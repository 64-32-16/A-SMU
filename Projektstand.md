# A-SMU â€“ aktueller Softwarestand

Stand: **28. November 2026**, einschlieÃŸlich der neuen Triggersteuerung. Diese Ãœbersicht beschreibt den aktuellen Arbeitsstand im Quellcode; einige Ã„nderungen sind noch nicht eingecheckt.

Die Firmware besitzt Touch-GUI, simulierte SMU, gemeinsame Messwertauswertungen, zentrale Triggersteuerung und einen linearen Sweep. Reale ADC/DAC-Ansteuerung und SCPI sind noch offen.

## 1. MenÃ¼ und Pages

Die Hauptansicht (`MainPage`) bÃ¼ndelt Messwertanzeige, Source-Bedienung, Graph und Statistik. Messfunktionen sind Spannung, Strom, Widerstand und Leistung. Sollwerte, Limits und Bereiche werden Ã¼ber gemeinsame Dialoge eingestellt.

Das VollbildmenÃ¼ (`MenuPage`) zeigt vier Funktionsspalten:

| MenÃ¼pfad | Seite / Funktion | Aktueller Stand |
| --- | --- | --- |
| Source â†’ Settings | `SourceSettingsPage` | Source Function, Range, Limit und Output Off State; gemeinsame Einstellungen und Dialoge mit Main |
| Source > Sweep | Implementiert | Linearer U/I-Sweep mit Start/Abort; siehe [Sweep.md](Sweep.md) |
| Measure â†’ Settings | `MeasureSettingsPage` | U/I-Bereiche, NPLC, nominale Rate und Zeit pro Kanal |
| Measure â†’ Reading Buffers | Platzhalter | Die Messhistorie selbst existiert bereits; eine eigene Konfigurationsseite fehlt |
| Measure â†’ Trigger | `TriggerPage` | AUTO, MANUAL, TIMER; Arm/Start, Stop, EinzelauslÃ¶sung und Intervall |
| Views â†’ Graph | `GraphPage` | Zeitkurven und I(V), Kurvenauswahl, Skalierung, Zoom/Pan und Cursor |
| Views â†’ Histogram | `HistogramPage` | HÃ¤ufigkeitsverteilung aus der gemeinsamen Messhistorie, Klassen und Skalierung |
| Views â†’ Reading Table | `ReadingTablePage` | Messwerte mit Zeit/Index, BlÃ¤ttern, HOLD und Vorschau |
| System â†’ Event Log | Platzhalter | Noch nicht implementiert |
| System â†’ Communication | Platzhalter | Noch keine Kommunikations-/SCPI-Bedienseite |
| System â†’ Settings | `SystemSettingsPage` | Tastenton, Hintergrundbeleuchtung und InaktivitÃ¤ts-Dimmer; Datum/Uhrzeit noch offen |
| System â†’ Calibration | Platzhalter | Noch nicht implementiert |
| System â†’ Info | `InfoPage` | GerÃ¤teinformationen, Messbereiche und Firmware-Build |
| Simulation, unter der System-Spalte | `SimulationPage` | Simulation ein/aus, Lastmodell, Widerstand und verfÃ¼gbare U/I-Bereiche |

Die eigenstÃ¤ndigen MenÃ¼gruppen **TRIGGER** und **SCRIPTS** sind ausgeblendet. Die neue Triggersteuerung befindet sich unter **Measure â†’ Trigger**. Der Ã¤ltere Trigger-Tab innerhalb der Graph-Seite enthÃ¤lt weiterhin deaktivierte Platzhalter und ist noch nicht mit ihr verbunden.

BACK fÃ¼hrt von den MenÃ¼seiten zum MenÃ¼, HOME zur Hauptansicht. Die bloÃŸe Navigation stoppt weder Messung noch Ausgang.

## 2. Software-Schichten

| Bereich | Aufgabe |
| --- | --- |
| `src/main.cpp` | Instanzen, Seitenwechsel, Dialogverdrahtung, Initialisierung und Schleifen beider Prozessorkerne |
| `src/Core/System.*` | Zentrale Hoheit Ã¼ber GerÃ¤tezustand und Einstellungen; Schnittstelle fÃ¼r GUI und spÃ¤tere Fernsteuerung |
| `src/Core/Trigger.h` | Backend-unabhÃ¤ngige Triggerplanung fÃ¼r AUTO, MANUAL und TIMER |
| `src/Core/Hardware/` | Backend-Schnittstelle, Simulation, Erfassung und Transport zwischen den Kernen |
| `src/Core/Buffer.*` | Einziger maÃŸgeblicher Messwertringpuffer und Statistik |
| `src/UI/Pages/` | Vollbildseiten |
| `src/UI/Panels/` | Zusammengesetzte Bedienbereiche, Popups und Eingabedialoge |
| `src/UI/Controls/` | Wiederverwendbare Bedienelemente wie Buttons, Labels und Tabs |
| `src/UI/Core/` | GUI-Grundklassen, Darstellung, Touch-Verarbeitung, Graph-/Tabellenzustand und Formatierung |

Grundregel: Die GUI liest Domain-Werte aus `SystemClass` und Ã¤ndert sie Ã¼ber dessen Setter. Lokaler UI-Zustand ist fÃ¼r Interaktion und Darstellung vorgesehen, etwa Fokus, Texteingabe und Zoom. HardwareabhÃ¤ngige Grafikoperationen bleiben in `GDClass`.

## 3. Aufteilung der RP2040-Kerne

| Core 0 | Core 1 |
| --- | --- |
| GUI, EVE-Display und Touch | Simulierte Hardware und Messwerterfassung |
| `SystemClass` und alleinige Messhistorie | Triggerplanung im Erfassungspfad |
| VerÃ¶ffentlichung neuer Messwerte | Schreiben in die begrenzte Transport-FIFO |
| Statistik und Graphaufbereitung | SpÃ¤ter ADC/DAC, Hardware-Bereichsumschaltung und Sweep-Timing |
| USB, Beeper; spÃ¤ter W5500 | Kein Zugriff auf GUI, USB, SystemClass oder Historie |

SPI1 gehÃ¶rt zu Core 0 (Display, spÃ¤ter W5500). SPI0 und IÂ²C0 sind fÃ¼r die reale SMU-Hardware auf Core 1 vorgesehen; die Simulation aktiviert diese Schnittstellen noch nicht. Core 1 besitzt einen separaten 8-KiB-Stack.

Eine mutexgeschÃ¼tzte Konfigurations-Mailbox Ã¼bertrÃ¤gt Einstellungen. Revisionen verhindern die VerÃ¶ffentlichung veralteter Ergebnisse; OFF bleibt bis zur Ãœbernahme verriegelt. Falls Core 1 beim Start nicht bereit wird, existiert ein gemeldeter synchroner Simulations-Fallback.

## 4. Messpfad und Speicher

```text
GUI / kÃ¼nftig SCPI oder Sweep
              â†“
    SystemClass: Einstellungen und Befehle
              â†“ Konfigurations-Mailbox
    Core 1: Trigger â†’ Backend â†’ U/I-Messwert
              â†“ Transport-FIFO, 256 Samples
    Core 0: SystemClass â†’ Ringpuffer, 1024 Samples
              â†“ nicht besitzende BufferViews
    Anzeige / Graph / Histogramm / Tabelle / Statistik
```

Ein Sample enthÃ¤lt U, I, Zeitstempel und Status in 16 Byte. Leistung und Widerstand werden daraus abgeleitet. Die Historie wird ausschlieÃŸlich auf Core 0 aktualisiert und bleibt wÃ¤hrend des Zeichnens stabil.

Live-Ansichten lesen ohne vollstÃ¤ndige Pufferkopien. Die Reading Table darf eine begrenzte HOLD-Seite mit 50 Samples behalten. Bei voller Transport-FIFO wird der Ã¤lteste ausstehende Wert verworfen und der Verlust gezÃ¤hlt. VersÃ¤umte Erfassungstermine werden ebenfalls gezÃ¤hlt; es entstehen keine kÃ¼nstlichen Nachholwerte.

## 5. Vorhandene Mess- und Bedienfunktionen

- **Simulation:** Spannungs- und Stromquelle mit Compliance, CV/CC, bipolaren Sollwerten, Widerstand, Leerlauf und Kurzschluss sowie reproduzierbarem Messrauschen.
- **Messbereiche:** U: 5 V / 30 V; I: 10 ÂµA / 1 mA / 100 mA / 1 A. Automatische und manuelle Bereichswahl; verfÃ¼gbare Bereiche sind in der Simulation konfigurierbar.
- **Erfassungsrate:** NPLC-Profile 0,01 / 0,1 / 0,5 / 1 / 5 / 10 bei fester 50-Hz-Grundlage. Nominal etwa 2500 bis 2,5 vollstÃ¤ndige U/I-Paare pro Sekunde; reale Hardware benÃ¶tigt gegebenenfalls zusÃ¤tzliche Einschwingzeit.
- **AUTO:** kontinuierliche Erfassung mit der eingestellten Rate.
- **MANUAL:** Nach Moduswahl direkt bereit, ohne Arm-Schritt und ohne automatische Messung; jeder Trigger fordert ein U/I-Paar an. Mehrfachanforderungen bleiben einzeln erhalten.
- **TIMER:** sofortige erste Messung nach Start, danach im Intervall; Intervall mindestens eine Paardauer, hÃ¶chstens 30 Minuten.
- **Auswertung:** Minimum, Maximum, Mittelwert, Spitze-Spitze und Standardabweichung fÃ¼r U/I/P/R; Behandlung ungÃ¼ltiger Widerstandswerte.
- **Graph:** gemeinsame Darstellung, feste Zeitachse ab t=0 mit schrittweisem Weiterschieben, Auswahl jedes zweiten Samples fÃ¼r die Darstellung; die vollstÃ¤ndige gespeicherte Historie bleibt fÃ¼r Auswertungen verfÃ¼gbar.
- **Bedienung:** gemeinsame numerische Eingaben und Bereichsdialoge, modale Hintergrundsperre, Touch-/Mehrfingerbedienung in den betreffenden Ansichten, Tastenton, Helligkeit und Dimmer mit abgefangenem Aufweck-Touch.

Die Seiten verwenden den gemeinsamen MenÃ¼stil mit Navigation oben. Dialoge orientieren sich am SET-LIMIT-Dialog. MessgrÃ¶ÃŸenfarben sind zentral festgelegt: U grÃ¼n, I cyan, P gelb, R rosa/lila; siehe StyleGuide fÃ¼r den Umsetzungsstand einzelner Ansichten.

## 6. Offene grÃ¶ÃŸere Bausteine

1. Reale ADC-/DAC-/Expander-Treiber einschlieÃŸlich Bereichsumschaltung und korrekter Wandlungs-/Einschwingzeiten.
2. Physische Umsetzung von Ausgangszustaenden und Schutzfunktionen.
3. Sweep-Erweiterungen: externe Trigger, Wiederholungen und logarithmische Verteilung.
4. SCPI und Kommunikation; Nutzung derselben zentralen System-/Triggerbefehle.
5. Kalibrierung, Ereignisprotokoll und eigene Buffer-Konfiguration. Measure-/Source-/System-Einstellungen werden bereits per EEPROM-Emulation gespeichert.
6. Anbindung beziehungsweise Bereinigung Ã¤lterer UI-Platzhalter, insbesondere Graph â†’ Trigger.

## 7. Letzte PrÃ¼fung

Nach der Trigger-Erweiterung bestanden die Host-Tests fÃ¼r Erfassung, Multicore-Transport, MenÃ¼navigation, Hardware-Simulation, Messbereiche, Statistik und Graphen. Der Pico-Build war erfolgreich: **88.028 Byte RAM (33,6 %)** und **172.948 Byte Flash**. Die Trigger-Erweiterung benÃ¶tigt gegenÃ¼ber dem vorher protokollierten Multicore-Build rund 2,3 KiB zusÃ¤tzliches RAM.

Die neue Triggerseite wurde noch nicht abschlieÃŸend am physischen Display geprÃ¼ft. Host-Tests und Simulation ersetzen keine PrÃ¼fung der realen Messhardware. FÃ¼r diese Bestandsaufnahme wurde der aktuelle Quellcode gelesen; Builds und Tests wurden nicht erneut ausgefÃ¼hrt.

WeiterfÃ¼hrend: [Systemregeln und Architektur](system.md), [Hardware](Hardware.md), [GUI-Stil](StyleGuide.md), [Triggersteuerung](Trigger.md), [Touch-/Render-Timing](TouchTiming.md).


## Ergänzung: EEPROM-Konfiguration

Measure-Funktion/Bereiche/NPLC, Source-Modus/Bereiche/Sollwerte/Limits/Output-Off-State und alle derzeit einstellbaren System-Settings werden beim Start geladen. Bestätigte Änderungen werden direkt gespeichert, Regleränderungen erst beim Loslassen. Versions- und CRC-Prüfung schützen vor der Übernahme ungültiger Datensätze. Kalibrierung folgt später; siehe [Settings.md](Settings.md).
