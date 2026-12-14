# Parameterliste: Herstellerstandard und aktuelle Einstellung

Stand: 14.12.2026 (abends) · Projektversion 0.12.1 · LWZ 303 SOL, Firmware 2.16

**Herstellerstandard:** Fachmann-Anleitung Stand 3/04, Parameterliste S. 19–22 ([Abgleich](FACHMANN-PARAMETERLISTE.md)), jeweils der Wert für die **LWZ 303 SOL** (Klammerwert). Bei P54–P57 gelten die Klammerwerte „bei Solarbetrieb“; die Anlage hat die Solarfunktion deaktiviert.
**Aktuell:** am 14.12.2026 aus Home Assistant gelesen (70/70 Parameter frisch), danach P47 und P42 geändert (siehe Auffälligkeiten). P14 und die Heizkurve siehe unten. „≠“ markiert Abweichungen vom Standard. P86 ist nicht lesbar (kein 2.x-Zugriff). P26–P28 und P76, P85, P87–P89 stehen nicht im Katalog bzw. ohne Standard in der gedruckten Liste.

## Heizkurve HK1

| Parameter | Hersteller | Normalwert (Nutzer) | Aktuell gelesen |
|---|---:|---:|---:|
| P13 Steigung | 0,6 | 0,3 K/K | 0,3 |
| P14 Fußpunktverschiebung | 0 K | **1,0 K** | **1,5 K ≠** (0,5 K über dem Normalwert) |
| P15 Raumeinfluss | 0 | 0 | 0 |

## Alle Parameter

| P | Bedeutung | Einheit | Standard | Aktuell | |
|---|---|---|---:|---:|:-:|
| P01 | Raumtemperatur Normalbetrieb | °C | 21 | 21,5 | ≠ |
| P02 | Raumtemperatur Absenkbetrieb | °C | 21 | 20,5 | ≠ |
| P03 | Raumtemperatur Bereitschaft | °C | 10 | 18 | ≠ |
| P04 | Warmwasser Normalbetrieb | °C | 45 | 47 | ≠ |
| P05 | Warmwasser Absenkbetrieb | °C | 45 | 44 | ≠ |
| P06 | Warmwasser Bereitschaft | °C | 10 | 10 | |
| P07 | Lüfterstufe Normalbetrieb | | 2 | 1 | ≠ |
| P08 | Lüfterstufe Absenkbetrieb | | 1 | 0 | ≠ |
| P09 | Lüfterstufe Bereitschaft | | 0 | 1 | ≠ |
| P10 | Heizungsvorlauf Handbetrieb | °C | 35 | 38 | ≠ |
| P11 | Warmwasser Handbetrieb | °C | 45 | 45 | |
| P12 | Lüfterstufe Handbetrieb | | 2 | 3 | ≠ |
| P13 | Steigung Heizkurve HK1 | | 0,6 | 0,3 | ≠ |
| P14 | Fußpunktverschiebung HK1 | K | 0 | 1,5 (Normalwert Nutzer: **1,0**) | ≠ |
| P15 | Raumeinfluss HK1 | | 0 | 0 | |
| P16 | Steigung Heizkurve HK2 | | 0,6 | 0,3 | ≠ |
| P17 | Fußpunktverschiebung HK2 | K | 0 | 0 | |
| P18 | Raumeinfluss HK2 | | 0 | 0 | |
| P19 | Vorlaufanteil HK1 | % | 30 | 30 | |
| P20 | Vorlaufanteil HK2 | % | 100 | 100 | |
| P21 | Hysterese Stufe 1 | K | 4 | 4 | |
| P22 | Hysterese Stufe 2 | K | 3 | 3 | |
| P23 | Hysterese Stufe 3 | K | 3 | 3 | |
| P24 | Hysterese Stufe 4 | K | 2 | 2 | |
| P25 | Hysterese Stufe 5 (SOL) | K | 1 | 1 | |
| P26 | Weitere Hysterese 6 | K | – | 1 | |
| P27 | Weitere Hysterese 7 | K | – | 1 | |
| P28 | Weitere Hysterese 8 | K | – | 1 | |
| P29 | Asymmetrie Schalthysteresen | | 2 | 2 | |
| P30 | Integralanteil Heizen | Kmin | 100 | 100 | |
| P31 | Freigegebene el. Nacherwärmstufen | | 3 | 3 | |
| P32 | Einschalthysterese Warmwasser | K | 2 | 2 | |
| P33 | Verzögerung el. Nachheizung Warmwasser | min | 90 | 90 | |
| P34 | Grenz-Außentemperatur sofortige el. Nachheizung WW | °C | −10 | −5 | ≠ |
| P35 | Intervall Legionellenschutz | Tage | 30 | 30 | |
| P36 | Max. Dauer Warmwasserbereitung | h | 12 | 12 | |
| P37 | Zuluft Stufe 1 | m³/h | 100 | 80 (am 14.12.2026 von 75 geändert) | ≠ |
| P38 | Zuluft Stufe 2 | m³/h | 135 | 100 | ≠ |
| P39 | Zuluft Stufe 3 | m³/h | 170 | 130 | ≠ |
| P40 | Abluft Stufe 1 | m³/h | 100 | 80 (am 14.12.2026 von 75 geändert) | ≠ |
| P41 | Abluft Stufe 2 | m³/h | 135 | 100 | ≠ |
| P42 | Abluft Stufe 3 | m³/h | 170 | 170 (am 14.12.2026 von 60 über 120 geändert) | |
| P43 | Lüftungszeit außerplanmäßig Stufe 3 | min | 60 | 60 | |
| P44 | Lüftungszeit außerplanmäßig Stufe 2 | min | 60 | 60 | |
| P45 | Lüftungszeit außerplanmäßig Stufe 1 | min | 60 | 60 | |
| P46 | Lüftungszeit außerplanmäßig Stufe 0 | min | 60 | 60 | |
| P47 | Wiedereinschaltverzögerung Verdichter | min | 20 | 20 (am 14.12.2026 von 0 geändert) | |
| P48 | Leistung Fortluftlüfter | % | 60 | 60 | |
| P49 | Umschalttemperatur Sommer/Winter | °C | 20 | 18 | ≠ |
| P50 | Hysterese Sommer/Winter | K | 1 | 2 | ≠ |
| P54 | Min. Einschaltzyklen Heizungspumpe | 1/Tag | 1 | 2 | ≠ |
| P55 | Max. Einschaltzyklen Heizungspumpe | 1/Tag | 50 | 50 | |
| P56 | Außentemperatur für max. Pumpenzyklen | °C | 0 | 12,7 | ≠ |
| P57 | Außentemperatur für min. Pumpenzyklen | °C | 25 | 20 | ≠ |
| P58 | Unterdrückung Temperaturfühler bei Pumpenanlauf | s | 60 | 60 | |
| P59 | Wiedereinschaltzeit vor Ende Absenkbetrieb | min | 120 | 100 | ≠ |
| P70 | Trockenheizprogramm Start | 0/1 | 0 | 0 | |
| P71 | Trockenheizprogramm Sockeltemperatur | °C | 25 | 25 | |
| P72 | Trockenheizprogramm Scheiteltemperatur | °C | 40 | 40 | |
| P73 | Trockenheizprogramm Dauer Sockel | Tage | 2 | 2 | |
| P74 | Trockenheizprogramm Steigung | K/Tag | 1 | 1 | |
| P75 | Passivkühlung | | 0 | 0 | |
| P77 | Dämpfung der Außentemperatur | h | 1 | 1 | |
| P78 | Bivalenzpunkt | °C | 0 | −10 | ≠ |
| P79 | Verzögerte Freigabe Nacherwärmung | min | 20 | 20 | |
| P80 | Freigabe Solarbetrieb | 0/1 | 0 | 0 | |
| P81 | Differenztemperatur Solar | K | 5 | 5 | |
| P82 | Sperrzeit Verdichter bei Solareintrag | min | 60 | 60 | |
| P83 | Warmwassertemperatur Solarbetrieb (Anzeige im Projekt „P84 Solar“) | °C | 60 | 60 | |
| P84 | Freigabe Pufferbetrieb Warmwasserspeicher | 0/1 | 0 | 0 | |
| P86 | Korrektur Außentemperaturerfassung | °C | 0 | nicht lesbar | |

## Auffälligkeiten

- **P42:** war 60 m³/h (unter Stufe 2 und unter der Herstellergrenze 80), am 14.12.2026 auf 120 und danach auf 170 gesetzt und zurückgelesen. Zuluft Stufe 3 (P39) steht auf 130, die Abluft ist damit 40 m³/h höher.
- **P47:** stand auf 0 min (keine Wiedereinschaltverzögerung), am 14.12.2026 mit v0.12.1 auf 20 min gesetzt und zurückgelesen (erster Schreibzugriff auf Block 03, bestätigt).
- **P14 = 1,5 K** statt des Normalwerts **1,0 K**. Die Anlage meldet „Benutzerdefiniert“, das gespeicherte Profil 3 „Winter Reduced“ hat laut Entwurfsfeld 0,8 K. Die frühere Angabe „Winter Reduced aktiv, setzt 1,5“ war nicht belegt.
- **P34 = −5 °C** (Standard −10): el. Nachheizung des Warmwassers beginnt früher. Noch ohne Einstellfeld im Projekt.
- P37 zwischenzeitlich auf 170 gesetzt und am selben Tag wieder auf 80 zurückgestellt.
- P37/P40 standen auf 75 m³/h (unter der Herstellergrenze 80) und wurden am 14.12.2026 auf 80 gesetzt.
- P21–P24, P29–P33, P35, P36, P43–P46, P48, P58 und P70–P84 entsprechen dem Standard.
