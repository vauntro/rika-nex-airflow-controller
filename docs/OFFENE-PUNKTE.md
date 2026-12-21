# Offene Punkte – RIKA NEX Abbrandregelung

## Für die Produktiv-Firmware (Entscheidung Nico 23.10.2026: erst beim Ausrollen umsetzen)

Strom- und WLAN-Ausfall werden **firmwareseitig** behandelt (Access Points können nicht
gepuffert werden).

- Regelung läuft vollständig autark auf dem Board; WLAN/MQTT/HA nur Anzeige und Bedienung.
- Selbstständiger Wiederaufbau von WLAN/MQTT, danach Discovery + Zustände neu senden.
- Messwerte während Ausfall puffern (z. B. 1–2 h im Minutenraster) und nachsenden.
- ~~AS5600 auch ohne MQTT-Verbindung lesen (bisher nur bei Verbindung).~~ Ab 0.4.0 umgesetzt.
- Nach Neustart: Ist-Stellung (AS5600) als Soll übernehmen, keine Bewegung; Ereignis
  „neustart“ mit Grund (Stromausfall/Reset).
- Betriebsart/Regelphase im Flash speichern und nach Neustart fortsetzen.
- Diagnose-Sensor: Zähler für WLAN-/MQTT-Ausfälle.
- Servo im Stand abschalten (E21, Nico 06.11.): nach Erreichen der Stellung stromlos, kein aktives Halten.
- **Entscheidung offen:** Puffer eigener Akku (eine 18650-Zelle reicht laut Abschätzung, ≈ 4,5 Wh von
  9–13 Wh für 6 h) oder Mini-DC-USV (5 V, unterbrechungsfrei) nur für Board + Servo. Wandler bzw. USV
  **≥ 3 A** wegen der Servo-Spitzen. Netzausfall über D0 (Spannungsteiler vor der USV); bei Akku knapp → Notstellung.
- **Entscheidung offen:** Stellung bei Störung (Akku leer, Fühler defekt, AS5600 gestört):
  a) letzte Stellung beibehalten, b) feste Notstellung z. B. 500 ‰, c) phasenabhängig
  (Abbrand → 500 ‰, Glut → letzte Stellung). Empfehlung: c), bis zur Regelung a).
  Nie automatisch „ganz zu“, solange Feuer im Ofen sein kann.

## Buzzer (ab 0.4.1)

- 0.4.1-luftbox geflasht (21.12.). Buzzer anschließen und alle Signale über „Buzzer Test“ probehören. Lautstärke über
  den Reihenwiderstand (33–47 Ω) einstellen, Freilaufdiode nachrüsten, sobald vorhanden.
- Signalzuordnung im Alltag prüfen: Ist das „Pling“ bei jeder Stellung zu häufig? Nachtruhe für fröhliche Töne gewünscht?
- Im Lab ohne Thermoelement meldet der MAX6675 „Fühler offen“: dann kommt der Alarm Temperaturfühler, einmal
  quittieren.
- Später mit Regelung: Hinweis „Nachlegen empfohlen“ (Glutphase erreicht), Alarm Übertemperatur Brennraum.
- ESP32/Schaltplan: Pin für den Buzzer festlegen (`PIN_BUZZER` dort noch −1), MOSFET + Freilaufdiode einzeichnen.

## Mechanik / Kalibrierung

- ~~AS5600-Sensorbrücke bauen~~ erledigt: montiert, Magnet ok, Nullpunkt raw 3241 gesetzt (Labortest 21.11.2026,
  `KALIBRIERUNG.md`).
- **Hysterese der Luftbox-Fahrt** (Labortest 21.11.): Ist liegt aufwärts bis +45 ‰ über, abwärts bis −29 ‰ unter
  dem Soll, die Plausibilitätsprüfung (±20 ‰) schlägt dadurch oft an. Zuerst Ursache klären: dieselben Stellungen
  langsam in kleinen Pulsschritten anfahren. Wird es dann genau, ist es Schwung (Abhilfe: Fahrrampe); bleibt es,
  ist es Spiel (Abhilfe: Ziele immer aus derselben Richtung anfahren oder mit dem AS5600 nachstellen).
- ~~**Ganz auf:** 860 µs ergibt nur 177,6° statt 182,3°.~~ Geklärt 21.11.: Anschlag liegt an der Sensorbrücke bei
  177,1–177,6°, `AS_RAW_SPAN` auf 2018 gesetzt. Beim nächsten Flashen übernehmen und Testreihe wiederholen.
- **Ganz zu:** „Glut halten“ von 500 ‰ aus blieb bei 6,6° stehen (von 160 ‰ aus 0,0°). Sie sah zu aus, ließ sich
  von Hand aber noch 1–2 mm weiter schließen (Nico, 21.11.). Firmware: bei Soll 0 ‰ nachstellen (zweite kurze Fahrt),
  wenn der AS5600 mehr als ca. 2° meldet. Für „Glut halten“ wichtig, weil dort ganz zu gewollt ist.
  0.3.3-luftbox (Nachstellen) geflasht und getestet 21.11.: Zwischenstellungen jetzt innerhalb ±20 ‰, aber „Glut halten“
  aus offener Stellung bleibt bei 4–7° stehen, das Wiederholen mit 2360 µs hilft nicht. **Offen:** Beim Schließen über
  2360 µs hinaus nachdrücken (z. B. bis 2420 µs, Schritt 20 µs, nur bei Soll 0 ‰)? Vorher mit „Servo-Puls (Kalibrierung)“
  testen, ob der Riemen dabei springt.
- Druck-Riemenräder (3 Varianten) eingetroffen? → passende Variante wählen, M3-Schraube nach
  Einschraubtiefe.
- Axialspiel der Luftbox-Welle: Scheiben M10 (≈ 3,6 mm) + Riemenrad als Anschlag.
- Servo gekoppelt. AIR_US_AT_0 = 2360 µs (ganz zu, 27.10.). AIR_US_AT_1000 = 860 µs (ganz auf, bestätigt 28.10.). AS5600-Nullpunkt neu gesetzt und Linearität geprüft (21.11.): Kennlinie linear, Hysterese siehe oben.
- ~~Klappen prüfen: Liegt der Übergang Primär/Sekundär wirklich bei 500 ‰?~~ Geklärt 20.12.: Übergang bei 89,4°,
  Primär ganz offen bei 158,2°, danach 24° Leerweg (`KALIBRIERUNG.md`, Neukalibrierung im Lab).
- ~~Firmware 0.3.6-luftbox flashen und Kontrollfahrt~~ erledigt 20.12.: alle Voreinstellungen ±6 ‰, Glut halten 0,1°.
  0.3.7 (Voreinstellungen je Richtung kalibriert) geflasht, alle Stellungen ≤ 0,5° (mittel schließend +0,9°, beobachten).
- **Servohalter dauerhaft fixieren:** Im Lab hält ein Kunststoff-Kabelbinder den Halter gegen das Vorfedern (20.12.).
  Für den Ofen hitzefest lösen (Edelstahlband/Schelle oder verschraubtes Distanzstück im „U“), Riemen etwas straffer
  (lose Seite ca. 5 mm). Danach zwei Stellungen nachmessen, die Pulswerte hängen von der Spannung ab.
- **Test (E21):** Hält der Riemenantrieb die Stellung mit stromlosem Servo, oder drücken die Klappen ihn zurück?
  Kalt bestätigt (21.11.): 180 s auf 500 ‰, Winkel 95,2–95,3°, keine Drift. Offen: dasselbe mit warmem Ofen. Falls er wegdriftet: Nachstellen bei Abweichung oder Servo doch halten lassen (dann Akku neu rechnen).
- Echten Verbrauch messen (Board + Servo, Phase 3) und die Akku-Abschätzung prüfen.
- Voreinstellungen „Abbrand mittel/leicht“ am echten Feuer festlegen.

## Schaltplan (Entwurf Rev. A, `docs/SCHALTPLAN.md`)

- Annahmen bestätigen: USV-/Power-Path-Modul 1S + 18650 als PWR1, Watchdog mit ATtiny85.
- Konkretes USV-Modul auswählen (5 V Ausgang ≥ 3 A dauerhaft, Laden und Entladen gleichzeitig).
- ERC in KiCad 8/9 laufen lassen.
- Firmware: IO26 (Servoversorgung) um jede Fahrt schalten, Lebenszeichen auf IO25, Taster/LED.
- Watchdog-Firmware für den ATtiny85 schreiben.
- Prüfen, ob die Module (PCA9685, AS5600) eigene I²C-Pull-ups haben (sonst R5/R6 bestücken).

## Türautomatik (Firmware 0.4.0-luftbox)

- Geflasht 20.12. (22:54, keine Bewegung). Im Lab ist der Original-Türschalter angeschlossen, aber nicht am Ofen
  betätigt und meldet deshalb „offen“; für die Lab-Tests ist D7 gegen G gebrückt (= Tür zu). Brücke vor dem Einbau
  entfernen. Unter 0.3.5 wechselte der Wert zeitweise im Sekundentakt: im Ofen nochmal auf sauberes Schalten prüfen.
- Im Lab testen: Tür auf → ganz auf; Tür zu → nach der Haltezeit zurück
  (zum Testen Haltezeit auf 1 min); aus „Glut halten“ → Abbrand stark; Auswahl bei offener Tür wird vorgemerkt;
  Auswahl in der Haltezeit fährt sofort; Türautomatik aus; Start mit offener Tür; Kontakt abziehen = offen.
- Prüfen, ob der Original-Türkontakt prellt bzw. ob 80 ms Entprellzeit passen.
- Haltezeit (Start 10 min) am echten Feuer festlegen.
- **Für die Abbrandregelung (Vorgabe Nico 20.12.):** Das Ende des Anfeuerns nach dem Nachlegen (Zeitpunkt, ab dem
  die Luft wieder schließt) soll **temperaturabhängig** sein statt fester Zeit, z. B. Brennraumtemperatur steigt
  über T_anbrand bzw. um x K über den Wert beim Türschließen, mit Mindest- und Höchstzeit als Rückfallebene.
  Schwellen aus den Messabbränden.

## Später

- Messphase mit echten Abbränden (Ereignisse Angeheizt/Nachgelegt nutzen).
- Abbrandregelung (Phasen + PID auf Brennraumtemperatur).
- Umstieg ESP32 + MAX31856, Gehäuse, Kabelführung.

- Optional: sanfte Fahrrampe im Servo-Antrieb (ca. 1,5 s voller Weg, langsamer vor den Anschlägen), nur falls im Betrieb hartes Anschlagen auffällt. Stand 28.10.: nicht nötig, Fahrweg passt.

## Platine D1 Mini (Inbetriebnahme 20.12.2026)

- AS5600 ausgerichtet (AGC 42, 20.12.). Offen: bei ganz geschlossener Box
  „Nullpunkt setzen“ und Endpunkte prüfen. Erst dann den Servo wieder fahren.
- PCA9685 noch nicht bestätigt (wird nur seriell gemeldet); beim nächsten USB-Anschluss prüfen.
- Ursache des SDA/SCL-Kurzschlusses gegen GND auf der Platine für die nächste Revision festhalten.
- Nächste Platinen-Revision: SCK auf D5 legen oder D0 so dokumentieren; Netzerkennung (Teiler 10k/20k an D5) bestücken.
- AS5600-Stecker verpolungssicher machen (JST-XH statt Dupont).

