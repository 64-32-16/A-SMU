# SCPI und Ethernet – Stand 01.12.2026

## Aktueller Stand

Die folgenden Funktionen sind auf dem **Prototype** implementiert und getestet.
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

## Befehle

Befehle sind unabhängig von Groß-/Kleinschreibung. Die aufgeführten kurzen und
langen Header werden akzeptiert. Pro Zeile wird ein Befehl verarbeitet.

| Befehl / Langform | Antwort oder Wirkung |
| --- | --- |
| `*IDN?` | `A-SMU,A-SMU,0,0.1` (vorläufige Kennung) |
| `SOUR:FUNC?` / `SOURCE:FUNCTION?` | `VOLT` oder `CURR` |
| `SOUR:FUNC VOLT` / `SOURCE:FUNCTION VOLTAGE` | Source Voltage wählen |
| `SOUR:FUNC CURR` / `SOURCE:FUNCTION CURRENT` | Source Current wählen |
| `SOUR:VOLT?` / `SOURCE:VOLTAGE?` | Spannungssollwert in Volt; nur Voltage-Modus |
| `SOUR:VOLT <Wert>` / `SOURCE:VOLTAGE <Wert>` | Spannungssollwert setzen; nur Voltage-Modus |
| `SOUR:CURR?` / `SOURCE:CURRENT?` | Stromsollwert in Ampere; nur Current-Modus |
| `SOUR:CURR <Wert>` / `SOURCE:CURRENT <Wert>` | Stromsollwert setzen; nur Current-Modus |
| `OUTP?` / `OUTPUT?` | Ausgangszustand `0` oder `1` |
| `SYST:ERR?` / `SYSTEM:ERROR?` | Gespeicherten Fehler lesen und löschen; sonst `0,"No error"` |

Moduswerte akzeptieren VOLT/VOLTAGE und CURR/CURRENT. Der Wechsel verwendet
SetSourceMode wie die GUI, einschließlich der vorhandenen Vorzeichenregeln.
Source-Werte sind vorzeichenbehaftet; die GUI zeigt den jeweils inaktiven
Stellwert als Limitbetrag. Während eines Sweeps sind Moduswechsel und
Sollwertänderungen gesperrt; gültige Abfragen bleiben möglich.

`OUTP ON/OFF` ist noch nicht implementiert und der vorgesehene nächste Schritt.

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
| `-221,"Settings conflict"` | Spannungsbefehl in Current, Strombefehl in Voltage oder gesperrte Änderung während Sweep |
| `-222,"Data out of range"` | Ungültiger Modus, ungültige/nicht endliche Zahl oder Wert außerhalb des aktiven Quellenbereichs |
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
Erfassung und Sweep-Timing. Keine zweite Erfassung oder Messhistorie.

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
