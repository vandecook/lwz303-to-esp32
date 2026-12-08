# Entwurf: Gruppen im Geräteweb

08.12.2026 · Umgesetzt in Projektversion 0.11.0 · Zuordnung maßgeblich in `research/apply_web_groups_v0110.py`

Die Gruppen betreffen nur das lokale Webinterface (`web_server` v3, `sorting_groups`). Home Assistant, Entitätsnamen, IDs und die Reihenfolge der YAML-Listen bleiben unverändert. Jede Entität kann genau einer Gruppe angehören. Innerhalb einer Gruppe ordnet `sorting_weight` je Entität, ohne Gewicht wird nach Namen sortiert.

Ausgangslage: Rund 90 Entitäten haben heute keine Gruppe. Das Frontend legt sie in die Standardblöcke „Sensor and Control“, „Configuration“ und „Diagnostic“ mit den Gewichten 0–2, also vor alle eigenen Gruppen. Im Entwurf bekommt deshalb jede Entität eine Gruppe.

Legende: **neu** = Entität gibt es noch nicht. In v0.11.0 umgesetzt sind davon nur die WLAN-Sensoren; Sperrzeiten, Störung im Klartext und `D1`-Fehlerhistorie stehen in der [Roadmap](../ROADMAP.md#offene-punkte-ohne-versionszuordnung). *(schreibbar)* = Einstellfeld, das vorgemerkt und gesammelt geschrieben wird.

## Gruppen

| Gewicht | ID | Name |
| --- | --- | --- |
| 10 | `lwz_status` | Status |
| 11 | `lwz_faults` | Fehlermeldungen |
| 15 | `lwz_write` | Änderungen schreiben |
| 20 | `lwz_heating` | Heizung Ist / Soll |
| 21 | `lwz_heating_config` | Heizung Einstellungen |
| 22 | `lwz_profiles` | Heizkurvenprofile |
| 30 | `lwz_dhw` | Warmwasser Ist / Soll |
| 31 | `lwz_dhw_config` | Warmwasser Einstellungen |
| 40 | `lwz_fan` | Lüftung Ist / Soll |
| 41 | `lwz_fan_config` | Lüftung Einstellungen |
| 50 | `lwz_statistics` | Statistik |
| 80 | `lwz_expert` | Expertenparameter |
| 85 | `lwz_raw` | Expertenwerte und Rohdaten |
| 90 | `lwz_system` | System und Diagnose |
| 91 | `lwz_communication` | Abfrage und Datenqualität |

## Zuordnung

### 10 Status
Programmbetriebsart · Heizbetrieb Sommer oder Winter · Heizungsanforderung · Warmwasseranforderung · Gleichzeitiger Bedarf laut F2 · Verdichter · Verdichter Betriebszweck vorläufig · Abtauen · Abtauzustand · Heizkreispumpe · Warmwasserpumpe · Umschaltventil · Zusatzheizung Stufe 1 · Zusatzheizung Stufe 2 · Zusatzheizung Stufe 3 (nur 2.06-Layout)
**neu:** Verdichter-Sperrzeit (`sDHW.compBlockTime`) · Heizungs-Sperrzeit (`sDHW.heatBlockTime`) · Sperrzeit nach Verdichterstart (`sHC1.blockTimeAfterCompStart`). Diese drei Felder stehen in der Auswahl auf „Später“, weil ihre Einheit nicht belegt ist.

### 11 Fehlermeldungen
F5 Abluft lokal erkannt · F6 Zuluft lokal erkannt · Abluft Zustand · Zuluft Zustand · Abluft Fehleranzahl · Zuluft Fehleranzahl · Abluft letzter Fehlerbeginn · Abluft letztes Fehlerende · Zuluft letzter Fehlerbeginn · Zuluft letztes Fehlerende · Letzte Lüfterfehler-Rücksetzung · Button „Lüfterfehler nach LWZ-Neustart zurücksetzen“ · Signal Hochdruck · Signal Niederdruck · Signal Vereisungsüberwachung · Signal Anode · Fehlerhistorie Rohwerte
**neu:** Störung aktiv und Fehlertext (Bitfeld aus `F6`, das heute nur roh angezeigt wird, über die FHEM-Fehlertabelle F01–F52 dekodiert) · Fehlerhistorie mit Code, Uhrzeit und Datum (Block `D1`, FHEM `sLast10errors`/`D1last206`; neue Abfrage)

### 15 Änderungen schreiben
Schreibfreigabe · Ausstehende Parameteränderungen · Button „Geänderte Parameter in LWZ schreiben“ · Button „Geänderte Parameter verwerfen“ · Schreibstatus

### 20 Heizung Ist / Soll
Außentemperatur · Außentemperatur gefiltert · Vorlauftemperatur · Rücklauftemperatur · Heizungs-Regeltemperatur Ist · Heizungs-Regeltemperatur Soll · Raum-Sollwert aktuell · Innentemperatur sGlobal · Innentemperatur sHC1 (2.14j-Layout) · Heizkreis-Betriebszustand aus sHC1 · Programmzustand Heizung

### 21 Heizung Einstellungen
Heizung Raum-Sollwert Tag · Heizung Raum-Sollwert Nacht *(schreibbar, P01/P02)* · HK1 Heizkurve Gradient · HK1 Heizkurve Fußpunkt · HK1 Raumeinfluss Heizen (P15) *(schreibbar)* · P03 Raum-Sollwert Bereitschaft einstellen · P10 Heizung Manuell Sollwert · P19 Vorlaufanteil HK1 · P31 Maximale Zusatzheizstufen Heizung · P49 Sommerbetrieb Temperatur · P78 Bivalenzpunkt einstellen · P79 Zusatzheizung Wartezeit Heizung · P54–P58 Pumpenzyklen *(alle schreibbar)* · P50 Sommerbetrieb Hysterese · P78 Bivalenzpunkt · P59 Wiederanlauf vor Absenkende · Wochenprogramm Heizkreis 1 · Wochenprogramm Heizprogramm 2

### 22 Heizkurvenprofile
wie bisher, 14 Entitäten, zusätzlich „Profil Raumeinfluss (Entwurf)“, das bisher unter Expert lag

### 30 Warmwasser Ist / Soll
Warmwasser-Isttemperatur · Warmwasser-Sollwert aktuell · Warmwasser-Betriebszustand aus sDHW · Programmzustand Warmwasser · Pasteurisierungsmodus · Stufenwert Zusatzheizung Warmwasser

### 31 Warmwasser Einstellungen
Warmwasser-Sollwert Tag · Warmwasser-Sollwert Nacht *(schreibbar, P04/P05)* · P06 Warmwasser Bereitschaft einstellen · P11 Warmwasser Manuell Sollwert · P32 Warmwasser Hysterese *(schreibbar)* · P33 Zusatzheizung Wartezeit Warmwasser · P34 Warmwasser Zusatzheizung Temperaturgrenze · P35 Legionellenprogramm Intervall · P36 Warmwasser maximale Ladedauer · P84 Warmwasserpuffer Freigabe · Wochenprogramm Warmwasser

### 40 Lüftung Ist / Soll
Aktuelle Lüfterstufe · Lüftung Laufgrund · Programmzustand Lüftung · Relative Drehzahl Zuluft · Relative Drehzahl Abluft · Relative Drehzahl Hauptlüfter · Ist-Drehzahl Zuluftventilator · Ist-Drehzahl Abluftventilator · Zuluft-Drehzahl-Sollwert · Abluft-Drehzahl-Sollwert

### 41 Lüftung Einstellungen
Lüfterstufe Tag · Lüfterstufe Nacht *(schreibbar, P07/P08)* · P09 Lüfterstufe Bereitschaft einstellen · P12 Lüfterstufe Manuell · P37–P42 Zuluft/Abluft Stufe 1–3 einstellen *(schreibbar)* · P43–P46 Lüftung Stufe 0–3 Zeitvorgabe · P48 Hauptlüfter Vorgabe · Wochenprogramm Lüftung 1 · Wochenprogramm Lüftung 2

### 50 Statistik
Alle vier Zähler sind wie bisher standardmäßig ausgeblendet; die Gruppe erscheint im Geräteweb erst über „Show All“.

Betriebsstunden-Zähler 1 · Betriebsstunden-Zähler 2 · Heizungsstunden · Warmwasserstunden

### 80 Expertenparameter
P16–P18 Heizkurve HK2 · P20 Vorlaufanteil HK2 · P21–P29 Hysteresen · P30 Heizungsregelung Integralanteil · P47 Verdichter Wiederanlaufverzögerung · P70–P74 Trockenheizen · P75 Passive Kühlung Vorgabe · P77 Außentemperatur Filterzeit · P80–P82 Solar · P84 Solar Warmwassertemperatur

### 85 Expertenwerte und Rohdaten
Heißgastemperatur · Verdampfertemperatur · Verflüssigertemperatur · Heat-Pipe-Ventil · Mischer fährt auf/zu (Statusbit) · Ofen- und Kamin-Signal · Heizungs-Integral · HK1 Integralschalter · Nummer der Ein-/Ausschalthysterese · HK1 Zusatzheizungsstufe · HK1 Heizstufe (2.14j-Layout) · Heizungsanforderung Rohcode · Warmwasseranforderung Rohcode · Betriebsanforderung F2 Rohcode · Betriebsanforderung F2 Vergleichscode · Abtauen F2 Rohcode · Abtauen Abgleich Betriebsanforderung · Zuluft/Abluft Speed200-Kalibrierkennwert

### 90 System und Diagnose
Projektversion · ESPHome-Version · Abgefragte Firmware · Button „Firmware jetzt abfragen“ · Firmwareprofil · Gerätemodell · HK1 Decoderlayout · Lüfterdiagnose Drehzahlquelle · ESP32 Laufzeit · Uptime · ESP32 Uhrzeit · Uhr Winterzeit Sommerzeit · Uhr-Buttons (Stunde ±1, unklare Uhrzeit bestätigen) · Geräteuhr Wochentag/Stunde/Minute/Sekunde/Jahr/Monat/Tag · Diagnose Speicherstatus · ESP32 Neustart bestätigen (30s) · Button „ESP32 neu starten“ · Button „RS232 neu initialisieren“
**neu:** WLAN-Signal (`wifi_signal`) · IP-Adresse, SSID, MAC (`wifi_info`)

### 91 Abfrage und Datenqualität
Statusabfrage Standardintervall · Statusabfrage Schnellintervall · Parameter-Abfrageintervall · Beschleunigte Statusabfrage · Schnellabfrage bei Verdichterbetrieb/Heizbetrieb/Warmwasserbereitung · Aktives Status-Abfrageintervall · Status-Abfrageintervall Grund · Buttons „Messwerte/Parameter/Heizungsparameter jetzt aktualisieren“ · Manuelle Aktualisierung · Kommunikation OK · Kommunikationszustand · Letzter Kommunikationsfehler · Erfolgreiche Abfragen · Fehlgeschlagene Abfragen · Timeouts · Retries · Letzter Erfolg seit Boot · Button „Kommunikationszähler zurücksetzen“ · Datenqualität je Statusblock · alle „Datenblock … frisch“ (14) · HK1 aktualisiert seit Boot · Programmierte Parameter Datenstatus · Programmierte Parameter gültig · Profil Datenstatus · Abtauzustand gültig · Abtauen Datenstatus · Verdichter Betriebszweck Datenstatus · Verdichter Betriebszweck gültig · Abluft/Zuluft aktuelle Datenbewertung · Lüfterstufe Datenbasis

## Nicht verfügbar auf LWZ 303 mit Firmware 2.x

- **Fortluft- und Außenlufttemperatur:** Die 2.x-Statusblöcke liefern keine Lufttemperaturen. „Außenluft“ ist die Außentemperatur, die unter Heizung Ist / Soll steht.
- **Wärmemengen und Energie:** Block `09` liefert nur Betriebsstunden. Wärmemengen gibt es erst in neueren Protokollgenerationen.
- **Kühlungsstunden:** Die LWZ 303 hat keine Kühlfunktion (Nutzerfestlegung vom 13.11.2026).
