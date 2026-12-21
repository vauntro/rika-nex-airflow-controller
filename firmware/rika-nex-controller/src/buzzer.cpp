#include "buzzer.h"

#include <EEPROM.h>

#include "config.h"

namespace buzzer {
namespace {

PubSubClient* mq = nullptr;
DiscoveryFn publishDiscovery = nullptr;
TopicFn topic = nullptr;

// --- Tonfolgen ---------------------------------------------------------------------
// {Frequenz in Hz, Dauer in ms}; Frequenz 0 = Pause; {0, 0} beendet die Folge.
// Fröhlich: hohe Töne (Dur, steigend). Alarm: tiefe Töne, fallend oder Sirene, deutlich länger.
struct Note { uint16_t hz; uint16_t ms; };

const Note kBereit[]      = {{1047, 110}, {1319, 110}, {1568, 110}, {2093, 260}, {0, 0}};  // c-e-g-c
const Note kErreicht[]    = {{1568, 70}, {2093, 130}, {0, 0}};                              // g-c "Pling"
const Note kGespeichert[] = {{2093, 80}, {0, 70}, {2093, 80}, {0, 0}};
const Note kTuerAuf[]     = {{880, 150}, {0, 0}};
const Note kZurueck[]     = {{880, 120}, {0, 120}, {880, 120}, {0, 0}};

const Note kAlarmRiemen[] = {{1400, 250}, {700, 250}, {1400, 250}, {700, 250},
                             {1400, 250}, {700, 250}, {1400, 250}, {700, 250}, {0, 0}};
const Note kAlarmFuehler[] = {{500, 600}, {0, 200}, {500, 600}, {0, 200}, {500, 600}, {0, 0}};
const Note kAlarmHardware[] = {{1200, 200}, {900, 200}, {650, 200}, {450, 600}, {0, 0}};

const Note* const kSignals[] = {kBereit, kErreicht, kGespeichert, kTuerAuf, kZurueck};
const Note* const kAlarms[] = {kAlarmRiemen, kAlarmFuehler, kAlarmHardware};
const char* const kSignalNames[] = {"Bereit", "Stellung erreicht", "Gespeichert", "Tür auf", "Zurückfahren"};
const char* const kAlarmNames[] = {"Riemen/Abweichung", "Temperaturfühler", "Servo-Treiber/AS5600"};
const char* const kAlarmIds[] = {"riemen", "fuehler", "hardware"};
const char* const kTestNone = "–";
constexpr int kNumSignals = (int)Signal::Count;
constexpr int kNumAlarms = (int)Alarm::Count;

// --- Zustand -----------------------------------------------------------------------
bool muted = false;
uint8_t activeMask = 0;    // Ursache besteht
uint8_t ackedMask = 0;     // quittiert, keine Wiederholung mehr
unsigned long lastAlarmPlay = 0;

const Note* seq = nullptr; // laufende Folge
bool seqIsAlarm = false;
unsigned long noteEnd = 0;

// EEPROM: Byte 7 Magic, Byte 8 stumm (0–6 belegt die Luftbox, siehe luftbox.cpp)
#define EEPROM_BUZZER_MAGIC 0xB5

void pub(const char* suffix, const String& value, bool retain = false) {
  if (mq && mq->connected()) mq->publish(topic(suffix).c_str(), value.c_str(), retain);
}

void silence() {
#if PIN_BUZZER >= 0
  noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);  // MOSFET sicher aus
#endif
}

void startNote() {
  if (!seq || (seq->hz == 0 && seq->ms == 0)) {
    seq = nullptr;
    silence();
    return;
  }
#if PIN_BUZZER >= 0
  if (seq->hz) tone(PIN_BUZZER, seq->hz);
  else silence();
#endif
  noteEnd = millis() + seq->ms;
}

void start(const Note* s, bool isAlarm) {
  if (seq && seqIsAlarm && !isAlarm) return;  // ein laufender Alarm wird nicht übertönt
  seq = s;
  seqIsAlarm = isAlarm;
  startNote();
}

int firstPending() {  // höchster Vorrang unter den aktiven, nicht quittierten Alarmen
  uint8_t m = activeMask & ~ackedMask;
  for (int i = 0; i < kNumAlarms; i++)
    if (m & (1 << i)) return i;
  return -1;
}

void playAlarm(int i) {
  start(kAlarms[i], true);
  lastAlarmPlay = millis();
}

void publishAlarm() {
  String s;
  for (int i = 0; i < kNumAlarms; i++) {
    if (!(activeMask & (1 << i))) continue;
    if (s.length()) s += ", ";
    s += kAlarmNames[i];
    if (ackedMask & (1 << i)) s += " (quittiert)";
  }
  pub("buzzer/alarm", s.length() ? s : String("keiner"), true);
}

void loadSettings() {
  if (EEPROM.read(7) == EEPROM_BUZZER_MAGIC) muted = EEPROM.read(8) != 0;
}

void saveSettings() {
  EEPROM.write(7, EEPROM_BUZZER_MAGIC);
  EEPROM.write(8, muted ? 1 : 0);
  EEPROM.commit();
}

}  // namespace

void begin(PubSubClient& mqtt, DiscoveryFn discovery, TopicFn topicFn) {
  mq = &mqtt;
  publishDiscovery = discovery;
  topic = topicFn;
#if PIN_BUZZER >= 0
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
#endif
  loadSettings();  // EEPROM.begin() hat luftbox::begin() schon aufgerufen
}

void announce() {
  {
    JsonDocument d;
    d["name"] = "Buzzer stumm";
    d["command_topic"] = topic("cmd/buzzer_stumm");
    d["state_topic"] = topic("buzzer/stumm");
    d["icon"] = "mdi:volume-off";
    d["entity_category"] = "config";
    publishDiscovery("switch", "buzzer_stumm", d);
  }
  {
    JsonDocument d;
    d["name"] = "Alarm quittieren";
    d["command_topic"] = topic("cmd/buzzer_quittieren");
    d["payload_press"] = "quittieren";
    d["icon"] = "mdi:bell-check";
    publishDiscovery("button", "alarm_quittieren", d);
  }
  {
    JsonDocument d;
    d["name"] = "Alarm";
    d["state_topic"] = topic("buzzer/alarm");
    d["icon"] = "mdi:alarm-light";
    publishDiscovery("sensor", "alarm", d);
  }
  {
    // Zum Probehören: spielt das gewählte Signal einmal, auch wenn stumm
    JsonDocument d;
    d["name"] = "Buzzer Test";
    d["command_topic"] = topic("cmd/buzzer_test");
    d["state_topic"] = topic("buzzer/test");
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add(kTestNone);
    for (const char* n : kSignalNames) opts.add(n);
    for (const char* n : kAlarmNames) opts.add(String("Alarm ") + n);
    d["icon"] = "mdi:music-note";
    d["entity_category"] = "config";
    publishDiscovery("select", "buzzer_test", d);
  }
  pub("buzzer/stumm", muted ? "ON" : "OFF", true);
  pub("buzzer/test", kTestNone, true);
  publishAlarm();
}

bool handleMessage(const String& t, const String& msg) {
  if (t == "cmd/buzzer_stumm") {
    bool on = msg == "ON";
    if (on != muted) {
      muted = on;
      saveSettings();
      if (muted && seq && !seqIsAlarm) {
        seq = nullptr;
        silence();
      }
    }
    pub("buzzer/stumm", muted ? "ON" : "OFF", true);
    return true;
  }
  if (t == "cmd/buzzer_quittieren") {
    if (activeMask & ~ackedMask) pub("event", "alarm:quittiert");
    ackedMask |= activeMask;
    if (seq && seqIsAlarm) {
      seq = nullptr;
      silence();
    }
    publishAlarm();
    return true;
  }
  if (t == "cmd/buzzer_test") {
    for (int i = 0; i < kNumSignals; i++)
      if (msg == kSignalNames[i]) start(kSignals[i], false);
    for (int i = 0; i < kNumAlarms; i++)
      if (msg == String("Alarm ") + kAlarmNames[i]) start(kAlarms[i], true);
    pub("buzzer/test", kTestNone, true);  // Auswahl zurücksetzen, damit dasselbe Signal wieder wählbar ist
    return true;
  }
  return false;
}

void loop() {
  unsigned long now = millis();
  if (seq && (long)(now - noteEnd) >= 0) {
    seq++;
    startNote();
  }
  // Nicht quittierte Alarme in festen Abständen wiederholen
  int p = firstPending();
  if (p >= 0 && !seq && now - lastAlarmPlay >= BUZZER_ALARM_REPEAT_MS) playAlarm(p);
}

void play(Signal s) {
  if (muted || s >= Signal::Count) return;
  start(kSignals[(int)s], false);
}

void raise(Alarm a) {
  if (a >= Alarm::Count) return;
  uint8_t bit = 1 << (int)a;
  if (activeMask & bit) return;  // besteht schon (quittiert oder nicht)
  activeMask |= bit;
  ackedMask &= ~bit;
  pub("event", String("alarm:") + kAlarmIds[(int)a]);
  publishAlarm();
  playAlarm((int)a);  // sofort, auch wenn stumm
}

void clear(Alarm a) {
  if (a >= Alarm::Count) return;
  uint8_t bit = 1 << (int)a;
  if (!(activeMask & bit)) return;
  activeMask &= ~bit;
  ackedMask &= ~bit;
  pub("event", String("alarm:") + kAlarmIds[(int)a] + "_ende");
  publishAlarm();
}

bool active(Alarm a) { return a < Alarm::Count && (activeMask & (1 << (int)a)); }

}  // namespace buzzer
