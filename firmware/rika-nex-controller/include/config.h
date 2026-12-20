#pragma once

// ---------------------------------------------------------------------------
// Sensortyp des Original-Flammtemperatursensors
// Widerstand bei Raumtemperatur messen:
//   wenige Ohm   -> Thermoelement Typ K -> SENSOR_MAX31856
//   ca. 1000 Ohm -> PT1000             -> SENSOR_MAX31865
// Ergebnis 18.10.: ca. 6 Ohm, lief bereits an einem MAX6675 -> Thermoelement Typ K
// ---------------------------------------------------------------------------
#define SENSOR_MAX31856 1
#define SENSOR_MAX31865 2
#define SENSOR_MAX6675  3   // Typ K, vorhandenes Modul; erkennt nur offenen Fühler
#ifndef TEMP_SENSOR_TYPE
#define TEMP_SENSOR_TYPE SENSOR_MAX31856
#endif

// ---------------------------------------------------------------------------
// Pinbelegung je Board
// ---------------------------------------------------------------------------
#if defined(ESP8266)
// Wemos D1 Mini (erste Tests). Gemieden: D3/GPIO0 und D4/GPIO2 (Bootmodus),
// D8/GPIO15 nur als CS (muss beim Booten LOW sein, Modul-CS ist unkritisch).
#define PIN_SPI_MISO  12   // D6
#define PIN_SPI_MOSI  13   // D7 (nur MAX31856/MAX31865, MAX6675 braucht es nicht)
#define PIN_SPI_CS    15   // D8
#define PIN_I2C_SDA    4   // D2
#define PIN_I2C_SCL    5   // D1
#if TEMP_SENSOR_TYPE == SENSOR_MAX6675
// Platine D1 Mini (Dez. 2026): SCK des MAX6675 ist auf D0 geführt statt auf D5.
// Software-SPI, daher geht GPIO16 als Takt. Die Netzerkennung ist auf der
// Platine nicht bestückt und entfällt (meldet immer "netz"); D5 bleibt frei
// und wäre der Pin für eine spätere Netzerkennung (Teiler 10k/20k).
#define PIN_SPI_SCK   16   // D0 (Platine)
#define PIN_DOOR      13   // D7, frei solange MAX6675 genutzt wird
#define PIN_MAINS_SENSE -1 // nicht bestückt (D5 ist ab 0.4.1 der Buzzer)
// Passiver Buzzer (ab 0.4.1) über IRLZ44N: Gate 100–220 Ω an D5, 10k Gate->GND, Buzzer zwischen 5 V und Drain
#define PIN_BUZZER    14   // D5
#else
#define PIN_SPI_SCK   14   // D5
// MAX31856/MAX31865 belegen D7 (MOSI): Tür auf D0 mit externem 10k-Pull-up
// nach 3,3 V (GPIO16 hat keinen internen Pull-up), Netzerkennung entfällt.
#define PIN_DOOR      16   // D0
#define PIN_DOOR_EXTERNAL_PULLUP 1
#define PIN_MAINS_SENSE -1
#define PIN_BUZZER    -1   // D5 ist hier SCK, kein Pin frei
#endif
#define PIN_BATTERY   A0   // einziger ADC; D1 Mini hat 220k/100k-Teiler an Bord (max. 3,2 V)
// Mit zusätzlichem 100k-Vorwiderstand an A0 sind 4,2 V = Vollausschlag
#define BATTERY_FULLSCALE_V 4.2f
#else
// ESP32 DevKit (Zielhardware)
#define PIN_SPI_CS     5
#define PIN_SPI_SCK   18
#define PIN_SPI_MISO  19
#define PIN_SPI_MOSI  23
#define PIN_I2C_SDA   21
#define PIN_I2C_SCL   22
#define PIN_DOOR      27
#define PIN_MAINS_SENSE 34 // digital über Spannungsteiler
#define PIN_BATTERY   35   // Teiler 100k/100k
#define BATTERY_DIVIDER 2.0f
// Reserviert laut Schaltplan (docs/SCHALTPLAN.md), von der Firmware noch nicht genutzt
#define PIN_HEARTBEAT 25   // Lebenszeichen an den Hardware-Watchdog
#define PIN_SERVO_EN  26   // HIGH = Servoversorgung ein (Q1), E21
#define PIN_BUTTON    32   // Taster nach GND
#define PIN_LED       33   // Status-LED, HIGH = an
#define PIN_BUZZER    -1   // noch nicht im Schaltplan (OFFENE-PUNKTE.md)
#endif

// Türkontakt: geschlossene Tür = geschlossener Kontakt nach GND.
// Kabelbruch liest sich dadurch wie "Tür offen" (sichere Seite).
// Netzerkennung: 5 V von der Netzteilseite (vor dem Lademodul) über Teiler
// 10k/20k auf ca. 3,3 V -> HIGH = Netz vorhanden.

// MAX31865: Referenzwiderstand des Moduls (PT1000-Module meist 4300 Ohm)
#define MAX31865_RREF     4300.0f
#define MAX31865_RNOMINAL 1000.0f

// ---------------------------------------------------------------------------
// Luftbox: Servo (PCA9685) + AS5600, siehe luftbox.h und
// rika-nex-servotest/KALIBRIERUNG.md. Stellung in ‰: 0 = ganz zu, 1000 = ganz auf.
// ---------------------------------------------------------------------------
#define PCA9685_ADDR     0x40
#define SERVO_CHANNEL    1          // zweiter Kanal von links
#define SERVO_MOVE_MS    1000UL     // Puls nur zum Anfahren, danach aus (Servo hält nicht)
// Abbildung ‰ -> Servo-Puls. Stützpunkte = Voreinstellungen + 750 ‰, je Stützpunkt der im Lab
// gemessene Puls (20.12.2026, Feinkalibrierung: aus gleicher Richtung auf ±0,2° wiederholbar).
// Wegen ca. 3–4° Spiel im Riemenantrieb je Fahrtrichtung eigene Werte: öffnend (‰ steigt) bzw.
// schließend (‰ fällt). Zwischen den Stützpunkten linear.
#define AIR_PTS_PERMILLE  {0,    165,  335,  500,  750,  1000}
#define AIR_PTS_US_OPEN   {2280, 2030, 1786, 1555, 1265, 1010}
#define AIR_PTS_US_CLOSE  {2280, 2060, 1819, 1590, 1305, 1010}
// 1000 ‰ mit 1010 µs ≈ 160° (im Leerweg, Primär sicher ganz offen); 0 ‰ mit 2280 µs = 0,1°.
// Harte Grenzen des Pulses. Über 2280 µs drückt der Servo gegen die geschlossene Klappe,
// der Halter federt zurück und der Riemen kann springen (20.12.: Zahnsprung nach 2330/2360 µs).
#define AIR_US_LIMIT_CLOSED 2280
#define AIR_US_LIMIT_OPEN   1000    // ca. 162°, schon im Leerweg (Primär ab 158,2° ganz offen)
#define AIR_US_PER_DEG      8.0f    // Steigung Servo über Riemen (7,8 öffnend / 8,2 schließend)
// Software-Sperre (wie der Hebel am Original-Schieber): der freie Regler fährt nicht
// unter diesen Wert, ganz zu nur über die Auswahl "Glut halten".
// Alter Zwischenanschlag des Handschiebers bei ca. 27,6° ≈ 154 ‰ (neue Skala).
#define AIR_LOCK_PERMILLE 160
// Plausibilitätsprüfung nach jeder Fahrt (Ist vom AS5600 gegen Soll)
#define AIR_CHECK_DELAY_MS     500UL
#define AIR_CHECK_TOL_PERMILLE 20
// Nachstellen mit dem AS5600 (Labortest 21.11.2026: Hysterese 30–40 ‰, "Glut halten" blieb
// einmal bei 6,6° statt 0° stehen). Liegt das Ist nach einer Fahrt außerhalb der Toleranz,
// wird mit korrigiertem Puls nachgefahren, höchstens AIR_CORR_MAX-mal. 0 = aus.
#define AIR_CORR_MAX              2
#define AIR_CLOSED_TOL_PERMILLE   11   // bei Soll 0 ‰ ("Glut halten"): ca. 2°
#define AIR_CORR_MIN_US           5    // kleinster Korrekturschritt (1 PCA9685-Stufe ≈ 4,9 µs ≈ 0,6°)
#define AIR_PRESET_TOL_DEG        1.0f // Voreinstellungen: Nachstellen ab 1° Abweichung (Wunsch Nico 20.12.)
// Riemensprung: ein Zahn am 20er-Rad = 18°. Weicht das Ist nach der Fahrt um mehr als diesen
// Winkel vom Soll ab, wird nicht nachgestellt, sondern "Riemen übergesprungen?" gemeldet.
#define AIR_BELT_JUMP_DEG         12.0f
// Voreinstellungen für Home Assistant: Name, Stellung in ‰ (mittel/leicht vorläufig)
#define AIR_PRESETS \
  {"Anfeuern", 1000}, {"Abbrand stark", 500}, {"Abbrand mittel", 335}, \
  {"Abbrand leicht", 165}, {"Glut halten", 0}

// "Luftbox Zustand" nennt die Voreinstellung, wenn die Ist-Stellung so nah daran liegt
#define AIR_PRESET_NEAR_PERMILLE 15

// Türautomatik (ab 0.4.0): Tür auf -> sofort "Anfeuern" (ganz auf), damit Restgas nicht verpufft und
// frisches Holz Luft bekommt (wie Rikatronic). Nach dem Schließen noch die Haltezeit ganz auf, dann
// zurück zur Stellung vor dem Öffnen; war das "Glut halten" (ganz zu), stattdessen AIR_DOOR_RETURN_FROM_CLOSED.
// Haltezeit und Ein/Aus sind in Home Assistant einstellbar und liegen im EEPROM.
// Später (Regelung): Ende der Haltezeit temperaturabhängig statt fester Zeit (Vorgabe Nico 20.12.).
#define DOOR_POLL_MS               20UL   // Türkontakt abfragen
#define DOOR_DEBOUNCE_MS           80UL   // so lange muss der neue Zustand stabil anliegen
#define AIR_DOOR_OPEN_PERMILLE     1000   // Stellung bei offener Tür ("Anfeuern")
#define AIR_DOOR_HOLD_MIN_DEFAULT  10     // Haltezeit nach dem Schließen in min
#define AIR_DOOR_HOLD_MIN_MAX      60
#define AIR_DOOR_RETURN_FROM_CLOSED 500   // nach Nachlegen aus "Glut halten" nicht wieder zu: "Abbrand stark"

#define AS5600_ADDR           0x36
#define AS_RAW_CLOSED_DEFAULT 3198   // ganz zu (Lab 20.12.2026); "Nullpunkt setzen" überschreibt im EEPROM
// Skala in zwei Abschnitten (Entscheidung Nico 20.12.2026), Weg ab "ganz zu" in raw (4096 = 360°):
//   0–500 ‰    Sekundärklappe öffnet (0 … 89,5°), Primär zu
//   500–1000 ‰ Primärklappe öffnet (89,5 … 158,2°), Sekundär ganz offen
//   darüber Leerweg bis zum Anschlag (182,3°): Stößel frei, Klappe ganz offen -> zählt als 1000 ‰
#define AS_RAW_AT_500         1018   // 89,5°  Übergang Sekundär/Primär
#define AS_RAW_AT_1000        1800   // 158,2° Primär gerade ganz offen
#define AS_RAW_STOP_OPEN      2074   // 182,3° Anschlag ganz auf (von Hand 182,1–182,4°)
#define AS_TOL_RAW            57     // ca. 5° Toleranz an den Anschlägen
#define AS_CHANGE_RAW         6      // ca. 0,5°: sofort senden
#define AS_INTERVAL_MS        100UL
#define AS_PUBLISH_MS         1000UL
#define AS_DIAG_MS            5000UL // Rohwinkel, AGC, Feldstärke (Diagnose)
#define EEPROM_MAGIC          0xA560 // gleiches Format wie das Servo-Testprogramm

// Buzzer (ab 0.4.1): nicht quittierte Alarme wiederholen sich in diesem Abstand
#define BUZZER_ALARM_REPEAT_MS   30000UL
#define FUEHLER_ALARM_READINGS   3        // so viele Fehlmessungen in Folge (je 2 s) -> Alarm Temperaturfühler
#define AS_ALARM_MS              3000UL   // so lange darf der AS5600 gestört sein -> Alarm Hardware

// Takt
#define SAMPLE_INTERVAL_MS   2000UL   // Messung
#define PUBLISH_INTERVAL_MS  5000UL   // MQTT
#define TEMP_FILTER_ALPHA    0.3f     // gleitender Mittelwert gegen Rauschen

// MQTT
#define DEVICE_ID    "rika_nex"
#define TOPIC_PREFIX "rika_nex/"
#define FW_VERSION   "0.4.1-luftbox"
