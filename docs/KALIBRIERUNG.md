# Servo-Kalibrierung TD-8125MG 360° (Dauerdreher) am PCA9685, Kanal 1

Gemessen am 18.10.2026 am Testaufbau, Servo ohne Last. Pulswerte sind Sollwerte
der Firmware (PCA9685, 50 Hz, Prescaler 121, interner Oszillator ~25 MHz) –
der echte Puls kann wegen Oszillatortoleranz einige Prozent abweichen, die
Werte gelten daher für genau diesen PCA9685.

| Puls (µs) | Verhalten (Blick des Beobachters) |
|-----------|-----------------------------------|
| 1370      | rechts, sehr schnell              |
| 1390      | rechts, viel schneller            |
| 1410      | rechts, schneller                 |
| 1430      | rechts, langsam                   |
| 1440–1540 | Stillstand (Totband)              |
| 1560      | links, langsam                    |
| 1570      | links                             |
| 1590      | links, schneller                  |
| 1610      | links, noch schneller             |
| 1630      | links, viel schneller             |

- Totband ca. 1435–1555 µs, Mitte ca. **1495 µs**
- Kleinster Puls, der sicher dreht: rechts **1430 µs**, links **1560 µs**
- Kein Puls (FULL_OFF): Servo steht kraftlos

# Positionsservo DS3225MG 270° am PCA9685, Kanal 1

Gemessen am 21.10.2026 am Testaufbau (Nico), Arm montiert, ohne Last.

- Optische Mitte des Arms bei ca. **1530 µs** (nicht 1500).
- Kleinster sicherer Schritt: 5 µs in gleicher Richtung (ab ca. 1520 zuverlässig),
  bei Richtungswechsel mindestens 10 µs (1510 → 1515 bewegt nicht, 1520 → 1510 schon).
- Ursache: Getriebespiel + Totband des Servos; eine PCA9685-Stufe = 4,9 µs ≈ 0,66°.
- Folgerung für die Firmware: Ziele immer aus derselben Richtung anfahren,
  Änderungen < 10 µs ignorieren, Endpunkte 0 ‰ / 1000 ‰ am echten Aufbau kalibrieren.

## Vorläufige Endwerte (21.10.2026, Geodreieck, 90° auf 1530 µs)

| Stellung | Puls     |
|----------|----------|
| 0°       | 860 µs   |
| 90°      | 1530 µs  |
| 180°     | 2200 µs  |

- 1340 µs für 180° → 7,44 µs pro Grad → 1 ‰ ≈ 1,34 µs
- Welcher Wert 0 ‰ (alles zu) und welcher 1000 ‰ (Primärluft voll offen) ist, legt
  erst die Kopplung an der Welle fest. Danach Endwerte am echten Anschlag nachmessen
  und je 20 µs Abstand zum Anschlag lassen.

## Offener Punkt: Zwischenanschlag vor „ganz zu“ (21.10.2026)

Der Original-Luftschieber hat kurz vor der Stellung „ganz zu“ einen Zwischenanschlag.
Erst nach Ziehen eines kleinen Hebels lässt sich die Luftbox komplett schließen
(Stellung „Glut halten“).

- Geklärt (Nico, 21.10.): Der Anschlag sitzt nur in der Box des Schiebers, nicht in
  der Luftbox. Mit Servo gibt es ihn also mechanisch nicht mehr; die Welle lässt sich
  bis „ganz zu“ fahren. Die Sperre muss bei Bedarf in der Software nachgebildet werden.
- Pulswert ermitteln, der der Stellung des Zwischenanschlags entspricht (Schieber bis
  an den Anschlag schieben, Wellenwinkel ablesen bzw. später mit dem AS5600 messen).
- Geplant: Software-Sperre. Regler und spätere Regelung fahren nur bis knapp vor die
  Position des alten Zwischenanschlags; „Glut halten“ (ganz zu) nur über die bewusste
  Auswahl in Home Assistant, wie der Hebel beim Original.
- Position des Anschlags noch offen, Nico liest sie ab.
- Mechanisch besteht keine Gefahr für den Servo; offen ist nur die Sicherheitsfunktion
  gegen versehentliches Ganz-Zu bei Feuer.

## Voreinstellungen Home Assistant (Servo-Testprogramm)

| Auswahl         | Puls     | ‰ (vorläufig) |
|-----------------|----------|---------------|
| Anfeuern        | 860 µs   | 1000          |
| Abbrand stark   | 1530 µs  | 500           |
| Abbrand mittel  | 1750 µs  | 336 (vorläufig) |
| Abbrand leicht  | 1980 µs  | 164 (vorläufig) |
| Glut halten     | 2200 µs  | 0             |

## Luftbox-Winkel AS5600 (22.10.2026)

Ausgebaute Luftschieberbox, Diametralmagnet auf der Ausgangswelle, AS5600 am Test-D1-Mini
(rika-nex-as5600test). Nullpunkt = „ganz zu“. Drehrichtung: positiv Richtung „ganz auf“.

| Marke | Stellung                     | raw  | absolut | relativ zu „ganz zu“ |
|-------|------------------------------|------|---------|----------------------|
| 0     | ganz zu (hinter Zwischenanschlag) | 2776 | 244,0°  | 0,0°   |
| 1     | Zwischenanschlag             | 3068 | 269,6°  | +25,7°  |
| 2     | genau mittig                 | 3845 | 337,9°  | +94,0°  |
| 3     | ganz auf                     | 823  | 72,3°   | +188,3° |

- Der Monitor zeigt bei „ganz auf“ rel = −171,7°, weil die Anzeige bei ±180° umbricht.
  Tatsächlich: (823 − 2776 + 4096) / 4096 × 360° = +188,3°.
- Gesamter Drehweg der Welle ca. 188° (nicht 180°); Mitte bei 94° passt genau zur Hälfte.
- Der Zwischenanschlag liegt 25,7° vor „ganz zu“ (≈ 14 % des Wegs).
- Magnet bei allen Stellungen ok, agc 112–118, mag ≈ 2120–2130.

## Alternative Position Einlass (22.10.2026)

Magnet und AS5600 hinten am Einlass der Luftbox (statt am Wellenende). Freier Durchlauf
ohne Nullpunkt, 14:59:39–15:00:39, 604 Messwerte, langsam von Anschlag zu Anschlag (2×).

| Endlage | raw  | absolut | angefahren |
|---------|------|---------|------------|
| A = ganz auf | 1507 | 132,5°  | 3× (Start, 15:00:06, 15:00:26), Streuung ±1 raw |
| B = ganz zu  | 3530 | 310,3°  | 2× (15:00:03, 15:00:23), Streuung ±1 raw |

- Zuordnung bestätigt von Nico (15:01): Endlage A (132,5°) = „ganz auf“, B (310,3°) = „ganz zu“.
- Drehweg ganz zu → ganz auf: **182,2°**. Der Weg läuft über den 0/360°-Übergang
  (310,3° → 360°/0° → 132,5°), geprüft am Verlauf 15:00:19–15:00:23. Die zuerst
  genannten 177,8° waren der kürzere Gegenweg und sind falsch.
- Drehrichtung: Öffnen = steigender Rohwinkel (mit Umbruch). Relativ zu „ganz zu“:
  rel = ((raw − 3530) mod 4096) × 360 / 4096 → ganz auf = 182,2°.
- Die Firmware muss modular rechnen, weil der Umbruch mitten im Arbeitsbereich liegt
  (bei rel ≈ 49,7°). Alternativ Magnet/Sensor so drehen, dass der Umbruch außerhalb liegt.
- Magnet in 100 % der Messungen ok, agc 19–45, mag 2048–2142 (sehr konstant, Magnet mittig).
- Keine Sprünge; Endlagen auf ca. 0,1° wiederholbar.
- Vergleich Wellenende (22.10.): 188,3° – Abweichung ca. 6°, Ursache noch offen
  (anderes Bauteil/Übersetzung oder Anschlag nicht ganz erreicht).
- Letzter Test 15:03:18–15:03:57 (389 Messwerte): ganz zu 310,3° (raw 3530), ganz auf
  132,4° (raw 1506), Drehweg 182,3°, Magnet 100 % ok, agc 37–47, mag 2049–2141, keine Sprünge.
  Bestätigt die Werte oben; der 0/360°-Übergang liegt weiterhin im Arbeitsbereich.

### Kontrolldurchlauf nach dem Kleben (22.10.2026, 16:07–16:12)

| Stellung          | raw        | absolut        | relativ zu „ganz zu“ (raw 3530) |
|-------------------|------------|----------------|---------------------------------|
| ganz zu           | 3525–3530  | 309,8–310,3°   | 0°                              |
| Zwischenanschlag  | 3844       | 337,9°         | +27,6° (Marke 16:12:00)         |
| ganz auf          | 1503–1516  | 132,1–133,2°   | +181,8 … +182,9°                |

- Endlagen stimmen mit den Werten vor dem Kleben überein (Abweichung ≤ 1°, Streuung
  durch unterschiedlich festes Andrücken an den Anschlag). Kleber hat nichts verschoben.
- Drehweg ca. 182–183°. Zwischenanschlag +27,6° (Wellenende-Messung: +25,7°).
- Magnet 2649/2649 Messungen ok, agc 13–63, mag 2046–2144.
- 3 „Sprünge“ um 16:09:57 = sehr schnelles Drehen (ca. 400°/s), kein Messfehler.
- Für die Firmware: 0 ‰ = ganz zu (raw 3530), Zwischenanschlag ≈ 152 ‰ (27,6/182,2),
  1000 ‰ = ganz auf (raw 1507). Umbruch 0/360° bei ca. +49,7° (≈ 273 ‰).

## Servo an der Luftbox gekoppelt – Endwerte (27.10.2026)

| Stellung | Puls | Quelle |
|---|---|---|
| ganz zu (0 ‰, „Glut halten“) | **2360 µs** | Nico, über „Servo-Puls (Kalibrierung)“ angetastet: vollständig geschlossen |
| ganz auf (1000 ‰, „Anfeuern“) | **860 µs** | Nico, 28.10.: Markierung am Riemenrad stimmt mit der von Hand erprobten Endlage überein → bestätigt |

- In der Firmware 0.3.2-luftbox eingetragen (AIR_US_AT_0 = 2360), geflasht 27.10.2026.
- Weg 2360 → 860 µs = 1500 µs; bei ca. 7,4 µs/° wären das ca. 200° – mehr als die
  gemessenen ca. 182–188° der Box. Das offene Ende liegt vermutlich zwischen ca. 980 und 1000 µs
  (bzw. 860 µs drückt bereits an den Anschlag) → beim Antasten prüfen.

### Endwerte bestätigt (28.10.2026)

- 0 ‰ = 2360 µs, 1000 ‰ = 860 µs. Firmware unverändert (beide Werte schon in 0.3.2).
- Der Servo braucht über den Riemen ca. 8,0 µs/° statt der geschätzten 7,4 µs/°; die Sorge „860 µs drückt an den Anschlag“ ist damit erledigt.
- Zwischenstellungen (linear): Abbrand stark 500 ‰ = 1610 µs, mittel 335 ‰ ≈ 1858 µs, leicht 165 ‰ ≈ 2113 µs, Reglersperre 160 ‰ ≈ 2120 µs.
- Offen, sobald der AS5600 wieder angeschlossen ist: auf „Glut halten“ fahren und „Nullpunkt setzen“; dann 1000/500/335/165 ‰ fahren und prüfen, dass „Luftklappe Abweichung“ überall unter ±20 ‰ bleibt.

## AS5600 an der Sensorbrücke – Labortest (21.11.2026)

Erster Test nach Montage der Sensorbrücke (Rückseite Luftbox, `hardware/sensorbruecke-as5600/`).
**Labortest ohne Feuer**, Firmware 0.3.2-luftbox unverändert. Fahrten per MQTT ausgelöst, Werte jeweils
4 s nach dem Befehl abgelesen. Rohdaten: [`messungen/as5600-labortest-2026-11-21-rohlog.csv`](messungen/as5600-labortest-2026-11-21-rohlog.csv),
Tabelle: [`messungen/as5600-labortest-2026-11-21-ergebnis.md`](messungen/as5600-labortest-2026-11-21-ergebnis.md).

- I²C und Magnet: Sensor antwortet, Magnetstatus in allen Messungen „ok“ (Luftspalt passt).
- Drehrichtung: Öffnen = steigender Winkel, DIR auf GND bleibt richtig.
- **Neuer Nullpunkt** bei „ganz zu“ (Glut halten): **raw 3241** (Ereignis `luft:nullpunkt:3241`, im EEPROM).
  Vorher 3530 an der Einlass-Position. Vor dem Setzen zeigte der alte Wert 2,5° bei geschlossener Box.

### Fahrten über den ganzen Weg

| Soll ‰ | Puls µs | Ist ‰ aufwärts | Winkel ° | Ist ‰ abwärts | Winkel ° | Mitte ‰ | Breite ‰ |
|---|---|---|---|---|---|---|---|
| 0    | 2360 | 0   | 0,0   | 0   | 0,0   | 0   | 0  |
| 160  | 2120 | 159 | 28,9  | 131 | 23,8  | 145 | 28 |
| 250  | 1985 | 262 | 47,8  | 233 | 42,5  | 248 | 29 |
| 335  | 1857 | 355 | 64,8  | 321 | 58,4  | 338 | 34 |
| 400  | 1760 | 423 | 77,2  | 389 | 70,9  | 406 | 34 |
| 500  | 1610 | 525 | 95,7  | 488 | 89,0  | 507 | 37 |
| 600  | 1460 | 614 | 112,0 | 580 | 105,6 | 597 | 34 |
| 700  | 1310 | 714 | 130,2 | 673 | 122,6 | 694 | 41 |
| 800  | 1160 | 832 | 151,6 | 776 | 141,4 | 804 | 56 |
| 900  | 1010 | 946 | 172,4 | 882 | 160,8 | 914 | 64 |
| 1000 | 860  | 974 | 177,6 | –   | –     | –   | –  |

„Mitte“ = Mittel aus auf- und abwärts, „Breite“ = Unterschied auf/ab bei gleichem Puls.

- **Kennlinie linear:** Die Mitte liegt bis 900 ‰ innerhalb −15 … +14 ‰ vom Soll. Die Endwerte
  2360/860 µs und die lineare Abbildung passen.
- **Hysterese:** Aufwärts liegt der Ist-Wert immer über dem Soll (+12 … +45 ‰), abwärts immer darunter
  (−10 … −29 ‰). Die Welle bleibt also in Fahrtrichtung vorne stehen. Breite ca. 30–40 ‰ (5–7°), oben
  bis 64 ‰. Dadurch meldet die Plausibilitätsprüfung (±20 ‰) bei 10 von 22 Fahrten „Abweichung“.
  Ursache noch offen: Schwung bei der schnellen Fahrt (ca. 95° in 0,3 s) mit anschließend stromlosem
  Servo, oder Spiel in Servogetriebe und Riemen.
- **Einschwingen:** Jede Fahrt ist nach 0,2–0,4 s fertig, danach ändert sich der Wert nicht mehr
  (kein Kriechen).
- **Ganz auf:** Bei 860 µs nur 177,6° (974 ‰) statt der hinterlegten 182,3° (`AS_RAW_SPAN 2074`).
  Geklärt (Nico, 21.11., 19:41): Welle stromlos von Hand bis zum Anschlag „ganz auf“ gedreht (Stößel berühren
  die Klappe nicht mehr): **177,1°**, 11 Messwerte ohne Schwankung. Der Servo erreicht mit 860 µs also den Anschlag
  (177,6°). Der Drehweg an dieser Sensorposition ist ca. **177,3°** statt 182,3°.
  → `AS_RAW_SPAN` 2074 → **2018** (177,3° × 4096 / 360). Die Servo-Endwerte 2360/860 µs bleiben.
  Vor dem Anschlag gibt es ein kurzes Stück, auf dem die Klappe schon ganz offen ist und die Stößel frei laufen.
- **Ganz zu nicht immer erreicht:** Von 160 ‰ aus kommt „Glut halten“ auf 0,0°, direkt von 500 ‰ aus
  blieb die Welle bei 6,6° (36 ‰) stehen. Auch vor dem Test stand sie bei 2,5°.
  Nico (21.11., 19:32): Bei 6,6° sah die Luftbox zu aus, ließ sich von Hand aber noch 1–2 mm weiter schließen.
  Sie war also **nicht ganz zu**. Die Meldung „Abweichung +36 ‰“ war berechtigt.
- **Rauschen und Halten (E21, kalt):** 180 s auf 500 ‰ mit stromlosem Servo, 180 Messwerte, 95,2–95,3°
  (±0,05°). Kein Rauschen, keine Drift. Der Riemenantrieb hält kalt die Stellung.

### Zweite Testreihe mit 0.3.3-luftbox (Nachstellen), 21.11.2026, 20:08

Riemen neu aufgelegt bei „ganz zu“ (Box und Servo 2360 µs), Ausgangslage 0,0°, kein neuer Nullpunkt nötig.
Wartezeit 7 s pro Schritt. Rohdaten liegen bei Nico unter `messungen/as5600-labortest-2026-11-21-v033-*`.

| Soll ‰ | aufwärts: Ist ‰ (Nachstellfahrten, Abweichung davor) | abwärts: Ist ‰ (Nachstellfahrten) |
|---|---|---|
| 0    | 0 (–)                       | 30 (2, beide wirkungslos) → „Abweichung +30“ |
| 160  | 157 (0)                     | 156 (1, vorher +51) |
| 250  | 264 (0)                     | 240 (1, vorher +67) |
| 335  | 346 (2: +27, +23)           | 334 (0) |
| 400  | 399 (2: +40, +27)           | 405 (0) |
| 500  | 500 (2: +45, +31)           | 505 (0) |
| 600  | 611 (2: +40, +33)           | 598 (0) |
| 700  | 706 (2: +45, +32)           | 693 (0) |
| 800  | 802 (2: +60, +27)           | 799 (0) |
| 900  | 920 (1: +74)                | 908 (0) |
| 1000 | 1000 (0), 177,4°            | – |

- **Zwischenstellungen ok:** Nach dem Nachstellen liegen alle Stellungen von 160 bis 1000 ‰ innerhalb −10 … +20 ‰.
  Ohne Nachstellen wären es aufwärts bis +74 ‰ gewesen.
- Eine Korrekturfahrt holt nur etwa ein Drittel bis die Hälfte der Abweichung zurück (z. B. +45 → +31 mit 68 µs).
  Der Richtungswechsel frisst einen Teil des Pulses (Spiel). Deshalb braucht es meist beide Fahrten.
- Abwärts ist die Abweichung diesmal klein (−7 … +8 ‰), nur unten (250/160 ‰) wurde nachgestellt.
- Ganz auf: 860 µs → 177,4° = 1000 ‰. Der neue Drehweg (`AS_RAW_SPAN 2018`) stimmt.
- **„Glut halten“ aus offener Stellung bleibt offen:** In allen 5 Fällen (aus 160, 2× aus 500, aus 1000, nach dem
  Haltetest) stand die Welle danach bei 4,0–7,3° (+23 … +41 ‰). Das Wiederholen mit 2360 µs bewegt nichts, weil
  der Servo seine Position schon erreicht hat. Die Box ist dann nicht ganz zu.
- Haltetest 500 ‰, 120 s, Servo stromlos: nach dem Nachstellen konstant 91,8° (117 Meldungen), keine Drift.

### Endpunkte und Magnet (21.11.2026, 20:30–20:45)

| Stellung | Puls | Winkel (Nullpunkt 3241) | raw |
|---|---|---|---|
| ganz zu (Glut halten) | 2360 µs | 1,1° | 3254 |
| ganz auf (Anfeuern)   | 860 µs  | 173,1° | 1114 |

- Servo-Hub damit 172,0° (1956 raw). Gegenüber der Testreihe um 20:08 (177,4° bei ganz auf, 4–7° bei ganz zu) sind
  beide Endpunkte um ca. 4° Richtung zu verschoben, vermutlich durch das erneute Auflegen des Riemens.
- Magnet mit 0.3.4-luftbox (Box steht, 60 s): **AGC 29** (0–128 bei 3,3 V, viel Reserve in beide Richtungen),
  **Feldstärke 2066–2067**, Rohwinkel 3229–3230 (±1 LSB ≈ ±0,1°). Magnet und Luftspalt sind in Ordnung.
- Nach dem Flashen meldete der Sensor „außerhalb Bereich (−6,9°)“ bei raw 3229. Der gespeicherte Nullpunkt liegt also
  bei ca. raw 3308, nicht mehr bei 3241. Klären, ob „Nullpunkt setzen“ zwischendurch gedrückt wurde; Nullpunkt bei
  „Glut halten“ neu setzen.

## Neukalibrierung im Lab (20.12.2026)

Neuer D1 Mini und neuer AS5600 (alte Teile nach Verpolung defekt), Firmware 0.3.5-luftbox, EEPROM anfangs leer.
Ziel: AS5600, Servo-Puls und echte Klappenstellung in Übereinstimmung bringen. Reihenfolge: erst die echte Klappe als
Referenz (Teil A, Riemen ab, Welle von Hand), dann den Servo dagegen (Teil B, mit Riemen). Messung per MQTT vom
Windows-PC im Lab, Rohdaten bei Nico unter `messungen/kalibrierung-2026-12-20-*`.

### Teil A: AS5600 ↔ echte Klappe (Riemen ab, Welle von Hand, axial nach hinten gedrückt)

**Neuer Nullpunkt „ganz zu“: raw 3198** (Ereignis `luft:nullpunkt:3198`, 18:32:50). Wiederholung: wieder exakt 3198.

| Punkt | Winkel ab „ganz zu“ | raw | AGC | Feldstärke |
|---|---|---|---|---|
| Anschlag ganz zu | 0,0° | 3198 | 24–26 | 2067–2111 |
| A: Sekundärklappe beginnt zu öffnen | 0,3° | 3201 | 24 | 2065 |
| B = C: Sekundär ganz offen, Primär beginnt | 89,4° (zurück 89,6°) | 119 / 121 | 24 | 2121–2124 |
| D: Primär gerade ganz offen / Stößel berührt die Klappe noch | 158,0 … 158,5° | 900–905 | 24–26 | 2083–2131 |
| Anschlag ganz auf | 182,1 … 182,4° | 1174 / 1177 | 24 | 2098 |

- **Kein Leerweg am Zu-Ende:** Die Sekundärklappe öffnet mit der kleinsten Bewegung. Jedes Grad, das der Servo vor
  „ganz zu“ stehen bleibt, ist offene Sekundärluft.
- **Übergang Sekundär/Primär ohne Pause und ohne Spiel** (Nico): Die Primärklappe beginnt genau dort, wo die
  Sekundärklappe ganz offen ist. Auf/ab 89,4° / 89,6°. Damit ist der offene Punkt „liegt der Übergang bei 500 ‰?“ geklärt.
- **Leerweg am Auf-Ende: ca. 24°** (158° → 182°). Dort berührt der Stößel die Klappe nicht mehr, die Klappe liegt fest
  ganz offen (Nico). Weiterdrehen ändert die Luft nicht. Das erklärt die 177° bzw. 182° der früheren Messungen.
- Axialspiel bei „ganz zu“: 0,6–1,0° (22.10.: 2,8°). AGC hinten 24–26, vorn 48–50 – die AGC zeigt die Axiallage an.
- Ohne Riemen ändert sich der Magnetabstand über den Weg kaum (AGC 24–26 überall).

**Neue Skala (Entscheidung Nico, 20.12.): zwei Abschnitte, 500 ‰ = echter Übergang.**

| ‰ | Winkel | raw ab Nullpunkt | Bedeutung |
|---|---|---|---|
| 0 | 0° | 0 | ganz zu |
| 500 | 89,5° | 1018 | Sekundär ganz offen, Primär beginnt |
| 1000 | 158,2° | 1800 | Primär gerade ganz offen |

Bereich 158–182° (Leerweg) gilt als 1000 ‰, nicht als Störung. Umgesetzt in 0.3.6-luftbox.

### Teil B: Servo ↔ AS5600, erste Messreihe mit Riemen (18:02–18:08)

Servo ohne Riemen auf 2300 µs gestellt, Welle auf „ganz zu“, Riemen aufgelegt. Mit Riemen bei „ganz zu“ weiter
raw 3198, AGC 26 – der Riemen verschiebt den Nullpunkt nicht.

| Puls µs | öffnend | schließend | Unterschied |
|---|---|---|---|
| 2300 | 0,0° | 1,6° | 1,6° |
| 2200 | 6,1° | 16,4° | 10,3° |
| 2100 | 19,0° | 29,1° | 10,1° |
| 2000 | 32,6° | 42,3° | 9,7° |
| 1900 | 45,4° | 54,1° | 8,8° |
| 1800 | 58,5° | 66,6° | 8,2° |
| 1700 | 71,1° | 78,8° | 7,7° |
| 1600 | 84,6° | 91,0° | 6,4° |
| 1500 | 95,7° | 103,1° | 7,4° |
| 1400 | 107,8° | 114,5° | 6,8° |
| 1300 | 119,5° | 126,1° | 6,6° |
| 1200 | 133,0° | 139,2° | 6,2° |
| 1100 | 147,1° | 152,1° | 4,9° |
| 1060 | 152,7° | 157,7° | 5,0° |
| 1020 | 158,7° | 162,2° | 3,4° |
| 980  | 164,5° | – | – |

- Steigung 7,8 µs/° öffnend, 8,2 µs/° schließend. Magnet mit Riemen überall AGC 22–26, Feldstärke 2056–2129
  (im Stand gemessen) – Riemenzug verschiebt den Magneten nicht messbar.
- **Spiel 3–10°** zwischen Auf- und Abwärtsfahrt, an der Luftbox selbst nur 0,2° → sitzt im Antrieb.
- **Zudrücken hilft nicht:** 2330 µs → kurz 0,1°, nach 0,6 s (Servo kraftlos) wieder 4,7–4,9°; 2360 µs → 2,9°.
  Kein Zahn gesprungen (2300 µs danach wieder ca. 1,6°).
- **Ursache:** Riemen zu locker (5–10 mm eindrückbar) und vor allem der **Servohalter federt** unter Riemenzug nach vorn
  (Nico, 18:16): Die 63 mm lange Servoplatte aus 2-mm-Alu hängt an einer Biegekante, das Riemenrad sitzt davor.
  0,5 mm Nachgeben ≈ 4,5° an der Welle je Richtung. Beim Zudrücken speichert der Halter Kraft und gibt sie zurück.
- Beim Nachspannen bzw. Zudrücken ist der Riemen **einen Zahn übergesprungen** (2100 µs → 37,0° statt 19,0°, genau 18°).
  Korrigiert: Riemen ab, Servo ohne Riemen auf 2300 µs, Welle an „ganz zu“ (0,3°), Riemen neu aufgelegt.

### Teil B: zweite Messreihe, Halter fixiert und Riemen gespannt (18:34–18:40)

Servohalter mit Kabelbinder um die Box gegen das Vorfedern fixiert (nur Labor, im Ofen durch etwas Hitzefestes
ersetzen), Riemen straffer: Zugseite ca. 3 mm, lose Seite ca. 5 mm eindrückbar.

| Puls µs | öffnend | schließend | Unterschied | Reihe 1 |
|---|---|---|---|---|
| 2280 | – | 0,1° | – | – |
| 2200 | – | 11,0° | – | 10,3° |
| 2100 | 20,2° | 24,5° | 4,3° | 10,1° |
| 2000 | 33,3° | 38,1° | 4,8° | 9,7° |
| 1900 | 45,4° | 50,5° | 5,1° | 8,8° |
| 1800 | 58,5° | 63,6° | 5,1° | 8,2° |
| 1700 | 70,7° | 76,5° | 5,8° | 7,7° |
| 1600 | 83,9° | 88,9° | 4,9° | 6,4° |
| 1500 | 95,5° | 100,9° | 5,5° | 7,4° |
| 1400 | 107,3° | 112,8° | 5,5° | 6,8° |
| 1300 | 119,4° | 124,5° | 5,1° | 6,6° |
| 1200 | 132,0° | 138,4° | 6,4° | 6,2° |
| 1100 | 146,6° | 151,4° | 4,8° | 4,9° |
| 1060 | 152,7° | 157,0° | 4,3° | 5,0° |
| 1020 | 158,6° | 162,3° | 3,8° | 3,4° |
| 980  | 164,4° | – | – | – |

- Spiel im Mittel **5,0°** (Reihe 1: 7,0°), gleichmäßig über den Weg → Ausgleich per Fahrtrichtung in der Firmware.
- „Ganz zu“ bei **2280 µs: 0,1°**, ohne Zurückfedern. Magnet AGC 21–25.

**Schließtest (18:41):** je 3× von 1020 µs (158,5–158,6°) und von 1600 µs (83,9–84,3°) direkt auf 2280 µs:
**6/6 Mal 0,1°**, kein Zurückfedern, kein Zahnsprung. Offene Stellungen aus gleicher Richtung auf 0,5° wiederholbar.
Fahrt ganz auf → ganz zu ca. 0,8 s (passt in den 1-s-Puls). **Entscheidung: Riemen behalten**, kein Direktantrieb.

**Abgeleitete Firmware-Werte (0.3.6-luftbox):**

| ‰ | Winkel | raw ab Nullpunkt | Puls öffnend | Puls schließend |
|---|---|---|---|---|
| 0 | 0° | 0 | 2280 µs | 2280 µs |
| 500 | 89,5° | 1018 | 1552 µs | 1595 µs |
| 1000 | 158,2° | 1800 | 1022 µs | 1051 µs |

Grenzen 1000–2280 µs, Nachstellen mit 8 µs/°, Riemensprung-Erkennung ab 12° Abweichung.
Per OTA geflasht 20.12., 19:54 (Build auf NHFNNB01, RAM 39,6 %, Flash 32,9 %). Nullpunkt 3198 blieb im EEPROM erhalten.

### Kontrollfahrt 0.3.6-luftbox (20.12.2026, 21:58–21:59)

| Schritt | Soll ‰ | Ist ‰ | Winkel | Abweichung |
|---|---|---|---|---|
| Anfeuern | 1000 | 998 | 157,9° | −2 |
| 750 von oben | 750 | 732 | 121,4° | −18 |
| Abbrand stark | 500 | 498 | 89,0° | −2 |
| Abbrand mittel | 335 | 341 | 61,0° | +6 |
| 250 von oben | 250 | 260 | 46,5° | +10 |
| Abbrand leicht | 165 | 170 | 30,5° | +5 |
| Glut halten | 0 | 0 | 0,1° | 0 |
| 250 von unten | 250 | 244 | 43,7° | −6 |
| 750 von unten | 750 | 730 | 121,0° | −20 |
| Glut halten (Ende) | 0 | 0 | 0,1° | 0 |

- Alle Stellungen mit einer Fahrt „ok“, kein Nachstellen, kein Riemensprung, Magnet ok (AGC 21–23).
- Voreinstellungen höchstens 6 ‰ daneben, „Glut halten“ exakt 0,1°.
- **750 ‰ aus beiden Richtungen ca. −20 ‰** (121° statt 123,9°): systematisch, die Pulskennlinie ist zwischen
  500 und 1000 ‰ nicht ganz linear. Abhilfe bei Bedarf: Stützpunkt bei 750 ‰ ergänzen.
- 250 ‰: 16 ‰ (2,8°) Richtungsunterschied, im Rahmen.
- Rohdaten bei Nico: `messungen/kontrollfahrt-2026-12-20-v036-*`.

### Feinkalibrierung der Voreinstellungen (20.12.2026, 22:02–22:15)

Wunsch Nico: Die festen Stellungen sollen sauber erreicht werden. Je Stellung und Fahrtrichtung den Puls gesucht,
der den Zielwinkel auf ±0,5° trifft (immer neu aus derselben Richtung angefahren, je 2× bestätigt).

| Stellung | Sollwinkel | öffnend: Puls → Winkel | schließend: Puls → Winkel | 0.3.6 |
|---|---|---|---|---|
| Anfeuern 1000 ‰ | ≥ 158° | 1010 µs → 160,1° | 1022 µs → 161,1° | 157,9° |
| 750 ‰ | 123,9° | 1265 µs → 123,6° (3×) | 1305 µs → 123,5–123,7° | 121,0–121,4° |
| Abbrand stark 500 ‰ | 89,5° | 1555 µs → 89,1° (3×) | 1590 µs → 89,2–89,3° | 89,0° |
| Abbrand mittel 335 ‰ | 60,0° | 1786 µs → 60,0–60,3° | 1819 µs → 59,8–60,0° | 61,0° |
| Abbrand leicht 165 ‰ | 29,5° | 2030 µs → 29,4–29,7° | 2060 µs → 29,4° (3×) | 30,5° |
| Glut halten 0 ‰ | 0° | 2280 µs → 0,1° | 2280 µs → 0,1° | 0,1° |

- Aus gleicher Richtung auf ±0,2° wiederholbar; zwischen Öffnen und Schließen 30–40 µs (3–4°).
- → **0.3.7-luftbox:** diese Pulse als Stützpunkte je Richtung (dazwischen linear), Nachstellen bei Voreinstellungen
  schon ab 1° Abweichung, kleinster Korrekturschritt 5 µs (eine PCA9685-Stufe).
- Im Vorlauf wurden als Startstellung auch 880 und 998 µs gefahren (unter der neuen Grenze 1000 µs, über dem Anschlag), unauffällig.
- Rohdaten bei Nico: `messungen/presets-2026-12-20-*`.

### Kontrollfahrt 0.3.7-luftbox (20.12.2026, 22:25–22:26)

Geflasht 22:20 per OTA (Board nach ca. 2,5 min wieder online), Nullpunkt erhalten (raw 3199 = 0,1°).

| Stellung | öffnend ↑ | schließend ↓ |
|---|---|---|
| Glut halten | 0,1° | 0,1° |
| Abbrand leicht (29,5°) | 29,9° (+0,4°) | 30,0° (+0,5°) |
| Abbrand mittel (60,0°) | 60,2° (+0,2°) | 60,9° (+0,9°) |
| Abbrand stark (89,5°) | 89,0° (−0,5°) | 89,6° (+0,1°) |
| 750 ‰ (123,9°) | 123,5° (−0,4°) | 123,5° (−0,4°) |
| Anfeuern | 160,1° (gewollt, im Leerweg) | – |

- Alle Stellungen mit einer Fahrt, kein Nachstellen, kein Riemensprung, Magnet ok (AGC 21–23).
- Voreinstellungen auf ≤ 0,5° genau, einzige Ausnahme Abbrand mittel schließend +0,9° (Feinkalibrierung: 59,8–60,0°).
  Falls das wiederholt auftritt: Puls 1819 µs um ca. 5–8 µs erhöhen.
- Rohdaten bei Nico: `messungen/kontrollfahrt-2026-12-20-v037-*`.
