#include "luftbox.h"

#include <EEPROM.h>
#include <Wire.h>

#include "buzzer.h"
#include "config.h"

namespace luftbox {
namespace {

PubSubClient* mq = nullptr;
DiscoveryFn publishDiscovery = nullptr;
TopicFn topic = nullptr;

// --- Zustand -----------------------------------------------------------------
bool pcaOk = false;
int soll = -1;                  // Soll-Stellung in ‰, -1 = seit dem Start nicht gestellt
int ist = -1;                   // Ist-Stellung (AS5600) in ‰, -1 = ungültig
int istRaw = -1;                // Ist als Weg ab "ganz zu" in raw (0 … AS_RAW_STOP_OPEN), -1 = ungültig
int asRawClosed = AS_RAW_CLOSED_DEFAULT;
unsigned long pulseUntil = 0;   // 0 = kein Puls aktiv
unsigned long checkAt = 0;      // Zeitpunkt der Plausibilitätsprüfung nach einer Fahrt
bool calibrationMove = false;   // letzte Fahrt kam vom Kalibrier-Puls
int lastUs = -1;                // zuletzt gefahrener Puls (für das Nachstellen)
int correctionsLeft = 0;        // verbleibende Nachstell-Fahrten für die aktuelle Soll-Stellung
unsigned long lastAsRead = 0;
unsigned long lastAsPublish = 0;
int lastAsRawPublished = -1000;
unsigned long lastDiagPublish = 0;
String lastSensorStatus;
String lastStatus;
bool chimeOnOk = false;         // Befehl aus HA: beim Erreichen der Stellung "Pling" spielen
bool pcaFault = false;          // für den Alarm Hardware
unsigned long asBadSince = 0;   // seit wann der AS5600 gestört ist, 0 = ok

// Türautomatik
enum class DoorPhase { Idle, Open, Hold };  // Hold = Tür wieder zu, Haltezeit läuft
DoorPhase doorPhase = DoorPhase::Idle;
bool doorAuto = true;                 // in HA abschaltbar (EEPROM)
int doorHoldMin = AIR_DOOR_HOLD_MIN_DEFAULT;
bool doorIsOpen = false;              // letzter gemeldeter Türzustand
int doorReturn = -1;                  // Stellung vor dem Öffnen in ‰, -1 = unbekannt
unsigned long doorClosedAt = 0;
String lastDoorStatus;

struct Preset { const char* name; int permille; };
const Preset kPresets[] = {AIR_PRESETS};
const char* const kManual = "Manuell";

void pub(const char* suffix, const String& value, bool retain = false) {
  if (mq && mq->connected()) mq->publish(topic(suffix).c_str(), value.c_str(), retain);
}

void event(const String& e) { pub("event", e); }

// Alarm Hardware: Servo-Treiber fehlt oder AS5600 länger als AS_ALARM_MS gestört
void updateHardwareAlarm() {
  bool asFault = asBadSince && millis() - asBadSince >= AS_ALARM_MS;
  if (pcaFault || asFault) buzzer::raise(buzzer::Alarm::Hardware);
  else buzzer::clear(buzzer::Alarm::Hardware);
}

// --- PCA9685 (ein Servo-Kanal, 50 Hz) -----------------------------------------
bool pcaWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(PCA9685_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool pcaBegin() {
  if (!pcaWrite(0x00, 0x10)) return false;  // Sleep
  pcaWrite(0xFE, 121);                       // Prescaler 50 Hz
  pcaWrite(0x01, 0x04);                      // Totem-Pole
  pcaWrite(0x00, 0x20);                      // Auto-Increment, aufwachen
  delay(5);
  pcaWrite(0x00, 0xA0);                      // Restart
  return true;
}

void pcaSet(uint16_t on, uint16_t off) {
  Wire.beginTransmission(PCA9685_ADDR);
  Wire.write(0x06 + 4 * SERVO_CHANNEL);
  Wire.write(on & 0xFF);
  Wire.write(on >> 8);
  Wire.write(off & 0xFF);
  Wire.write(off >> 8);
  Wire.endTransmission();
}

void pulseOff() {
  pcaSet(0, 0x1000);  // FULL_OFF: kein Puls, Servo kraftlos
  pulseUntil = 0;
}

bool pulse(int us) {
  if (!pcaOk) pcaOk = pcaBegin();  // z. B. nach Umstecken bei laufendem Board
  if (!pcaOk) {
    event("luft:pca9685_fehlt");
    pcaFault = true;
    updateHardwareAlarm();
    return false;
  }
  if (pcaFault) {
    pcaFault = false;
    updateHardwareAlarm();
  }
  pcaSet(0, (uint16_t)(us * 4096UL / 20000UL));
  pulseUntil = millis() + SERVO_MOVE_MS;
  if (pulseUntil == 0) pulseUntil = 1;
  checkAt = pulseUntil + AIR_CHECK_DELAY_MS;
  return true;
}

// --- Umrechnung ‰ <-> µs / raw (Skala in zwei Abschnitten) ---------------------------
int clampUs(int us) { return constrain(us, AIR_US_LIMIT_OPEN, AIR_US_LIMIT_CLOSED); }

const int kPtsPermille[] = AIR_PTS_PERMILLE;
const int kPtsUsOpen[] = AIR_PTS_US_OPEN;
const int kPtsUsClose[] = AIR_PTS_US_CLOSE;
const int kPtsN = sizeof(kPtsPermille) / sizeof(kPtsPermille[0]);

// opening = true: Ziel liegt offener als die aktuelle Stellung (‰ steigt)
int permilleToUs(int p, bool opening) {
  p = constrain(p, 0, 1000);
  const int* us = opening ? kPtsUsOpen : kPtsUsClose;
  for (int i = 1; i < kPtsN; i++) {
    if (p <= kPtsPermille[i]) {
      float t = float(p - kPtsPermille[i - 1]) / (kPtsPermille[i] - kPtsPermille[i - 1]);
      return clampUs((int)lroundf(us[i - 1] + (us[i] - us[i - 1]) * t));
    }
  }
  return clampUs(us[kPtsN - 1]);
}

bool isPreset(int permille) {
  for (const Preset& p : kPresets)
    if (p.permille == permille) return true;
  return false;
}

// Soll in ‰ -> Weg in raw ab "ganz zu"
float permilleToRaw(int p) {
  p = constrain(p, 0, 1000);
  return p <= 500 ? AS_RAW_AT_500 * p / 500.0f
                  : AS_RAW_AT_500 + (AS_RAW_AT_1000 - AS_RAW_AT_500) * (p - 500) / 500.0f;
}

// Weg in raw ab "ganz zu" -> ‰; der Leerweg über AS_RAW_AT_1000 zählt als 1000 ‰
int rawToPermille(int rel) {
  if (rel <= 0) return 0;
  if (rel >= AS_RAW_AT_1000) return 1000;
  if (rel <= AS_RAW_AT_500) return (int)lroundf(rel * 500.0f / AS_RAW_AT_500);
  return 500 + (int)lroundf((rel - AS_RAW_AT_500) * 500.0f / (AS_RAW_AT_1000 - AS_RAW_AT_500));
}

const char* presetName(int permille) {
  for (const Preset& p : kPresets)
    if (p.permille == permille) return p.name;
  return kManual;
}

void setStatus(const String& s) {
  if (s == lastStatus) return;
  lastStatus = s;
  pub("luft/status", s, true);
}

// Fährt die Luftbox auf eine Stellung. viaPreset = bewusste Auswahl (darf unter die Sperre).
void moveTo(int permille, bool viaPreset) {
  permille = constrain(permille, 0, 1000);
  if (!viaPreset && permille < AIR_LOCK_PERMILLE) {
    // Software-Sperre wie der Hebel am Original-Schieber: ganz zu nur über "Glut halten"
    permille = AIR_LOCK_PERMILLE;
    event("luft:sperre");
  }
  // Fahrtrichtung aus der Ist-Stellung (sonst letztes Soll) bestimmt die Pulstabelle
  int from = ist >= 0 ? ist : soll;
  bool opening = from < 0 ? true : permille > from;
  int us = permilleToUs(permille, opening);
  chimeOnOk = false;  // nur Befehle aus HA setzen das nach dem Aufruf wieder
  if (!pulse(us)) return;
  soll = permille;
  lastUs = us;
  correctionsLeft = AIR_CORR_MAX;
  calibrationMove = false;
  pub("luft/soll", String(soll), true);
  pub("luft/preset", presetName(soll), true);
  pub("luft/stellung", String(soll) + " ‰ / " + String(us) + " µs", true);
  event("luft:" + String(soll) + "/" + String(us) + "us");
  setStatus("fährt");
}

// --- Zustand in Worten -------------------------------------------------------------
// Rikatronic-Aufteilung: 0–500 ‰ öffnet die Sekundärluft (Primär zu),
// 500–1000 ‰ öffnet zusätzlich die Primärluft (Sekundär voll offen).
String describe(int p) {
  p = constrain(p, 0, 1000);
  int sek = min(p, 500) / 5;           // %
  int pri = max(p - 500, 0) / 5;       // %
  String luft;
  if (p <= 10) luft = "ganz zu";
  else if (p >= 990) luft = "ganz auf";
  else if (pri == 0) luft = "Sekundärluft " + String(sek) + " %, Primärluft zu";
  else luft = "Sekundärluft offen, Primärluft " + String(pri) + " %";
  // nächstgelegene Voreinstellung, wenn nah genug
  for (const Preset& pr : kPresets)
    if (abs(p - pr.permille) <= AIR_PRESET_NEAR_PERMILLE) return String(pr.name) + " · " + luft;
  return luft;
}

void publishDescription() {
  int p = ist >= 0 ? ist : soll;
  if (p < 0) return;
  String text = describe(p);
  if (ist < 0) text += " (Soll, Ist fehlt)";
  pub("luft/zustand", text, true);
  pub("luft/primaer", String(max(constrain(p, 0, 1000) - 500, 0) / 5), true);
  pub("luft/sekundaer", String(min(constrain(p, 0, 1000), 500) / 5), true);
}

// --- AS5600 ---------------------------------------------------------------------
bool asRead(uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)AS5600_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// EEPROM: 0–1 Magic, 2–3 Nullpunkt raw, 4 Magic Türautomatik, 5 ein/aus, 6 Haltezeit in min
#define EEPROM_DOOR_MAGIC 0xD7

void loadZero() {
  EEPROM.begin(16);
  uint16_t magic = EEPROM.read(0) | (EEPROM.read(1) << 8);
  int raw = EEPROM.read(2) | (EEPROM.read(3) << 8);
  if (magic == EEPROM_MAGIC && raw >= 0 && raw < 4096) asRawClosed = raw;
  if (EEPROM.read(4) == EEPROM_DOOR_MAGIC) {
    doorAuto = EEPROM.read(5) != 0;
    doorHoldMin = min((int)EEPROM.read(6), AIR_DOOR_HOLD_MIN_MAX);
  }
}

void saveDoorSettings() {
  EEPROM.write(4, EEPROM_DOOR_MAGIC);
  EEPROM.write(5, doorAuto ? 1 : 0);
  EEPROM.write(6, (uint8_t)doorHoldMin);
  EEPROM.commit();
}

void saveZero(int raw) {
  EEPROM.write(0, EEPROM_MAGIC & 0xFF);
  EEPROM.write(1, EEPROM_MAGIC >> 8);
  EEPROM.write(2, raw & 0xFF);
  EEPROM.write(3, raw >> 8);
  EEPROM.commit();
}

void readAngle() {
  uint8_t b[2], st;
  if (!asRead(0x0C, b, 2) || !asRead(0x0B, &st, 1)) {
    ist = -1;
    istRaw = -1;
    if (lastSensorStatus != "keine Antwort") {
      lastSensorStatus = "keine Antwort";
      pub("luft/magnet", lastSensorStatus, true);
    }
    if (!asBadSince) asBadSince = millis() | 1;
    return;
  }
  int raw = ((b[0] & 0x0F) << 8) | b[1];
  // Diagnose alle AS_DIAG_MS: Rohwinkel, AGC (Verstärkung, 3,3 V: 0–128, klein = starkes Feld)
  // und Magnitude (Feldstärke nach der AGC, 12 Bit)
  if (millis() - lastDiagPublish >= AS_DIAG_MS) {
    uint8_t agc, mag[2];
    if (asRead(0x1A, &agc, 1) && asRead(0x1B, mag, 2)) {
      lastDiagPublish = millis();
      pub("luft/raw", String(raw));
      pub("luft/agc", String(agc));
      pub("luft/magnitude", String(((mag[0] & 0x0F) << 8) | mag[1]));
    }
  }
  String status = !(st & 0x20) ? "fehlt" : (st & 0x08) ? "zu stark" : (st & 0x10) ? "zu schwach" : "ok";
  // Weg ab "ganz zu" modulo 4096 (Umbruch liegt im Arbeitsbereich). ±5° an den Anschlägen
  // werden auf 0 bzw. Vollausschlag geklemmt, alles weiter außerhalb ist eine Störung.
  int rel = ((raw - asRawClosed) % 4096 + 4096) % 4096;
  bool inRange = true;
  if (rel >= 4096 - AS_TOL_RAW) rel = 0;
  else if (rel > AS_RAW_STOP_OPEN && rel <= AS_RAW_STOP_OPEN + AS_TOL_RAW) rel = AS_RAW_STOP_OPEN;
  else if (rel > AS_RAW_STOP_OPEN) inRange = false;
  if (status == "ok" && !inRange) {
    int dev = rel - AS_RAW_STOP_OPEN < 4096 - rel ? rel - AS_RAW_STOP_OPEN : -(4096 - rel);
    char tb[40];
    snprintf(tb, sizeof(tb), "außerhalb Bereich (%+.1f°)", dev * 360.0f / 4096.0f);
    status = tb;
  }
  if (status != lastSensorStatus) {
    lastSensorStatus = status;
    pub("luft/magnet", status, true);
  }
  if (status != "ok") {
    ist = -1;
    istRaw = -1;
    if (!asBadSince) asBadSince = millis() | 1;
    return;
  }
  asBadSince = 0;
  istRaw = rel;
  ist = rawToPermille(rel);
  int d = abs(raw - lastAsRawPublished);
  d = min(d, 4096 - d);
  if (d < AS_CHANGE_RAW && millis() - lastAsPublish < AS_PUBLISH_MS) return;
  lastAsRawPublished = raw;
  lastAsPublish = millis();
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1f", rel * 360.0f / 4096.0f);
  pub("luft/ist_winkel", buf);
  pub("luft/ist", String(ist));
  publishDescription();
}

// Nach jeder Fahrt: stimmt die gemessene Stellung mit dem Soll überein?
void checkPosition() {
  if (soll < 0 || calibrationMove) return;
  if (ist < 0) {
    setStatus("Sensor: " + lastSensorStatus);
    return;
  }
  int diff = ist - soll;
  pub("luft/abweichung", String(diff), true);
  // Abweichung als Winkel; bei Soll 1000 ‰ zählt der Leerweg darüber nicht als Abweichung
  float diffDeg = (istRaw - permilleToRaw(soll)) * 360.0f / 4096.0f;
  if (soll == 1000 && diffDeg > 0) diffDeg = 0;
  if (fabsf(diffDeg) > AIR_BELT_JUMP_DEG) {
    // So viel Abweichung kommt nicht vom Spiel (ca. 5°), sondern von einem übergesprungenen Riemen
    // (ein Zahn = 18°) oder einer klemmenden Klappe. Nicht nachstellen, Störung melden.
    correctionsLeft = 0;
    char tb[48];
    snprintf(tb, sizeof(tb), "Störung: Riemen übergesprungen? (%+.0f°)", diffDeg);
    setStatus(tb);
    event("luft:riemensprung:" + String((int)lroundf(diffDeg)));
    buzzer::raise(buzzer::Alarm::Riemen);
    return;
  }
  int tol = soll == 0 ? AIR_CLOSED_TOL_PERMILLE : AIR_CHECK_TOL_PERMILLE;
  // Voreinstellungen sollen sauber sitzen: dort schon ab AIR_PRESET_TOL_DEG nachstellen
  bool needCorr = abs(diff) > tol || (isPreset(soll) && soll != 1000 && fabsf(diffDeg) > AIR_PRESET_TOL_DEG);
  if (needCorr && correctionsLeft > 0 && lastUs > 0) {
    // Nachstellen: Puls um die gemessene Winkelabweichung korrigieren, innerhalb der harten Grenzen.
    // Bei Soll 0 ‰ bleibt der Puls an der Grenze, die Fahrt wird dann einfach wiederholt.
    correctionsLeft--;
    int step = (int)lroundf(diffDeg * AIR_US_PER_DEG);  // offener als Soll -> größerer Puls
    if (abs(step) < AIR_CORR_MIN_US) step = step < 0 ? -AIR_CORR_MIN_US : AIR_CORR_MIN_US;
    int us = clampUs(lastUs + step);
    if (pulse(us)) {
      lastUs = us;
      pub("luft/stellung", String(soll) + " ‰ / " + String(us) + " µs", true);
      event("luft:nachstellen:" + String(diff) + "/" + String(us) + "us");
      setStatus("Nachstellen " + String(diff > 0 ? "+" : "") + String(diff) + " ‰");
      return;
    }
  }
  if (abs(diff) > tol) {
    setStatus("Abweichung " + String(diff > 0 ? "+" : "") + String(diff) + " ‰");
    event("luft:abweichung:" + String(diff));
    buzzer::raise(buzzer::Alarm::Riemen);
  } else {
    setStatus("ok");
    buzzer::clear(buzzer::Alarm::Riemen);
    if (chimeOnOk) buzzer::play(buzzer::Signal::Erreicht);
  }
  chimeOnOk = false;
}

// --- Türautomatik -----------------------------------------------------------------
// Ziel nach der Haltezeit: Stellung vor dem Öffnen. Unter der Sperre (= "Glut halten") wäre das nach dem
// Nachlegen ganz zu, deshalb dann AIR_DOOR_RETURN_FROM_CLOSED. -1 = unbekannt, Luftbox bleibt auf Anfeuern.
int doorTarget() {
  if (doorReturn < 0) return -1;
  return doorReturn < AIR_LOCK_PERMILLE ? AIR_DOOR_RETURN_FROM_CLOSED : doorReturn;
}

unsigned long doorHoldMs() { return (unsigned long)doorHoldMin * 60000UL; }

void publishDoorStatus() {
  String s;
  if (!doorAuto) {
    s = "aus";
  } else if (doorPhase == DoorPhase::Idle) {
    s = "bereit";
  } else {
    int t = doorTarget();
    String ziel = t < 0 ? String("bleibt auf Anfeuern") : String("danach ") + presetName(t) + " (" + t + " ‰)";
    if (doorPhase == DoorPhase::Open) {
      s = "Tür offen · Anfeuern, " + ziel;
    } else {
      unsigned long left = doorHoldMs() - min(doorHoldMs(), millis() - doorClosedAt);
      s = "Anbrennen · noch " + String((left + 59999UL) / 60000UL) + " min, " + ziel;
    }
  }
  if (s == lastDoorStatus) return;
  lastDoorStatus = s;
  pub("tuer/automatik_status", s, true);
}

void doorFinish() {
  doorPhase = DoorPhase::Idle;
  int t = doorTarget();
  if (t < 0) {
    event("tuer:zurueck_unbekannt");
  } else {
    event("tuer:zurueck:" + String(t));
    buzzer::play(buzzer::Signal::Zurueck);
    if (t != soll) moveTo(t, isPreset(t));
  }
  publishDoorStatus();
}

// Ein Befehl aus HA während der Türautomatik. true = verbraucht (nicht fahren).
bool doorInterceptCommand(int permille, bool viaPreset) {
  if (doorPhase == DoorPhase::Open) {
    // Tür offen: Luft bleibt ganz auf, der Befehl wird zum Ziel nach der Haltezeit
    doorReturn = viaPreset ? permille : max(permille, AIR_LOCK_PERMILLE);
    event("tuer:vorgemerkt:" + String(doorReturn));
    pub("luft/soll", String(soll), true);  // HA-Regler zurück auf die echte Stellung
    pub("luft/preset", presetName(soll), true);
    publishDoorStatus();
    return true;
  }
  if (doorPhase == DoorPhase::Hold) {
    // Tür zu, Haltezeit läuft: Handbefehl beendet sie
    doorPhase = DoorPhase::Idle;
    event("tuer:haltezeit_abgebrochen");
    publishDoorStatus();
  }
  return false;
}

// --- Home Assistant ---------------------------------------------------------------
void discoverSensor(const char* id, const char* name, const char* stateSuffix, const char* unit,
                    const char* icon, bool diagnostic = false) {
  JsonDocument d;
  d["name"] = name;
  d["state_topic"] = topic(stateSuffix);
  if (unit) {
    d["unit_of_measurement"] = unit;
    d["state_class"] = "measurement";
  }
  d["icon"] = icon;
  if (diagnostic) d["entity_category"] = "diagnostic";
  publishDiscovery("sensor", id, d);
}

}  // namespace

void begin(PubSubClient& mqtt, DiscoveryFn discovery, TopicFn topicFn) {
  mq = &mqtt;
  publishDiscovery = discovery;
  topic = topicFn;
  loadZero();
  // Nach dem Start kein Puls: der Servo bewegt sich erst auf Befehl
  pcaOk = pcaBegin();
  if (pcaOk) pulseOff();
  else Serial.println("PCA9685 nicht gefunden");
}

void announce() {
  {
    JsonDocument d;
    d["name"] = "Luftklappe";
    d["command_topic"] = topic("cmd/luft_soll");
    d["state_topic"] = topic("luft/soll");
    d["min"] = 0;
    d["max"] = 1000;
    d["step"] = 5;
    d["mode"] = "slider";
    d["unit_of_measurement"] = "‰";
    d["icon"] = "mdi:valve";
    publishDiscovery("number", "luftklappe", d);
  }
  {
    JsonDocument d;
    d["name"] = "Luftbox Stellung";
    d["command_topic"] = topic("cmd/luft_preset");
    d["state_topic"] = topic("luft/preset");
    JsonArray opts = d["options"].to<JsonArray>();
    opts.add(kManual);
    for (const Preset& p : kPresets) opts.add(p.name);
    d["icon"] = "mdi:fire";
    publishDiscovery("select", "luftbox_stellung", d);
  }
  discoverSensor("luftklappe_stellung", "Luftklappe Stellung", "luft/stellung", nullptr, "mdi:valve");
  discoverSensor("luftbox_stellung_ist", "Luftbox Stellung Ist", "luft/ist", "‰", "mdi:angle-acute");
  discoverSensor("luftbox_winkel", "Luftbox Winkel", "luft/ist_winkel", "°", "mdi:angle-acute");
  discoverSensor("luftklappe_abweichung", "Luftklappe Abweichung", "luft/abweichung", "‰", "mdi:delta");
  discoverSensor("luftklappe_status", "Luftklappe Status", "luft/status", nullptr, "mdi:check-decagram");
  discoverSensor("luftbox_zustand", "Luftbox Zustand", "luft/zustand", nullptr, "mdi:weather-windy");
  discoverSensor("primaerluft", "Primärluft", "luft/primaer", "%", "mdi:arrow-up-bold-box-outline");
  discoverSensor("sekundaerluft", "Sekundärluft", "luft/sekundaer", "%", "mdi:arrow-down-bold-box-outline");
  discoverSensor("as5600_magnet", "AS5600 Magnet", "luft/magnet", nullptr, "mdi:magnet", true);
  discoverSensor("as5600_raw", "AS5600 Rohwinkel", "luft/raw", nullptr, "mdi:angle-acute", true);
  discoverSensor("as5600_agc", "AS5600 AGC", "luft/agc", nullptr, "mdi:magnet", true);
  discoverSensor("as5600_magnitude", "AS5600 Feldstärke", "luft/magnitude", nullptr, "mdi:magnet", true);
  {
    JsonDocument d;
    d["name"] = "Nullpunkt setzen";
    d["command_topic"] = topic("cmd/luft_nullpunkt");
    d["payload_press"] = "setzen";
    d["icon"] = "mdi:target";
    d["entity_category"] = "config";
    publishDiscovery("button", "nullpunkt", d);
  }
  {
    // Nur zum Kalibrieren: roher Servo-Puls ohne Grenzen der Luftbox
    JsonDocument d;
    d["name"] = "Servo-Puls (Kalibrierung)";
    d["command_topic"] = topic("cmd/servo_puls");
    d["state_topic"] = topic("servo/puls");
    d["min"] = 500;
    d["max"] = 2500;
    d["step"] = 5;
    d["mode"] = "box";
    d["unit_of_measurement"] = "µs";
    d["icon"] = "mdi:tune-variant";
    d["entity_category"] = "config";
    publishDiscovery("number", "servo_puls", d);
  }
  {
    JsonDocument d;
    d["name"] = "Türautomatik";
    d["command_topic"] = topic("cmd/tuer_automatik");
    d["state_topic"] = topic("tuer/automatik");
    d["icon"] = "mdi:door-open";
    d["entity_category"] = "config";
    publishDiscovery("switch", "tuer_automatik", d);
  }
  {
    JsonDocument d;
    d["name"] = "Anfeuern nach Türschließen";
    d["command_topic"] = topic("cmd/tuer_haltezeit");
    d["state_topic"] = topic("tuer/haltezeit");
    d["min"] = 0;
    d["max"] = AIR_DOOR_HOLD_MIN_MAX;
    d["step"] = 1;
    d["mode"] = "box";
    d["unit_of_measurement"] = "min";
    d["icon"] = "mdi:timer-sand";
    d["entity_category"] = "config";
    publishDiscovery("number", "tuer_haltezeit", d);
  }
  discoverSensor("tuer_automatik_status", "Türautomatik Status", "tuer/automatik_status", nullptr, "mdi:door-open");
  // Zustände nach (Neu-)Verbindung erneut senden
  if (soll >= 0) {
    pub("luft/soll", String(soll), true);
    pub("luft/preset", presetName(soll), true);
  }
  lastSensorStatus = "";
  lastStatus = "";
  lastDoorStatus = "";
  lastAsRawPublished = -1000;
  pub("tuer/automatik", doorAuto ? "ON" : "OFF", true);
  pub("tuer/haltezeit", String(doorHoldMin), true);
  publishDoorStatus();
  setStatus(soll < 0 ? "bereit (nicht gestellt)" : "ok");
}

bool handleMessage(const String& t, const String& msg) {
  if (t == "cmd/luft_soll") {
    if (!msg.length()) return true;
    int p = constrain((int)lroundf(msg.toFloat()), 0, 1000);
    if (!doorInterceptCommand(p, false)) {
      moveTo(p, false);
      chimeOnOk = true;
    }
    return true;
  }
  if (t == "cmd/luft_preset") {
    for (const Preset& p : kPresets) {
      if (msg == p.name) {
        if (!doorInterceptCommand(p.permille, true)) {
          moveTo(p.permille, true);
          chimeOnOk = true;
        }
        return true;
      }
    }
    return true;  // "Manuell" bewegt nichts
  }
  if (t == "cmd/luft_nullpunkt") {
    uint8_t b[2];
    if (asRead(0x0C, b, 2)) {
      asRawClosed = ((b[0] & 0x0F) << 8) | b[1];
      saveZero(asRawClosed);
      lastAsRawPublished = -1000;
      event("luft:nullpunkt:" + String(asRawClosed));
      buzzer::play(buzzer::Signal::Gespeichert);
    } else {
      event("luft:nullpunkt_fehler");
    }
    return true;
  }
  if (t == "cmd/tuer_automatik") {
    bool on = msg == "ON";
    if (on != doorAuto) {
      doorAuto = on;
      saveDoorSettings();
      event(on ? "tuer:automatik_ein" : "tuer:automatik_aus");
      if (!on) doorPhase = DoorPhase::Idle;  // Luftbox bleibt, wo sie ist
    }
    pub("tuer/automatik", doorAuto ? "ON" : "OFF", true);
    publishDoorStatus();
    if (on && doorIsOpen && doorPhase == DoorPhase::Idle) doorChanged(true);  // Tür steht gerade offen
    return true;
  }
  if (t == "cmd/tuer_haltezeit") {
    int m = constrain((int)lroundf(msg.toFloat()), 0, AIR_DOOR_HOLD_MIN_MAX);
    if (m != doorHoldMin) {
      doorHoldMin = m;
      saveDoorSettings();
    }
    pub("tuer/haltezeit", String(doorHoldMin), true);
    publishDoorStatus();
    return true;
  }
  if (t == "cmd/servo_puls") {
    if (doorPhase == DoorPhase::Open) {
      event("tuer:kalibrierung_gesperrt");  // bei offener Tür bleibt die Luft ganz auf
      return true;
    }
    if (doorPhase == DoorPhase::Hold) {
      doorPhase = DoorPhase::Idle;
      event("tuer:haltezeit_abgebrochen");
      publishDoorStatus();
    }
    int us = constrain((int)lroundf(msg.toFloat()), 500, 2500);
    if (pulse(us)) {
      calibrationMove = true;
      correctionsLeft = 0;
      pub("servo/puls", String(us), true);
      event("luft:kalibrierung:" + String(us) + "us");
      setStatus("Kalibrierung " + String(us) + " µs");
    }
    return true;
  }
  return false;
}

void loop() {
  unsigned long now = millis();
  if (pulseUntil && (long)(now - pulseUntil) >= 0) pulseOff();
  // AS5600 auch ohne MQTT lesen: Türautomatik und Nachstellen brauchen das Ist offline
  if (now - lastAsRead >= AS_INTERVAL_MS) {
    lastAsRead = now;
    readAngle();
    updateHardwareAlarm();
  }
  if (checkAt && (long)(now - checkAt) >= 0) {
    checkAt = 0;
    checkPosition();
  }
  if (doorPhase == DoorPhase::Hold) {
    if (now - doorClosedAt >= doorHoldMs()) doorFinish();
    else publishDoorStatus();  // Restzeit, sendet nur bei Änderung
  }
}

void doorChanged(bool open) {
  doorIsOpen = open;
  if (!doorAuto) return;
  if (open) {
    if (doorPhase == DoorPhase::Idle) {
      // Stellung vor dem Öffnen merken (wiederholtes Öffnen während der Haltezeit behält sie)
      if (soll < 0 && ist < 0) readAngle();
      doorReturn = soll >= 0 ? soll : ist;
    }
    doorPhase = DoorPhase::Open;
    event("tuer:anfeuern");
    buzzer::play(buzzer::Signal::TuerAuf);
    if (soll != AIR_DOOR_OPEN_PERMILLE || ist < 0 || ist < AIR_DOOR_OPEN_PERMILLE - AIR_CHECK_TOL_PERMILLE)
      moveTo(AIR_DOOR_OPEN_PERMILLE, true);
  } else if (doorPhase == DoorPhase::Open) {
    doorPhase = DoorPhase::Hold;
    doorClosedAt = millis();
    event("tuer:anbrennen:" + String(doorHoldMin) + "min");
  }
  publishDoorStatus();
}

int sollPermille() { return soll; }
int istPermille() { return ist; }

}  // namespace luftbox
