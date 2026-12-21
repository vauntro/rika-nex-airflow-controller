#pragma once
// Akustische Signale über einen passiven Buzzer (ab 0.4.1).
//
// Drei Klangfamilien, damit man sie auch aus dem Nebenraum nicht verwechselt:
//   fröhlich  – kurz, hell, steigend        (alles gut, etwas hat geklappt)
//   Hinweis   – ein oder zwei neutrale Piepe (Automatik tut gerade etwas)
//   Alarm     – tief, fallend oder Sirene, wiederholt sich bis zum Quittieren
//               oder bis die Ursache weg ist
//
// "Buzzer stumm" (Home Assistant, EEPROM) unterdrückt fröhliche Töne und Hinweise,
// Alarme kommen immer. Die Tonfolgen stehen in buzzer.cpp, die Zuordnung zu den
// Ereignissen in luftbox.cpp und main.cpp (Aufrufe von buzzer::play / raise / clear).

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>

namespace buzzer {

enum class Signal : uint8_t {
  // fröhlich
  Bereit,        // gestartet und erstmals mit MQTT verbunden: Dreiklang aufwärts
  Erreicht,      // Luftstellung auf Befehl erreicht: kurzes "Pling"
  Gespeichert,   // Nullpunkt gespeichert: zwei kurze hohe Töne
  // Hinweis
  TuerAuf,       // Tür auf erkannt, Luft geht ganz auf: ein Piep
  Zurueck,       // Haltezeit vorbei, Luft fährt zurück: zwei Piepe
  Count
};

// Alarme, nach Vorrang sortiert (kleinster Wert zuerst gespielt)
enum class Alarm : uint8_t {
  Riemen,        // Riemen übergesprungen oder Stellung weicht ab: Sirene hoch/tief
  Fuehler,       // Temperaturfühler defekt: drei lange tiefe Töne
  Hardware,      // PCA9685 oder AS5600 fehlt/gestört: fallende Tonfolge
  Count
};

using DiscoveryFn = void (*)(const char* component, const char* objectId, JsonDocument& doc);
using TopicFn = String (*)(const char* suffix);

void begin(PubSubClient& mqtt, DiscoveryFn discovery, TopicFn topic);
void announce();
bool handleMessage(const String& topicSuffix, const String& msg);
void loop();

void play(Signal s);          // einmal spielen (stumm -> nichts)
void raise(Alarm a);          // Alarm setzen; ein neuer Alarm ertönt sofort, auch wenn stumm
void clear(Alarm a);          // Ursache weg: Alarm beenden
bool active(Alarm a);

}  // namespace buzzer
