# SCPI und Ethernet – Stand 03.12.2026

## Aktueller Stand

Der Grundumfang ist auf dem **Prototype** implementiert und getestet.
Die Erweiterung vom 03.12.2026 (Limits, Ausgang schalten, Messabfragen und
Bereiche) ist im Hosttest geprüft. Die nachträgliche Korrektur der
Stromlimit-Grenze ist ebenfalls im Hosttest geprüft, aber noch nicht auf den
Prototype hochgeladen. Die unten dokumentierte TCP-Prüfung zeigt deshalb noch
das Verhalten der vorherigen Firmware.
**PCB** bezeichnet die fertige Platine; die hier dokumentierten Hardwaretests
beziehen sich auf den Prototype.

- TCP-Port 5025, ein steuernder Client, Hostname `A-SMU`.
- DHCP als Standard; feste IPv4-Adresse, Subnetzmaske und Gateway über
  MENU > Communication > Configure einstellbar. Apply speichert und startet
  das Netzwerk neu; die SCPI-Verbindung wird dabei getrennt.
- Zuletzt beim automatischen DHCP-Test: IP `192.168.178.24`,
  MAC `66:07:E3:4F:69:22`. Die aktuelle IP ist unter Communication sichtbar.
- REMOTE bedeutet verbundener SCPI-Client, LOCAL bedeutet kein Client.
  GUI-Bedienung bleibt möglich und hebt REMOTE nicht auf. Es gibt keine
  exklusive Fernsteuerung und keine automatische lokale Übernahme bei Touch.
- GUI und SCPI lesen und ändern denselben SystemClass-Zustand.
- Reale ADC/DAC-Treiber fehlen noch; die SMU-Messfunktion läuft mit Simulation.

## SCPI-Befehle

Ein Befehl steht jeweils allein in einer Zeile und endet mit LF oder CRLF.
Groß- und Kleinschreibung spielen keine Rolle. Zahlen werden ohne Einheit in
Volt oder Ampere gesendet; `0.01` und `1e-2` bezeichnen denselben Wert.
Schreibbefehle senden bei Erfolg **keine Antwort**. Die Beispiele für Abfragen
zeigen den Antworttext ohne das abschließende LF. Messwerte und Sollwerte können
wegen der Fließkommadarstellung geringfügig vom Beispiel abweichen.

Die Tabelle verwendet die Kurzformen. Auch die Langformen sind möglich:
`SOURCE:FUNCTION`, `SOURCE:VOLTAGE`, `SOURCE:CURRENT`,
`SOURCE:VOLTAGE:ILIM`, `SOURCE:CURRENT:VLIM`,
`SOURCE:VOLTAGE:RANGE`, `SOURCE:CURRENT:RANGE`, `OUTPUT`,
`MEASURE:VOLTAGE?`, `MEASURE:CURRENT?` und `SYSTEM:ERROR?`.

| Priorität | Befehl | Bedeutung und gültiger Modus | Beispiel | Antwort oder Wirkung |
| --- | --- | --- | --- | --- |
| Vorhanden | `*IDN?` | Gerätekennung abfragen; beide Modi. | `*IDN?` | `A-SMU,A-SMU,0,0.1` (vorläufige Kennung) |
| 1 | `SOUR:FUNC VOLT` | Spannung als Quellenmodus wählen; beide Modi. | `SOUR:FUNC VOLT` | Keine Antwort; die GUI zeigt Voltage. |
| 1 | `SOUR:FUNC CURR` | Strom als Quellenmodus wählen; beide Modi. | `SOUR:FUNC CURR` | Keine Antwort; die GUI zeigt Current. |
| 1 | `SOUR:FUNC?` | Aktiven Quellenmodus abfragen; beide Modi. | `SOUR:FUNC?` | `VOLT` oder `CURR` |
| 1 | `SOUR:VOLT <V>` | Vorzeichenbehafteten Spannungssollwert setzen; nur Voltage. | `SOUR:VOLT 5` | Keine Antwort; V_SET wird 5 V. |
| 1 | `SOUR:VOLT?` | Spannungssollwert abfragen; nur Voltage. | `SOUR:VOLT?` | Zum Beispiel `5` (V) |
| 1 | `SOUR:CURR <A>` | Vorzeichenbehafteten Stromsollwert setzen; nur Current. | `SOUR:CURR 0.01` | Keine Antwort; I_SET wird 10 mA. |
| 1 | `SOUR:CURR?` | Stromsollwert abfragen; nur Current. | `SOUR:CURR?` | Zum Beispiel `0.01` (A) |
| 1 | `SOUR:VOLT:ILIM <A>` | Stromlimit als nichtnegativen Betrag setzen; nur Voltage. | `SOUR:VOLT:ILIM 0.02` | Keine Antwort; Stromlimit wird 20 mA. |
| 1 | `SOUR:VOLT:ILIM?` | Stromlimit abfragen; nur Voltage. | `SOUR:VOLT:ILIM?` | Zum Beispiel `0.02` (A) |
| 1 | `SOUR:CURR:VLIM <V>` | Spannungslimit als nichtnegativen Betrag setzen; nur Current. | `SOUR:CURR:VLIM 5` | Keine Antwort; Spannungslimit wird 5 V. |
| 1 | `SOUR:CURR:VLIM?` | Spannungslimit abfragen; nur Current. | `SOUR:CURR:VLIM?` | Zum Beispiel `5` (V) |
| 1 | `OUTP ON` | Ausgang einschalten; beide Modi. Auch `OUTP 1`. | `OUTP ON` | Keine Antwort; Ausgang wird eingeschaltet. |
| 1 | `OUTP OFF` | Ausgang ausschalten; beide Modi. Auch `OUTP 0`. | `OUTP OFF` | Keine Antwort; ein laufender Sweep wird abgebrochen. |
| 1 | `OUTP?` | Aktuellen Ausgangszustand abfragen; beide Modi. | `OUTP?` | `1` für ein, `0` für aus |
| 1 | `MEAS:VOLT?` | Spannung des letzten Messdatensatzes abfragen; beide Modi. | `MEAS:VOLT?` | Zum Beispiel `4.998` (V) |
| 1 | `MEAS:CURR?` | Strom des letzten Messdatensatzes abfragen; beide Modi. | `MEAS:CURR?` | Zum Beispiel `0.005` (A) |
| 1 | `READ?` | Spannung, Strom und Status **desselben** Messdatensatzes; beide Modi. | `READ?` | Zum Beispiel `4.998,0.005,1` |
| 2 | `SOUR:VOLT:RANG <V>` | Gemeinsamen Spannungsbereich für Quelle und Messung wählen; beide Modi. | `SOUR:VOLT:RANG 30` | Keine Antwort; Bereich wird ±30 V, Manual. |
| 2 | `SOUR:VOLT:RANG?` | Aktuellen Spannungsbereich abfragen; beide Modi. | `SOUR:VOLT:RANG?` | Zum Beispiel `30` (für ±30 V) |
| 2 | `SOUR:CURR:RANG <A>` | Gemeinsamen Strombereich für Quelle und Messung wählen; beide Modi. | `SOUR:CURR:RANG 0.1` | Keine Antwort; Bereich wird ±100 mA, Manual. |
| 2 | `SOUR:CURR:RANG?` | Aktuellen Strombereich abfragen; beide Modi. | `SOUR:CURR:RANG?` | Zum Beispiel `0.1` (für ±100 mA) |
| Vorhanden | `SYST:ERR?` | Ältesten ausstehenden SCPI-Fehler lesen und löschen; beide Modi. | `SYST:ERR?` | Zum Beispiel `-221,"Settings conflict"`; ohne Fehler `0,"No error"` |

Die Beispiele mit 10 mA Sollwert oder 20 mA Limit setzen einen passenden
Strombereich voraus, etwa ±100 mA oder AUTO. Beim festen ±1-mA-Bereich
werden solche Werte mit `-222` abgelehnt.

### Quellenmodus, Sollwert und Limit

GUI und SCPI arbeiten mit demselben Zustand: Es gibt nur einen Spannungswert
`V_SET` und einen Stromwert `I_SET`. Im Voltage-Modus ist `V_SET` der Sollwert
und der Betrag von `I_SET` das Stromlimit. Im Current-Modus ist `I_SET` der
Sollwert und der Betrag von `V_SET` das Spannungslimit. Deshalb wird
`SOUR:VOLT 5` im Current-Modus abgelehnt; das Spannungslimit wird dort mit
`SOUR:CURR:VLIM 5` gesetzt. Dasselbe gilt für die zugehörigen Abfragen.

Beim Umschalten des Modus bleiben beide Beträge erhalten. Die Polarität des
bisherigen Sollwerts wird auf den neuen Sollwert übertragen. Sollwerte dürfen
positiv oder negativ sein, Limits nur null oder positiv. Bei festem Bereich
darf ein Limit dessen positive Grenze nicht überschreiten. Bei AUTO gilt der
größte verfügbare Bereich als Eingabegrenze; die Bereichsautomatik wählt nach
dem Setzen einen passenden Bereich. Ein unzulässiger Wert erzeugt
`-222,"Data out of range"` und lässt das bisherige Limit unverändert.

### Bereiche für Quelle und Messung

Die Bereichsbefehle gelten in **beiden** Quellenmodi. Für Spannung sind
`5` und `30` V vorgesehen; für Strom `0.00001`, `0.001`, `0.1` und `1` A.
Die Zahlen bezeichnen jeweils die positive Grenze eines symmetrischen Bereichs.
Die Befehle wählen nur einen tatsächlich verfügbaren Bereich und schalten
seine Bereichswahl auf Manual. Es gibt kein automatisches Aufrunden.
`RANG?` liefert den aktuell aufgelösten Bereich als Zahl, aber keine Angabe
zu AUTO oder Manual. AUTO lässt sich derzeit nur in der GUI wählen.

Spannungs- und Strombereich gelten jeweils gemeinsam für Quelle und Messung.
Der Strombereich ist nicht selbst das Stromlimit: Ein kleineres Limit innerhalb
des Bereichs kann separat eingestellt werden. Wird ein manueller Bereich
verkleinert und der vorhandene Stromwert passt nicht mehr, setzt das System
`I_SET` auf null. Entsprechend kann ein kleinerer Spannungsbereich `V_SET`
auf null setzen. Das betrifft den jeweiligen Sollwert oder Limitwert,
je nachdem welcher Quellenmodus gerade aktiv ist.

Beispiel im Voltage-Modus: Nach `SOUR:CURR:RANG 0.001` liefert
`SOUR:CURR:RANG?` den Wert `0.001` (±1 mA). Der Versuch
`SOUR:VOLT:ILIM 0.1` wird abgelehnt: Der Schreibbefehl sendet keine direkte
Antwort, danach liefert `SYST:ERR?` den Fehler `-222,"Data out of range"`.
`SOUR:VOLT:ILIM 0.001` ist zulässig und setzt das Limit auf 1 mA.

### Sweep und Ausgang

Während eines Sweeps sind Änderungen an Modus, Sollwerten, Limits und
Bereichen gesperrt. `OUTP ON` ist dann ebenfalls gesperrt. `OUTP OFF`
funktioniert weiterhin und bricht den Sweep ab. Ohne verfügbares Hardware-
oder Simulations-Backend wird `OUTP ON` abgelehnt.

Abfragen bleiben möglich. `SOUR:FUNC?` und die passenden Sollwert- und
Limitabfragen beziehen sich während eines Sweeps auf dessen aktiven Modus.
Die Sollwertabfrage liefert den aktuellen Sweep-Sollwert. Die Bereichsabfragen
liefern die für den Sweep gewählten Bereiche. Der normale Modus und seine
Sollwerte bleiben für die Zeit nach dem Sweep erhalten.

### Messwerte und Status von READ?

`MEAS:VOLT?`, `MEAS:CURR?` und `READ?` lesen den letzten abgeschlossenen
Messdatensatz. Sie starten keine neue Messung und warten nicht auf eine solche.
Bei angehaltener Erfassung kann der Datensatz älter sein. Zwei getrennte
`MEAS`-Abfragen können unterschiedliche Datensätze lesen. `READ?` nimmt alle
drei Felder aus einem gemeinsamen Datensatz.

Die Antwort hat die Form `<Spannung>,<Strom>,<Status>` ohne Einheiten oder
Leerzeichen. Zahlen haben einen Dezimalpunkt und bis zu neun signifikante
Stellen; auch Exponentschreibweise ist möglich. Der Status ist eine dezimale
Bitmaske. Die Werte der gesetzten Bits werden addiert:

| Bit | Wert | Bedeutung beim gemessenen Datensatz |
| --- | --- | --- |
| 0 | 1 | Ausgang war eingeschaltet. |
| 1 | 2 | Spannungsmessbereich wurde überschritten. |
| 2 | 4 | Strommessbereich wurde überschritten. |
| 3 | 8 | Datensatz ist ungültig oder nicht verfügbar, etwa wegen eines Backendfehlers oder nicht endlicher Messwerte. |

`4.998,0.005,1` bedeutet 4,998 V und 5 mA bei eingeschaltetem Ausgang,
ohne Bereichsüberschreitung. `4.998,0.005,3` bedeutet zusätzlich, dass
der Spannungsmessbereich überschritten wurde. Der Status beschreibt den
Zeitpunkt des Messdatensatzes; er ist keine Aussage über den jetzigen
Ausgangszustand oder darüber, ob ein Compliance-Limit erreicht wurde.

Bei einem ungültigen oder fehlenden Datensatz liefern die `MEAS`-Abfragen
`NAN` und `READ?` zum Beispiel `NAN,NAN,56`. Das erzeugt keinen weiteren
SCPI-Fehler. Bei einer Bereichsüberschreitung bleiben die gemessenen Zahlen
in der Antwort; das entsprechende Statusbit wird gesetzt.

## Zeilenabschluss, Antworten und Fehler

Fehler werden zusätzlich mit Laufzeit und Code im zentralen Event Log angezeigt.
Jeder Fehler wird protokolliert, unabhängig vom ersten ausstehenden SCPI-Fehler.
Neue Fehler erzeugen bei eingeschaltetem Error beep maximal einmal pro Sekunde
einen 80-ms-Ton. SYST:ERR? und Clear im Event Log löschen jeweils nur ihren
eigenen Speicher. Eine überlange Zeile erzeugt -222 und wird bis LF verworfen.
Meldungskatalog und Bedienung stehen in Messages.md.

Der Parser akzeptiert LF und CRLF. Einzelnes CR beendet keinen Befehl.
Abfragen liefern eine LF-beendete Antwort, erfolgreiche Schreibbefehle keine.
Auch abgelehnte Abfragen liefern keine direkte Antwort: danach SYST:ERR? senden.
Mehrere vollständige Befehlszeilen dürfen in einer TCP-Übertragung stehen;
auf mehrere Übertragungen aufgeteilte Zeilen werden zusammengesetzt.

| Fehler | Bedeutung |
| --- | --- |
| `-221,"Settings conflict"` | Unpassender Sollwert- oder Limitbefehl, gesperrte Änderung während Sweep oder `OUTP ON` ohne Backend |
| `-222,"Data out of range"` | Ungültiges Argument, nicht endliche Zahl, Wert außerhalb der zulässigen Grenzen oder nicht verfügbarer Bereich |
| `-113,"Undefined header"` | Unbekannter Befehl |

V1 hält genau den ersten ausstehenden Fehler in einem festen Slot, bis er mit
SYST:ERR? gelesen wird. Die nächste Abfrage liefert dann `0,"No error"`.
Fließkommaantworten können kleine Darstellungsabweichungen enthalten:
`1.99999999e-06` entspricht dem als 2 µA eingegebenen Sollwert.

PuTTY: Raw, Port 5025; Local echo und Local line editing nach Bedarf Force on.
Implicit CR in every LF verhindert versetzte Antwortzeilen. Falls Enter nur CR
sendet, Ctrl+J für LF verwenden. Einfügen per Rechtsklick oder Shift+Einfg.

## Architektur und Verdrahtung

Core 0 besitzt USB, Ethernet, Display, SPI1 und SystemClass. Core 1 behält
Erfassung und Sweep-Timing. Es gibt einen aktiven Messring; das unabhaengige,
begrenzte Sweep-Archiv gehoert ebenfalls SystemClass auf Core 0. Keine zweite Erfassung.

W5500: SPI1 SCK GP14, MOSI GP15, MISO GP12; CS GP22. Display-CS ist GP17.
INT ist an GP8 verdrahtet, der aktuelle Treiber verwendet jedoch Polling
(`intr=-1`). Seit 01.12.2026 ist RSTn am Prototype bestätigt an GP28 (Pico-Pin 34).
Beide CS werden zuerst HIGH gesetzt; Reset hält RSTn 1 ms LOW und wartet nach
HIGH 50 ms vor Initialisierung. Pinregeln und Beschaltung stehen in system.md.

Der Adapter SharedSpiW5500 ergänzt die fehlenden SPI-Transaktionen des
gebündelten Roh-Treibers. Eine Ethernet-Kontextsperre verhindert Hintergrund-
zugriffe während GUI-Zugriffen. Alle 20 ms bearbeitet die Hauptschleife
handlePackets() und sys_check_timeouts(), damit Empfang und DHCP-/TCP-Timer
auch bei verzögertem Hintergrund-Callback laufen.

Der Server liest maximal 64 Bytes pro Schleifendurchlauf und hält höchstens
eine begrenzte Antwort vor. Eingabezeilen sind auf 79 Zeichen begrenzt.
Bei Trennung wird die unvollständige Zeile verworfen. Ein zusätzlicher Client
wird abgewiesen. USB CDC dient weiter der Diagnose. Ein Diagnose-Watchdog
fängt Hänger beim Netzwerkstart oder im Betrieb durch Neustart mit anschließend
übersprungenem Netzwerkstart ab. Unterliegende Treiber-Warteschleifen besitzen
weiterhin keine eigene Zeitgrenze.

## Verifizierte Tests

Automatisch: Hosttests für Parser, Navigation und Einstellungen einschließlich
EEPROM-Version-3-Migration, Entwurf/Apply/Cancel und IPv4-Validierung erfolgreich;
Pico-Build und Upload mit Flash-Verifikation erfolgreich.

Am Prototype per TCP geprüft: Identifikation, Spannungs- und Strombefehle,
Moduswechsel, Ausgangsabfrage, Fehlerabfrage und Fehlerlöschung. Ebenso kurze
und lange Formen, Exponentschreibweise, aufgeteilte Zeilen, CRLF, mehrere
Befehlszeilen, Trennen/Wiederverbinden sowie LOCAL -> REMOTE -> LOCAL.
Die Sweep-Sperre der Modusänderung ist im Hosttest geprüft.

Nutzerbestätigungen vom 01.12.2026:

- Erste SCPI-Testfälle einschließlich Ablehnung der Spannungsbefehle nach
  GUI-Wechsel auf Current erfolgreich.
- Wechsel DHCP -> feste IP -> DHCP einschließlich Speicherung erfolgreich.
- GUI zeigt SCPI-Moduswechsel und Stromänderungen korrekt an. Protokoll:

```text
SOUR:FUNC?       -> VOLT
SOUR:FUNC CURR
SOUR:CURR 0.002
SYST:ERR?        -> -222,"Data out of range"
SOUR:CURR 0.000002
SOUR:CURR?       -> 1.99999999e-06
SOUR:FUNC VOLT
```

2 mA lagen außerhalb des gewählten Strombereichs; 2 µA wurden übernommen.

## Diagnoseergebnisse und verbleibende Prüfungen

Am 30.11.2026 erschwerten Resetbeschaltung und gemeinsam genutztes SPI1 die
Inbetriebnahme. VERSIONR 0x04, eine geschriebene MAC und Link ON belegten noch
keine funktionierende Paketverarbeitung. Nach SPI-Absicherung blieb der
Empfangsaufruf aus (`polls 0`), während sich über 9.000 Bytes im Chip sammelten.
Explizite Empfangsverarbeitung löste das Problem: fünf von fünf Pings, 5–19 ms;
anschließend DHCP mit erneut fünf von fünf Pings, 6–16 ms.

Nach Hardware-Reset am 01.12.2026 fehlten zunächst DHCP-Wiederholungen (TX 1).
Mit explizitem sys_check_timeouts() wurden DHCP und fünf Pings (2–11 ms)
erfolgreich geprüft. Frühere IP 192.168.178.127 und negative Ping-Ergebnisse
sind historische Diagnosen und beschreiben nicht den aktuellen Stand.

Offen bleiben Langzeit-/Lasttests mit gleichzeitiger GUI-, Sweep- und
SCPI-Nutzung sowie reale ADC/DAC-Hardware. Die Reset-Pulsform wurde nicht mit
einem Oszilloskop gemessen. Keine automatische Rückkehr zu LOCAL bei GUI-Touch.

Hosttests: `test\host\run_scpi.cmd`, `test\host\run_menu_navigation.cmd`
und `test\host\run_settings.cmd`.

## Erweiterungsprüfung 03.12.2026

Hosttests prüfen Limits, Modussperren, Bereiche, Messantworten, Ausgangsschaltung
und Sweep-Verhalten. `test\host\run_scpi.cmd` und `test\host\run_sweep.cmd`
waren erfolgreich. Der frühere Pico-Build war erfolgreich (RAM 153232 /
262144 Byte, Flash 248112 / 2093056 Byte). Diese Zahlen gelten nicht für die
nachträgliche Stromlimit-Korrektur; deren neuer Build ist unten angegeben.

### Reproduzierbare Testfälle für Bereich und Stromlimit

Die folgenden Fälle laufen im Hosttest `test\host\run_scpi.cmd`. Jeder Fall
beginnt mit einem frischen Systemzustand oder baut ausdrücklich auf dem
vorherigen Fall auf. Antworten sind hier auf die wesentliche Zahl gekürzt;
der Parser kann Fließkommazahlen mit mehr Stellen ausgeben.

| Fall | Eingabe und Ausgangslage | Erwartetes und geprüftes Ergebnis |
| --- | --- | --- |
| T1 | Voltage-Modus; `SOUR:CURR:RANG 0.001`, dann `SOUR:CURR:RANG?` | Bereich ist Manual und die Antwort ist `0.001` A. |
| T2 | Nach T1: `SOUR:VOLT:ILIM 0.1`, dann `SYST:ERR?` und `SOUR:VOLT:ILIM?` | `-222,"Data out of range"`; das Limit bleibt unverändert bei 0 A. |
| T3 | Nach T2: `SOUR:VOLT:ILIM 0.001`, dann beide Abfragen | Zulässiges Limit von 1 mA; `SYST:ERR?` liefert `0,"No error"`. |
| T4 | Nach T3: `SOUR:VOLT:ILIM 0.001001`, `1.01`, negativ, `NAN`, `INF` oder nicht numerisch | Jeweils `-222`; das Limit von 1 mA bleibt erhalten. |
| T5 | Nach T3: `SOUR:VOLT:ILIM 0` | Null ist zulässig und wird bei der Abfrage zurückgegeben. |
| T6 | Nach erneutem `ILIM 0.001`: `SOUR:CURR:RANG 0.00001` | Bereich wird ±10 µA; das bisherige Limit wird auf 0 gesetzt. |
| T7 | Nach T6: `SOUR:FUNC CURR`, dann `SOUR:VOLT:ILIM 0.001` | Falscher Modus für ILIM: `-221,"Settings conflict"`. |
| T8 | Nach T7: `SOUR:CURR?`, danach `SOUR:CURR 0.1` | Der Moduswechsel sieht 0 A als Current-Sollwert. 0,1 A wird bei ±10 µA Bereich mit `-222` abgelehnt. |
| T9 | Nach T8: zurück zu Voltage, `SOUR:CURR:RANG 0.1`, dann `SOUR:VOLT:ILIM 0.1` | Bei ±100 mA Bereich wird das 100-mA-Limit angenommen. |
| T10 | Current-Modus und ±5 V Bereich: `SOUR:CURR:VLIM 10`, danach `SYST:ERR?` und `SOUR:CURR:VLIM?` | `-222,"Data out of range"`; das Spannungslimit bleibt 0 V. |
| T11 | Nach T10: `SOUR:CURR:VLIM 5`; dann ±30 V Bereich und `SOUR:CURR:VLIM 10`; zuletzt zurück auf ±5 V | 5 V und danach 10 V werden jeweils im passenden Bereich angenommen. Die Rückkehr zu ±5 V setzt das nun zu hohe Spannungslimit auf 0 V. |

Die GUI verwendet dieselbe Bereichsgrenze. Alte gespeicherte Einstellungen,
deren `I_SET` einen festen manuellen Strombereich überschreitet, werden beim
Laden auf 0 A normalisiert und für die nächste Speicherung vorgemerkt.

### TCP-Prüfung der vorherigen Firmware am Prototype, 03.12.2026

Auf `192.168.178.24:5025` antwortete `*IDN?` mit
`A-SMU,A-SMU,0,0.1`. Die Ausgangslage war Voltage-Modus, 2 V Sollwert,
±5 V Spannungsbereich, ±1 mA Strombereich, 0,1 A Stromlimit und Ausgang EIN.
Die tatsächlich gemessenen Antworten lauteten:

| Eingabe | Antwort / beobachtete Wirkung |
| --- | --- |
| `SOUR:CURR:RANG?` | `0.00100000005` A |
| `SOUR:VOLT:ILIM 0.1`, danach `SOUR:VOLT:ILIM?` | Schreibbefehl ohne Antwort; Abfrage `0.100000001` A |
| Nach dem Setzen `SYST:ERR?` | `0,"No error"` |
| `READ?` | `2.00009847,0.00200001709,5`: etwa 2 V, 2 mA, Ausgang ein und Strombereich überschritten |
| `SOUR:VOLT:ILIM 1.01`, danach `SYST:ERR?` | `-222,"Data out of range"`; das Limit blieb `0.100000001` A |

Der Test stellte das ursprüngliche Limit von 0,1 A wieder her. Diese Antworten
zeigen ausdrücklich das **alte Verhalten vor der Stromlimit-Korrektur**.
Nach einem Upload muss T2 am Prototype erneut geprüft werden: Bei ±1 mA
Bereich soll `SOUR:VOLT:ILIM 0.1` dann `-222` erzeugen und das Limit
unverändert lassen.

### Korrekturprüfung im Quellcode, 03.12.2026

Die Hosttests für SCPI, Current Ranges, Hardware-Simulation, Settings,
Sweep, Menu Navigation und Graph sind nach der Grenzwertkorrektur erfolgreich.
Der GUI-Test prüft, dass der Zahleneditor 100 mA bei ±1 mA Bereich nicht
übernimmt; der Migrationstest prüft einen älteren gespeicherten Wert.
Der SCPI-Test deckt entsprechend auch das Spannungslimit im Current-Modus
bei festen ±5-V- und ±30-V-Bereichen ab.
Der Pico-Build ist erfolgreich: RAM 153232 / 262144 Byte, Flash 248200 /
2093056 Byte. Die neue Firmware wurde noch nicht auf den Prototype geladen.
Beim ersten Start nach dem Upload wird ein gespeichertes Stromlimit von
0,1 A bei manuellem ±1-mA-Bereich auf 0 A normalisiert.


## Ausgangsmodi und Sweep-Rueckkehr - 05.12.2026

- `OUTP:OFF:MODE?` meldet `ZERO`, `Z_HIGH` oder `RELAY_OFF`.
- `OUTP:OFF:MODE ZERO|Z_HIGH|RELAY_OFF` setzt den unabhaengigen OFF-Modus.
  Waehrend eines laufenden Sweeps ist die Aenderung gesperrt.
- `OUTP ON` nach einem Sweep aktiviert die gespeicherten manuellen Sollwerte,
  Bereiche und Compliance, mit definierter Einschwingphase. Kein neuer Sweep.
  Der wartende SWEEP-Triggermodus wechselt zu AUTO. Der Sweep wird zentral
  archiviert; neue Live-Messwerte werden an den aktiven Messpuffer angehaengt.
  Zeitursprung und vergangene OFF-Zeit bleiben erhalten. CLEAR BUFFER
  bzw. System-Reset setzt den Ursprung zurueck. Jeder erfolgreiche Sweep-Start
  ruft ebenfalls CLEAR BUFFER auf: Messpunkte und Archiv werden geloescht,
  der erste neue Sweep-Punkt beginnt bei t=0.
  Wiederholtes `OUTP ON` im Live-Betrieb leert den Puffer nicht erneut.
  `OUTP?` meldet den angeforderten ON/OFF-Zustand; READ-Status zeigt die
  Messgueltigkeit und das Einschwingen.
- Alle OFF-Modi liefern weiterhin Spannungs- und Strommesswerte. Z_HIGH
  misst die Spannung am Ausgang und den Strom der hochohmigen Endstufe.
  RELAY_OFF schaltet auf interne Sense-Messung: interne Restspannung und
  Ausgangsstrom (im idealen Modell 0 A). OFF allein erzeugt niemals NAN.
- HOME-Messwerte, READ und MEAS verwenden die Live-Messung. Graph und
  Pufferstatistik zeigen bis OUTPUT ON den Sweep, danach den mit Live-Messungen
  fortgefuehrten Puffer.
  Das Sweep-Archiv bleibt bis CLEAR, Reset oder erneutem Sweep-Start erhalten;
  ein eigener SCPI-Archivabruf ist nicht implementiert.
- Boot-Start und BOOT ERROR sperren `OUTP ON` mit `-221` (Settings conflict).
  Ein abgewiesenes ON veraendert weder Historie noch Zeitbasis. Boot-Fehler
  schalten zentral ab; WARNING erlaubt ON nach abgeschlossenem Boot.
- `SIM:EXT:CURR <Ampere>` / `SIM:EXT:CURR?` konfigurieren einen idealen externen
  Einspeisestrom parallel zur Simulationslast (positiv in den Ausgang).
  Default 0, maximal +/- groesster physischer Strombereich (aktuell 1 A).
  Beispiel: bei 1 kOhm und `SIM:EXT:CURR 0.001` misst ZERO 0 V / -1 mA;
  Z_HIGH misst 1 V / 0 A. Der Wert wird nicht im EEPROM gespeichert.

Die neuen Statusbits ergaenzen die bisherigen Bits. Bei teilgueltigen Daten
bleibt der gueltige Kanal numerisch. Diese Fehlerbits werden nicht allein
durch OUTPUT OFF gesetzt. Beispielsweise liefert Z_HIGH mit 1 V externer
Spannung im idealen Modell `1,0,0`.
