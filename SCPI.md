# SCPI V1 – Stand 30.11.2026

`src/Core/Scpi.*` implements the first, transport-independent command interpreter. `ScpiLine.h` frames LF-terminated ASCII lines, accepts CRLF, and bounds input to 79 characters. Queries return one LF-terminated line. Commands are case insensitive; the listed short and long forms are accepted. Only one command per line is supported.

| Command | Response / effect |
| --- | --- |
| `*IDN?` | `A-SMU,A-SMU,0,0.1` (provisional identification) |
| `SOUR:VOLT?`, `SOURCE:VOLTAGE?` | Current voltage source value in V |
| `SOUR:VOLT <value>`, `SOURCE:VOLTAGE <value>` | Set voltage source via `SystemClass` |
| `OUTP?`, `OUTPUT?` | `0` or `1` |
| `SYST:ERR?`, `SYSTEM:ERROR?` | Oldest pending error, or `0,"No error"` |

Both voltage commands reject Current source mode with `-221,"Settings conflict"`. An out-of-range or malformed value produces `-222,"Data out of range"`; an unknown command produces `-113,"Undefined header"`. V1 retains the first pending error in one fixed slot until it is read. All changes use the existing SystemClass state; no second setpoint is maintained.

The first hardware probe returned VERSIONR 0x00 because the module RESET pin was unconnected. With RESET connected, it returned VERSIONR 0x04 and initialized successfully. DHCP subsequently reported `192.168.178.127` on the test board. The RP2040's bundled `W5500lwIP` driver uses SPI1 with CS GP22 and INT GP8; no Arduino-core modifications or additional Ethernet dependency were needed.

The TCP server now listens on port 5025 on Core 0. It accepts one controlling client, reads at most 64 input bytes per main-loop iteration, handles split/combined LF-terminated lines, retains at most one bounded pending reply and discards a partial line on disconnect. USB CDC remains a diagnostics channel. Host parser tests and the Pico build passed; the firmware was uploaded and Flash verified.

**LAN end-to-end test remains open:** from the PC at `192.168.178.106`, ping to the last reported board IP `192.168.178.127` returned `Destination host unreachable` and ARP had no entry. TCP could therefore not be tested. COM6 was held open by another serial process during the post-upload status check. Verify the board's current IP/link with one serial monitor, close it before another process opens COM6, and check that PC and board are on the same unrestricted LAN. The reported IP is DHCP-assigned for this hardware test, not the planned fixed production IP.

Run the parser test with `test\host\run_scpi.cmd`.

## Verifizierter LAN-Test vom 30.11.2026

Aktueller Diagnosestand: statische IP `192.168.178.24`, MAC
`66:07:E3:4F:69:22`, Hostname `A-SMU`; DHCP und SCPI-Server bleiben
für diesen isolierten Start-/Empfangstest deaktiviert. Die folgenden
Messungen ersetzen die früheren negativen Ping-Ergebnisse für diesen Build.

Der unveränderte Arduino-Pico-Treiber erwartet einen exklusiven SPI-Bus.
Der Projektadapter `SharedSpiW5500` setzt pro Rohoperation 4 MHz/Mode 0;
der Ethernet-Async-Kontext wird während der Hauptschleife einschließlich
Displayzugriffen gesperrt. Core 1 und seine Erfassung bleiben unabhängig.

Nach der SPI-Synchronisierung blieben die automatischen Empfangsaufrufe im
Test aus (`polls 0`), während sich mehr als 9.000 Bytes im W5500 ansammelten.
Die Hauptschleife ruft deshalb alle 20 ms zusätzlich `handlePackets()` unter
derselben Sperre auf. Der Bibliotheksaufruf verarbeitet höchstens neun Frames;
die darunterliegenden Treiber-Warteschleifen besitzen weiterhin keine eigene
Zeitgrenze. Der Diagnose-Watchdog bleibt aktiv.

Verifiziert nach Upload: fünf Ping-Antworten, kein Verlust, 5–19 ms;
ARP-Eintrag am PC mit der korrekten MAC. RX-Zähler steigt, Empfangspuffer wird
geleert, `INIT OK` und Link `ON`.

Anschließender DHCP-Test, ebenfalls 30.11.2026: statische Konfiguration deaktiviert,
Firmware hochgeladen und DHCP vergab erneut `192.168.178.24`. Fünf von fünf
Pings erfolgreich (6–16 ms), korrekter ARP-Eintrag, RX-/TX-Zähler aktiv,
Empfangspuffer leer und `INIT OK`. Der Diagnose-Watchdog bleibt aktiv;
der SCPI-Server bleibt für diesen Test deaktiviert und ist noch zu prüfen.


Hardwarediagnose 30.11.2026: Der Treiber meldet direkt MAC `66:07:E3:4F:69:22`, W5500-Versionsregister `0x04` und Link `ON`. In mehreren Statusabfragen über mehr als 20 Sekunden blieb die IP jedoch unset. Die früher einmal gemeldete DHCP-Adresse `192.168.178.127` ist daher nicht als aktuelle Adresse zu verwenden; der PC erhielt für sie keinen ARP-Eintrag. DHCP-/Netzweg ist vor dem SCPI-LAN-Test zu klären.


Display-Startdiagnose: Mit angeschlossenem W5500 wurde die EVE-Initialisierung zeitweise unzuverlässig. Firmwarekorrektur: GP17 (Display-CS) und GP22 (W5500-CS) werden als erste Setup-Aktion auf HIGH gesetzt, bevor SPI1 oder EVE initialisiert werden. Pico-Build erfolgreich; die Änderung ist noch nicht hochgeladen, während die Verdrahtung gemessen wird. Für einen definierten Zustand bereits vor Firmwarestart sollte W5500-CS hardwareseitig einen Pull-up nach 3,3 V haben; diese Bestückung ist am Test-Board zu prüfen. GP8/ETH_INT_N muss für den derzeitigen Interruptmodus tatsächlich verbunden sein.


Nach dem Windows-Neustart (30.11.2026) meldet die laufende Interrupt-Firmware nach >40 s weiterhin `SPI OK`, `VERSIONR 0x04`, `link ON`, aber `IP unset`. Das belegt den physikalischen Link, nicht den Empfang von DHCP-Paketen. Der Core registriert bei einem angegebenen INT-Pin den Paketempfang über diesen GPIO; bei `intr=-1` nutzt er seinen vorgesehenen Paket-Polling-Handler. Für die nächste Diagnose ist `intr=-1` in `src/main.cpp` eingestellt und der Pico-Build erfolgreich. Kein Upload durch Codex; der Nutzer übernimmt COM6. Ein früherer Pollingversuch lieferte wegen konkurrierender COM6-Monitore kein verwertbares serielles Ergebnis.
