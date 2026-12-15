# Roadmap – LWZ303 to ESP32

Festlegung 08.11.2026 umgesetzt: F2ctrl-Heizungs-/Warmwasseranforderung als Basis; SOL-Mapping einschließlich Decoder 2.16, andere Stufenquellen Expert. [Mapping](docs/MAPPING-STUFEN.md).

**Decoder FW 2.16 vorbereitet:** eigenes Profil auf 2.06-Basis; sHC1-Innentemperatur und vier sFan-Ist-/Soll-Drehzahlen vorläufig nicht verfügbar. Relative sGlobal-Istwerte bleiben F5/F6-Quelle. [Details und Verifikation](docs/DECODER-FW2.16.md).

Stand: **25.11.2026**. Geräte-Firmware laut Nutzer: **2.16**. Die Einstellungen **2.06 / 2.14 / 2.14j** bezeichnen getrennte FHEM-Decoderlayouts.

**Praxisstand 13.11.2026:** Laut Nutzer sind die bisherigen Funktionen soweit getestet; das System läuft. Ältere Hinweise auf offene Geräteprüfungen unten dokumentieren den damaligen Prüfstand und sind keine neue pauschale Testsperre. Die Rückmeldung bestätigt keine Einzelprüfung aller Modelle und Sonderfälle.

**Aktueller Stand:** v0.11.2 entfernt die Sekundenzähler aus drei Diagnosetexten, damit der HA-Recorder nicht mehr sekündlich schreibt. v0.11.1 begrenzt die Luftmengen P37–P42 auf höchstens 230 m³/h. v0.11.0 gliedert das Geräteweb in 15 Themenbereiche, zeigt Erklärtexte unter den Parametern und ergänzt WLAN-Sensoren. v0.10.1 macht P78 Bivalenzpunkt einstellbar. v0.10.0 merkt Parameteränderungen vor und schreibt sie per Button gesammelt (nur geänderte Felder, ein SET je Block). v0.9.0 ordnet die Abfragen in drei Klassen: Betriebsdaten im langsamen oder schnellen Intervall ohne 10-Sekunden-Grenze, Parameter im einstellbaren Intervall (Startwert 60 Minuten) und die LWZ-Uhr alle 5 Minuten. Buttons lesen Parameter oder Messwerte bei Bedarf sofort. v0.8.2 berücksichtigt P59 „Wiederanlauf vor Absenkende“ in der Lüfterdiagnose, v0.8.1 zeigt das zweite Heizzeitfenster (HP2). Das Auslesen der Wochenprogramme hat der Nutzer am 24.11.2026 bestätigt, die programmierten Parameter kommen aus v0.7.0. Offene Punkte sind unter [Offene Punkte](#offene-punkte-ohne-versionszuordnung) gesammelt. Die Abtau-Integration aus 0.6.2 ist vom Nutzer am 16.11.2026 als funktionierend bestätigt. [Prüfstand v0.9.0](docs/VALIDATION-v0.9.md), [Wochenprogramme](docs/VALIDATION-v0.8.md), [Parameterkatalog](docs/PARAMETER-v0.7.md)

Die Bearbeitung der Wochenprogramme und die HA-Auswertungen bleiben geplant.

**Verbindliche Bestandssicherung 15.11.2026:** Bestehende ESPHome-Entitätsbezeichnungen nicht mehr verändern. Namen, explizite IDs, Konfigurationsschlüssel sowie die für Home Assistant maßgebliche Geräte- und Entitätsidentität erhalten, damit vorhandene Dashboards, Automationen und Historien weiter zugeordnet bleiben. Bestehende Entitäten wiederverwenden; neue Parameter nur ergänzen. Auch die Einführung des Bereichs „Programmierte Parameter“ darf keine Umbenennung oder Neuanlage bereits vorhandener Entitäten auslösen. **Genehmigte Ausnahme 26.11.2026:** „Heizkurven-Abfrageintervall HK1“ → „Parameter-Abfrageintervall“ (v0.9.1), „HK1 jetzt aktualisieren“ → „Heizungsparameter jetzt aktualisieren“ (v0.9.2).

## Vorgemerkte Konfigurationspflege

- **13.11.2026 - Anzeige bei Kommunikationsproblemen:** Letzte gültige Mess-, Status- und gelesene Einstellwerte bei ausbleibenden LWZ-Antworten weiter anzeigen. Zeitweilige Kommunikationsprobleme und Datenalter dürfen vorhandene Anzeigen nicht auf unbekannt/nicht verfügbar setzen. Kommunikationsstatus, letzte erfolgreiche Aktualisierung und Datenqualität getrennt ausweisen. Noch nie gelesene oder im gewählten Decoder nicht unterstützte Werte bleiben unbekannt. In v0.6.0 lokal umgesetzt; neue Geräteprüfung offen.
- **Interne Gültigkeit beibehalten:** Behaltene Anzeigewerte sind keine frischen Beobachtungen. F5/F6, Plausibilitätsprüfungen, Schreibfreigabeprüfungen und Rücklesebestätigungen weiterhin nur auf frische gültige Daten stützen. HA-Auswertungen müssen Datenlücken anhand des separaten Gültigkeitsstatus erkennen; weder Starts noch Laufzeit aus gehaltenen Zuständen ableiten. Ein Ausfall der ESPHome-Verbindung zu HA ist von einer Störung der seriellen LWZ-Kommunikation zu unterscheiden.

- **09.11.2026 vorgemerkt, in v0.6.0 umgesetzt:** Profil-Editorstatus in beiden YAMLs zu **`Gespeichertes Profil und Editorstatus`** umbenannt. Entitätsnamen beider Konfigurationen auf Schrägstriche geprüft; keine weiteren gefunden.

## Versionsübersicht

| Version | Umgesetzter bzw. verbleibender Umfang | Status |
|---|---|---|
| 0.1 | Serielle Basiskommunikation, 9600 8N1, Pegelwandler, RX5/TX6 im bestätigten Aufbau, Decoderprofile, Retry-/Nonblocking-Logik | Basiskommunikation vom Anwender als funktionierend bestätigt |
| 0.2 | Basiswerte, Kommunikationsdiagnose, P13/P14 lesend, dynamische Abfrageintervalle, lokale Webbedienung und Serviceaktionen | Software umgesetzt; in v0.3 weitergeführt. Neue Hardwarefunktionen nicht vollständig geprüft |
| **0.3** | **Freigegebene Parameterauswahl aus sieben Statusblöcken, Parameterblock 17, eindeutige Hauptquellen, optionale Entitäten, Speed200-Analysewerte, P01/P02/P04/P05 schreiben und Uhr manuell ±1h mit Rücklesen** | **Software umgesetzt und synthetisch getestet; ESP32-Build und Geräteprüfung offen** |
| **0.4** | **Wohnraumlüftung:** feste Tag-/Nachtstufen dauerhaft ändern; aktuelle Stufe aus LWZ-Zustand ermitteln. F5/F6 in ESPHome bei Stufe > 0 und 120 Sekunden Istdrehzahl null erkennen und gespeichert halten; Rücksetzung nach bestätigtem LWZ-Neustart bzw. über HA-Automation, dauerhafte Fehlerhistorie und Meldung bei jedem neuen Fehler. **Zusätzlich Geräteauswahl i / SOL, sControl.hcStage / dhwStage für FW 2.16, Zeitumstellungs-Auswahl und einheitliche Entitätsnamen** | Software lokal umgesetzt; Hardwareprüfung und Veröffentlichung offen. Lüftungszeitprogramme bearbeiten und zeitlich begrenzte Übersteuerung gehören nicht zum v0.4-Umfang. Ausgewählte Lüftungswerte einschließlich Speed200 bereits in v0.3 enthalten |
| 0.5 | Heizkurven-Gradient und Fußpunkt schreiben; benannte Heizkurvenprogramme für Übergangszeit, Winter und eigene Profile als Kombination aus P13/P14/P15 in ESPHome speichern und manuell anwenden | Software lokal umgesetzt; fester bewährter Standard plus fünf bearbeitbare Speicherplätze, Erkennung und gemeinsame Rückleseprüfung. Physische Geräteprüfung und Veröffentlichung offen |
| **0.6.1** | **FHEM-Betriebsstunden ohne Kühlung, Anzeige letzter gültiger Werte, getrennte blockweise Datenfrische und vorläufiger Verdichter-Betriebszweck** | Lokal umgesetzt; neue Geräteprüfung und Veröffentlichung offen. Weitere unbelegte Zähler und noch zu definierende Plausibilitätsgrenzen bleiben für spätere 0.6.x |
| **0.6.2** | **Verdampfer-Abtauzustand aus F2: Rohbyte, eigene Zustandsanzeige und Datenfrische; Abgleich mit Betriebsanforderung** | Umgesetzt; Abtau-Integration am 16.11.2026 vom Nutzer am Gerät als funktionierend bestätigt. Veröffentlichung offen |
| **0.7.0** | Programmierte Parameter: 70 belegte P-Felder lesen; P1–P15, P19, P31, P32, P37–P42, P49, P54–P58 und P79 einstellbar; bestehende Entitäten erhalten | Lokal umgesetzt; P86 weiterhin offen (kein belegter 2.x-Zugriff). Neue Geräteprüfung und Veröffentlichung offen |
| **0.8.0** | Wochenprogramme für Heizung, Warmwasser und Lüftung auslesen und in Home Assistant sowie im Webinterface anzeigen. Heizkreis 2 optional. | Lokal umgesetzt. Auslesen der angezeigten Programme am 24.11.2026 vom Nutzer am Gerät bestätigt. [Wochenprogramme und Prüfstand](docs/VALIDATION-v0.8.md) |
| **0.8.1** | Zweites Heizzeitfenster (HP2) aus Block `0B` als „Wochenprogramm Heizprogramm 2“ standardmäßig anzeigen. | Lokal umgesetzt. Abgleich mit getrennt eingestellten HP1-/HP2-Zeiten am Gerät steht aus. |
| **0.8.2** | Lüfterdiagnose berücksichtigt P59 „Wiederanlauf vor Absenkende“ (ProgStateFAN 4/5): kein F5/F6, eigene Zustandsanzeige und neuer Textsensor „Lueftung Laufgrund“. | Lokal umgesetzt, Host-Tests und ESP32-C3-Build erfolgreich. Gerätebeobachtung der P59-Phase steht aus. |
| **0.9.0** | Abfrageplanung in drei Klassen: Betriebsdaten langsam/schnell ohne 10-s-Deckel, Parameter (Standard 60 min), Uhr alle 5 min. Lüfterdiagnose folgt dem Intervall. Älteste Fälligkeit zuerst. Buttons „Parameter/Messwerte jetzt aktualisieren“. | Lokal umgesetzt, Hosttests und ESP32-C3-Build erfolgreich. Gerätebeobachtung steht aus. |
| **0.9.1** | Einstellung „Heizkurven-Abfrageintervall HK1“ heißt „Parameter-Abfrageintervall“ (genehmigte Ausnahme von der Bestandssicherung). | Lokal umgesetzt. |
| **0.9.2** | Button „HK1 jetzt aktualisieren“ heißt „Heizungsparameter jetzt aktualisieren“ und liest nur Block `05` (genehmigte Ausnahme von der Bestandssicherung). | Lokal umgesetzt. |
| **0.10.0** | Parameteränderungen vormerken und mit Button „Geänderte Parameter in LWZ schreiben“ gesammelt übertragen; nur geänderte Felder, ein SET je Block mit frischem Lesen und Rücklesen. | Umgesetzt und veröffentlicht. Schreiben am 07.12.2026 vom Nutzer am Gerät als funktionierend bestätigt. |
| **0.10.1** | P78 Bivalenzpunkt einstellbar (neues Einstellfeld, vorzeichenbehaftet −10 bis 20 °C, gesammeltes Schreiben). | Lokal umgesetzt; Gerätetest offen. |
| **0.11.0** | Geräteweb nach Themen gegliedert (15 Gruppen, jede Entität zugeordnet), graue Erklärzeile und Tooltip je Parameter aus `web/entity-help.json`, WLAN-Signal/IP/SSID/MAC. HA unverändert. [Webgruppen](docs/WEBGRUPPEN-ENTWURF.md) | Lokal umgesetzt; am Gerät noch nicht geprüft. |
| **0.11.1** | P37–P42 (Zu-/Abluft Stufe 1–3): Obergrenze der Eingabe von 250 auf **230 m³/h** gesenkt (Fachmann-Parameterliste S. 20, LWZ 303 i/SOL). Untergrenze bleibt 60, weil die Anlage 75 m³/h hält und unter der Herstellerangabe 80 liegt. Die Grenze steht im Katalog `parameters.json` und in `parameters.h` (Ausnahme in `research/prepare_v070.py` festgehalten) und gilt damit für die Einstellfelder und die Prüfung in `stage_parameter`. Einschränkung: Die Modellauswahl trennt 303 SOL und 403 SOL nicht, 403 SOL (Hersteller bis 280) kann über 230 nicht mehr setzen. [Abgleich](docs/FACHMANN-PARAMETERLISTE.md) | Lokal umgesetzt 09.12.2026; Gerätetest offen. |
| **0.11.2** | Recorder-Last: „Datenqualitaet je Statusblock“ (`data_quality`), „Luefterstufe Datenbasis“ (`fan_stage_diagnostics`) und „Profil Datenstatus“ (`profile_data_status`) ohne Alter in Sekunden. Der Zähler änderte den Text jede Sekunde, HA speicherte je Sensor 1,2–1,8 Mio. Zeilen. `data_quality` wird nur bei Änderung gesendet. Entitäten unverändert. | Lokal umgesetzt 10.12.2026; Gerätetest offen. |
| **0.12.0** | P47 Verdichter-Wiederanlaufverzögerung (Block `03`, 0–20 min) einstellbar, neues Feld „P47 Verdichter Wiederanlaufverzoegerung einstellen“, gesammeltes Schreiben wie P78; Bereiche und Einheiten der nur lesbaren Felder P17, P30, P59, P70–P75, P81–P84 aus der Fachmann-Liste im Katalog; Erklärtexte im Geräteweb für alle 265 Entitäten. 33 einstellbare Parameter. | Lokal umgesetzt 14.12.2026; Python-Tests, Konfigurationsprüfung und ESP32-C3-Build (siehe Übergabe). C++-Hosttests nur in CI (lokal kein Compiler). Gerätetest offen: P47 auf 20 setzen, Rücklesen am Display prüfen. |
| **0.12.1** | CI-Korrektur: Referenz-Hash im Katalog zeilenenden-unabhängig (`test_parameters`). Keine Funktionsänderung. | Lokal umgesetzt 14.12.2026; Python-Tests grün. |
| **0.12.2** | P34 einstellbar (Block `07`, Offset 2, vorzeichenbehaftet, −10 bis 10 °C), Feld „P34 Warmwasser Zusatzheizung Temperaturgrenze einstellen“; 34 einstellbare Parameter. | Lokal umgesetzt 14.12.2026. Gerätetest offen: P34 auf −10 setzen und zurücklesen. |
| **0.14.0** | Fehlerpfad beim gesammelten Schreiben (Lesefehler hält Vormerkung, Anzeige bleibt konsistent), „Letzter Erfolg seit Boot“ im Minutentakt, FD-Abfrage mit Wiederholung, Vorzeichen bei Ein-Byte-Feldern, `request_parameter` und `PACKAGE-SHA256.json` entfernt. Keine neuen Entitäten. | Lokal umgesetzt 15.12.2026; C++-Hosttests, Python-Tests, Konfigurationsprüfung und Build grün. Gerätetest offen: RS232 beim Schreiben trennen, Anzeige und Status prüfen; Start ohne LWZ, FD-Wiederholung beobachten. |
| **0.xx** | Wochenprogramme in Home Assistant bearbeiten, validieren, dauerhaft in die LWZ schreiben und zurücklesen. | Geplant. |

## Offene Punkte (ohne Versionszuordnung)

Stand 25.11.2026. Die Punkte sind gesammelt, aber bewusst noch keiner Version zugeordnet. Reihenfolge ohne Priorität.

**Am Gerät prüfen**

- **Heizprogramm 2 (HP2):** HP1 und HP2 mit unterschiedlichen Zeiten und Wochentagen einstellen und prüfen, dass beide Anzeigen getrennt richtig folgen.
- **Programmende 24:00:** Die Herstelleranleitung nennt 24:00. Klären, wie die LWZ diesen Wert überträgt. Der Lesedecoder zeigt ihn derzeit als unbekannt.
- **Parameter-Schreibwege:** Die in v0.7.0 ergänzten Schreibwege (P1–P15, P19, P31, P32, P37–P42, P49, P54–P58, P79) gezielt mit Rücklesen testen. Tatsächlich zulässige Gerätebereiche verifizieren; die UI-Grenzen sind Vorschläge.
- **Heizkurvenprofile:** Anwenden der Profile (P13/P14/P15) mit gemeinsamer Rückleseprüfung physisch prüfen.
- **Lüfterdiagnose:** F5/F6 im realen Fehlerfall und die Priorität der F6-Übersteuerung prüfen.
- **P59-Phase der Lüftung:** Am Gerät beobachten, ob `ProgStateFAN` vor Absenkende 4 oder 5 meldet und der „Lueftung Laufgrund“ passend wechselt. Klären, welche Stufe die LWZ in dieser Phase fährt; erst dann könnte ein Stillstand in der P59-Phase als Fehler bewertet werden.
- **Verdichter-Betriebszweck:** Zuordnung von `heatRequest`/`heatRequest2` und Umschaltverhalten auf FW 2.16 bestätigen.
- **Booster-Zuordnung:** RS232-Boosterbits den Leistungsstufen der FW 2.16 zuordnen. [Booster-Zuordnung](docs/BOOSTER-ZUORDNUNG.md)
- **Speed200 (OUT063/OUT064):** Physikalische Einheit und Bedeutung des Kalibrierpunkts klären.
- **Andere Anlagen:** Aktive Solarfunktion und andere Modelle (z. B. LWZ 303 i) brauchen eigene Geräteprüfungen.

**Decoder und Quellen**

- **FW 2.16:** Ersatzoffsets für die sHC1-Innentemperatur sowie je zwei Ist-/Soll-Drehzahlen aus `E8` fehlen. [Decodergrenzen](docs/DECODER-FW2.16.md)
- **Filtertausch (vorgemerkt 14.12.2026):** Anzeige „Filtertausch“ für die Wartungsanzeige „FILt“ (Handbuch S. 25, zurückgesetzt mit der Reset-Taste am Schaltkasten). Als Text- oder Binärsensor in HA und im Geräteweb. Quelle offen: FHEM kennt `filterBoth`/`filterUp`/`filterDown` nur im Register `0A0176` einer neueren Protokollgeneration; ein 2.x-Block für FW 2.16 ist nicht belegt und müsste am Gerät gesucht werden (Statusbits, solange FILt am Display steht, mit dem Zustand ohne Meldung vergleichen). Zugehörig: Schwelle „Volumenstrom Filterwechsel“ (Block `04`, FHEM `VolumeFlowFilterReplacement`).
- **P89 Warmwasserbereitungsmodus (vorgemerkt 14.12.2026):** Steht laut handschriftlichen Anlagenwerten auf 1 („nur mit Wärmepumpe“). Dann kann die LWZ P04/P05/P06 selbst ändern. Weder lesbar noch im Katalog; Block und Offset sind nicht belegt.
- **P86:** Kein belegter 2.x-Zugriff. `0A05A3` aus einer neueren Protokollgeneration wird ohne Nachweis nicht verwendet.
- **Betriebsdaten:** Belegte Quellen für einen echten Verdichterstartzähler und Zusatzheizungsstunden bestimmen.
- **Plausibilitätsprüfungen:** Geprüfte Sensoren, Grenzen, Änderungsraten und Mindestdauern festlegen.
- **Sperrzeiten (aus dem Webgruppen-Entwurf):** `sDHW.compBlockTime`, `sDHW.heatBlockTime` und `sHC1.blockTimeAfterCompStart` stehen in der Auswahl auf „Später“, weil die Einheit nicht belegt ist. Für die Gruppe „Status“ vorgesehen.
- **Störung im Klartext:** Das Fehler-Bitfeld aus `F6` (heute „Fehlerhistorie Rohwerte“) über die FHEM-Fehlertabelle F01–F52 als „Störung aktiv“ und Fehlertext anzeigen. Die Fehlerhistorie mit Code, Uhrzeit und Datum bräuchte eine neue Abfrage von Block `D1` (FHEM `D1last206`).
- **Nicht verfügbar:** Fortluft- und Außenlufttemperatur sowie Wärmemengen liefert die LWZ 303 mit Firmware 2.x nicht.

**Funktionen**

- **Geräteweb:** Seit v0.12.0 haben alle 265 Entitäten einen Erklärtext; neue Entitäten brauchen einen Eintrag in `web/entity-help.json`. Die Stundenzähler sind wie bisher standardmäßig ausgeblendet; die Gruppe „Statistik“ erscheint deshalb erst über „Show All“.

- **Manuelles Aktualisieren per Button:** in v0.9.0 umgesetzt („Parameter jetzt aktualisieren“, „Messwerte jetzt aktualisieren“, Status „Manuelle Aktualisierung“).
- **Wochenprogramme bearbeiten und schreiben:** Umfang siehe [v0.xx](#v0xx---alle-wochenprogramme-lesen-und-schreiben).
- **HA-Auswertungen:** Verdichterstatistik als eigenständige HA-Version, siehe [HA 0.1.0](#ha-010---verdichterstatistik-und-auswertung).
- **Echo II:** Bleibt eine unabhängige Option.

**Projektpflege**

- **Veröffentlichung:** Git-Tags und Pakete ab 0.6.x sind noch nicht veröffentlicht. Die veraltete `PACKAGE-SHA256.json` wurde mit 0.14.0 entfernt.

## v0.4 – Wohnraumlüftung, Geräteauswahl und sControl (lokal umgesetzt)

- **Anzeige/Datenalter (08.11.):** letzte gültige Lüfterstufe behalten, fehlende/veraltete Daten in eigener Datenbasis markieren; F5/F6 weiterhin nur mit frischen Werten. ESP32-Laufzeit in Tagen und hh:mm:ss ergänzt.

- **Heizkurve vorgezogen (08.11.2026):** P13/P14 als Basis-Slider, P15 als Expert-Slider; frisches Lesen-Ändern-Schreiben-Rücklesen in Block 05. Dokumentierte Versuchswerte für Übergangszeit und Kälte; keine automatische Übernahme. Benannte Profilprogramme bleiben v0.5. [Details](docs/HEIZKURVE-HK1.md).

- **Aktuelle Optional-Auswahl:** Relative Drehzahl Hauptlüfter (OUT032) sowie beide Speed200-Werte (OUT063/OUT064) optional, in HA standardmäßig deaktiviert und im Geräteweb unter Expert. Die relativen Zuluft-/Abluftwerte bleiben für F5/F6 unverändert.

Die bisherigen Vorhaben für Lüftungssteuerung und Lüftungsdiagnose bilden eine gemeinsame Version. Die verbleibenden Punkte sind ohne doppelte Versionsnummern neu geordnet. Am 08.11.2026 wurde die bisherige v0.9 als neue v0.6 vorgezogen; die bisherigen v0.6 bis v0.8 wurden jeweils um eine Version verschoben. Die Leseansicht aller P-Parameter gehört damit zu v0.7.

- **Bedienung:** Nur die festen Lüfterstufen Tag/Nacht (P07/P08) dauerhaft ändern, mit gezieltem Schreiben und Rücklesen. Laut aktuellem Nutzerkenntnisstand ist zeitlich begrenzte Übersteuerung über FHEM nicht möglich; sie wird für v0.4 nicht vorgesehen. Aktuelle Stufe zur Diagnose aus der LWZ ermitteln. Lüftungszeitprogramme gehören zur geplanten v0.xx.
- **Analyse:** Zuluft- und Abluftventilator getrennt bewerten. Die bereits in v0.3 enthaltenen Ist-/Soll-Drehzahlwerte sowie OUT063/OUT064 (Speed200) als Datengrundlage verwenden; Einheit, Kalibrierbedeutung und Decoderzuordnung zunächst am Gerät verifizieren.
- **Zustandsbewertung in ESPHome:** F5 lokal erkennen, wenn die gültige Abluft-Istdrehzahl bei tatsächlich wirksamer Lüfterstufe > 0 ununterbrochen 120 Sekunden null ist; F6 entsprechend für Zuluft. Beide Lüfter unabhängig überwachen. Datenlücken ergeben „Unbekannt“. Die Zwei-Minuten-Regel ersetzt für diese Fehlererkennung die bisher allgemein geplanten Mindestdrehzahlgrenzen. Details und Abnahmefälle: [Lüfterdiagnose v0.4](docs/LUEFTERDIAGNOSE-v0.4.md).
- **Zeitprogramme:** Tag/Nacht und zeitweise Übersteuerungen der Wärmepumpe bei der tatsächlich wirksamen Lüfterstufe berücksichtigen. Aktuellen LWZ-Programmzustand bevorzugen; keine unabhängige HA-Zeitsteuerung zur Fehlerentscheidung. Uhrumstellungen dürfen den monoton gemessenen 120-Sekunden-Zeitraum nicht beeinflussen.
- **Fehlerdiagnose:** Herstellerzuordnung F5 = Abluft, F6 = Zuluft bestätigt. Lokale Fehler bis zur Rücksetzung gespeichert halten, auch bei später positiver Drehzahl oder Stufe 0. Wärmepumpenneustart und dessen Steuerung liegen bei HA; ESPHome stellt dafür eine Rücksetzung seines lokalen Fehlerstatus bereit. Eine eigene Neustarterkennung muss belastbar sein; Kommunikationsausfall allein genügt nicht. Je neuem Fehlereintritt melden; je Lüfter Anzahl, letzten Beginn und letztes Ende über ESP-Neustarts erhalten. Details siehe Diagnosekonzept.
- **Abfrage:** Für Diagnosewerte 10 Sekunden als Ausgangsintervall verwenden. Maximale zulässige Datenalterung im Gerätetest bestimmen; Lücken unterbrechen den Prüfzeitraum und löschen keinen bereits gespeicherten Fehler.
- **Uhrbedienung:** Manuelle Auswahl Winterzeit / Sommerzeit ergänzen. Vom Nutzer bestätigter Ausgangszustand ist Winterzeit/Normalzeit/Standardzeit. Nur ein tatsächlicher Auswahlwechsel korrigiert um +1h bzw. −1h, mit Rückleseprüfung und ohne erneute Verschiebung bei Neustart oder gleicher Auswahl. Separate Stunde-+1/−1-Korrekturknöpfe beibehalten; keine automatische jährliche Umstellung. Details und bestehende Tagesgrenzen-Beschränkung siehe Diagnosekonzept.
- **Prüfung:** Tag-/Nachtstufen, aktuellen Programmzustand und Diagnose gemeinsam gegen Geräteanzeige und Rohtelegramme der tatsächlichen Geräte-Firmware 2.16 testen. Maßgeblich sind immer LWZ-Werte und LWZ-Uhr, auch nach direkter manueller Uhrkorrektur an der Wärmepumpe. Die noch offenen v0.3-Geräteprüfungen bleiben bestehen.
- **Geräteauswahl:** LWZ 303 i / Integral oder LWZ 303 / 403 SOL; zusätzlich „Unbekannt / nur Rohwerte“. Auswahl unabhängig von Geräte-Firmware und Decoderlayout führen. Modellabhängige Darstellung gemäß [Booster-Zuordnung](docs/BOOSTER-ZUORDNUNG.md) vorsehen.
- **Entitätsnamen (aktualisiert 09.11.2026):** Das frühere manuelle Gerätenamenpräfix ist wieder entfernt. Entitäts-Anzeigenamen bleiben kurz; Gerätezuordnung erfolgt über HA. ESPHome-Gerätename, Geräte-Anzeigename und explizite interne IDs bleiben erhalten. Bestehende HA-Registrierung am System prüfen.
- **sControl:** `sControl.hcStage` (Heizungsanforderung) und `sControl.dhwStage` (Warmwasseranforderung) aus F2 für v0.4 integrieren, ausdrücklich auch für Geräte-Firmware **2.16**. Die bestehende F2ctrl-Kommentartabelle als Ausgangspunkt verwenden und den F2type-Verweisfehler der FHEM-Profile 2.14/j berücksichtigen. Rohcodes erhalten, Zuordnung je Modell prüfen und unbekannte Codes kenntlich machen. Keine gemessene Leistung aus einer angeforderten Stufe ableiten.

## v0.5 - Heizkurve und saisonale Heizkurvenprogramme

Festgelegt am 08.11.2026: Profile werden dauerhaft in ESPHome gespeichert. Ausschließlich manuelle Anwendung, keine automatische Umschaltung. Die nachfolgenden Profilfunktionen sind in v0.5 lokal als Software umgesetzt; physische Geräteprüfung offen.

- **Konfiguration vereinfachen:** `enable_v03` und `enable_v04` vollständig entfernen, ohne Ersatz durch einen Aktivierungsschalter. Die Funktionen sind automatisch Bestandteil der Komponente; ihre Abhängigkeiten werden intern behandelt. Bestehende Konfigurationen beim Übergang berücksichtigen. Die separate Schreibfreigabe bleibt erhalten.
- **Einzelwerte bereits vorgezogen:** Gradient **P13**, Fußpunkt **P14** und Raumeinfluss **P15** sind in der lokalen v0.4 als einzelne Slider mit Rückleseprüfung umgesetzt. Alle drei bleiben unabhängig manuell bedienbar, auch direkt an der LWZ.
- **Profilinhalt:** Jedes Heizkurvenprogramm enthält die zusammengehörige Kombination **P13 + P14 + P15**. P15 wird ausdrücklich mitgeführt, damit ein manueller Eingriff dort ebenfalls als Abweichung erkannt wird. Die bisherigen Vorschläge verwenden P15=0; ein bestehender Anlagenwert wird dadurch nicht automatisch geändert.
- **Benannte Profile:** „Übergangszeit“, „Winter“ und eigene Programme anlegen, benennen, bearbeiten und dauerhaft in ESPHome speichern. Eigene Werte in den vereinbarten Sliderbereichen mit Schritt 0,1. Ein fester bewährter Standard (P13=0,3/P14=1,0 K/P15=0), dazu fünf bearbeitbare Plätze: zwei vorbelegte Vorschläge und drei eigene. Entwurf/Speichern/Anwenden getrennt; ein ungespeicherter Entwurf blockiert Wechsel und Anwendung. Die Vorschlagswerte sind keine bereits bestätigten optimalen Anlageneinstellungen.
- **Speicherung und Anwendung:** Profile und Änderungen über ESP-Neustarts erhalten. Speichern/Bearbeiten eines Profils verändert die Wärmepumpe nicht. Nur eine ausdrückliche manuelle Profilanwendung mit Schreibfreigabe schreibt in die LWZ. ESP-Neustart, Wiederverbindung oder erkannte Abweichung dürfen kein Profil erneut anwenden. Ein nativer Mehrprofilspeicher der LWZ-Firmware wird nicht vorausgesetzt.
- **Gezieltes Schreiben:** Block 05 frisch lesen, ausschließlich P13/P14/P15 gemeinsam ändern, andere Parameter erhalten und anschließend alle drei Werte unabhängig zurücklesen. Profil erst nach erfolgreicher Kontrolle als angewendet kennzeichnen; bei Fehler keine automatische Wiederholung oder Rückkehr zu einem früheren Profil.
- **Profilerkennung:** Die tatsächlich zurückgelesenen P13/P14/P15 mit den gespeicherten Profilkombinationen vergleichen, auf dem belegten 0,1-Raster statt über ungenaue Fließkomma-Gleichheit. Passt die Kombination zu einem hinterlegten Profil, dessen Namen als erkanntes Profil anzeigen. Passt sie zu keinem, **„Benutzerdefiniert“** anzeigen. Das gilt sowohl nach Sliderbedienung als auch nach Änderungen direkt an der Wärmepumpe, sobald sie zurückgelesen wurden. Keine automatische Rückstellung oder Änderung gespeicherter Profile.
- **Anzeige:** Gespeichertes/ausgewähltes Profil, zuletzt erfolgreich angewendetes Profil und aktuell anhand der Anlagenwerte erkanntes Profil getrennt führen. Ein angewendetes Profil ist bei manueller Abweichung nicht weiter als aktuell aktiv auszugeben. Fehlende oder veraltete Lesedaten gesondert als unbekannt/veraltet markieren; sie beweisen keine benutzerdefinierte Kombination. Eine letzte bestätigte Zuordnung darf erkennbar als letzte Zuordnung erhalten bleiben.
- **Abgrenzung:** Keine automatische Umschaltung nach Außentemperatur, Datum, Uhrzeit oder Jahreszeit. „Winter“ bezeichnet ein Heizkurvenprofil, nicht die Uhrumstellung ±1h aus v0.3.

## v0.6 – Betriebsdaten und Überwachung

**Festlegung 13.11.2026 - Betriebsstunden:** Kühlungsstunden (`coolingHours`) bei der LWZ303 nicht anzeigen und nicht für spätere Versionen einplanen; laut Nutzer ist diese Funktion an der LWZ303 nicht verfügbar. In beiden Hauptkonfigurationen ist die Entität bereits nicht enthalten. Die allgemeine FHEM-Decoderreferenz bleibt unverändert.

**Verbindliche Zählerdefinition gemäß FHEM:** Für die 2.x-Decoder das Layout `sHistory` / `09his206` verwenden. Alle vier Werte als vorzeichenlose 16-Bit-Zahlen (Big Endian) ohne Skalierung in ganzen Stunden anzeigen. Die Definition ist damit festgelegt; zusätzliche Aggregatzuordnungen sind dafür nicht erforderlich.

| FHEM-Feld | ESPHome-Schlüssel | Anzeige | Nutzdatenbytes |
|---|---|---|---|
| `operatingHours1` | `operating_hours_1` | Betriebsstunden-Zähler 1 | 0–1 |
| `operatingHours2` | `operating_hours_2` | Betriebsstunden-Zähler 2 | 2–3 |
| `heatingHours` | `heating_hours` | Heizungsstunden | 4–5 |
| `DHWhours` | `dhw_hours` | Warmwasserstunden | 6–7 |

Quelle: [FHEM-Referenz, 09his206](docs/references/fhem/00_THZ.pm). Zähler 1/2 wie in FHEM neutral benennen; keine Umdeutung zu Verdichterstarts oder Heizstabstunden. `coolingHours` bleibt ausgeschlossen. Das abweichende Layout `09his` anderer Firmwarefamilien wird nicht auf diese Zähler übertragen.

**Festlegung 10.11.2026 – Temperaturmesspunkte:** Die beobachteten Unterschiede zwischen ECHOII und internen WP-Temperaturen werden entsprechend Nutzerfestlegung auf die unterschiedlichen Messpunkte von Vorlauf und Rücklauf zurückgeführt. Die bestehende Decoderzuordnung bleibt erhalten. Eine zeitweise negative WP-Spreizung allein wird nicht als Fehler bewertet und löst weder eine automatische Vertauschung noch eine Korrektur aus.

Am 08.11.2026 von der bisherigen v0.9 vorgezogen. Der belegte und festgelegte Umfang ist lokal als v0.6.0 umgesetzt; siehe [Bedienung und Grenzen](docs/BETRIEBSDATEN-v0.6.md). Zusätzliche Quellen und nicht definierte Grenzwertprüfungen bleiben für spätere 0.6.x offen.

**Abgrenzung 13.11.2026:** Die Verdichterstatistik mit Kalenderzählern, Trends, Bewertung, Dashboard und Benachrichtigungen gehört zur eigenständigen HA-Version 0.1.0 und nicht zur ESPHome-v0.6. Hier verbleiben die Bereitstellung belegter Gerätewerte und die gerätenahe Plausibilitätsüberwachung.

- Zusätzliche Verdichterstarts und -laufzeiten sowie Zusatzheizungsstunden erfassen, soweit die betreffenden Quellen und Bedeutungen belegt sind. Vorhandene sHistory-Zähler wiederverwenden; unterschiedliche Zähler nicht ohne Nachweis gleichsetzen.
- Sensorwerte auf Plausibilität prüfen und erkannte Auffälligkeiten mit Zeitpunkten sichtbar machen. Fehlende, veraltete und tatsächlich auffällige Werte unterscheiden.
- Keine unbelegten Verdichterstarts aus Kommunikationsunterbrechungen, Abfrageausfällen oder unbekannten Zuständen ableiten. Bereits umgesetzte Datenalterung und F5/F6-Diagnose berücksichtigen.
- Konkrete zusätzliche Datenfelder und Bewertungsgrenzen vor der Umsetzung quellenbasiert festlegen.

### Folgeumfang für spätere v0.6.x

- **Anforderung 15.11.2026 - Verdampfer-Abtauzustand aus F2:** Zusätzlich zur bisherigen vorläufigen Ableitung aus `heatRequest = 6` das FHEM-Feld `F2ctrl.defrostEvaporator` auswerten. Rohbyte anzeigen und einen eigenen Zustand „Verdampfer taut ab“ mit separater Datenfrische/Gültigkeit bereitstellen. Laut FHEM-Kommentar bedeutet `0x10` aus und `0x30` Verdampfer-Abtauen; andere Codes als unbekannt behandeln. Das Feld ist in FHEM als Rohbyte definiert, daher nicht ungeprüft als einzelnes Bit interpretieren. Mit `heatRequest`/`heatRequest2` vergleichen; widersprüchliche Angaben getrennt kenntlich machen. Abtauzustand nicht allein von einem eingeschalteten Verdichter abhängig machen. Bei Kommunikationslücken letzte gültige Anzeige erhalten und Gültigkeit zurücknehmen. Rohwerte und Zustandswechsel während eines tatsächlichen Abtauvorgangs an FW 2.16 prüfen. Das separate `sDisplay.defrost`-Bit neuerer Firmwareprofile nicht auf 2.x übertragen. Grundlage: [FHEM-F2-Referenz](docs/references/fhem/00_THZ.pm), Definition `F2ctrl`. Ziel: **Release 0.6.2**. Status: umgesetzt; Abtau-Integration am 16.11.2026 vom Nutzer am Gerät als funktionierend bestätigt. Veröffentlichung offen. Statistik und Auswertung von Abtauvorgängen bleiben dem eigenständigen HA-Umfang zugeordnet.

- **Zusätzliche Quellen:** Belegte Quellen für einen echten Verdichterstartzähler und Zusatzheizungsstunden bestimmen; nicht verfügbare Werte aus dem Umfang streichen, keine Ersatzwerte erfinden.
- **Verdichter-Betriebszweck (in 0.6.0 vorläufig umgesetzt; Gerätebestätigung offen):** Zusätzlich zum Verdichter-Ein/Aus-Status den aktuellen Zweck Heizung, Warmwasser, Abtauen oder nicht eindeutig zuordenbar bereitstellen. FHEM `F2ctrl.heatRequest` nennt 0=Warmwasser, 2=Heizung, 5=aus und 6=Verdampfer-Abtauen; `heatRequest2` ist laut Kommentar gleichartig. Beide Rohcodes werden in v0.6.0 veröffentlicht; frische Quellen und übereinstimmende Codes sind für eine Zuordnung erforderlich. Zuordnung und Umschaltverhalten auf FW 2.16 vor Verwendung prüfen. F2-Anforderungsstufen und Pumpenstatus ergänzend betrachten, jedoch nicht als Nachweis gleichzeitiger Wärmelieferung verwenden. Bei gleichzeitigem Heizungs-/Warmwasserbedarf dies getrennt als Anforderung ausweisen; Betriebszweck „beides“ nur nach belastbarem Nachweis vorsehen. Aus Anforderung allein keinen laufenden Verdichter ableiten. Startzählung und Laufzeitauswertung nach Zweck gehören zu HA 0.1.0; ein Zweckwechsel bei durchlaufendem Verdichter ist kein zusätzlicher Start.
- **Prüfumfang:** Festlegen, welche Sensoren auf Wertebereich, Sprünge, auffällig konstante Werte und welche Statuskombinationen auf Widersprüche geprüft werden. Zählerrücksetzung und Überlauf gesondert berücksichtigen.
- **Grenzen und Zeiten:** Zulässige Bereiche, Änderungsraten, Mindestdauer, Rückkehr zum Normalzustand und betriebsabhängige Ausnahmen pro Prüfung festlegen. Negative WP-Spreizung allein bleibt ausdrücklich ausgenommen.
- **Datenqualität und Anzeige:** Letzte gültige Werte bei LWZ-Kommunikationsproblemen erhalten. In v0.6.0 sind Alter/Gültigkeit je Block umgesetzt. Zusätzliche Plausibilitätsereignisse einschließlich Zeitpunkt noch konkretisieren; HA kann gehaltene Zustände anhand der neuen Frische-Binärsensoren unterscheiden.
- **Abfrage und Abnahme:** Abfrageintervalle, Umgang mit Datenlücken und konkrete Geräteprüfungen festlegen. Bestehende F5/F6-Diagnose sowie geprüfte Schreibwege müssen erhalten bleiben.

**Ausgaben:** 0.6.0 als Quellpaket erstellt; 0.6.1 ergänzt ausschließlich die lokal eingebettete Webserver-Hilfe und Versionsangaben. Das Paket 0.6.0 bleibt unverändert erhalten. [Prüfbericht 0.6.1](docs/VALIDATION-v0.6.1.md).

**Ausnahme auf Nutzerwunsch:** Die Korrektur des GitHub-Ressourcenpfads bleibt bei 0.6.1 ohne Versionserhöhung. Das vorherige ZIP wird im Revisionsverzeichnis erhalten; Nachbesserung und neue Prüfsumme sind dokumentiert.

### Versionsführung ab v0.6

**Festlegung 13.11.2026:** Die erste fertige Ausgabe erhält **0.6.0**. Nachfolgende Änderungen werden als **0.6.1, 0.6.2 usw.** getrennt nachvollziehbar geführt; eine bereits ausgelieferte Version wird nicht unter gleicher Nummer verändert.

- Für jede Unterversion einen eigenen Eintrag in CHANGELOG.md mit Datum, Änderungen, Korrekturen, Prüfstand und verbleibenden Einschränkungen führen.
- Versionsnummern in ESPHome-Projektangaben, Komponenten-Startmeldung, Paketnamen und zugehöriger Dokumentation übereinstimmend aktualisieren.
- Bei Veröffentlichung jeder Unterversion einen eigenen Git-Tag und ein eindeutig zugeordnetes Paket bereitstellen; ältere Ausgaben erhalten. Quellstand und zugehörige Tests über den Commit nachvollziehbar machen.
- Noch nicht ausgelieferte Änderungen bis zur Fertigstellung als unveröffentlicht kennzeichnen. Die Planung allein erzeugt keine fertige 0.6.0 und keine Veröffentlichung.
- HA 0.1.x wird unabhängig von ESPHome 0.6.x versioniert.

## v0.7 – Programmierte Parameter

**Umsetzungsstand 16.11.2026:** v0.7.0 lokal erstellt. 31 der 32 unten angeforderten Einstellungen sind implementiert; P86 bleibt als einziger angeforderter Parameter offen. Keine Übernahme des neueren Registers `0A05A3` ohne Nachweis für FW 2.16. 70 belegte P-Felder lesend berücksichtigt, neue Datenfrischeanzeige und eigener Webbereich ergänzt. Bestehende Namen, IDs, Domänen und Geräteidentität durch Kompatibilitätsprüfung geschützt. Neue Schreibzugriffe noch am Gerät prüfen. [Details](docs/PARAMETER-v0.7.md).

**Priorisiert am 15.11.2026:** Nächstes Umsetzungsvorhaben vor weiteren funktionalen 0.6.x-Erweiterungen. Bestehende Entitätsbezeichnungen und Identitäten bleiben verbindlich unverändert. Vor Abschluss beide YAML-Konfigurationen mit dem aktuellen Bestand vergleichen: keine bestehenden Namen, IDs oder Konfigurationsschlüssel ändern oder entfernen; vorhandene Parameterquellen und Entitäten wiederverwenden. Die neue Bereichszuordnung ausschließlich ohne Änderung der bestehenden HA-Zuordnung umsetzen.

Nutzerfestlegung vom 07.11.2026: **Alle P-Werte auslesen und in einem eigenen Bereich „Programmierte Parameter“ verfügbar machen.** Der Bereich zeigt gespeicherte Einstellungen getrennt von aktuellen Prozess- und Messwerten.

**Erweiterung 16.11.2026 – einstellbare Parameter:** Für v0.7 zusätzlich manuelles Einstellen und dauerhaftes Schreiben der folgenden 32 Parameter planen:

- P1–P12
- P13–P15
- P19
- P31 und P32
- P37–P42
- P49
- P54–P58
- P79
- P86

Bereits vorhandene Einstellmöglichkeiten unverändert weiterverwenden; keine doppelten Entitäten anlegen und keine bestehenden Entitätsnamen oder IDs ändern. Je Parameter Modell-/Firmwareverfügbarkeit, Register, Datentyp, Skalierung, Einheit, gültigen Wertebereich und Schrittweite anhand der Referenzen prüfen. Nicht unterstützte oder noch unbelegte Schreibwege nicht freigeben; offene Zuordnungen vor der Umsetzung dokumentieren.

Schreiben nur nach ausdrücklicher manueller Bedienung und mit bestehender Schreibfreigabe: betroffenen Block frisch lesen, ausschließlich gewünschte Felder ändern, übrige Inhalte erhalten und unabhängig zurücklesen. Erfolg erst nach bestätigtem Rücklesen anzeigen; bei unklarem Schreibausgang keinen Schreibbefehl blind wiederholen. Neustart oder Wiederverbindung dürfen keine Einstellungen automatisch erneut schreiben. Die Parameterliste ist bis auf P86 als Software in v0.7.0 umgesetzt; die zusätzliche Geräteprüfung steht aus.

- Alle dokumentierten und am gewählten Modell tatsächlich verfügbaren P-Parameter erfassen; Varianten LWZ 303 i / Integral und LWZ 303 / 403 SOL sowie Geräte-Firmware 2.16 berücksichtigen. Keine lückenlose P-Nummernfolge erfinden und keine modellfremden Werte als vorhanden darstellen.
- Parameter mit belegter P-Nummer, verständlichem Namen, Wert, Einheit und Verfügbarkeits-/Verifikationsstatus anzeigen. Unbekannte oder nicht auslesbare Werte kenntlich machen, statt sie mit null zu füllen. Nachweislich nicht vorhandene Parameter wie P25 beim i-Modell ausblenden bzw. als nicht anwendbar dokumentieren.
- Einen eigenen Bedienbereich für die programmierten Parameter vorsehen. Vorhandene Lesequellen wiederverwenden; gleiche Werte nicht durch doppelte Abfragen oder doppelte Entitäten vervielfachen.
- Gespeicherten Sollwert und aktuell wirksamen Sollwert eindeutig unterscheiden. Datenalterung und Aktualisierung der Konfigurationswerte sichtbar berücksichtigen.
- Leseumfang und die oben festgelegten Schreibfunktionen anhand Herstellerunterlagen, FHEM-Decoder und Geräteprüfung vervollständigen. Weitere Parameter gehören zunächst nur zur Leseansicht; bestehende Schreibfunktionen bleiben erhalten.

## v0.xx - Alle Wochenprogramme lesen und schreiben

**Festlegung 13.11.2026:** Wochenprogramme für **Heizung, Warmwasser und Lüftung** in einer gemeinsamen neuen Version bündeln. `0.xx` ist ein Platzhalter; die genaue Versionsnummer und der Umsetzungstermin bleiben offen.

**Umsetzungsstand 25.11.2026:** Das Lesen ist mit v0.8.0 und v0.8.1 vorgezogen: je zwei Zeitfenster für Heizung (HP1/HP2) und Lüftung, eines für Warmwasser. Bearbeiten, Schreiben und Rücklesen sind noch nicht umgesetzt.

- **Lesen:** Alle am gewählten Modell und Decoder belegten Wochenprogramme mit Wochentagen und Zeitfenstern aus der LWZ lesen und anzeigen. Vorhandene Tagesgruppen und mehrere Zeitfenster entsprechend dem tatsächlichen Geräteformat berücksichtigen.
- **Bearbeiten:** Wochenprogramme in Home Assistant bearbeiten; Entwurf und tatsächlich aus der LWZ gelesenen Stand getrennt anzeigen. Änderungen erst durch ausdrückliches manuelles Anwenden übertragen.
- **Schreiben:** Geänderte Wochenprogramme mit Schreibfreigabe dauerhaft in der LWZ speichern. Vorher frisch lesen, nur die gewünschten Programmfelder ändern und andere Inhalte erhalten. Anschließend unabhängig zurücklesen und erst bei Übereinstimmung Erfolg melden; keine blinde Wiederholung bei unklarem Schreibausgang.
- **Validierung:** Zulässige Tage, Anzahl der Zeitfenster, Zeitraster, deaktivierte Zeitfenster, Tageswechsel und Überschneidungsregeln anhand des belegten Geräteformats prüfen. Nicht belegte oder nicht unterstützte Programme kenntlich machen.
- **Abnahme:** Lesen, manuelles Ändern und Rücklesen für alle drei Programmbereiche am Zielgerät prüfen, einschließlich Erhalt anderer Einstellungen, Verbindungsunterbrechungen und dauerhaftem Erhalt der Programme.
- **Einordnung:** Bisherige Planung v0.8 (Lesen), v0.9 (Warmwasser schreiben), v0.10 (Heizung schreiben) sowie das vorgemerkte Lüftungszeitprogramm sind hier zusammengeführt. Die bestehende LWZ-Zeitsteuerung führt die gespeicherten Programme aus.

## Modellabhängige Zuordnung P21 bis P25

Die folgende Stufenzuordnung wurde laut Nutzerangabe vom **07.11.2026** der **„Bedienungsanweisung für den Fachmann“, Seite 20, unten**, entnommen. Sie wurde inzwischen anhand einer [Herstelleranleitung, Ausgabe A 166459-37161-8835, Seiten 70/71](https://www.stiebel-eltron.com/static/ste/docportal/manual/DM0000017729-nsm.pdf), unabhängig bestätigt. Die ältere vom Nutzer herangezogene Ausgabe bleibt nicht identifiziert. Die Zuordnung der RS232-Boosterbits zu den Leistungsstufen der tatsächlichen Firmware 2.16 ist weiterhin offen; siehe [Prüfung für Heizung und Warmwasser](docs/BOOSTER-ZUORDNUNG.md).

| Parameter | LWZ 303 i | LWZ 303 SOL / 403 SOL |
|---|---|---|
| P21 | Stufe 1: Verdichter | Stufe 1: Solar |
| P22 | Stufe 2: elektrische Nacherwärmung 2,6 kW | Stufe 2: Verdichter |
| P23 | Stufe 3: elektrische Nacherwärmung 5,6 kW | Stufe 3: elektrische Nacherwärmung 2,6 kW |
| P24 | Stufe 4: elektrische Nacherwärmung 8,8 kW | Stufe 4: elektrische Nacherwärmung 5,6 kW |
| P25 | Nicht vorhanden laut vom Nutzer herangezogener Fachmann-Anweisung | Stufe 5: elektrische Nacherwärmung 8,8 kW |

**Parameterbedeutung:** Der vorhandene [FHEM-Decoder](https://github.com/mhop/fhem-mirror/blob/0178ba5567d8b203db51215d29406454f1c7d001/fhem/FHEM/00_THZ.pm#L88) bezeichnet P21 bis P25 als `p21Hyst1` bis `p25Hyst5`; die [Parameterdefinitionen](https://github.com/mhop/fhem-mirror/blob/0178ba5567d8b203db51215d29406454f1c7d001/fhem/FHEM/00_THZ.pm#L670) führen die Einheit **K**. Die Leistungsangaben oben beschreiben die zugeordneten Wärmeerzeugerstufen, nicht den einzustellenden Parameterwert. Die modellspezifische Zuordnung und die genannten Leistungen werden durch diese allgemeinen Decoderdefinitionen allein nicht bestätigt.

**Für die weitere Umsetzung:** Gerätemodell getrennt von Firmware und Decoderlayout auswählen. Bei LWZ 303 i P25 ausblenden und keine Schreibmöglichkeit anbieten. P21–P25 nicht pauschal mit den Statusbits `boosterStage1/2/3` gleichsetzen und aus ihnen keine gemessene elektrische Leistung ableiten. Das Lesen der modellabhängig verfügbaren Hystereseparameter gehört zur P-Parameteransicht in v0.7; zusätzliche Schreibfunktionen hierfür sind keiner Version zugeordnet. Die Heizkurvenprofile in v0.5 umfassen Gradient P13, Fußpunkt P14 und Raumeinfluss P15.

## Bereits umgesetzt

### v0.2 – Basis und Kommunikation

- Außen-, Vorlauf-, Rücklauf- und Warmwassertemperatur; Verdichter und Pumpenstatus. „Heizbetrieb“ bzw. „Warmwasserbereitung“ beruhen auf den Pumpenbits und sind keine eigenständigen Nachweise aktiver Wärmeerzeugung.
- HK1-Gradient **P13** und Fußpunkt **P14** lesen; Konfiguration manuell aktualisieren.
- Normalintervall 10 s, dynamisch 5 s und Konfigurationsintervall 60 min als Standard. Intervalle, Dynamik und ODER-Trigger für Verdichter/Heizung/Warmwasser einstellbar.
- Erfolgs-, Fehler-, Timeout- und Retryzähler, Kommunikationsstatus und letzte Aktualisierung; Zähler zurücksetzen und RS232 neu initialisieren.
- Lokales Webinterface, persistente lokale Einstellungen sowie gesonderte Bestätigung vor ESP-Neustart.

### v0.3 – Gewählte Werte und Darstellung

- Die ausgewählten Felder aus **sGlobal (FB), sDHW (F3), sFan (E8), sHC1 (F4), sHistory (09), sProgram (EE) und sTimedate (FC)** lesen. Zusätzlich Einstellungen aus **p01-p12 (17)** und P13/P14 aus **pHeat1 (05)**.
- Alle **Ja- und Optional-Einträge** der angepassten Auswahl integrieren. Nicht gewählte Werte werden in den mitgelieferten Konfigurationen nicht angelegt. Auswahl, Dateihash und die letzte Chatkorrektur sind in [selection.json](components/lwz2/selection.json) dokumentiert.
- Die **47 optionalen Entitäten** sind mit eingebaut, in Home Assistant zunächst deaktiviert und dort ohne Firmwareupdate aktivierbar. Das Geräteweb hat Basis- und Expert-Gruppen; ein eigener Schalter zum Ausblenden der Webgruppe ist nicht umgesetzt.
- **Doppelte Werte nur einmal veröffentlichen:** gemeinsame Temperaturen und Aktorzustände stammen aus sGlobal. sHC1 überschreibt sie nicht zusätzlich. Unterschiedliche Raumtemperaturquellen und aktive gegenüber gespeicherten Sollwerten bleiben getrennt.
- Globales Decoderprofil und HK1-Layout unabhängig wählen. Standard: Global **2.14j**, HK1 **2.06**. Fehlende layoutabhängige Werte bleiben unbekannt; keine pauschale Freigabe eines Profils für Geräte-Firmware 2.16.
- Datenfrische blockweise intern bewerten. Gemäß Festlegung vom 13.11.2026 bei veralteten Daten den letzten gültigen Anzeigewert behalten und die Datenqualität separat markieren; keine erfundenen Nullwerte. Die Veröffentlichung wurde in v0.6.0 entsprechend angepasst.
- Ausgewählte sFan-Ist- und Soll-Drehzahlwerte optional bereitstellen. Decoderzuordnung und physikalische Plausibilität bleiben zu prüfen.
- **OUT063 / OUT064:** In v0.3 zunächst als Ja integriert; auf neue Nutzerfestlegung in v0.4 **Optional**, in HA standardmäßig deaktiviert und im Web der Expert-Gruppe zugeordnet. `sFan.supplyFanSpeed200` und `sFan.exhaustFanSpeed200` bleiben für die Wohnraumlüftungsanalyse verfügbar. FHEM-Skalierung unsigned 16 Bit Big Endian /10, eine Nachkommastelle. Physikalische Einheit und Bedeutung des Kalibrierpunkts sind noch nicht bestätigt; keine Umdeutung in U/min oder 1/s. Die F5-/F6-Quelle bleibt unverändert.
- Vorhandene sHistory-Zähler unter ihren belegten Feldnamen lesen; ungesicherte Aggregatzuordnungen nicht ergänzen.

### v0.3 – Erste manuelle Schreibfunktionen

- **P01/P02:** Raum-Solltemperaturen Tag und Nacht lesen und manuell ändern.
- **P04/P05:** Warmwasser-Solltemperaturen Tag und Nacht lesen und manuell ändern.
- **Geräteuhr manuell +1h / −1h:** frischen Uhrblock lesen und die absolute Zielstunde schreiben; keine automatische Synchronisation durch SNTP.
- Schreibfreigabe nach jedem Neustart aus. Pro Auftrag vollständigen Block frisch lesen, nur das Zielfeld ändern und anschließend unabhängig zurücklesen. Zielwert und erhaltene Felder prüfen.
- Bei unklarer Schreibantwort keinen SET-Befehl blind wiederholen; zunächst den tatsächlichen Wert zurücklesen. Mehrfachklicks auf Uhraktionen sperren.
- Vorgeschlagene Bediengrenzen: Raum 15–25 °C, Warmwasser 35–55 °C, Raster 0,1 °C. Dies sind keine bestätigten Herstellergrenzen der Geräte-Firmware 2.16.
- **Tageswechsel werden abgelehnt.** Datum, Jahr und Wochentag werden nicht geschrieben; Kalenderunterstützung und automatische Zeitumstellung sind nicht umgesetzt.

## Als Nächstes: v0.3 am Gerät prüfen

- Vollständigen ESP32-C3-Build einschließlich Flash-/RAM-Verbrauch prüfen und die neue Version am konkreten Gerät testen.
- Feldmappings gegen frische Rohtelegramme und Geräteanzeige abgleichen, insbesondere HK1-Raum-Sollwert, zusätzliche Innentemperatur, Zusatzheizungsstufen und die ausgewählten sFan-/Speed200-Werte.
- Vier Sollwert-Schreibwege und beide Uhraktionen mit Rücklesekontrolle am Gerät testen. Tatsächlich erlaubte Gerätebereiche verifizieren; bisherige UI-Grenzen bleiben Vorschläge.
- Home-Assistant-Aktivierung optionaler Entitäten, Webgruppen, Neustartverhalten, Verbindungsunterbrechung und Langzeitbetrieb prüfen.
- In der individuellen `lwz303.yaml` die Secret-Verweise auf dem eigenen ESPHome-Host auflösen; lokal fehlt derzeit `api_encryption_key`. Die übrige Konfiguration wurde mit Prüfplatzhaltern validiert.

Prüfstand und Grenzen: [Softwarevalidierung v0.3](docs/VALIDATION-v0.3.md). Erfolgreiche Softwaretests sind kein abgeschlossener Hardwaretest.

## Eigenständige Home-Assistant-Versionen

Die HA-Verdichterstatistik erhält eine eigene Versionsfolge, unabhängig von den ESPHome-Versionen 0.x. Eine HA-Veröffentlichung erfordert keine gleichzeitige neue ESPHome-Version. Bestehende gültige Entitäten werden als Datenquellen verwendet; zusätzlich benötigte Firmwarewerte werden bei Bedarf separat geplant.

| HA-Version | Inhalt | Status |
|---|---|---|
| **HA 0.1.0** | **Verdichterstatistik: Kalenderzähler, Tagesauswertung, Takt-/Pausenlängen, Trends, einstellbare Bewertung, Dashboard und Benachrichtigungen** | Geplant; noch nicht umgesetzt |

### HA 0.1.0 - Verdichterstatistik und Auswertung

**Umfang HA 0.1.0:** Die Kalenderzähler für Verdichterstarts und Verdichterlaufzeit werden in HA umgesetzt: heute, gestern sowie Wochen-, Monats- und Jahreszähler. ESPHome stellt die belegten LWZ-Grundwerte und den gültigen Verdichterstatus bereit; Kalenderwechsel, Speicherung der Periodenwerte und deren Anzeige gehören zur HA-Lösung. Keine Tages-, Wochen-, Monats- oder Jahreszähler in ESPHome einbauen. Datenlücken und unbekannte Zustände dürfen keine erfundenen Starts oder Laufzeiten erzeugen. Die konkrete HA-Konfiguration ist noch zu erstellen.

**Geplante HA-Auswertungen (13.11.2026):**

- Je Kalendertag Starts, Verdichterlaufzeit und Laufzeitanteil auswerten; vollständige Taktlaufzeiten gesondert mit Mittelwert, Median und kürzestem Takt erfassen. Über Mitternacht laufende Takte korrekt berücksichtigen; Tageslaufzeit geteilt durch Tagesstarts ist dann keine exakte mittlere Taktlänge.
- Änderung und Tendenz anzeigen: Vergleich mit dem Vortag sowie gleitenden 7- und 28-Tage-Referenzen. Laufenden Tag nur bis zur gleichen Uhrzeit vergleichen; absolute und prozentuale Änderung zeigen, bei Referenz null keine Prozentzahl berechnen.
- Bewertungsgrenzen für unauffällig, beobachten und auffällig konfigurierbar planen. Herstellergrenzen nur mit Nachweis für die LWZ303 übernehmen; anlagenbezogene Trends getrennt von technischen Grenzwerten bewerten. Konkrete Zahlen und Mindestdatenbasis bleiben vor der Umsetzung festzulegen.
- HA-Benachrichtigung bei anhaltendem starkem Anstieg der Starts, wiederholt kurzen Takten oder auffällig zunehmender Laufzeit planen. Vergleichbare Außentemperaturen und Betriebsarten berücksichtigen. Mindestabweichung, Beobachtungsdauer, Wiederholsperre und Entwarnung vorsehen; Datenlücken nicht als Anlagenstörung melden. Noch keine Benachrichtigungsautomation erstellt.
- Zusätzlich sinnvoll: Verteilung der Takt- und Pausenlängen, Starts pro beobachteter Stunde, Zusatzheizungsanteil und Trennung Heizen/Warmwasser/Abtauen, jeweils nur mit belastbaren Quellen. Ein Wechsel der Betriebsart bei weiterlaufendem Verdichter zählt nicht als Start.
- Datenabdeckung und Auswertungsbeginn sichtbar machen; unvollständige Tage und durch Lücken abgeschnittene Takte kennzeichnen und nicht ungeprüft bewerten. Änderungen an Heizkurvenprofilen für Vorher-/Nachher-Vergleiche markieren. Energieeffizienz bleibt in der separaten HA-Lösung.

- **Lieferumfang:** Separates HA-Paket mit Sensoren, Helfern und Automationen, dazu Dashboard und Einrichtungsanleitung; eigene Versionskennzeichnung und Änderungsverlauf.
- **Datenquellen und Grenzen:** Vorhandenen Verdichterstatus und belegte Gerätewerte verwenden. Ohne belegten LWZ-Startzähler sind die Starts nur während gültiger HA-Beobachtung erfassbar; HA-Ausfälle und Kommunikationslücken sichtbar kennzeichnen. Keine ESPHome-Erweiterung für lokale Kalenderzähler vorsehen.
- **Abnahme:** Bestätigte Aus-/Ein-Wechsel, Neustarts, Datenlücken, Takte über Mitternacht, Kalenderwechsel, Speicherung, Trendberechnung und Benachrichtigungen prüfen. Entitätszuordnung, Meldeziel und konkrete Bewertungsgrenzen vor der Umsetzung festlegen.

## Übergreifende Anforderungen

- Geräte-Firmware und Decoderlayout getrennt dokumentieren; keine erfundenen Register, P-Nummern, Einheiten oder Grenzwerte.
- Eigene Geräteauswahl **LWZ 303 i / Integral** bzw. **LWZ 303 / 403 SOL**, mit „Unbekannt / nur Rohwerte“ als Rückfall, sowie `sControl.hcStage` und `sControl.dhwStage` sind für **v0.4 einschließlich Geräte-Firmware 2.16** eingeplant. Modellabhängige Sichtbarkeit und P21–P25-Beschriftung; keine automatische Kopplung an ein Decoderprofil und keine ungeprüfte Bit-zu-kW-Zuordnung. Umfang siehe [Booster-Zuordnung](docs/BOOSTER-ZUORDNUNG.md); Software lokal umgesetzt, Hardwareprüfung offen. Damit ist kein zusätzliches Lesen/Schreiben von P21–P25 beauftragt.
- Parameterkatalog und einfache Auswahltabelle bei neuen Erkenntnissen fortführen. Messbeobachtung, Decoderbeleg und Hardwareprüfung getrennt kennzeichnen.
- Eindeutige Entitäten und Hauptquellen; keine zusätzlichen Ausgaben allein aufgrund mehrfacher Datenblöcke.
- Keine automatische Heizungs-/Warmwasserregelung durch die neuen manuellen Schreibfunktionen.
- Wärmepumpenneustart zur Fehlerbehebung wird durch HA gesteuert, nicht selbständig durch ESPHome. ESPHome-Fehlerstatus nach bestätigtem Neustart bzw. ausdrücklicher Rücksetzung aus der HA-Automation zurücksetzen; bestehende Neustart-/Fingerbot-Lösung bleibt bei HA.
- Alle Wochenprogramme für Heizung, Warmwasser und Lüftung gemeinsam in v0.xx bearbeiten und schreiben; das Lesen ist mit v0.8.0/v0.8.1 umgesetzt. Konkrete Versionsnummer noch offen.
- Echo II bleibt eine unabhängige Option für eine spätere Version.
- Energieeffizienz bleibt in der separaten Home-Assistant-Lösung außerhalb dieser Integration.
