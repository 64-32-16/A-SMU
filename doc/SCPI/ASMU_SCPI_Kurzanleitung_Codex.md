# A-SMU: SCPI-Kurzanleitung und Implementierungsvorgabe für Codex

Stand: 28.11.2026. Dies ist ein vorgeschlagener Funktionsumfang, keine Beschreibung bereits implementierter Befehle.

## Ziel und Architektur

Implementiere einen kleinen SCPI-Befehlssatz, angelehnt an die Keithley 2450. TSP wird nicht benötigt; vollständige Keithley-Kompatibilität ist kein Ziel. Prüfe zuerst den vorhandenen Code.

SCPI und GUI müssen dieselben Gerätefunktionen und denselben Zustand verwenden. Hardware und Simulation bleiben über den vorhandenen Hardware-Layer angebunden. Sweep und Trigger laufen im Gerät; der PC konfiguriert, startet und liest Ergebnisse aus. Keine Änderung des Arduino-Cores im Rahmen dieser Aufgabe.

PC-Anbindung für den Testaufbau über einen W5500 mit SCPI über TCP vorsehen. Die vorhandene USB-Verbindung kann als zusätzlicher Transport dienen; bei USB-CDC handelt es sich um einen virtuellen COM-Port, nicht um USBTMC. Beide Transporte verwenden denselben SCPI-Parser und Geräte-Layer.

## LAN-Testaufbau: RP2040 + Display + W5500

Ziel ist der vollständige Test von PC → LAN → SCPI → simulierter A-SMU, während die analoge Hardware noch fehlt.

Hardware:

- W5500-Modul mit Ethernet-Buchse über SPI anbinden. Möglichst einen freien, separaten SPI-Bus verwenden, sofern die gewählte Bibliothek ihn unterstützt. Bei gemeinsamem Bus eigene CS-Leitungen und abgestimmte SPI-Transaktionen verwenden.
- Eigenen CS und steuerbaren RESET vorsehen. GPIOs erst nach Prüfung der bestehenden Display-Verdrahtung festlegen; vorhandene Pinbelegung erhalten.
- Versorgung passend zum konkreten Modul prüfen. Der W5500-Chip arbeitet mit 3,3 V; eine eventuell vorhandene 5-V-Versorgung des Moduls hängt von dessen Beschaltung ab. Gemeinsame Masse mit dem RP2040, kurze SPI-Leitungen und ausreichende Versorgung vorsehen.
- Ethernet-Bibliothek auf Kompatibilität mit dem aktuell verwendeten Arduino-Core prüfen; keine Core-Umstellung im Rahmen dieser Ergänzung.

Firmware:

- TCP-Server auf Port **5025**; zunächst ein SCPI-Client. Für den ersten Test eine konfigurierbare feste IP-Adresse verwenden und IP/Port auf einer vorhandenen Status- oder Netzwerkseite anzeigen.
- SCPI-Zeilen und Antworten wie unten beschrieben mit LF abschließen. TCP ist ein Bytestrom: Eine Zeile kann auf mehrere Empfangsvorgänge verteilt sein; mehrere Zeilen können gemeinsam eintreffen.
- Netzwerkbearbeitung und Bufferausgabe in begrenzten Schritten ausführen. Langsame oder getrennte Clients dürfen Display, Touch und Sweep-Ablauf nicht blockieren. Unvollständige Eingaben beim Verbindungsende verwerfen.
- Für Version 1 nur einen steuernden PC-Zugang gleichzeitig zulassen, damit USB und LAN keine konkurrierenden Befehlsfolgen ausführen.
- Sweep und Trigger weiter im Gerät ausführen; Netzwerkverkehr bestimmt nicht das Timing einzelner Messpunkte. Diese erste LAN-Anbindung ist ein einfacher SCPI-TCP-Socket, keine vollständige LXI-/VXI-11-Implementierung.

## Syntax

- ASCII, ein Befehl pro Zeile, Abschluss LF; CRLF ebenfalls akzeptieren.
- Groß-/Kleinschreibung ignorieren; SCPI-Kurz- und Langformen akzeptieren, z. B. `SOUR:VOLT` und `SOURCE:VOLTAGE`.
- Zahlen in SI-Einheiten mit Dezimalpunkt, einschließlich Exponentialschreibweise: `0.01` = `10e-3` A. Zunächst keine Einheitensuffixe.
- `?` kennzeichnet Abfragen. Antworten enden mit LF; Zahlen ohne Einheit, Booleans als `0`/`1`.
- Für Version 1 nur einzeln gesendete Befehle; keine Befehlsverkettung mit Semikolon erforderlich.

## Wichtigste Befehle

Die Tabelle verwendet Kurzformen. Bei Einstellungen zusätzlich die passende `?`-Abfrage vorsehen.

| Befehl / Beispiel | Bedeutung |
|---|---|
| `*IDN?` | Gerätekennung: Hersteller,A-SMU,Seriennummer,Firmwareversion |
| `*RST` | Ablauf stoppen, Ausgang ausschalten, definierte Grundeinstellungen laden; Kalibrierung erhalten |
| `*CLS` | Fehler-/Ereignisstatus löschen; Messbuffer erhalten |
| `SYST:ERR?` | Ältesten Fehler entnehmen; leer: `0,"No error"` |
| `SOUR:FUNC VOLT` | Spannungsquelle auswählen |
| `SOUR:VOLT 5` | Spannungssollwert 5 V |
| `SOUR:VOLT:ILIM 0.01` | Strom-Compliance 10 mA |
| `SOUR:VOLT:RANG 30` | Quellspannungsbereich 30 V |
| `SENS:FUNC "CURR"` | Strom als zurückgegebenen Messwert auswählen |
| `SENS:CURR:RANG 0.1` | Strommessbereich 100 mA |
| `SENS:CURR:RANG:AUTO ON` | Autorange, sofern vorhanden |
| `SENS:VOLT:RANG 30` | Spannungsmessbereich 30 V, sofern separat einstellbar |
| `OUTP ON` / `OUTP OFF` | Ausgang ein-/ausschalten |
| `OUTP?` | Ausgangsfreigabe abfragen |
| `READ?` | Neue Einzelmessung erfassen und zurückgeben |
| `FETC?` | Letzten vorhandenen Messwert zurückgeben; keine Messung auslösen |
| `TRAC:CLE "defbuffer1"` | Messbuffer leeren |
| `TRAC:ACT? "defbuffer1"` | Anzahl gespeicherter Messpunkte |
| `TRAC:DATA? 1,11,"defbuffer1",SOUR,READ,REL` | Punkte 1 bis 11 als Sollwert, Messwert, relative Zeit in Sekunden; kommasepariert |
| `SOUR:SWE:VOLT:LIN 0,5,11,0.02` | Sweep konfigurieren: Start, Ende, Punktzahl einschließlich Endpunkte, Verzögerung in Sekunden |
| `INIT` | Konfigurierten Ablauf starten |
| `*TRG` | Software-Triggerereignis an den vorhandenen Triggerautomaten senden |
| `TRIG:STAT?` | Ablaufzustand abfragen |
| `ABOR` | Ablauf abbrechen |

Später, sofern der bestehende Geräte-Layer Stromquellenbetrieb unterstützt: `SOUR:FUNC CURR`, `SOUR:CURR 0.01`, `SOUR:CURR:VLIM 5`; Spannungsmessung über `SENS:FUNC "VOLT"`. Keine neue analoge Regelarchitektur für SCPI einführen.

## Verhalten der A-SMU verbindlich festlegen

- Nur tatsächlich vorhandene Bereiche und Funktionen anbieten. Ungültige Werte ablehnen, nicht still begrenzen. Bereichsumschaltungen über den Geräte-Layer ausführen.
- Sweep-Konfiguration schaltet den Ausgang nicht ein. Vorschlag für Version 1: `INIT` nur bei freigegebenem Ausgang; andernfalls Fehler. Nach Sweep-Ende und bei `ABOR` Ausgang ausschalten, vorhandenes OFF-Profil beachten. Messdaten erhalten.
- Verzögerung bezeichnet die Wartezeit nach jedem Sollwertwechsel vor der Messung; die Messdauer kommt hinzu.
- `TRIG:STAT?` liefert für unsere A-SMU genau `IDLE`, `RUN`, `WAIT`, `ABORTED` oder `ERROR`. Dies ist bewusst ein vereinfachtes A-SMU-Antwortformat, keine identische Keithley-Antwort.
- `READ?` während eines laufenden Sweeps ablehnen. `FETC?` ohne vorhandene Messung meldet einen Fehler.
- Buffer vor dem Sweep auf ausreichende Kapazität prüfen; kein unbemerkter Datenverlust. `SOUR` bedeutet den programmierten Sollwert, nicht eine zusätzlich gemessene Spannung.
- Parser, Wartezeiten und Datenausgabe dürfen GUI, Regelung und Abbruch nicht blockieren. Feste Eingabelimits und begrenzte Fehlerqueue verwenden; keine Debugtexte auf dem SCPI-Kanal.
- Fehler mindestens: unbekannter Befehl `-113`, ungültiger Zahlenwert/Bereich `-222`, unzulässiger Gerätezustand `-221`. Fehler mit Text über `SYST:ERR?` ausgeben.

## Beispiel: 5 V mit 10 mA Compliance

Jede Zeile einzeln senden; auf Abfragen jeweils eine Antwort lesen.

```text
*RST
SOUR:FUNC VOLT
SOUR:VOLT:RANG 30
SOUR:VOLT:ILIM 0.01
SENS:FUNC "CURR"
SENS:CURR:RANG 0.1
SOUR:VOLT 5
OUTP ON
READ?
OUTP OFF
SYST:ERR?
```

Für einen Sweep stattdessen bei ausgeschaltetem Ausgang `TRAC:CLE "defbuffer1"` und `SOUR:SWE:VOLT:LIN 0,5,11,0.02` senden, danach `OUTP ON` und `INIT`. `TRIG:STAT?` bis zum Ende abfragen, bei `ERROR` die Fehlerqueue auslesen. Nach erfolgreichem Ende Anzahl und Daten abfragen. Beispiel: `TRAC:DATA? 1,11,"defbuffer1",SOUR,READ,REL`.

## Abnahme

An der Simulation prüfen: Einzelmessung, Strom-Compliance bei ohmscher Last, Sweep mit 11 Punkten, Abbruch mit erhaltenen Daten, ungültiger Bereich und unbekannter Befehl. GUI muss SCPI-Änderungen anzeigen; Hardware-Simulation darf nicht durch einen zweiten SCPI-Zustand ersetzt werden.

Zusätzlich über LAN prüfen: `*IDN?`, Sollwerte setzen, `READ?`, Sweep starten und Buffer auslesen. Dabei komplexe Displayseiten und Touch bedienen und auf zusätzliche Verzögerungen prüfen. Auch Verbindungsabbruch mit anschließendem Wiederverbinden sowie aufgeteilte und gemeinsam empfangene SCPI-Zeilen testen. Für diesen Simulationsaufbau soll ein LAN-Abbruch einen laufenden Sweep weiterlaufen lassen; sein reguläres Ende schaltet den Ausgang wie oben beschrieben aus. Das Verhalten bei Verbindungsverlust vor Anschluss der realen Ausgangshardware erneut festlegen.

## Referenz

[Keithley 2450 Reference Manual, Rev. D](https://download.tek.com/manual/2450-901-01_D_May_2015_Ref.pdf), insbesondere Kapitel 6 (SCPI). Befehlsnamen daran angelehnt; Umfang, Ablaufpolitik und vereinfachte Antworten oben sind Festlegungen für die A-SMU.
