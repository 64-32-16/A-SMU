# Linearer Sweep

Stand: 05.12.2026. Implementierung mit dem Simulationsbackend.

## Bedienung

Unter **MENU → Source → Sweep** stehen Spannungs- oder Stromquelle, Startwert,
Endwert, Punktzahl, Einschwingzeit und das jeweils gegenüberliegende Limit bereit.
Die Punktzahl umfasst beide Endpunkte (2 bis zur zentralen Historienkapazität,
aktuell 1024). Absteigende und negative Verläufe sind möglich. Die Schrittweite
berechnet sich aus `(Ende - Start) / (Punkte - 1)`.

**Start** leert die bisherige Historie, schaltet den Ausgang ein und startet einen
einmaligen Lauf. Der Button wechselt zu **Abort**. Einstellungen sind während des
Laufs gesperrt; Navigation zu Home, Graph oder anderen Ansichten bleibt möglich.
Die Einschwingzeit gilt nach jedem Sollwertwechsel, auch am ersten Punkt. Danach
folgt die Messdauer des vorhandenen NPLC-Profils für ein U/I-Messpaar.

Bei Compliance wird weitergemessen. Bei einem gemeldeten Backendfehler endet der
Lauf. Abschluss und Abbruch schalten den Ausgang aus; die erfassten Punkte bleiben
erhalten. Gueltige OFF-Messwerte aktualisieren HOME weiter, ohne den Sweep zu
veraendern. Ein erfolgreiches **OUTPUT ON** verwendet die aktuellen manuellen
Sollwerte, Bereiche und Compliance. Aus dem wartenden SWEEP-Modus wird AUTO;
der Graph fuehrt seine bisherige Zeitachse und Aufzeichnung fort.
Jeder erfolgreiche Sweep-Start ruft CLEAR BUFFER auf: Messpunkte und altes
Archiv werden geloescht, der erste neue Sweep-Punkt beginnt bei t=0.
Auch ausdrueckliches CLEAR BUFFER und System-Reset setzen den Zeitursprung zurueck.

## Live-Zeitreihe und gespeicherter Sweep

Bis OUTPUT ON zeigen Graph und Pufferstatistik den abgeschlossenen oder
abgebrochenen Sweep. Beim erfolgreichen Einschalten archiviert `SystemClass`
die Sweep-Punkte einmal und haengt neue Live-Messungen an den aktiven Ring an.
HOME-Graph, MENU/Graph und Pufferstatistik verwenden diesen fortgefuehrten Puffer.
Zeitursprung, vergangene OFF-Zeit und manueller Zoom bleiben erhalten, auch bei
zuvor versteckten Ansichten. Ein reiner Trigger-Moduswechsel archiviert den
Sweep noch nicht.

Das zentrale Archiv bleibt bis CLEAR, Reset oder einem neuen Sweep erhalten,
auch bei mehrfacher Ueberschreibung des Live-Rings. `GetSweepHistory()` liefert
eine lesende Sicht auf den aktiven oder archivierten Sweep. Das Archiv ist
RAM-Datenhaltung, keine Speicherung im EEPROM. Eine Auswahl des Archivs in der
GUI oder ein eigener SCPI-Archivabruf wurde mit dieser Aenderung nicht ergaenzt.

Boot-Start und BOOT ERROR sperren OUTPUT ON und Sweep-Start. Ein abgewiesenes
ON veraendert weder Daten noch Zeitbasis. Eine neue Boot-Fehlermeldung schaltet
zentral ab und bricht einen laufenden Sweep unter Erhalt seiner Punkte ab.
WARNING erlaubt OUTPUT ON nach abgeschlossenem Boot.

## Home-Status

| Anzeige | Bedeutung |
| --- | --- |
| CONT | Kontinuierliche AUTO-Erfassung |
| WAIT | Manueller Modus wartet auf einen Trigger |
| RUN | Sweep, gestarteter Timer oder ausstehende manuelle Messung |
| IDLE | Kein Backend, Timer nicht gestartet oder Sweep beendet/abgebrochen |

RUN bleibt auch während Einschwingzeit und Timerintervallen sichtbar.

## Architektur

`SystemClass` besitzt SweepSettings, Befehls-ID und quittierten Fortschritt.
`Hardware::SweepController` führt den Ablauf im vorhandenen Erfassungsworker auf
Core 1 aus. Der synchrone Fallback verwendet denselben Controller. GUI und
SCPI-Kommandos nutzen SetSweepSettings, StartSweep, AbortSweep und SetOutputOn.
HOME und Graph lesen den gemeinsamen aktuellen Geraetezustand; eigene Kopien
von Ausgangszustand, Sollwerten und Bereichen sind nicht vorgesehen.

Es gibt genau eine Transport-FIFO, einen aktiven Messring und ein auf
`BufferClass::Capacity` begrenztes Sweep-Archiv in SystemClass auf Core 0.
Das Archiv benoetigt 16 KiB zusaetzlichen RAM, keinen zweiten Erfassungsworker
und keinen weiteren Live-Ring. Beim Uebergang zur Live-Aufzeichnung verwirft Worker-Clear
alte FIFO-Werte und veraltete laufende Ergebnisse. Eine volle FIFO
pausiert die Sweep-Erfassung, ohne Punkte zu verwerfen; dadurch kann sich ein Lauf
verlängern. Normale kontinuierliche Erfassung behält ihre bisherige Overflow-Regel.
Befehls-IDs und die bestehende Revisionsprüfung verhindern veraltete Ergebnisse
nach Abbruch oder Neustart. Der Fortschritt wird gemeinsam mit der FIFO übertragen.
Graphen zeichnen jeden Sweep-Messpunkt, ohne die normale Halbierung der Anzeige.

AUTO-Messbereiche werden vor dem Lauf passend zum gesamten Sweep ausgewählt und
bleiben währenddessen fest. Manuelle Bereiche bleiben erhalten; Übersteuerung
wird über bestehende Messwertflags angezeigt. Sweep-Sollwerte überschreiben nicht
die gespeicherten Source-Einstellungen und lösen keine EEPROM-Schreibfolge aus.
Sweep-Parameter selbst sind in dieser Version noch nicht persistent.

## Grenzen und Prüfung

Implementiert ist ein einmaliger linearer Sweep ohne externe Schritttrigger,
Wiederholungen oder logarithmische Verteilung. Reale ADC/DAC-Treiber sind
noch nicht vorhanden; SCPI ist implementiert, siehe [SCPI.md](SCPI.md).
Der Simulator unterstützt Spannungs- und Stromquelle mit
Widerstand, Leerlauf, Kurzschluss und dem jeweiligen Compliance-Limit.

Host-Tests prüfen Endpunkte, Strom-/Spannungsbetrieb, Compliance, absteigende
Verläufe, NPLC plus Einschwingzeit, volle FIFO, alle Historienpunkte, Abbruch,
Neustart, Zeitüberlauf und Status. UI-Tests prüfen Menüroute, Start/Abort,
Einstellungssperre und modale Eingabe. Die Darstellung ist am Display zu prüfen.

Start, End und Limit verwenden dieselbe NumberPad-Instanz wie Home, mit Vorzeichen und V/mV/uV beziehungsweise A/mA/uA. OK schreibt nur die Sweep-Konfiguration; Cancel verwirft die Eingabe. Punkte und Einschwingzeit verwenden den vorhandenen NumericEntryDialog.

## Modusauswahl

MENU > Measure > Trigger bietet SWEEP als vierten Modus und einen direkten Link zu den Sweep-Einstellungen. Start aktiviert automatisch SWEEP. Nach Ende oder Abort bleibt dieser Modus auf IDLE. Gueltige OFF-Messwerte werden live aktualisiert, ohne die Sweep-Historie zu erweitern. OUTPUT ON wechselt aus dem wartenden SWEEP-Modus zu AUTO und setzt die Aufzeichnung mit unveraenderter Zeitbasis fort. AUTO waehlen aktiviert die kontinuierliche Live-Erfassung ebenfalls, gibt allein aber die Historienaufzeichnung nach einem Sweep noch nicht frei; bei einem noch laufenden Sweep wird zuvor abgebrochen und der Ausgang ausgeschaltet.

## Dioden-Testlast

Unter MENU > Simulation steht Load > Diode bereit. Positive Spannung
liegt in Durchlassrichtung an. Das feste illustrative Modell verwendet
I = Is * (exp(Uj / nVt) - 1), U = Uj + I * Rs mit Is = 1 nA,
nVt = 40 mV und Rs = 5 Ohm. Es gibt keinen Sperrdurchbruch, keine Kapazitaet
und keine Temperaturdynamik. Der Widerstandswert der Resistor-Last bleibt separat.
Die Spannungsloesung verwendet eine begrenzte Iteration ohne Exponentialueberlauf;
Stromquellenbetrieb nutzt die inverse Kennlinie innerhalb des Spannungslimits.
Nicht erreichbare negative Quellstroeme laufen ins Spannungslimit. Stromlimit,
Spannungslimit, Output-OFF, Bereichsflags und Messrauschen bleiben wirksam.

Zum Testen: Simulation ON, Last Diode; Spannungssweep -1 V bis +1 V,
101 Punkte, 10 mA Limit. Im Graph I(V) waehlen. Die Durchlasskennlinie steigt
nahe 0,6 bis 0,7 V an; bei 10 mA liegen etwa 0,695 V an. Unter Compliance
fallen weitere Sollwertschritte auf nahezu denselben gemessenen U/I-Punkt.
