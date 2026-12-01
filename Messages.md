# Meldungskatalog und Event Log

Aktuelle Schriftvorgabe: Event Log und DataList in Schrift 28, Spaltenkoepfe hellgrau, acht Zeilen mit 36 Pixel Hoehe.

Stand: 01.12.2026. Die verbindliche Code-/Textzuordnung steht in
`src/Core/EventLog.h` (`EventCode`, `GetEventDefinition`). Texte liegen einmalig
im Programm, jeder Ringpuffereintrag speichert nur Code und Laufzeitsekunden.
Das Systemlog speichert und zeigt Informationen, Warnungen und Fehler.
Typanzeige: INFO (weiss), WARN (gelb), ERROR (rot).

| Code | Typ | Text | Auslöser |
| ---: | --- | --- | --- |
| 1 | Info | System started | Systemstart nach Reset |
| 2 | Info | SCPI server ready | TCP-Server beim Start aktiviert |
| 3 | Info | SCPI client connected | Clientverbindung erkannt |
| 4 | Info | SCPI client disconnected | TCP-Trennung erkannt oder Netzwerk neu konfiguriert |
| 5 | Info | IP address assigned | DHCP-/statische Adresse verfügbar |
| 6 | Info | Network settings applied | Netzwerk nach Apply erfolgreich neu gestartet |
| 7 | Info | Ethernet link ON | Linkwechsel auf ON |
| 8 | Warnung | Ethernet link OFF | Linkwechsel auf OFF |
| 101 | Fehler | Core 1 acquisition unavailable | Erfassungsworker startet nicht; synchroner Fallback |
| 102 | Fehler | Settings storage failed | Speichertransport beim Laden nicht verfügbar oder Speichern fehlgeschlagen |
| 103 | Fehler | Network initialization failed | Netzwerkstart/-neustart fehlgeschlagen |
| 104 | Fehler | Network start timed out | Neustart nach Watchdog während Netzwerkstart |
| 105 | Fehler | Network runtime timed out | Neustart nach Laufzeit-Watchdog |
| -113 | Fehler | Undefined header | SCPI-Header unbekannt |
| -221 | Fehler | Settings conflict | SCPI-Befehl kollidiert mit Source-Modus oder laufendem Sweep |
| -222 | Fehler | Data out of range | Ungültiger Modus/Zahlenwert, Bereichsüberschreitung oder überlange SCPI-Zeile |

Code 0 / No error ist nur die leere SCPI-Fehlerantwort und wird nicht automatisch
als Ereignis eingetragen. Meldungstexte sind wie die bestehende GUI auf Englisch.
Neue Ereignisse werden zentral ergänzt; freie Textkopien und Messwertpuffer sind
nicht Bestandteil des Logs. Dies sind die aktuell angebundenen Meldungen, keine
vorweggenommenen Fehlercodes für noch fehlende reale ADC-/DAC-Treiber.

## Speicher und Zeit

SystemClass besitzt genau einen EventLog mit `EventLog::Capacity` (aktuell 64)
Einträgen. Der älteste Eintrag wird bei vollem Puffer überschrieben. Keine
Heap-Allokation und keine Persistenz; nach Systemstart ist das Log neu.
Das Log ist unabhängig vom einzigen Messhistorienpuffer.

Core 0 aktualisiert die Laufzeit aus millis()-Differenzen; der 32-Bit-millis-
Überlauf wird bei laufender Hauptschleife berücksichtigt. Anzeige als hh:mm:ss
mit fortlaufenden Stunden (kein Umbruch nach 24 Stunden). Mangels RTC handelt es
sich um Laufzeit seit dem Start, nicht um Kalenderzeit. Clear setzt die Zeit
nicht zurück.

## Bedienung und Ton

MENU > SYSTEM > Event Log: neueste Ereignisse zuerst, acht Einträge pro Seite.
Newer/Older blättern; bei laufendem Log sind die Seiten live, keine eingefrorene
Kopie. Clear leert nur das Log. MENU/HOME oben; Listenraster wie DataList mit
Laufzeit, Code, Typ und Meldung sowie seitlicher Seitenanzeige. Schrift 28
(statt 26), Zeilenh�he 36 Pixel. Warnungen sind
gelb, Fehler rot; Zeit und Code weiß. Leeres Log: No events.

Jeder abgelehnte SCPI-Befehl wird eingetragen, auch wenn bereits ein anderer
SCPI-Fehler auf seine Abfrage wartet. Eine überlange Zeile erzeugt nur einen
Eintrag; der Rest wird bis LF verworfen. `SYST:ERR?` liest weiterhin genau den
ersten ausstehenden SCPI-Fehler und löscht ihn; Event-Log-Einträge bleiben.
Umgekehrt löscht Clear keinen ausstehenden SCPI-Fehler.

Neue Fehler beantragen einen 80-ms-Fehlerton über die bestehende Beeper-Klasse.
Core 0 löst höchstens einmal pro `SystemClass::ErrorBeepIntervalMs` (1000 ms)
einen Ton aus; keine aufgestaute Folge verzögerter Töne. Informationen und
Warnungen, Clear und reine Fehlerabfragen erzeugen keinen Fehler-Beep.
Der normale Tastenklick dauert 10 ms und bleibt davon unabhängig.

Error beep ON/OFF auf der Event-Log-Seite wirkt nur auf Fehler-Tonanforderungen.
Diese Einstellung ist zunächst ein Laufzeitschalter, Default ON nach Reset,
und wird nicht ins EEPROM geschrieben. KeyClick wird dadurch nicht geändert.

## Prüfung

Hosttests prüfen Ringüberlauf, zeitliche Reihenfolge, leeres Log, Clear ohne
Uhrreset, millis()-Überlauf, unabhängige SCPI-Fehlerabfrage, Wiederholungsfehler,
überlange Zeilen, Tonbegrenzung und Abschaltung. GUI-Hosttest prüft Menüroute,
Paging, Clear, Ton-Schalter und MENU/HOME. Beeper-Timertest prüft den 80-ms-Ton.
Die sichtbare Darstellung und Hörbarkeit sind am Prototype zu kontrollieren.

Pico-Build/Upload erfolgreich: 153.816 Byte statisches RAM (58,7 %), etwa
1.060 Byte mehr als vor dem Event Log. TCP-Test am Prototype: unbekannter
Header und ungültiger Modus erzeugt, erster SCPI-Fehler bleibt erhalten;
überlange Zeile liefert -222, anschließende Abfrage liefert No error.
Netzwerk bleibt bei INIT OK und Link ON. Testeinträge wurden bewusst im Log
belassen, damit Darstellung und Clear direkt am Prototype geprüft werden können.
