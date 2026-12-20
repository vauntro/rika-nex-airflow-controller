# RIKA NEX – Firmware (Logger + Luftbox)

Stand 0.4.1-luftbox (Buzzer für akustische Signale, noch nicht geflasht). Auf dem D1 Mini im Lab läuft
0.4.0-luftbox (Türautomatik, geflasht 20.12.2026, Funktionstest offen).
Misst Brennraumtemperatur, Tür, Netz/Akku und stellt die Luftbox über den Servo;
der AS5600 kontrolliert die Ist-Stellung. Noch **keine automatische Regelung** –
die Stellung kommt aus Home Assistant. Einzige Automatik ist die **Türautomatik** (ab 0.4.0, s. u.).

## Flashen

```bash
./flash_ota.sh logger            # aus dem Projektordner, per WLAN
```

## Home Assistant (MQTT-Discovery, Gerät „RIKA NEX“)

| Entität | Bedeutung |
|---|---|
| sensor Brennraumtemperatur, Vergleichsstelle, Sensorfehler | Temperatur (MAX6675/Typ K) |
| binary_sensor Feuerraumtür, Netzversorgung; sensor Akkuspannung | Ofen / Versorgung |
| button Angeheizt, Nachgelegt | Ereignisse fürs Log |
| **select Luftbox Stellung** | Voreinstellungen: Anfeuern 1000 ‰, Abbrand stark 500 ‰, Abbrand mittel 335 ‰, Abbrand leicht 165 ‰, Glut halten 0 ‰; „Manuell“ bei freiem Regler |
| **number Luftklappe** | Soll in ‰ (Regler, Schritt 5) – fährt nicht unter die Sperre 160 ‰ |
| **sensor Luftbox Zustand** | Stellung in Worten aus dem Ist-Wert, z. B. „Abbrand mittel · Sekundärluft 67 %, Primärluft zu“ (Voreinstellung wird genannt, wenn ±15 ‰ nah) |
| sensor Primärluft / Sekundärluft | Öffnung in %: 0–500 ‰ öffnet die Sekundärluft, 500–1000 ‰ zusätzlich die Primärluft |
| sensor Luftklappe Stellung | zuletzt gefahren, „‰ / µs“ |
| sensor Luftbox Stellung Ist / Luftbox Winkel | AS5600: Ist in ‰ und ° ab „ganz zu“ |
| sensor Luftklappe Abweichung | Ist − Soll in ‰ (0,5 s nach jeder Fahrt) |
| sensor Luftklappe Status | ok / fährt / Abweichung ±x ‰ / Sensor: … / Kalibrierung … |
| sensor AS5600 Magnet (Diagnose) | ok / zu schwach / zu stark / fehlt / außerhalb Bereich |
| sensor AS5600 Rohwinkel, AGC, Feldstärke (Diagnose, ab 0.3.4) | raw 0–4095; AGC 0–128 bei 3,3 V (klein = starkes Feld); Magnitude 12 Bit, alle 5 s |
| button Nullpunkt setzen (Konfiguration) | aktuelle Stellung als „ganz zu“ speichern (EEPROM) |
| number Servo-Puls (Kalibrierung) (Konfiguration) | roher Puls 500–2500 µs, **ohne** Luftbox-Grenzen; bei offener Tür gesperrt |
| switch Türautomatik (Konfiguration, ab 0.4.0) | ein/aus, Standard ein, im EEPROM |
| number Anfeuern nach Türschließen (Konfiguration, ab 0.4.0) | Haltezeit 0–60 min, Standard 10 min, im EEPROM |
| sensor Türautomatik Status (ab 0.4.0) | „bereit“, „aus“, „Tür offen · Anfeuern, danach …“, „Anbrennen · noch N min, danach …“ |
| **sensor Alarm** (ab 0.4.1) | „keiner“ oder die anstehenden Alarme, z. B. „Riemen/Abweichung (quittiert)“ |
| **button Alarm quittieren** (ab 0.4.1) | stoppt die Wiederholung der anstehenden Alarme |
| switch Buzzer stumm (Konfiguration, ab 0.4.1) | unterdrückt fröhliche Töne und Hinweise, **Alarme kommen trotzdem**; im EEPROM |
| select Buzzer Test (Konfiguration, ab 0.4.1) | spielt das gewählte Signal einmal, auch wenn stumm |

Dashboard zum Einfügen: `../../home-assistant/rika-nex-dashboard.yaml`.

## Verhalten

- Nach dem Start bewegt sich nichts, bis ein Soll kommt. Ausnahme: Steht die Tür beim Start offen (oder ist der
  Kontakt unterbrochen), greift die Türautomatik sofort.
- Jede Fahrt: 1000 ms Puls, danach Puls aus (Servo hält nicht aktiv).
- Skala (ab 0.3.6) in zwei Abschnitten: 0–500 ‰ = Sekundärklappe öffnet (0–89,5°), 500–1000 ‰ = Primärklappe
  öffnet (89,5–158,2°). Der Leerweg bis zum Anschlag (182,3°) zählt als 1000 ‰.
- Pulse je Fahrtrichtung, weil der Riemenantrieb 3–4° Spiel hat. Ab 0.3.7 je Voreinstellung gemessen (Stützpunkte
  0/165/335/500/750/1000 ‰, öffnend 2280/2030/1786/1555/1265/1010 µs, schließend 2280/2060/1819/1590/1305/1010 µs),
  dazwischen linear. Harte Grenzen 1000–2280 µs. Voreinstellungen werden ab 1° Abweichung nachgestellt.
- Software-Sperre: Regler und spätere Regelung nicht unter 160 ‰ (alter Zwischenanschlag
  bei ca. 154 ‰); ganz zu nur über „Glut halten“.
- Nachstellen (ab 0.3.3): Liegt das Ist 0,5 s nach der Fahrt mehr als 20 ‰ neben dem Soll (bei „Glut halten“
  mehr als 11 ‰ ≈ 2°), fährt die Firmware mit einem um die Winkelabweichung korrigierten Puls nach (8 µs/°), höchstens
  2-mal (`AIR_CORR_MAX`, 0 = aus). Bei „Glut halten“ wird die Fahrt an der Grenze 2280 µs wiederholt.
- Riemensprung (ab 0.3.6): Weicht das Ist nach der Fahrt um mehr als 12° vom Soll ab (ein Zahn = 18°), wird nicht
  nachgestellt. Status „Störung: Riemen übergesprungen? (±x°)“, Ereignis `luft:riemensprung:<°>`.
  Ereignis `luft:nachstellen:<Abweichung>/<µs>us`, Status „Nachstellen …“.
- Plausibilität: bleibt die Abweichung danach über der Toleranz → Status „Abweichung“ und Ereignis `luft:abweichung:…`.
  Vor dem Koppeln und Kalibrieren ist das normal (Servo und Box sind noch nicht verbunden).
- AS5600 wird ab 0.4.0 auch ohne MQTT-Verbindung gelesen (Türautomatik und Nachstellen arbeiten offline).
- Ereignisse auf `rika_nex/event`: `luft:<‰>/<µs>us`, `luft:sperre`, `luft:abweichung:<‰>`,
  `luft:nullpunkt:<raw>`, `luft:kalibrierung:<µs>us`, `tuer_auf`, `tuer_zu`, `nachgelegt`, `tuer:…` (s. u.), …

## Türautomatik (ab 0.4.0)

Wie bei der Rikatronic: Öffnet jemand die Feuerraumtür, geht die Luft sofort ganz auf. So verpufft kein
Restgas aus einer gedrosselten Glutphase, und frisches Holz bekommt Luft zum Anbrennen.

1. **Tür auf** (Kontakt alle 20 ms abgefragt, 80 ms entprellt): Stellung vor dem Öffnen merken, sofort
   „Anfeuern“ (1000 ‰). Ereignis `tuer:anfeuern`. Läuft lokal, auch ohne WLAN/MQTT.
2. **Tür zu:** Haltezeit beginnt (Standard 10 min, `Anfeuern nach Türschließen`), Ereignis `tuer:anbrennen:<min>min`.
   Wird die Tür in der Haltezeit wieder geöffnet, zählt das als dieselbe Öffnung (gemerkte Stellung bleibt).
3. **Haltezeit vorbei:** zurück zur Stellung vor dem Öffnen, Ereignis `tuer:zurueck:<‰>`. War das „Glut halten“
   (ganz zu), geht es stattdessen auf **Abbrand stark** (500 ‰), damit das nachgelegte Holz nicht ohne Luft
   liegt. Ist die alte Stellung unbekannt (nach dem Start nie gestellt und kein AS5600), bleibt die Luftbox auf
   Anfeuern (`tuer:zurueck_unbekannt`).

Bedienung währenddessen:
- **Tür offen:** Eine Auswahl in HA fährt nicht, sondern wird zum Ziel nach der Haltezeit (`tuer:vorgemerkt:<‰>`).
  Der Kalibrier-Puls ist gesperrt (`tuer:kalibrierung_gesperrt`).
- **Haltezeit läuft:** Jede Auswahl in HA beendet die Haltezeit und fährt sofort (`tuer:haltezeit_abgebrochen`).
- **Türautomatik aus:** keine Fahrt bei Tür auf/zu, eine laufende Haltezeit endet, die Luftbox bleibt stehen.
  Wird sie bei offener Tür eingeschaltet, geht die Luft sofort auf.
- Ein Kabelbruch am Türkontakt liest sich wie „Tür offen“: Die Luft geht auf und bleibt auf (sichere Seite).

Später, mit der Abbrandregelung, endet das Anfeuern nicht nach fester Zeit, sondern temperaturabhängig
(Vorgabe Nico, 20.12.2026; `docs/OFFENE-PUNKTE.md`).

## Akustische Signale (ab 0.4.1)

Passiver Buzzer an D5 über IRLZ44N (Anschluss in `VERKABELUNG-D1-MINI.md`). Drei Klangfamilien, damit man sie
auch aus dem Nebenraum nicht verwechselt (Wunsch Nico 20.12.2026: „fröhliche“ Signale und Alarmsignale):

| Familie | Signal | Wann | Klang |
|---|---|---|---|
| fröhlich | Bereit | nach dem Start, erste MQTT-Verbindung | Dreiklang aufwärts c-e-g-c (1047–2093 Hz) |
| fröhlich | Stellung erreicht | Stellung aus HA (Regler oder Voreinstellung) erreicht, Prüfung ok | kurzes „Pling“ g-c |
| fröhlich | Gespeichert | Nullpunkt gespeichert | zwei kurze hohe Töne (2093 Hz) |
| Hinweis | Tür auf | Türautomatik: Tür auf, Luft geht ganz auf | ein Piep (880 Hz) |
| Hinweis | Zurückfahren | Haltezeit vorbei, Luft fährt zurück | zwei Piepe (880 Hz) |
| **Alarm** | Riemen/Abweichung | Riemen übergesprungen (> 12°) oder Abweichung nach dem Nachstellen | Sirene hoch/tief (1400/700 Hz), 2 s |
| **Alarm** | Temperaturfühler | 3 Fehlmessungen in Folge (6 s), z. B. Fühler offen | drei lange tiefe Töne (500 Hz) |
| **Alarm** | Servo-Treiber/AS5600 | PCA9685 antwortet nicht oder AS5600 länger als 3 s gestört | fallende Tonfolge 1200→450 Hz |

- Alarme ertönen sofort und dann **alle 30 s**, bis man sie in HA quittiert oder die Ursache weg ist
  (Fühler wieder ok, nächste Fahrt ok, AS5600 wieder ok). Mehrere gleichzeitig: Vorrang Riemen, Fühler, Hardware.
  Ein laufender Alarm wird von fröhlichen Tönen nicht übertönt.
- Ereignisse: `alarm:riemen|fuehler|hardware`, `alarm:<id>_ende`, `alarm:quittiert`.
- Bei Fahrten der Türautomatik gibt es kein „Pling“, dort reichen die Hinweistöne.
- Tonfolgen in `src/buzzer.cpp`, Zuordnung zu den Ereignissen in `src/luftbox.cpp` und `src/main.cpp`,
  Wiederholabstand und Alarmschwellen in `include/config.h` (`BUZZER_*`, `FUEHLER_ALARM_READINGS`, `AS_ALARM_MS`).
- Später mit Regelung: Hinweis „Nachlegen empfohlen“ und Alarm Übertemperatur (`docs/OFFENE-PUNKTE.md`).

## Kalibrierung

Stützpunkte in `include/config.h` (`AIR_PTS_*`, `AS_RAW_AT_500`, `AS_RAW_AT_1000`),
gemessen im Lab am 20.12.2026 mit gespanntem Riemen und fixiertem Servohalter:

| ‰ | Winkel | Puls öffnend | Puls schließend | Bedeutung |
|---|---|---|---|---|
| 0 | 0° | 2280 µs | 2280 µs | ganz zu („Glut halten“) |
| 165 | 29,5° | 2030 µs | 2060 µs | Abbrand leicht |
| 335 | 60,0° | 1786 µs | 1819 µs | Abbrand mittel |
| 500 | 89,5° | 1555 µs | 1590 µs | Abbrand stark, Übergang Sekundär/Primär |
| 750 | 123,9° | 1265 µs | 1305 µs | Stützpunkt |
| 1000 | 158,2° (gefahren ≈ 160°) | 1010 µs | 1010 µs | Anfeuern, Primär ganz offen |

Nullpunkt „ganz zu“ raw 3198 (per „Nullpunkt setzen“ im EEPROM). Nicht über 2280 µs drücken: Dann federt der
Halter zurück und der Riemen kann springen. Nach Änderungen an Riemenspannung oder Halter zwei Stellungen prüfen.
Details und Messreihen: `docs/KALIBRIERUNG.md`.
