# Triggersteuerung

Stand: 05.12.2026.

## Bedienung

MENU > MEASURE > Trigger oeffnet die gemeinsame Triggerseite.

Die Konfiguration befindet sich unter MENU > MEASURE > Trigger. AUTO zeigt nur die Moduswahl; MANUAL zeigt zusaetzlich einen Trigger-Button; TIMER zeigt Timerintervall und Start. Unpassende Felder und Buttons sind vollstaendig ausgeblendet. Auf Main ist der Trigger-Button zwischen Range und Measure ausschliesslich in MANUAL sichtbar und ohne Backend deaktiviert. Graph und Histogramm haben keinen Trigger-Tab.

- AUTO ist der Standard und misst kontinuierlich mit der NPLC-Erfassungsrate.
- Graphen auf Main und unter MENU > Views > Graph zeigen im Modus MANUAL jeden Messwert, auch bei Lines und Both. Die Auswahl jedes zweiten Wertes bleibt auf AUTO/TIMER beschraenkt.
- MANUAL: Die Moduswahl wartet direkt auf einen Triggerimpuls, ohne eine Messung auszufuehren. Es gibt keinen Arm-/Start-/Stop-Schritt. Jeder Druck auf Trigger fordert genau ein vollstaendiges U/I-Paar an. Mehrere Anforderungen bleiben einzeln erhalten und werden maximal mit der NPLC-Rate abgearbeitet.
- TIMER: Start fordert sofort die erste Messung an; danach gilt das eingestellte Intervall. Waehrend die Folge laeuft, bleibt Start sichtbar deaktiviert. Modus- oder Intervallaenderung beendet die Folge; es gibt keinen zusaetzlichen Stop-Button. Wiederholtes Start ueber die API startet eine laufende Folge nicht neu.
- Modus- oder Intervallaenderungen verwerfen offene Anforderungen und stoppen TIMER. MANUAL wartet immer direkt auf neue Triggerimpulse. MENU/HOME lassen den Triggerzustand unveraendert. Ausgang und Triggerbereitschaft sind unabhaengig: Auch bei ausgeschaltetem Ausgang kann gemessen werden.
- Das Timerintervall wird in Sekunden eingegeben, intern in Mikrosekunden gespeichert. Es liegt zwischen der aktuellen U/I-Paardauer und TriggerSettings::MaxIntervalUs (30 Minuten). Ein NPLC-Wechsel, dessen Paardauer das konfigurierte Timerintervall ueberschreiten wuerde, wird abgelehnt. Beim Wechsel von AUTO/MANUAL zu TIMER wird ein inzwischen zu kleines Intervall auf die aktuelle Paardauer angehoben.
- Ohne Backend sind Trigger/Start gesperrt. Ein Backendwechsel verwirft offene Anforderungen und stoppt TIMER; MANUAL ist mit dem neuen Backend sofort wieder bereit.

## Architektur und Erweiterung

SystemClass besitzt die TriggerSettings. SetTriggerMode, SetTriggerIntervalUs, StartTrigger, StopTrigger und TriggerMeasurement sind die gemeinsamen Einstiegspunkte fuer GUI und SCPI; ihre bool-Rueckgaben melden die Annahme einer Einstellung/Anforderung, nicht den Abschluss einer Hardwaremessung. StartTrigger startet ausschliesslich TIMER. StopTrigger stoppt TIMER beziehungsweise verwirft offene manuelle Anforderungen; MANUAL bleibt fuer neue Impulse bereit. SCPI verwendet dieselben SystemClass-Einstiegspunkte; siehe [SCPI.md](SCPI.md). Sweep nutzt den eigenen Ablaufcontroller im gemeinsamen Erfassungsworker.

TriggerController ist eine backend- und GUI-unabhaengige Zeitplanung. Er wird im bestehenden AcquisitionCore auf Core 1 ausgefuehrt; der vorhandene synchrone Fallback verwendet dieselbe Klasse. Es entsteht kein zweiter Erfassungsworker. Die Simulation liefert weiter Hardware::Measurement, die vorhandene 256-Sample-FIFO transportiert die Werte, ausschliesslich SystemClass publiziert auf Core 0 in die bestehende Historie.

Die Mailbox uebertraegt einen kumulativen Zaehler manueller Anforderungen. Nur dessen Aenderung verwirft weder FIFO-Werte noch laufende Ergebnisse und erhoeht keine Konfigurationsrevision. Generationen unterscheiden Start/Stop/Moduswechsel. Die eigentliche Triggerplanung bleibt ausschliesslich beim Erfassungseigentuemer; Core 0 greift nicht auf deren Laufzustand zu.

TIMER/AUTO behalten ihren Zeitraster bei. Verspaetete Termine erzeugen einen echten Messwert und zaehlen ausgelassene Termine, keine erfundenen Nachholwerte. Ein faelliges Ereignis bleibt bis zur erfolgreichen Backend-Read-Rueckgabe offen. Bei realen ADCs bedeutet sofortiger Start daher keine Messung ohne Wandlungszeit. Der spaetere Hardwaretreiber muss die Wandlung passend starten und ein vollstaendiges Paar quittieren; Sweep-Schritte brauchen zusaetzlich explizite Abschlussquittungen.

Die vorhandene FIFO-Ueberlaufregel (aeltesten Wert verwerfen und Verlust zaehlen) und das Verwerfen veralteter Werte bei Hardware-Konfigurationswechseln bleiben bestehen. Eine angenommene Ausloesung garantiert daher keine verlustfreie Aufzeichnung bei Ueberlauf oder gleichzeitigem Konfigurationswechsel. Buffer Clear leert aktiven Messring, Sweep-Archiv und FIFO; ein laufender Sweep wird zuvor abgebrochen. AUTO/MANUAL/TIMER werden dabei nicht umgeschaltet. Fuer einen definierten Neubeginn zuerst Stop ausfuehren.

## Pruefung

Host-Tests pruefen AUTO-Raten, MANUAL ohne Ausloesung bei der Moduswahl und sofortige Bereitschaft nach Backendwechsel, Mehrfachausloesungen durch die Mailbox, Stop, TIMER-Sofortmessung, Intervallgrenzen, verspaetete Termine, Zeitueberlauf, synchronen Fallback und den vorhandenen Multicore-Transport. Der Navigationstest prueft den neuen Menueeintrag, direkte manuelle Ausloesung ohne Arm-Button und die Sperre des Hintergrunds bei der Intervall-Eingabe.

Der Pico-Build wird mit PlatformIO geprueft. Die abschliessende Darstellung und Touchbedienung am physischen Display sowie reale ADC/DAC-Wandlungen sind damit noch nicht verifiziert.

Build-Ergebnis der urspruenglichen Trigger-Erweiterung am 28.11.2026: Pico erfolgreich, RAM 88.028 / 262.144 Byte (33,6 %), Flash 172.948 Byte. Gegenueber dem protokollierten Multicore-Build (85.672 Byte RAM) sind dies +2.356 Byte; kein zusaetzlicher Messwertpuffer. Host-Suiten acquisition, multicore, menu_navigation, hardware, current_ranges, statistics und graph erfolgreich.

## SWEEP als vierter Modus

Die Modusauswahl bietet AUTO, MANUAL, TIMER und SWEEP. SWEEP allein startet keine Messung (IDLE). Der Button Sweep settings oeffnet die vorhandene Source-Sweep-Seite. Start dort aktiviert immer SWEEP und beginnt den Lauf (RUN). Nach Abschluss oder Abort bleibt SWEEP ausgewaehlt (IDLE), Ausgang aus und Verlauf erhalten. Die Wahl eines anderen Modus beendet einen laufenden Sweep; AUTO nimmt die kontinuierliche Erfassung auf, MANUAL wartet und TIMER wartet auf Start. Der Ausgang bleibt nach dem Abbruch aus. Der normale TriggerController erzeugt im Modus SWEEP keine Messungen; der SweepController nutzt weiterhin denselben Erfassungsweg.


## OUTPUT ON nach Sweep - 05.12.2026

Ein erfolgreicher SetOutputOn(true)-Aufruf nach Abschluss oder Abort archiviert
zentral den Sweep und setzt die Aufzeichnung im bestehenden Live-Ring fort. Ein wartender SWEEP-Modus
wechselt dabei zu AUTO. Die Wahl von AUTO allein aktualisiert zwar Live-Werte,
loest diesen Archiv-/Pufferwechsel aber noch nicht aus. Wiederholtes ON im
Live-Betrieb setzt die Zeitbasis nicht zurueck. Boot-Start oder BOOT ERROR
verhindern den gesamten ON-Uebergang; Daten und Zeitbasis bleiben erhalten.
CLEAR BUFFER und System-Reset setzen den Zeitursprung zurueck. Jeder
erfolgreiche Sweep-Start ruft ebenfalls CLEAR BUFFER auf und beginnt bei t=0. Die monotone
Messzeit genuegt dafuer, eine RTC-Uhrzeit wird nicht benoetigt.
Details zu Archiv, CLEAR und Graph-Verhalten stehen in [Sweep.md](Sweep.md).
