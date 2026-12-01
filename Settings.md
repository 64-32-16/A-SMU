# EEPROM-Konfiguration

Stand: 01.12.2026. Aktuelle Nutzerentscheidung: bestätigte Änderungen sofort speichern, Live-Regler erst beim Loslassen. Netzwerkkonfiguration wird erst mit Apply übernommen, gespeichert und anschließend aktiviert.

## Gespeicherte Werte

| Bereich | Inhalt |
| --- | --- |
| Measure Settings | Messfunktion V/I/R/P, U-/I-Range-Modus AUTO/MANUAL, manuelle U-/I-Bereiche, Widerstandsbereich und NPLC |
| Source Settings | Source-Modus, gemeinsame Bereiche, die zwei vorzeichenbehafteten Stellwerte V_SET und I_SET, Output Off State (Z-High/Standard/Zero) |
| System Settings | KeyClick, Backlight-Prozent und Dimmer-Minuten |
| Communication | DHCP (Default) oder feste IPv4-Adresse mit Subnetzmaske und Gateway |

Beim Source-Moduswechsel bleiben die Beträge von V_SET und I_SET erhalten. Der neue Sollwert übernimmt das Vorzeichen des bisherigen aktiven Sollwerts; dadurch bleibt die Ausgangsrichtung erhalten. Source-Zugriffe liefern den vorzeichenbehafteten Stellwert, Limit-Zugriffe seinen Betrag. Limit-Änderungen erhalten das vorhandene Vorzeichen. Es gibt keine getrennten gespeicherten Source-/Limit-Werte. Measure und Source besitzen gemeinsame U/I-Bereiche; diese werden nur einmal gespeichert. Bei AUTO wird der Bereichsmodus gespeichert, nicht der laufend aufgelöste Hardwarebereich. Dieser wird beim Laden aus Sollwerten und Limits neu ermittelt.

Output-State bezeichnet **Output Off State**, nicht den momentanen Ausgangsstatus ON/OFF. Der bestehende GUI-Entwicklungsstart mit eingeschalteter Simulation bleibt erhalten; die Persistenz selbst schaltet keinen Ausgang ein.

Nicht enthalten: Messhistorie, Simulationseinstellungen, Triggerkonfiguration/-anforderungen, Graph-/Histogrammpräferenzen, Sense, Schutz- und Sweep-Einstellungen. Datum/Uhrzeit ist noch nicht einstellbar (RTC nicht angebunden). Kalibrierdaten folgen später mit einem eigenen definierten Format.

## Speichern nach Bestätigung und Loslassen

`SystemClass::ServicePersistentSettings()` beobachtet auf Core 0 den serialisierten persistenten Teil des Systemzustands. **Bestätigte Änderungen werden unmittelbar im nächsten Hauptschleifendurchlauf gespeichert**, nach der Eingabeverarbeitung und vor dem Zeichnen. Die bisherige allgemeine Wartezeit entfällt.

- Buttons und bestätigte Dialogwerte werden direkt übernommen und anschließend gespeichert. Mehrere Setter innerhalb derselben Bedienaktion ergeben einen gemeinsamen Commit.
- Während einer Live-Reglerbewegung meldet die Seite über `SystemClass::BeginSettingsEdit()` eine laufende Bearbeitung. Domainwerte und Anzeige ändern sich weiter live; der Speicher-Service schreibt noch nicht.
- Beim Loslassen beendet `EndSettingsEdit()` die Bearbeitung. Der nächste Service speichert den Endwert genau einmal. Auch das Ausblenden oder erneute Öffnen der System-Settings-Seite beendet eine noch laufende Reglerbearbeitung. Bei verschachtelten Bearbeitungen wird erst nach dem letzten EndSettingsEdit gespeichert.
- Die Helligkeitsbuttons +/− ändern ihren Wert erst beim Loslassen und werden direkt gespeichert. Done schließt lediglich den Reglerdialog.
- Numberpad-Text ist kein Systemzustand. Erst OK übernimmt den Wert; Cancel verursacht keinen Commit.
- Identische oder abgelehnte Werte, laufende Messungen, Auto-Range-Auflösung, Touch-Aktivität und reines Dimmen schreiben nicht ins Flash.
- Endet eine Reglerbewegung wieder beim gespeicherten Ausgangswert, entfällt der Commit. Unberührte Defaults werden nicht bei jedem Start gespeichert.
- Nur nach einem fehlgeschlagenen Commit bleibt eine Wiederholungsfrist von 30 Sekunden (`SettingsPersistence::RetryDelayMs`), damit ein Speicherfehler keine Schreibschleife erzeugt.

GUI-Seiten öffnen/schließen ausschließlich die Bearbeitung im System-Layer und schreiben nie selbst ins EEPROM. Spätere Frontends verwenden dieselbe System-Schnittstelle. Die zwei kleinen serialisierten Vergleichsdatensätze gehören zur Persistenz; sie sind keine Datenquelle für GUI oder Hardware. Es gibt keine zusätzlichen Messwertpuffer.

## Laden und Validierung

Startup: `System.Reset()` → `BeginPersistentSettings(storage)` → Backend aktivieren → GUI verwenden. Feste Setup-Zuweisungen von Modus, Sollwerten und Limits wurden entfernt, damit sie die geladenen Werte nicht überschreiben.

Das explizite Little-Endian-Format (Version 3, 01.12.2026) ist 64 Byte groß und enthält Magic, Version, Datensatzlänge, feste Feldpositionen, 32-Bit-Floats, reservierte Bytes und CRC-32. Es wird kein C++-Objekt mit compilerabhängigem Padding gespeichert. Netzwerkmodus liegt bei Offset 44, IP/Subnetz/Gateway bei 45/49/53, CRC bei 60. Gültige Version-1/2-Datensätze mit 48 Byte werden unter Erhalt der bisherigen Werte geladen und auf Version 3 mit DHCP migriert.

Version 2 und 3 speichern V_SET bei Offset 24 und I_SET bei Offset 32; die ehemaligen Limit-Felder bei 28 und 36 sind reserviert und null. Gültige Version-1-Datensätze werden anhand des gespeicherten Source-Modus migriert: Voltage übernimmt Spannungssollwert und Stromlimit, Current übernimmt Spannungslimit und Stromsollwert. Die beiden damals inaktiven Werte entfallen. Der nächste Speicher-Service schreibt Version 3; Ausgang und Trigger bleiben ausgeschaltet beziehungsweise im Startzustand.

Vor der vollständigen Übernahme werden Struktur, Version, Prüfsumme, Enumerationen, NPLC, Helligkeit, Dimmer und endliche Werte innerhalb der physikalischen Spannungs-/Stromgrenzen geprüft. I_SET kann größer als der ausgewählte Strommessbereich sein; sie werden deshalb gegen die Gerätegrenzen geprüft. Die interaktiven Setter werden beim Laden nicht einzeln durchlaufen, da ihre Preset-/Bereichsnebenwirkungen gespeicherte Werte verändern könnten.

Bei leerem, beschädigtem oder unbekanntem Format bleiben die zuvor gesetzten Defaults aktiv. Ausgangsfreigabe und Triggerzustand werden nicht geladen. Spätere Formaterweiterungen benötigen eine Migration oder einen dokumentierten Default-Fallback.

## Flash und Multicore

`EepromSettingsStorage` verwendet die Arduino-Pico-EEPROM-Emulation. EEPROM.write ändert nur abweichende Bytes im RAM-Abbild; erst EEPROM.commit schreibt ins Flash. Die Bibliothek rundet die angeforderten 64 Bytes auf ein 256-Byte-RAM-Abbild auf. Physisch wird der reservierte 4-KiB-Flash-Sektor gelöscht und programmiert. Dies ist kein EEPROM mit einzeln löschbaren Zellen und kein Wear-Leveling.

Der Commit erfolgt auf Core 0 außerhalb von Erfassungsmutexen und Rendering. Die Framework-Implementierung hält Core 1 während des Flashzugriffs an. Eine kurze Messpause ist möglich; versäumte Termine werden von der Erfassung gezählt. Kein Commit erfolgt direkt im Setter, Dialog, Interrupt oder auf Core 1.

Ein Stromausfall während des Löschens/Programmierens kann den zuletzt gespeicherten Datensatz zerstören; die Prüfung führt dann beim Neustart zu Defaults. Während einer Reglerbewegung und bis zum erfolgreichen Commit sind Änderungen noch nicht dauerhaft gespeichert. Kalibrierung oder garantierter Erhalt des letzten Datensatzes bei Stromausfall benötigen später ein separates Speicher-/Redundanzkonzept.

Quellen: [Arduino-Pico EEPROM](https://arduino-pico.readthedocs.io/en/stable/eeprom.html), [Multicore und Flash](https://arduino-pico.readthedocs.io/en/stable/multicore.html). Die lokal installierte EEPROM.cpp wurde ebenfalls geprüft.

## Dateien und Diagnose

- `src/Core/SettingsPersistence.*`: Format, Validierung, Änderungsvergleich, Commit und Live-Bearbeitungen.
- `src/Core/Hardware/EepromSettingsStorage.h`: EEPROM-Adapter.
- `src/Core/System.h`: zentrale Schnittstelle und Status.
- `src/UI/Pages/SystemSettingsPage.*`: Start/Ende der Helligkeitsregler-Bearbeitung.
- `src/main.cpp`: Laden und Speicher-Service auf Core 0, serielle Lade-/Speicher-/Fehlermeldungen.
- `test/host/settings_persistence.cpp`: Speichermodell, Roundtrip, Schreibzählung, Fehlerfälle.
- `test/host/menu_navigation.cpp`: echte Bedienfolge einschließlich Slider und Numberpad.

GetSettingsStorageStatus liefert NotStarted, Defaults, Loaded, Pending, Saved oder Error. HasPendingSettings meldet ausstehende Änderungen. ServicePersistentSettings liefert true, wenn ein Commit erfolgreich ausgeführt wurde.

## Validierung

01.12.2026: Nutzer bestätigt den Wechsel DHCP -> feste IP -> DHCP mit
Speicherung am Prototype. Hosttests prüfen zusätzlich DHCP-Default, Entwurf
ohne Flashschreibzugriff, ungültige IPv4-Adressen/Subnetzmasken/Gateways,
Apply, Static-/DHCP-Roundtrip und Migration der Versionen 1/2 auf Version 3.

Die Host-Tests prüfen sofortiges Speichern, langes Ziehen ohne Schreibzugriff, einen Commit nach Loslassen, unveränderte Endwerte, Ende der Bearbeitung beim Ausblenden, verschachtelte Bearbeitungen, Roundtrip, gekoppelte Widerstands-Presets, AUTO-Bereiche, ungültige Werte, Schreibfehler/Wiederholung, Zeitüberlauf und CRC-/Versionsprüfung.

Nach der Änderung: Persistenz- und Navigationstests sowie Pico-Build erfolgreich. Build am 28.11.2026: 88.448 Byte statisches RAM (33,7 %), 175.368 Byte Flash; zusätzlich 256 Byte EEPROM-Abbild auf dem Heap. Die statische RAM-Belegung ist gegenüber der vorherigen Persistenzversion unverändert.

Die Tests verwenden einen Speicheradapter. Echte Flash-Schreibzyklen, Neustart und Stromunterbrechung während eines Commits sind noch am Pico zu prüfen. Es wurde kein Firmware-Upload durchgeführt.

## Speichern und Tastenton

Der Flash-Commit sperrt kurzzeitig Interrupts. Die Hauptschleife startet ihn daher erst, wenn der laufende Beeper-Ton beendet ist (normaler Klick: 20 ms). Es gibt keine blockierende Wartefunktion und keinen festen Speicher-Timer. NumberPad-Ziffern bleiben lokale Eingaben; erst OK uebernimmt den Wert.
