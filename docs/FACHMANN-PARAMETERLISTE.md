# Abgleich Fachmann-Parameterliste ↔ Projektkatalog

Stand: 08.12.2026 · Projektversion 0.10.1 · Katalog [`components/lwz2/parameters.json`](../components/lwz2/parameters.json)

## Quelle

STIEBEL ELTRON „LWZ 303 i / LWZ 303 SOL / LWZ 403 SOL – Regelung für zentrales Lüftungsgerät mit Wärmerückgewinnung – Bedienungsanweisung nur für den Fachmann“, Druckvermerk `CAP 251918/34227/5/8160`, Stand 3/04, Abschnitt 3 „Parameterliste“, Seiten 19–22. Die Grundlage sind Fotos der Ausgabe des Nutzers. Sie liegen lokal und nicht in Git, siehe [Referenzunterlagen](references/README.md). Seite 19 = `IMG_7975.JPEG` bis Seite 22 = `IMG_7978.JPEG`.

Die Anleitung ist von 2004 und nennt keine Firmwareversion. Sie belegt Bedeutung, Einstellbereich und Werkseinstellung der P-Nummern, aber **keine Register, Blöcke oder Offsets**. Für Firmware 2.16 bleibt die Geräteprüfung maßgeblich.

Weitere Inhalte: Freigabe der Fachmann-Parameter P13–P59 und P70–P84 nach P12 über `C12` mit Code **7** (S. 2). Fehlerliste, Einstellungen und Wartungsanzeigen sind in diesem Abgleich nicht ausgewertet.

## Wichtigste Ergebnisse

1. **P83/P84 aufgelöst.** In der Fachmann-Liste heißt P83 „Warmwassertemperatur Solarbetrieb“ (0–70 °C, Standard 60) und P84 „Freigabe Pufferbetrieb Warmwasserspeicher“ (0/1, Standard 0). Das FHEM-Feld `p84DHWTempSolarMode` in Block `08` (Katalogschlüssel `parameter_p84_solar`) entspricht damit **P83**. `p84EnableDHWBuffer` in Block `07` ist das echte P84. Die doppelte P84-Benennung im Katalog ist ein Benennungsfehler der FHEM-Referenz. Eine Umbenennung der Anzeige auf P83 ist möglich, Schlüssel und Entitäts-ID sollten aber unverändert bleiben (bestehende HA-Identität).
2. **Booster-Zuordnung bestätigt.** Die Fußnote auf S. 20 unten ist genau die bisher „nicht identifizierte“ Quelle aus [Booster-Zuordnung](BOOSTER-ZUORDNUNG.md). Sie stimmt mit der dortigen Tabelle überein: LWZ 303 i Stufe 1 Verdichter, 2–4 NE 2,6/5,6/8,8 kW; LWZ 303/403 SOL Stufe 1 Solar, 2 Wärmepumpe, 3–5 NE 2,6/5,6/8,8 kW.
3. **P86 bekommt eine Bedeutung, aber keinen Zugriff.** P86 = „Korrektur Außentemperaturerfassung“, −20 bis 40 °C, Standard 0. Ein 2.x-Block bzw. -Offset ist auch hier nicht belegt; der offene Punkt bleibt bestehen.
4. **Nicht im Katalog:** P76 Korrektur Raumtemperaturerfassung (0–25 °C), P83 (siehe 1.), P85 Betriebsart Abtauen LL/WT (1–3), P86, P87 Start Volumenstrommessung Heizkreis (0–3), P88 Volumenstrom Heizkreis (0–99,9 l/min), P89 Warmwasserbereitungsmodus (0/1), Datum/Uhr P64–P68. Für P76 und P85–P89 hat die mitgelieferte FHEM-2.x-Referenz kein Feld; sie werden ohne Beleg nicht ergänzt.
5. **P26–P28** stehen nicht in der gedruckten Liste. Auf S. 20 oben sind sie handschriftlich nachgetragen („P26 1K 0 1“, ebenso P27, P28). Das spricht dafür, dass sie am Bedienteil der Anlage erscheinen. Der Katalog führt sie bisher ohne Bereich (0–0). Am Gerät prüfen, was die Anzeige zeigt und was Block `06` liefert.

## Abweichende Bereiche

Nur Unterschiede zwischen Katalog (FHEM) bzw. enger UI und Fachmann-Liste. Alle hier nicht aufgeführten Felder stimmen in Bereich und Einheit überein.

| P | Fachmann-Liste | Katalog | UI (Einstellfeld) | Bewertung |
|---|---|---|---|---|
| P01/P02 | 10–30 °C | 10–30 | 15–25 | UI bewusst enger, unverändert lassen |
| P04/P05 | 10–55 °C | 10–55 | 35–55 | UI bewusst enger |
| P13 | 0–5 | 0–5 | 0–1 | UI bewusst enger |
| P14 | 0–20 K | 0–20 | 0–5 | UI bewusst enger |
| P17 | 0–20 K | 0–10 | nur lesen | Katalog zu eng, nur Anzeige betroffen |
| P30 | 1–999 Kmin | 10–999 | nur lesen | Katalog-Untergrenze weicht ab |
| P37–P42 | 80–230 m³/h (303 i/SOL), 110–280 (403 SOL) | 60–250 | 60–250 | **Eingabe für LWZ 303 erlaubt 60–79 und 231–250**, was laut Hersteller außerhalb liegt. Kandidat für Modellgrenzen 80–230 bzw. 110–280. **Seit v0.11.1 Eingabe 60–230** |
| P49 | 10–25 °C | 10–24 | 10–24 | UI 1 K enger, unkritisch |
| P75 | 0–2 | 0–1 | nur lesen | Fachmann kennt drei Stufen |
| P59 | 0–300 min | 0–0 | nur lesen | Bereich fehlt im Katalog |
| P70–P74 | 0/1; 20–40 °C; 25–50 °C; 0–5 Tage; 1–10 K/Tag | 0–0 | nur lesen | Bereiche fehlen im Katalog |
| P81 | 2–15 K | 0–0 | nur lesen | Bereich fehlt |
| P82 | 0–500 min | 0–0 | nur lesen | Bereich fehlt |
| P83 (Katalog „P84 Solar“) | 0–70 °C | 0–0 | nur lesen | Bereich fehlt |
| P84 | 0/1 | 0–0 | nur lesen | Bereich fehlt |

## Bezeichnungen

Die Fachmann-Namen sind teils genauer als die FHEM-Übersetzungen:

| P | Fachmann-Liste | Projekt |
|---|---|---|
| P48 | Leistung Fortluftlüfter (Std. 60 % bei 303) | Hauptluefter Vorgabe |
| P59 | Wiedereinschaltzeit vor Beendigung des Absenkbetriebs [min] | Wiederanlauf vor Absenkende (ohne Einheit) |
| P72 | Trockenheizprog. Scheiteltemperatur | Trockenheizen Maximaltemperatur |
| P73 | Trockenheizprog. Dauer Sockeltemperatur [Tage] | Trockenheizen Temperaturdauer |
| P77 | Dämpfung der Außentemperatur [h] | Aussentemperatur Filterzeit |
| P82 | Sperrzeit Verdichter bei Solareintrag | Solar Verdichterstart Verzoegerung |

## Unnummerierte Einträge

Die Liste enthält Einstellungen ohne P-Nummer, vermutlich nur über Servicesoftware oder spätere Firmware erreichbar: Max./Min. Heizkreis-Solltemperatur HK1 (55/5 °C) und HK2 (35/5 °C), Max. Vorlauftemperatur (75 °C), Legionellenschutztemperatur, freigegebene NE-Stufen und max. Vorlauftemperatur WW-Bereitung, Ofen-/Kaminbetrieb (0–4), Abtauparameter Verdampfer und Kreuzgegenstrom-WT, Abtaubeginnschwelle, Volumenstrom Filterwechsel (303: 50–100 %, Std. 90) bzw. Drehzahlerhöhung (403), Mischerparameter, Kollektorgrenztemperatur, Hysterese Differenztemperatur, Dauer Abtauzyklus, relative Abtaudauer bei −3/−14 °C, Heizleistung el. Heizstufe 1 (2,6 kW). Kein Handlungsbedarf, solange kein Feld dafür belegt ist.

## Handschriftliche Anlagenwerte

In der Spalte „Anlagenwert“ stehen bis zu zwei handschriftliche Einträge (A, B), rechts außerhalb der Tabelle ein dritter (C). Spalte C ist auf S. 19–22 mit „①“ markiert, oben auf S. 19 steht „① Service 15.04.202?“ (letzte Ziffer unsicher). Welche Spalte der heutige Stand ist, ist nicht gesichert. Die Werte sind vom Foto abgelesen, „?“ = unsicher. Sie eignen sich als Vergleich mit den aktuell gelesenen Werten, nicht als Sollwerte.

| P | A | B | C (①) | P | A | B | C (①) |
|---|---|---|---|---|---|---|---|
| P01 | 21,5? | – | 19,5 | P34 | −10 | −5 | −5 |
| P02 | 21,5 | – | 18 | P35 | 30 | 30 | 30 |
| P03 | 18 | – | 18 | P36 | 12 | 12 | 12 |
| P04 | 48 | – | 45 | P37 | 100 | 70 | 75 |
| P05 | 48 | – | 45 | P38 | 135 | 103 | 100 |
| P06 | 10 | – | 10 | P39 | 170 | 120 | 130 |
| P07 | 1 | – | 2 | P40 | 100 | 70 | 100 (75?) |
| P08 | 1 | – | 1 | P41 | 135 | 103 | 100 |
| P09 | 0 | – | 2 | P42 | 170 | 120 | 130 |
| P10 | 30 | – | 20 | P43–P46 | 60 | – | 60 |
| P11 | 45 | – | 45 | P47 | 20 | – | 20 |
| P12 | 2 | – | 3 | P48 | 60 | 70 | 60 |
| P13 | 0,6 | 0,5 | 0,4 | P49 | 15 | 17 | 16 |
| P14 | 0 | 1 | 0 | P50 | 1 | 1 | 1,5 |
| P15 | 0 | 0 | 0 | P54 | 5 | 1 | 2 |
| P16 | 0,6 | 0,3 | 0,3 | P55 | 288 | 100 | 100 |
| P17 | 0 | 0 | 0 | P56 | 17? | 15 | 0,7? |
| P18 | 0 | 0 | 0 | P57 | 20 | 19 | 19 |
| P19 | 30 | 30 | 30 | P58 | 60 | 60 | 60 |
| P20 | 100 | 100 | 100 | P59 | 120 | 100 | 100 |
| P21 | 3 | 4 | 4 | P70–P74 | 0/25/40/2/1 | – | 0/25/40/2/1 |
| P22 | 4 | 3 | 3 | P75 | 0 | – | 0 |
| P23 | 3 | 3 | 3 | P77 | 1 | – | 1 |
| P24 | 2 | 2 | 2 | P78 | 10 | – | ? (durchgestrichen) |
| P25 | 2 | 1 | 1 | P79 | 20 | – | 20 |
| P26–P28 | 1 K? | – | – | P80 | 0 | – | 0 |
| P29 | 2 | 2 | 2? | P81 | 5 | – | 5? |
| P30 | 100 | 100 | 100 | P82/P83 | 60/60 | – | 60/60? |
| P31 | 3 | 3 | 3 | P84 | 0 | – | 0 |
| P32 | 2 | 2 | 2 | P86 | 15,2? | – | 15,2? |
| P33 | 90 | 90 | 90 | P87/P88/P89 | 0/0/1 | – | 0/0/1 |

Auffällig: Bei P21/P22 sind in Spalte B und C die Werkseinstellungen der SOL-Variante (4/3) eingetragen, passend zur Praxisanlage LWZ 303 SOL. P86 = 15,2 liegt im Bereich, ist als Korrekturwert aber ungewöhnlich hoch; möglicherweise ist eine andere Angabe notiert.

## Mögliche Folgearbeiten

- Anzeige von `parameter_p84_solar` als P83 bezeichnen (Schlüssel/ID unverändert).
- Eingabegrenzen P37–P42: Festlegung 08.12.2026 nur Obergrenze 230 m³/h, umgesetzt in v0.11.1 ([Roadmap](../ROADMAP.md)). Keine Untergrenze 80, weil die Anlage P37/P40 = 75 m³/h hält.
- Erledigt in v0.12.0: Fehlende Lesebereiche und Einheiten (P17, P30, P59, P70–P75, P81–P84) stehen jetzt aus der Fachmann-Liste im Katalog (`research/prepare_v070.py`, Tabelle `FACHMANN`). Ergänzt wurden: P82 min (Handbuch S. 15), P81 K, P83 °C, P59 min, P73 Tage, P74 K/Tag, P71/P72 °C. Die Einheiten stehen bisher nur in der Fachmann-Liste, nicht im Katalog.
- Aktuell gelesene Werte mit Spalte C vergleichen; P26–P28 am Bedienteil prüfen.
