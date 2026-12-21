# Changelog

Alle Änderungen am Projekt (Firmware, Kalibrierung, Hardware, Planung) werden hier festgehalten, neueste oben.

## 2026-12-20

### Firmware
- **0.4.1-luftbox: Buzzer für akustische Signale** (geflasht 21.12., 01:55, per OTA bei geschlossener Tür; danach Version, Magnet ok, keine Bewegung, kein Alarm; Buzzer danach angeschlossen, 47 Ω, Test ok). Passiver Buzzer aus einem PC-Gehäuse
  (11,7 Ω) an **D5** über IRLZ44N und 33–47 Ω an 5 V. Fröhliche Signale (Bereit, Stellung erreicht, Gespeichert),
  Hinweise (Tür auf, Zurückfahren) und Alarme (Riemen/Abweichung, Temperaturfühler, Servo-Treiber/AS5600), die sich
  alle 30 s wiederholen, bis sie quittiert sind oder die Ursache weg ist. Neue HA-Entitäten: Sensor Alarm, Button
  Alarm quittieren, Schalter Buzzer stumm (Alarme kommen trotzdem), Auswahl Buzzer Test. D5 war für die
  Netzerkennung vorgesehen, die entfällt damit am D1 Mini. Signalvorschlag noch von Nico zu bestätigen.
- **0.4.0-luftbox: Türautomatik** (geflasht 20.12., 22:54, per OTA bei geschlossener Tür; danach Version, Magnet und Nullpunkt ok, keine Bewegung; Funktionstest offen). Tür auf → Luftbox sofort auf „Anfeuern“ (1000 ‰);
  nach dem Schließen Haltezeit (Start 10 min, in HA 0–60 min einstellbar), dann zurück zur Stellung vor dem Öffnen,
  aus „Glut halten“ auf „Abbrand stark“ (Entscheidung Nico 20.12.). Auswahl bei offener Tür wird vorgemerkt,
  Auswahl in der Haltezeit beendet sie. Türkontakt alle 20 ms abgefragt und 80 ms entprellt (vorher alle 2 s);
  Start mit offener Tür löst die Automatik aus. Neue HA-Entitäten: Schalter Türautomatik, Zahl „Anfeuern nach
  Türschließen“, Sensor „Türautomatik Status“; Einstellungen im EEPROM. AS5600 wird jetzt auch ohne MQTT gelesen.
  Ereignisse `tuer:anfeuern`, `tuer:anbrennen:<min>min`, `tuer:zurueck:<‰>`, `tuer:vorgemerkt:<‰>`, ….
  Vorgabe für die spätere Regelung: Ende des Anfeuerns temperaturabhängig (`docs/OFFENE-PUNKTE.md`).

### Kalibrierung (Lab, 20.12.)
- **AS5600 neu auf die echte Klappe bezogen** (Riemen ab, Welle von Hand): Nullpunkt „ganz zu“ **raw 3198** im EEPROM.
  Sekundär öffnet ab 0,3°, Übergang Sekundär/Primär bei **89,4°** (ohne Spiel), Primär ganz offen bei **158,2°**,
  danach ca. 24° Leerweg bis zum Anschlag 182,2°. Der Übergang liegt also bei ca. 500 ‰ (offener Punkt geklärt).
- **Neue Skala beschlossen** (Nico): zwei Abschnitte, 0–500 ‰ = 0–89,5°, 500–1000 ‰ = 89,5–158,2°; Leerweg = 1000 ‰.
  Noch nicht in der Firmware.
- Erste Servo-Messreihe mit Riemen: 7,8–8,2 µs/°, aber **3–10° Spiel** auf/ab und Zurückfedern bei „ganz zu“.
  Ursache: lockerer Riemen und federnder Servohalter; beim Zudrücken (2330/2360 µs) bzw. Nachspannen sprang der Riemen
  einen Zahn (18°), korrigiert.
- Halter im Lab mit Kabelbinder fixiert, Riemen gespannt: Spiel im Mittel **5,0°**, „ganz zu“ bei **2280 µs** sicher
  (Schließtest 6/6 × 0,1°). Riemenantrieb bleibt, kein Direktantrieb. Details in `docs/KALIBRIERUNG.md`.

### Firmware
- **0.3.7-luftbox** (geflasht 20.12., Kontrollfahrt: Voreinstellungen ≤ 0,5°, mittel schließend +0,9°): Voreinstellungen einzeln kalibriert (Wunsch Nico). Pulse je Stellung und
  Fahrtrichtung als Stützpunkte 0/165/335/500/750/1000 ‰ (öffnend 2280/2030/1786/1555/1265/1010 µs, schließend
  2280/2060/1819/1590/1305/1010 µs), Nachstellen bei Voreinstellungen ab 1°, Korrekturschritt 5 µs.
- **0.3.6-luftbox** (geflasht 20.12., Kontrollfahrt ok: Voreinstellungen ±6 ‰, 750 ‰ ca. −20 ‰): Skala in zwei Abschnitten (500 ‰ = 89,5°, 1000 ‰ = 158,2°, Leerweg bis
  182,3° = 1000 ‰), Servo-Pulse je Fahrtrichtung (öffnend 2280/1552/1022 µs, schließend 2280/1595/1051 µs), harte
  Grenzen 1000–2280 µs, Nachstellen nach Winkel (8 µs/°), **Riemensprung-Erkennung** (> 12° Abweichung → Status
  „Störung: Riemen übergesprungen?“, Ereignis `luft:riemensprung`). Nullpunkt-Vorgabe 3198.
  `LIESMICH.md` und `VERKABELUNG-D1-MINI.md` angepasst.

### Firmware
- **0.3.5-luftbox:** MAX6675-Takt (SCK) am D1 Mini auf **D0/GPIO16** statt D5, passend zur fertigen Platine.
  Dort ist SCK auf D0 geführt; mit D5 kam kein Takt an und die Temperatur stand fest auf 0,0 °C (Durchgang
  D5→SCK fehlte, D0→SCK vorhanden, gemessen Nico). Netzerkennung am D1 Mini abgeschaltet (`PIN_MAINS_SENSE -1`),
  sie ist auf der Platine nicht bestückt; D5 bleibt dafür frei. ESP32 und MAX31856/31865 unverändert.

### Hardware
- **Inbetriebnahme Platine D1 Mini:** Verpolter AS5600 hat den Spannungsregler des ersten D1 Mini zerstört
  (3V3-Pin 4,2 V an USB). Neuer D1 Mini: 3,21 V, mit 0.3.4 per USB geflasht, WLAN/MQTT ok.
- AS5600 antwortete zunächst nicht (auch ein zweiter Chip nicht), angesteckt gab es Neustarts/Hänger des D1.
  Ursache: SDA und SCL hatten Durchgang zu GND (Kurzschluss in Verdrahtung/Platine, von Nico behoben). Danach
  antwortet der AS5600: Magnet ok, Feldstärke 2006–2009, **AGC 128 = Maximum** (21.11.: 29), Sensor muss näher
  bzw. mittiger an den Magneten. Nach dem Ausrichten AGC 42 (Nico, 18:17). Danach „Nullpunkt setzen“ (EEPROM des neuen D1 ist leer).
- Abschluss-Check 0.3.5 (20.12., 18:06): alle Werte kommen an, Temperatur ok, stabil, keine Aussetzer.
- `VERKABELUNG-D1-MINI.md`: SCK = D0, Netzerkennung nicht bestückt (vorgesehen D5).

## 2026-11-21

### Doku
- **Verkabelungsplan D1 Mini** neu für Firmware 0.3.4 (`firmware/rika-nex-controller/VERKABELUNG-D1-MINI.md`): alle Pins,
  PCA9685 mit Servo auf Kanal 1 und externer 5-V-Versorgung (≥ 3 A), AS5600, MAX6675, Tür, Netz, Akku.
  `docs/VERKABELUNG.md` verweist darauf. Der alte Plan der Logger-Firmware enthielt den Servo noch nicht.

### Firmware
- **0.3.4-luftbox:** AS5600-Diagnose in HA (Konfiguration/Diagnose): Rohwinkel, AGC und Feldstärke (Magnitude),
  alle 5 s (`AS_DIAG_MS`). Zum Prüfen von Luftspalt und Magnet.
- **0.3.3-luftbox: Nachstellen mit dem AS5600**, gebaut (RAM 39,3 %, Flash 32,8 %) und per OTA geflasht 21.11. 19:56. Board online, Discovery meldet 0.3.3; Box von Hand ganz auf zeigt jetzt 177,1° = 999 ‰ (neuer Drehweg passt). Zweite Testreihe mit montiertem Riemen (20:08): Zwischenstellungen nach dem Nachstellen innerhalb −10 … +20 ‰
  (vorher bis +45 ‰), ganz auf 1000 ‰. „Glut halten“ aus offener Stellung bleibt bei 4–7° stehen, Nachstellen an der
  Grenze 2360 µs wirkt dort nicht (offener Punkt). Nach jeder Fahrt wird bei Abweichung über der
  Toleranz (20 ‰, bei „Glut halten“ 11 ‰ ≈ 2°) bis zu 2-mal mit korrigiertem Puls nachgefahren. Gegen die im
  Labortest gemessene Hysterese und das unvollständige Schließen. Neue Werte `AIR_CORR_MAX`,
  `AIR_CLOSED_TOL_PERMILLE`, `AIR_CORR_MIN_US` in `config.h`.

### Kalibrierung
- **AS5600 an der Sensorbrücke in Betrieb genommen (Labortest ohne Feuer).** I²C und Magnet ok, Drehrichtung
  passt (DIR auf GND). Neuer Nullpunkt „ganz zu“ raw 3241 (vorher 3530, Einlass-Position), im EEPROM gesetzt.
- Testreihe 0 → 1000 → 0 ‰ in 21 Schritten plus 3 min Haltetest. Kennlinie linear, aber Hysterese von ca.
  30–40 ‰ (oben bis 64 ‰): aufwärts Ist über Soll, abwärts darunter. Ganz auf nur 177,6° statt 182,3°,
  „Glut halten“ von 500 ‰ aus nur bis 6,6°. Rauschen ±0,05°, keine Drift bei stromlosem Servo (E21, kalt).
  Ergebnisse in `docs/KALIBRIERUNG.md`, Rohdaten in `docs/messungen/`.
- `config.h`: `AS_RAW_CLOSED_DEFAULT` auf 3241 (nur Vorgabe, falls kein EEPROM-Wert da ist; nicht geflasht).
- `config.h`: `AS_RAW_SPAN` 2074 → 2018 (Drehweg 177,3°, Anschlag „ganz auf“ von Hand gemessen 177,1°, Servo 177,6°).
  Noch nicht geflasht.
- „Glut halten“ von 500 ‰ aus blieb bei 6,6° stehen, die Box ließ sich von Hand noch 1–2 mm weiter schließen
  (Nico). Nachstellen bei Soll 0 ‰ als offener Punkt.

## 2026-11-06

### Schaltplan
- **Neu: KiCad-Schaltplan der ESP32-Steuerung** (`hardware/schaltplan/`, Doku `docs/SCHALTPLAN.md`), Rev. A Entwurf:
  Versorgung mit USV-/Power-Path-Modul und 18650, Netz- und Akkuüberwachung, ESP32 D1 Mini, MAX31856, AS5600 über
  JST-XH, PCA9685, schaltbare Servoversorgung über P-MOSFET (E21), Dioden-ODER für den Servopuls, Hardware-Watchdog
  mit ATtiny85, Türkontakt, Taster und LED. PDF/PNG-Export und Generator-Skript dabei.
- Annahmen (Akku statt Mini-USV, ATtiny als Watchdog) in `docs/SCHALTPLAN.md` und `docs/OFFENE-PUNKTE.md`.
- `config.h`: GPIO 25/26/32/33 für Lebenszeichen, Servoversorgung, Taster und LED reserviert (noch ohne Funktion).
- `docs/VERKABELUNG.md`: neue GPIOs und Verweis auf den Schaltplan.

### Planung
- **E21: Servo im Stand stromlos** (Nico, 06.11.). Nach Erreichen der Stellung wird der Servo abgeschaltet.
  Akku-Abschätzung für 6 h: ESP32 + WLAN ≈ 3,3 Wh, mit Wandlerverlusten ≈ 4 Wh, Servo-Stellbewegungen ≈ 0,5 Wh;
  eine 18650-Zelle (9–13 Wh) reicht. Wandler ≥ 3 A wegen der Servo-Spitzen. `docs/projektplan-v3.md` (E21,
  Abschnitt 2.3) und `docs/OFFENE-PUNKTE.md` ergänzt. Offen: Hält der Riemenantrieb stromlos? Akku oder Mini-DC-USV?

### Hardware
- **Sensorbrücke Anschluss:** Belegung der 5 Adern (VCC, GND, SDA, SCL, DIR auf GND) im README des Bauteils,
  Kabel 5-adrig 24 AWG mit Dupont- oder JST-XH-Stecker statt 4-poligem Dupont-Kabel.
- **Sensorbrücke Mutter:** Sicherungsmutter DIN 985 M5 A2 mit Nylonring statt Ganzmetall ISO 7042. An der
  Stelle wird es nicht heiß (Nico). Höhe gleich (5 mm), M5 × 30 bleibt. README, Zeichnungen und Montage aktualisiert.
- **3D-Baugruppe Sensorbrücke** als STEP, STL und GLB, montiert und als Explosion, mit Vorschaubild.
- **Montageanleitung Sensorbrücke** (`sensorbruecke-as5600-montage.pdf`): Explosionsdarstellung aus dem CAD-Modell
  mit Positionsnummern, Teileliste und Montageschritten.
- **Sensorbrücke Befestigung korrigiert:** Laschen sind 6,2 mm dick (gemessen Nico), daher ISO 4017 **M5 × 30** statt
  M5 × 22, Ganzmetall-Sicherungsmutter ISO 7042 (keine Nylon-Stoppmutter wegen Wärme), Abstandshalter aus Messing.
  Einkaufsliste im README des Bauteils, beide Zeichnungen neu erzeugt.
- **ISO-Fertigungszeichnung der Sensorbrücke** (`sensorbruecke-as5600-zeichnung-iso.pdf`, RNX-S-001): A4 quer,
  1:1, Schriftfeld nach ISO 7200 wie beim Servohalter. Blatt 1 Ansichten, Blatt 2 Montage und Hinweise.
- **Sensorbrücke schmaler** (Wunsch Nico, weniger Luftwiderstand): Steg 8 statt 16 mm, Augen Ø 14 um die
  M5-Löcher, Mittelplatte 24 × 24 statt 32 × 32, Länge 161. STEP, STL, DXF und Zeichnung neu erzeugt; die
  Zeichnung übernimmt die Kontur jetzt direkt aus dem CAD-Modell.
- **Neu: AS5600-Sensorbrücke** für die Rückseite der Luftbox (`hardware/sensorbruecke-as5600/`): flaches
  2-mm-Alublech 163 × 16 mit Mittelplatte 32 × 32, befestigt an den mittleren Laschen (Lochabstand 147) mit
  M5 × 22 und Distanzhülsen 12 mm, Platine auf Abstandshaltern M3 × 6, Fenster 17 × 11 für die Stecker.
  STEP, STL, DXF, Zeichnung 1:1 (PDF) und Entwurfsskizzen. Ersetzt den Sensorwinkel aus E16.

### Doku
- **Neu: `docs/VERKABELUNG.md`**: Verkabelungsplan aus dem Testaufbau ins Repo übernommen und für den ESP32 ergänzt
  (AS5600 mit DIR auf GND, PCA9685, Thermoelement, Türkontakt, Netz/Akku).
- `docs/MECHANIK.md`: Abschnitt Sensorbrücke mit den von Nico gemessenen Maßen.
- `docs/OFFENE-PUNKTE.md`: Bau und Inbetriebnahme der Sensorbrücke.

## 2026-10-28

### Hardware / Test
- Dauer- und Stresstest des Antriebs ohne AS5600: 16 Fahrten im 10-s-Takt, danach 120 Fahrten im 1,5-s-Takt (60 volle Hübe). Alle Befehle quittiert, kein Neustart. Servo kalt, Riemenrad-Markierungen an beiden Endlagen exakt, keine Geräusche. **Antrieb freigegeben.** Details in `docs/MECHANIK.md`.
- Servo mit Unterlegscheiben ausgerichtet (Riemen lief am inneren Bord an), Nachtest mit 56 Fahrten (10 s und 3 s) ohne Fehler, Endlage „Anfeuern“ passt.
- 10-Minuten-Stresstest (200 Fahrten, 3 s): alle quittiert, danach fehlte bei „Glut halten“ ca. 1 mm, vermutlich Riemensprung um einen Zahn. Riemen neu auflegen und strammer spannen, Pulswerte bleiben. Details in `docs/MECHANIK.md`.

### Kalibrierung
- Endwert „ganz auf“ (1000 ‰, „Anfeuern“) = **860 µs** bestätigt: stimmt mit der von Hand erprobten Endlage überein. Firmware unverändert. Zwischenstellungen und nächste Schritte (AS5600-Nullpunkt, Linearitätsprüfung) in `docs/KALIBRIERUNG.md`.

## 2026-10-27

### Planung
- **E20: Umstieg auf ESP32 für den Produktivbetrieb** (Nico, 27.10.). Empfohlenes Board: ESP32 D1 Mini (WROOM-32). Servo-PWM bleibt auf dem PCA9685, die Pulswerte gelten weiter. Pinbelegung, Verkabelung und Portierungsschritte in `docs/projektplan-v3.md`, Abschnitt 6.1. Stückliste angepasst.

### Firmware 0.3.2
- Endwert „ganz zu“ (0 ‰) neu gemessen: **2360 µs** statt 2200 µs. „Glut halten“ schließt damit vollständig. Endwert „ganz auf“ (1000 ‰, vorläufig 860 µs) wird noch nachgemessen.
