# A-SMU System Rules

## Fortlaufende Zeitachse nach Sweep - 05.12.2026

Nutzerkorrektur: OUTPUT ON nach Sweep-Ende oder Abort fuehrt die Zeitachse
und den aktiven Messring fort. SystemClass archiviert die Sweep-Punkte einmal
und gibt die Live-Aufzeichnung frei, ohne den Ring oder seinen Zeitursprung
zurueckzusetzen. Die OFF-Zeit bleibt als verstrichene Zeit sichtbar. Ein erneuter
Sweep ruft ClearMeasurementBuffer auf und loescht damit Messpunkte, Archiv
und Zeitursprung. Ebenso setzen ausdrueckliches CLEAR BUFFER und System-Reset
den Zeitursprung zurueck; die
erste folgende gueltige Messung definiert dann t=0. Ein Ringumlauf aendert den
Ursprung nicht. Die vorhandenen monotonen Millisekunden genuegen; die RTC wird
hier nicht verwendet. Datums-/Uhrzeitanzeige ist eine separate Funktion.

GUI, SCPI und Simulationsaktivierung verwenden denselben SetOutputOn-Uebergang.
HOME und Graph halten keine eigenen Kopien von Ausgang, Sollwerten oder Bereichen.
ReportBootCheck schaltet weiterhin ueber diesen zentralen Pfad ab. Ein durch
Boot-Start/ERROR abgewiesenes ON veraendert weder Historie noch Zeitbasis.

GetSweepHistory liefert eine nicht besitzende Sicht auf den aktiven oder
archivierten Sweep. Das auf BufferClass::Capacity begrenzte zentrale Archiv
bleibt bis CLEAR, Reset oder einem neuen Sweep erhalten, auch wenn der Live-Ring
mehrfach umlaeuft. Es gibt keinen zweiten Live-Ring und keine Messdatenkopien
in den Ansichten. Das Archiv ist die Ausnahme zur frueheren Ein-Puffer-Regel.
Eine GUI-Archivwahl oder eigene SCPI-Archivabfrage ist nicht implementiert.

Beim ON-Uebergang bleiben manuelle Graph-Ansichten erhalten. Worker-Clear
verwirft alte FIFO-/in-flight-Messungen, ohne die Historie zu loeschen.
IsSweepBufferActive unterscheidet den aktiven Sweep von einem lediglich
vorhandenen Archiv. Der Graph zeichnet nach ON wieder die normale Live-Auswahl.

Host-Regressionen pruefen SCPI/Worker, alle OFF-Modi, Ringumlauf, fortlaufende
Zeitachsen, manuelle Ansichten, CLEAR, Boot-Sperre und Sweep. Der grosse
Graph-Host-Test nutzt wegen vieler lokaler SystemClass-Instanzen 2 MiB
Windows-Teststack; die Firmware-Stacks bleiben unveraendert. Das Archiv
benoetigt 16 KiB in der globalen SystemClass, nicht auf einem Core-Stack.

## BootManager und Startbildschirm - 04.12.2026

Der Startbildschirm wird als native EVE-Vektorgrafik mit Text, Flaechen,
Statussymbolen und Fortschrittsbalken gezeichnet, nicht als Bitmap. Die
Gestaltung verwendet nach Nutzerkorrektur den HOME-Stil: schwarzer Hintergrund,
gemeinsamer petrolfarbener Kopf (MenuPageStyle::TitleFrame), gruene/blaue
Akzente aus Theme, Schrift 28 und 36 Pixel Zeilenabstand. Das Logo verwendet
den nativen Font 31; keine unzugeordneten erweiterten Font-Handles beim Boot.
Alle Grafikoperationen laufen ueber GDClass auf Core 0.

SystemClass besitzt den BootManager als einzige Quelle fuer Boot-Ergebnisse.
BootManager.h enthaelt die feste Komponentenliste und Zustandsauswertung;
BootManager::Draw in UI/BootScreen.cpp zeichnet diese Ergebnisse ohne eigene
GUI-Zustandskopie. Kuenftige Komponentenpruefungen melden ihr Ergebnis ueber
SystemClass::ReportBootCheck(Component, Result).

- BeginBoot aktiviert die Startsperre vor der Hardwareinitialisierung und
  schaltet einen eventuell aktiven Ausgang aus. OUTPUT ON und Sweep-Start
  sind bis CompleteBoot gesperrt. BeginBoot ist keine Fehlerquittierung.
- Result unterscheidet Pending, Running, Ok, NotChecked, Warning und Error.
  Der Gesamtstatus ist NotStarted, Starting, Ready, Warning oder Error;
  Error hat Vorrang. NotStarted dient isolierten System-/Host-Instanzen;
  der Firmware-Einstieg ruft immer zuerst BeginBoot auf.
- ERROR verriegelt OUTPUT ON bis zum Neustart. Ein neu gemeldeter Fehler
  schaltet sofort ab und bricht einen laufenden Sweep ab, ohne seine Daten
  zu loeschen. Reset, Backend-Wechsel, erneutes BeginBoot, spaetere OK-Meldungen
  und das Loeschen des Ereignisprotokolls heben diese Sperre nicht auf.
- WARNING sperrt den Ausgang nach abgeschlossenem Boot nicht. Noch nicht
  implementierte Pruefungen werden NICHT GEPRUEFT statt OK angezeigt und
  erzeugen ebenfalls den Gesamtstatus Warning.
- SetOutputOn, StartSweep, Simulationsaktivierung und die Erstellung des
  Hardware-Requests beachten dieselbe Sperre. SCPI OUTP ON meldet bei Sperre
  -221 (Settings conflict). Die GUI zeigt bei Fehler dauerhaft BOOT ERROR
  im Hardwarestatus. Boot-Fehler und explizite Warnungen werden protokolliert.

Aktuell werden Displayinitialisierung (EVE), Core-1-Messwerterfassung,
Einstellungsspeicher und Netzwerkinitialisierung ausgewertet. Fehler bei
Display oder Core-1-Start sind ERROR; Netzwerk- und Speicherprobleme WARNING.
Ein OK bestaetigt nur diesen Initialisierungsschritt, keinen umfassenden
Komponentenselbsttest; Netzwerk-OK garantiert weder Link noch DHCP-Adresse.
Temperatursensoren, Luefter und eine umfassende SPI-/I2C-Pruefung sind noch
nicht implementiert. Es werden keine fiktiven OK-Ergebnisse oder eine
angebliche Luefteransteuerung angezeigt.

CompleteBoot laesst den Ausgang AUS. Die bisherige automatische Aktivierung
der Simulation beim Firmwarestart entfaellt. Ergebnisse bleiben fuer 2500 ms
sichtbar; danach erscheint die Hauptansicht, auch zur Diagnose bei ERROR.
Waehrend des Startbildschirms werden GUI-Beruehrungen und SCPI-Befehle nicht
verarbeitet. Netzwerk und Messwerterfassung laufen im normalen Loop weiter.
Der Fortschritt zaehlt abgeschlossene/pruefungslose Schritte. Nutzerwunsch:
Jedes der sieben Ergebnisse bleibt vor dem naechsten Schritt eine Sekunde
sichtbar (BootManager::CheckDisplayMs=1000), auch NICHT GEPRUEFT. Danach
bleibt die Gesamtauswertung wie bisher 2500 ms sichtbar. Die Startsequenz
verlaengert sich damit um rund sieben Sekunden. ShowBootResult aktualisiert
das Display, bedient Messwerterfassung und Netzwerk/Watchdog und gibt mit
kurzen delay(1)-Schritten USB/Interrupts Zeit; keine einsekundige SPI-Sperre.
OUTPUT bleibt waehrenddessen gesperrt. Die abschliessende Ergebnisanzeige
im normalen Loop bleibt nichtblockierend.

Host-Test run_boot_manager.cmd prueft Start-/Fehlersperre, WARNING, SCPI,
Reset-/Backend-Umgehungsversuche, Fehler waehrend eines Core-1-Sweeps,
Erhalt der Historie, Zeitueberlauf und Zeichenbereich/Statustexte des Screens.
Reale analoge Komponentenpruefungen und Hardwaresequenzen bleiben Aufgaben
der spaeteren Inbetriebnahme.


## Ausgangszustaende und Sweep-Rueckkehr - Korrektur 04.12.2026

OUTPUT OFF ist nicht MEASUREMENT OFF. Diese Nutzerkorrektur ersetzt die
vorherige Deaktivierung von Messkanaelen in Z_HIGH und RELAY_OFF sowie die
aelteren abweichenden Beschreibungen weiter unten. Output ON/OFF, der
OFF-Modus (Default Z_HIGH), SOURCE/Compliance und gemessene Istwerte werden
unabhaengig verwaltet.

| Modus | Endstufe | K5 | Sense | U/I-Messung |
| --- | --- | --- | --- | --- |
| ON | Aktiv | Geschlossen | Ausgang | Aktiv |
| ZERO | Aktiv auf 0 V geregelt | Geschlossen | Ausgang | Aktiv |
| Z_HIGH | Hochohmig, PI reset/deaktiviert | Geschlossen | Ausgang | Aktiv |
| RELAY_OFF | Hochohmig, PI reset/deaktiviert | Offen | Intern | Aktiv |

Die Sequenz liegt in Hardware::OutputController und der gemeinsamen Backend-
Basisklasse. SensePath bezeichnet den Messpunkt und behauptet keine konkrete
Schaltstellung eines noch nicht in Betrieb genommenen Sense-Relais. ON
schliesst K5 unter High-Z, initialisiert PI, hebt High-Z auf und faehrt den
aktuellen SOURCE-Sollwert an. Modellzeiten: 5 ms Relaiseinschwingen (nur nach
RELAY_OFF), 5 ms Rampe und 5 ms Messeinschwingen. Umschaltreihenfolge und
Zeiten der realen Hardware sind bei der Inbetriebnahme zu validieren.
Reale Treiber implementieren ApplyOutputSignals/ReadElectrical; hier wird
keine konkrete GPIO-/ADC-/DAC-Ansteuerung vorweggenommen.

Die Simulation verwaltet den internen Spannungsknoten getrennt von SOURCE
und Messrauschen. Bei offenem K5 klingt seine zuletzt berechnete Spannung
mit einer rein illustrativen Zeitkonstante von 20 ms ab. Interne Messung
liest diese Restspannung; Strom ist mangels geschlossenem Ausgangspfad 0 A.
Externe Einspeisung und SOURCE-Aenderungen beeinflussen den abgetrennten
Knoten nicht. Ein anfangs entladener Knoten liefert 0 V; nach ON kann eine
Restspannung sichtbar sein. Die Zeitkonstante ist keine Hardwareannahme.

SimulationSettings.externalCurrent ist ein idealer parallel zur Testlast
in den Ausgang eingespeister Strom (Default 0 A). ZERO misst dessen negatives
Vorzeichen; an einem Widerstand ergibt Z_HIGH I_ext*R als Spannung und 0 A
Ausgangsstrom. Beispiel: 1 mA extern an 1 kOhm ergibt in Z_HIGH 1 V / 0 A.
Ein offener externer Knoten mit nicht-null eingespeistem Strom hat keinen
statischen Arbeitspunkt; das Modell meldet dann einen Konfigurationsfehler.
Einstellbar ueber SIM:EXT:CURR; keine neue persistente Einstellung.

Kein OFF-Modus setzt die Anzeige kuenstlich auf null oder ---. Bis zur
naechsten echten Messung bleibt der letzte Datensatz sichtbar. --- / NAN
bleiben fuer tatsaechlich ungueltige/fehlende Daten und ON-Einschwingen
reserviert, nicht fuer OFF. Alle stabilen OFF-Modi liefern gueltige U/I-Paare.
Datensaetze bleiben 16 Byte gross; die Historie speichert nur gueltige Paare.

SOURCE und Compliance bleiben in allen OFF-Modi sichtbar und editierbar.
Die GUI liest Sollwerte, Ausgangsstatus und Istwerte getrennt aus SystemClass.
GUI und SCPI verwenden dieselbe zentrale HAL-Zustandslogik.

Idealisierte Anzeige bei SOURCE = 5 V, Compliance = 100 mA und passiver
Last = 1 kOhm, ohne externe Einspeisung und ohne Messrauschen:

| Anzeige | ON | OFF ZERO | OFF Z_HIGH | OFF RELAY |
| --- | --- | --- | --- | --- |
| MEASURE VOLTAGE | 5.00000 V | 0.00000 V | 0.00000 V | Interne Restspannung |
| MEASURE CURRENT | 5.00000 mA | 0.00000 mA | 0.00000 mA | 0.00000 mA |
| SOURCE | 5.000 V | 5.000 V | 5.000 V | 5.000 V |
| COMPLIANCE | 100 mA | 100 mA | 100 mA | 100 mA |

Bei entladenem internen Knoten zeigt OFF RELAY ebenfalls 0.00000 V.
Diese Nullwerte entstehen aus dem elektrischen Modell, nicht aus einer
Anzeigeersetzung aufgrund von OUTPUT OFF.
Nach Sweep-Ende werden die manuellen SOURCE- und Compliance-Einstellungen
von vor dem Sweep wiederhergestellt, ohne den Ausgang erneut zu aktivieren.


Sweep-Ende/Abort schaltet im konfigurierten OFF-Modus ab. Manuelle Sollwerte,
Bereiche und Compliance bleiben erhalten und sind danach wieder editierbar.
Bis OUTPUT ON bleibt der Sweep im aktiven Puffer fuer Diagramme und Statistik.
Live-Werte laufen weiter, werden aber nicht an den abgeschlossenen Sweep
angehaengt. Erfolgreiches OUTPUT ON archiviert den Sweep und setzt die Aufzeichnung im
aktiven Puffer mit unveraenderter Zeitbasis fort. Das Archiv bleibt bis CLEAR, Reset oder
einem neuen Sweep erhalten. OUTPUT ON verwendet die aktuell editierten Werte,
verlaesst den wartenden SWEEP-Triggermodus zugunsten AUTO und startet keinen Sweep. Schnelles OFF/ON
wird sofort an die bestehende, OFF-latchende Worker-Mailbox uebergeben.

EEPROM-Format V4 erhaelt bisherige Settings; der vormals funktionslose Modus
Standard aus V1-V3 wird auf Z_HIGH migriert. V4 speichert RELAY_OFF explizit.


## HOME-Range und Button-Schrift - 03.12.2026

HOME zeigt bei Spannungs- und Strombereichen in Quelle und Messung
`+/-` vor dem Bereichswert, auch bei AUTO. Widerstandsbereiche bleiben
ohne Vorzeichen. Die Button-Texte auf HOME einschließlich MENU und der
oberen Source-Navigation werden mit einem um ein Pixel versetzten zweiten
Textzug kräftiger dargestellt; andere Seiten verwenden weiterhin ihre
bisherige Button-Schrift.

## Stromlimit und manueller Strombereich - 03.12.2026

Neue Nutzerentscheidung: Das Stromlimit darf bei MANUAL den gewählten
Strombereich nicht überschreiten. Bei ±1 mA erzeugt daher
`SOUR:VOLT:ILIM 0.1` den SCPI-Fehler `-222,"Data out of range"` und ändert
`I_SET` nicht. GUI-Zahleneditor und SystemClass verwenden dieselbe Grenze.
Bei AUTO gilt der größte verfügbare Strombereich als Eingabegrenze; nach
Übernahme wird der Bereich automatisch aufgelöst. Wird ein manueller Bereich
unter einen vorhandenen `I_SET`-Betrag verkleinert, wird `I_SET` auf null
gesetzt. Dasselbe gilt beim Laden älterer gespeicherter Einstellungen mit
einem nicht mehr zulässigen `I_SET`. Diese Regel ersetzt die Aussage vom
27.11.2026, dass Strom-Compliance unabhängig vom Strommessbereich ist.

## Wertbuttons mit lesbaren Einheiten - 02.12.2026

Wertbuttons fuer physikalische Groessen verwenden die zentrale
DisplayFormat-Einheitenformatierung statt wissenschaftlicher Schreibweise:
Spannung/Strom als V/mV/uV bzw. A/mA/uA und Zeit als s/ms/us. Sweep-Start,
-Ende und -Limit entsprechen damit HOME/Source; Sweep-Settling und das
Trigger-Intervall zeigen lesbare Zeiteinheiten. NPLC und Messindizes sind
dimensionslose Werte; der Simulationswiderstand hat eine eigene auswaehlbare
Einheit. Diese Regel bei neuen Wertbuttons ebenfalls anwenden.

## Gemeinsames Limit fuer Sweep und normalen Betrieb - 02.12.2026

SweepSettings enthaelt nur Sweep-Start, -Ende, Punktzahl, Settling und Modus.
Das Sweep-Limit ist keine eigene Einstellung: Spannungssweeps verwenden
SystemClass::GetCurrentLimitValue(), Stromsweeps GetVoltageLimitValue(). Die
Sweep-Limit-Eingabe schreibt denselben Systemwert wie HOME/Source Settings.
Der Worker bekommt den Wert im gemeinsamen Request.compliance; der
SweepController haelt keine zweite Kopie. Waehrend des Sweeps zeigen HOME und
Statistik-Footer den aktuellen Sweep-Sollwert und den gemeinsamen Grenzwert
in der zugehoerigen Einheit. HOME und Source Settings sperren ihre Eingaben
waehrend des Sweeps. Da der Sweep einen eigenen, automatisch gewaehlen
Messbereich nutzen kann, zeigen diese Ansichten dann "Sweep range" statt
eines eventuell falschen normalen Bereichswerts.
SCPI SOUR:FUNC?/SOUR:VOLT?/SOUR:CURR? melden den aktiven Sweep-Modus und
Sweep-Sollwert. SOURCE-Modus und normale SET_V/SET_I-Sollwerte bleiben fuer die
Zeit nach dem Sweep erhalten. OUTPUT? meldet den eingeschalteten Sweep sofort;
nach Abschluss/Abort bleibt OUTPUT aus. Neue Tests decken den Wechsel von
2 uA auf 10 mA, beide Sweep-Modi, Abschluss/Abort/AUTO und SCPI-Abfragen ab.

## Loesbarer Cursorfang - 02.12.2026

Im Zeitgraph und I(V) faengt der Fadenkreuzcursor sichtbare gueltige Messpunkte
beider sichtbaren Kurven. Der Bildschirmabstand entscheidet: Fang innerhalb
14 Pixeln, ein bestehender Fang bleibt bis 28 Pixel Abstand zur naechsten
Messposition erhalten. Wegziehen loest den Fang, erneutes Annaehern faengt wieder.
Beim Ziehen bleibt der Fang auf seiner Kurve, bis der Loeseradius verlassen wird;
ein neuer Fingertipp waehlt wieder die naechste Kurve (bei Gleichstand die Hauptkurve).
Wert, Einheit, Farbe und Messgroessenname der Cursoranzeige gehoeren zur gefangenen
Kurve, ohne Hauptauswahl oder Achsenzuordnung zu veraendern.

Alle gespeicherten Messpunkte sind waehlbar, unabhaengig von der bestehenden
Darstellungsreduktion; zwischen Punkten wird nicht interpoliert. Die Suche laeuft
nur beim Positionieren. Ein gebundener Punkt wird per Samplekennung und
Resetgeneration ohne weiteren Pufferscan nachgefuehrt. Es gibt keinen weiteren
Messpuffer. Clear, Ablauf im Ring, Messgroessen-/Ansichtswechsel und Verlassen
des sichtbaren Ausschnitts loesen den Fang. Die Anzeige unterscheidet freien
Cursor und Messpunktfang; im Fang kommen X/Y direkt aus dem Sample (Zeit in ms).
Autoscale und Zoom halten den Bezug zum Punkt, solange er sichtbar bleibt.

## Zeitgraph: SCALE vereinfacht - 02.12.2026

SCALE zeigt wie beim U/I-Graph nur Informationen: aktuelle X-/Y-Grenzen
einschliesslich der optionalen zweiten Messgroesse. Manuelle Zahlenfelder,
Zeitfensterwahl und Step-scrolling/Full-buffer-Schalter sind entfernt, ebenso
der nicht mehr benoetigte graphlokale Zahleneditor. AUTO SCALE, Pan/Zoom und
das automatische schrittweise Zeitfenster bleiben erhalten. Die generischen
GraphState-Achsenfunktionen bleiben fuer Berechnung und Tests verfuegbar.
Bei zwei Zeitkurven zeigt der gemeinsame Renderer links die Hauptmessgroesse
und rechts die zweite Messgroesse mit jeweils eigener Skalierung, Einheit und
Messfarbe. Die zweite Legende zeigt nur den Namen ohne "[right]"; ihre
Achsenwerte verwenden wie links die Schrift 26. Der linke Plotrand liegt bei
104 Pixeln, rechts bleiben bei zwei Kurven 100 Pixel fuer die Achse. Damit ist
der Plot 596 statt 528 Pixel breit; mit einer Kurve und im U/I-Graph 668 statt
636 Pixel. Cursor, Pan, Pinch und Hit-Test verwenden dieselbe Plotgeometrie.

## Graph- und Statistikcaches - 02.12.2026

- BufferClass besitzt vier lazy berechnete Statistik-Ergebnisse, keine weiteren
  Messdaten. AddSample invalidiert alle Ergebnisse auch bei Ringueberschreibung.
  Reset/Clear setzt Ergebnisse und Gueltigkeitsmaske vollstaendig zurueck.
  Welford-Reihenfolge, double-Akkumulatoren und bisherige Ergebnistypen bleiben erhalten.
- GraphState cached nur Extrema der benoetigten sichtbaren/ausgewaehlten Achsen.
  Bufferidentitaet, Resetgeneration und TotalSamples sichern den Datenstand;
  Zeitursprung, effektiver X-Ausschnitt und Log-Transformation sichern den Bezug
  zur Ansicht. Die bestehende Fit-/Hystereselogik laeuft weiterhin.
  Lineares I(V) verwendet gemeinsame Extrema aller gueltigen U/I-Paare.
- Versteckte Graphen beobachten Clear beim naechsten Resolve, loeschen dann alle
  Cachewerte vor einer Verwendung und fuehren die bestehende Achsen-Resetlogik aus.
  Das gilt auch bei zwischenzeitlicher Wiederbefuellung auf dieselbe Samplezahl.
  Unversionierte oder partielle BufferViews werden nicht wiederverwendbar gecached.
- Pan schaltet nur sichtbare und ausgewaehlte Y-Achsen auf manuell. Ausgeblendete
  automatische Achsen werden beim Einblenden aktuell berechnet. Manuelle Ansichten
  sowie die unabhaengigen Graph-/I(V)-Zustaende bleiben erhalten.
- Testzaehler und Cache-Inspektion sind ausschliesslich mit ASMU_CACHE_TEST aktiv.
  Regressionen pruefen Treffer ohne neue Scans, Ringablauf, Clear inklusive leerer
  Cachewerte, gleiche Zaehler nach Reset, Teilansichten, Logwechsel und I(V).
- Pico-Build-Vergleich (gleiche Konfiguration, ASMU_UI_TIMING=1): RAM 153908 ->
  154388 Byte (+480), Flash 248072 -> 249024 Byte (+952). Keine weiteren
  Messpuffer, keine Aenderung an Core-Zustaendigkeiten oder Rendering.
  Prototype-Laufzeitvergleich steht noch aus: gleiche Daten/NPLC und Ansichten,
  PlotPrepare/Draw/Loop-Gap jeweils bei ruhendem und laufendem vollen Ring messen.

## Graph-Zoom-Korrektur - 01.12.2026

Ausgeblendete Messgroessen duerfen den Zoom der sichtbaren Kurve nicht
blockieren. Zoom transformiert/prueft nur sichtbare Y-Achsen und die aktuelle
Achse; bei reinem X-Zoom bleiben Y-Skalierungen erhalten. Sehr kleine,
automatisch ermittelte Teilungen werden nicht pauschal bei 1e-12 abgelehnt:
gueltig sind positive endliche Teilungen mit unterscheidbaren Achsengrenzen.
Regression: Spannungskurve mit winziger ungenutzter Leistungsachse sowie
Zoom auf die winzige Leistungsachse selbst und Zoom nach Dialogschliessen.


## Zeitgraph: gemeinsames Design und Messgroessenauswahl - 01.12.2026

MENU > Graph verwendet wie der U/I-Graph 240 Pixel Plothoehe, obere Werkzeuge,
Statistik als Default, einen einzelnen Cursor in Ocker (Theme::GraphCursor)
und Backend/Pufferanzahl in der Werkzeugzeile. Cursor X zeigt Zeit, Cursor Y
zeigt die ausgewaehlte Messgroesse. Der untere SCALE-Button entfaellt; der
Scale-Tab und die bisherigen Zeitfenster-/Achsenfunktionen bleiben vorhanden.
Dies ersetzt die vorherige Zeitgraph-Darstellung mit zwei Cursorn.

Ein einzelner Messgroessenbutton zeigt die aktuelle Graph-Auswahl und oeffnet
auf allen Tabs den vorhandenen gemeinsamen MeasureModePopup. Der Dialog liest
die Auswahl ueber einen Provider direkt aus GraphState und schreibt sie ueber
einen Callback zurueck; es gibt keine zweite Dialog- oder Setting-Kopie.
Graph-Auswahl veraendert weder SourceMode noch den globalen MeasureMode.
Beim normalen Graph-Umschalten wird die gewaehlte Kurve sichtbar; im Data-Tab
bleibt Add/Remove die ausdrueckliche Steuerung fuer mehrere Kurven.
Cancel behaelt die Auswahl. Navigation, Pan/Zoom und Cursorbewegung bleiben
waehrend des modalen Dialogs gesperrt. Derselbe Dialog wird fuer Main wieder
im normalen SystemClass-Modus geoeffnet. Messpuffer und 50-Sample-Cache bleiben
unveraendert.


## U/I-Graph: obere Werkzeuge und Einzelcursor - 01.12.2026

AUTO SCALE, STATS und CURSOR stehen in einer Zeile oben. Der untere SCALE-
Button entfaellt; Achseninformationen bleiben im Scale-Tab. STATS/CURSOR lassen
sich umschalten; Standard ist immer Statistik. CURSOR ausschalten kehrt
zur Statistik zurueck. Der U/I-Plot ist 240 statt 204 Pixel
hoch; Darstellung, Touchbereich, Cursorposition und Gesten verwenden dieselbe
Hoehe. Die Zeitgraph-Ansicht behaelt ihre bisherige Geometrie und zwei Cursor.

CURSOR aktiviert genau ein Fadenkreuz mit X/Y. Tippen oder Ziehen positioniert
es im Plot; darunter stehen Cursor X in Volt und Cursor Y in Ampere. Es gibt
im U/I-Graph weder A/B-Umschaltung noch Vert/Horiz/Both-Moduswahl. STATS zeigt
stattdessen die bisherigen Stromstatistiken. Das Bewegen des Cursors verschiebt
keine Achsen und schaltet Autoskalierung nicht ab. Es entstehen keine neuen
Messpuffer; alle Werte werden aus dem bestehenden Zustand abgeleitet.


## U/I-Graph vereinfacht - 01.12.2026

- Nur lineare Achsen: X = gemessene Spannung, Y = gemessener Strom.
- Logarithmusauswahl, Auto/Manual-Umschalter und Min/Max-Eingaberegler entfallen
  im U/I-Graph. Scale zeigt lineare Achsen und die aktuellen Grenzen als Text.
- AUTO SCALE bleibt aktiv und passt beide Achsen fortlaufend an alle gueltigen
  U/I-Paare im vorhandenen Messpuffer an, auch wenn erst ein Sweep-Punkt vorliegt.
- Neuer Sweep / Pufferreset und erneutes Oeffnen der U/I-Ansicht aktivieren die
  automatische Skalierung. Ein alter manueller U/I-Ausschnitt bleibt nicht stehen.
- Pan/Zoom erlaubt weiterhin eine temporaere Detailansicht; AUTO SCALE aktiviert
  die Automatik wieder. Zeitgraph-Einstellungen bleiben davon getrennt.
- Line/Points/Both bleiben als Darstellungsauswahl erhalten; keine zweite
  Erfassung, keine weitere Messhistorie und keine zusaetzlichen Sample-Kopien.

Ursache der bisherigen Bedienprobleme: AUTO SCALE setzte die U/I-Achsen nach
Einpassen wieder auf manuell, auch bei unvollstaendigem Sweep. Ein Pufferreset
setzte vorher nur die Zeitachse zurueck. Jetzt werden U/I-Achsen bei neuer
Puffergeneration wieder automatisch; lineare Achsen werden aus derselben Menge
vollstaendiger, gueltiger U/I-Paare berechnet, ohne Y an altem X auszuschneiden.
Diese Regel ersetzt die aeltere Aussage zum Erhalt manueller I-V-Achsen bei Clear.

Hosttests: wiederholte Sweep-Historien mit wechselnden Groessenordnungen und
Vorzeichen, AUTO SCALE am ersten Punkt, identische Wiederholungs-Redraws,
Pan/Zoom gefolgt von neuem Puffer und simulierte Dioden-Sweeps.


## Tabellenstil - 01.12.2026

Event Log und DataList verwenden Theme::FontTable (28), hellgraue
Spaltenkoepfe Theme::ListHeaderText (#B0B0B0) und Theme::TableRowHeight (36).
DataList zeigt nur Index, Zeit und die Messgroesse aus GetMeasureMode();
Die Vorschau folgt derselben Auswahl. Der Detaildialog zeigt alle vier
Messgroessen U/I/R/P in einer Tabelle mit Schrift 28 und hellgrauen Spaltenkoepfen. MENU/HOME stehen oben.
Die 50-Sample-Seitenablage und vollstaendige Messhistorie bleiben erhalten.
Graph-/Navigationstests inklusive aller vier Measure-Modi erfolgreich.


## Ereignisse und Fehlerton – 01.12.2026

SystemClass besitzt einen eigenen, begrenzten Ereignisring (`EventLog`) mit
64 Code-/Laufzeit-Einträgen, getrennt von der Messhistorie. Core 0 schreibt und
liest ihn synchron; GUI hält keine vollständige Kopie. Texte und Schweregrade
stehen im zentralen Katalog `EventLog.h`, dokumentiert in Messages.md.
MENU > Event Log zeigt Laufzeit, Code und Text sowie Newer/Older und Clear.
Informationen, Warnungen und Fehler werden im Ring gespeichert und mit
INFO/WARN/ERROR gekennzeichnet. Es gibt keinen Info-Filter. Die Liste verwendet das
GDClass-Tabellenraster wie DataList, acht Zeilen mit Laufzeit/Code/Typ/Text in Schrift 28 (36 Pixel Zeilenhoehe).
Clear verändert weder die Laufzeit noch den ausstehenden SCPI-Fehler.

SCPI protokolliert jeden Fehler, bewahrt für SYST:ERR? aber weiter nur den ersten
ausstehenden Fehler. Neue Fehler beantragen auf Core 0 einen nicht blockierenden
80-ms-Beep, maximal einmal pro Sekunde. Lesen/Löschen erzeugt keinen weiteren
Fehler-Beep. Error beep lässt sich im Event Log unabhängig von KeyClick
abschalten (Laufzeitschalter, nach Reset ON). Details und Meldungsliste: Messages.md.

## Communication / LOCAL und REMOTE – 01.12.2026

Netzwerkkonfiguration: DHCP ist der Default. MENU > Communication > Configure
öffnet Mode, Static IP, Subnet mask und Gateway. IPv4-Eingabe verwendet den
bestehenden NumericEntryDialog mit Punkteingabe. Im DHCP-Modus sind die festen
Adressfelder deaktiviert, ihre gespeicherten Werte bleiben für später erhalten.
Die Statusansicht zeigt die tatsächlich aktive Adresse getrennt vom Entwurf.

SystemClass besitzt die dauerhafte NetworkSettings-Konfiguration und einen
ausdrücklichen, transaktionalen Netzwerkentwurf. GUI-Felder halten nur
Formatierungstexte; Cancel bzw. Verlassen übernimmt den Entwurf nicht.
Apply validiert gewöhnliche IPv4-Unicast-Hostadresse, zusammenhängende Maske
(/1 bis /30) und Gateway im gleichen Subnetz (0.0.0.0 = keines), übernimmt
die Konfiguration und erhöht eine Änderungskennung. Core 0 speichert zuerst
erfolgreich und beendet dann SCPI-Client, Server und Ethernet; nach Reset und
Neukonfiguration startet Ethernet mit DHCP oder fester IP und Port 5025 erneut.
Bei Speicherfehler bleibt die aktuelle Verbindung bestehen, Wiederholung folgt
gemäß Persistenz-Service. SCPI-Verbindungen müssen nach Apply neu aufgebaut werden.
EEPROM-Version 3 migriert Version 1/2 mit DHCP, siehe Settings.md.

Hosttests für Validierung, Entwurf/Apply/Cancel, Dialogsperre, Persistenz und
Migration erfolgreich. Nach Upload DHCP und SCPI am Prototype geprüft.
Der Nutzer bestätigt den vollständigen Live-Wechsel DHCP -> Static -> DHCP
einschließlich Speicherung über die GUI als erfolgreich (01.12.2026).

`SystemClass::GetCommunicationStatus()` liefert den zentralen
Laufzeitstatus für Ethernet-Initialisierung, Link, IP, MAC, SCPI-Server und Client.
Der Status wird nicht in EEPROM gespeichert. Der Transport aktualisiert ihn auf
Core 0; GUI-Seiten lesen ihn ausschließlich aus SystemClass. Der TCP-Port ist
einmalig als `SystemClass::ScpiTcpPort` definiert.

LOCAL bedeutet kein verbundener SCPI-Client, REMOTE bedeutet verbundener
SCPI-Client, auch ohne gesendeten Befehl. Die GUI bleibt in beiden Zuständen
bedienbar. Das ist unabhängig von Local/Remote Sense. Bei erkanntem TCP-Abbau
kehrt die Anzeige zu LOCAL zurück; ein stiller Verbindungsabbruch kann erst bei
Erkennung durch TCP sichtbar werden. Es gibt noch keine exklusive Fernsteuerung.

Main zeigt den Zustand im Header. MENU > SYSTEM > Communication zeigt denselben
Zustand sowie Link, DHCP-IP, MAC und SCPI-Serverstatus mit Port. MENU und HOME
stehen gemäß StyleGuide oben. Netzwerkstatus wird alle 250 ms aktualisiert;
der Clientzustand nach jedem ServiceScpiTcp-Aufruf.

Prototype-Test 01.12.2026: SCPI-Source-Moduswechsel und Stromsollwert werden in
der GUI korrekt nachgeführt (Nutzerbestätigung). 2 mA außerhalb des gewählten
Strombereichs erzeugen -222; 2 µA werden übernommen. REMOTE bleibt auch bei
GUI-Bedienung aktiv, solange der Client verbunden ist. Siehe SCPI.md für die
aktuelle Befehlsliste und das Testprotokoll. PCB bezeichnet die fertige Platine,
Prototype den bisherigen Testaufbau; die genannten Tests gelten für Prototype.

## Entwicklungsweg â€“ 19.11.2026

Zuerst die gesamte GUI mit echtem Pico/Display und simulierten SMU-Funktionen fertigstellen. Ziel: GUI â†” SystemClass â†” Hardware-Schnittstelle â†” Simulation / reale Hardware. SystemClass bleibt die einzige Quelle fÃ¼r Domain-Werte. Die bisherige Demo-Messwertsimulation ist noch kein vollstÃ¤ndiger Hardware-Layer. Komponenten und offene Unterschiede zwischen Software- und Hardwarebereichen stehen in [Hardware.md](Hardware.md). SPI-AnschlÃ¼sse werden direkt aus dem Schaltplan Ã¼bernommen.


## Verbindliche Mainboard-Basis â€“ 20.11.2026

Nutzerfestlegung: Der Mainboard-Schaltplan ist die feste Basis fÃ¼r Software und Hardware-Simulation; vorerst sind keine SchaltplanÃ¤nderungen geplant. MaÃŸgeblich sind die zwÃ¶lf SVG-BlÃ¤tter vom **10.11.2026** unter `doc/hardware/Main_Board/`, zusammen mit `ProDoc_MAIN_BOARD 2.0_4_2026-11-10.epro2`. Diese Bestandsaufnahme ersetzt widersprechende Ã¤ltere AuswahlvorschlÃ¤ge aus README/Backlog. Sie ist keine neue elektrische Freigabe. Die GUI darf nur dokumentierte Hardwarefunktionen als vorhanden behandeln.

### Strombereiche und Messpfad (Blatt 6 / 7)

Nutzerkorrektur vom 20.11.2026: Verbindlich sind **Â±1 A / Â±100 mA / Â±1 mA / Â±10 ÂµA**. Die abweichende Texttabelle auf Blatt 6 (Â±1 A / Â±10 mA / Â±100 ÂµA / Â±1 ÂµA) ist veraltet und wird nicht als Softwarevorgabe verwendet. Schaltplan und Bauteilwerte bleiben unverÃ¤ndert:

| Bereich, bipolar | Effektiver Shunt | Freigabe | Kelvin-MUX U21 |
|---|---|---|---|
| Â±1 A | 1 Î© | I_RANGE_1_EN | S1A / S1B |
| Â±100 mA | 10 Î© | I_RANGE_2_EN | S2A / S2B |
| Â±1 mA | 1 kÎ© | I_RANGE_3_EN | S3A / S3B |
| Â±10 ÂµA | 100 kÎ© | I_RANGE_4_EN | S4A / S4B |

U21 ist ein ADG1209YRZ. Steuerung Ã¼ber `IMON_MUX_A0`, `IMON_MUX_A1`, `IMON_MUX_EN`. Relais: K6 G2RL-2 DC12 fÃ¼r Kanal 1; U18/U19/U20 HE3621A6012 fÃ¼r KanÃ¤le 2/3/4. Kanalnummern sind Hardwareadressen, keine Software-Enum-Ordnungswerte: Die GUI sortiert aufsteigend, Hardwarekanal 1 ist dagegen der grÃ¶ÃŸte Bereich.

Der 1-Î©-Shunt besteht aus R67/R20/R21/R65 (je 1 Î© / 4 W); der 10-Î©-Pfad aus R4/R52/R59/R60; der 1-kÎ©-Pfad aus R19/R24/R49/R51; R58 ist mit 100 kÎ© beschriftet. â€žODER 1M Ohmâ€œ, â€ž100mRâ€œ und Ã¤ltere Bereichsangaben werden nicht als zusÃ¤tzlicher auswÃ¤hlbarer Bereich Ã¼bernommen. Die Leistungsangaben Ã¤lterer Backlogtabellen sind keine aktuelle StÃ¼ckliste.

I_MON: U6 OPA4192ID, Eingangspuffer fÃ¼r IMâˆ’ und IM+, anschlieÃŸender DifferenzverstÃ¤rker; Widerstandsnetzwerk U31 mit 10-kÎ©-Elementen. Die Guard-Funktion verwendet einen weiteren Spannungsfolger, mit R30 = 1 kÎ© nach GUARD_PCB und R29 = 10 kÎ© nach GUARD_OUT. Guard ist kein zusÃ¤tzlicher Messbereich.

**Skalierung:** Mit den bestÃ¤tigten Bereichen fallen nominal an jedem effektiven Shunt bei Bereichsendwert 1 V ab (I Ã— R). Die Ã¤ltere 100-mA-Bezeichnung am 10-Î©-Pfad passt damit zur Nutzerfestlegung. Vorzeichen, I_MON-VerstÃ¤rkung, ADC-/DAC-Umrechnung und Kalibrierung sind vor realer Hardwareansteuerung weiterhin zu bestÃ¤tigen. Diese Ã„nderung setzt die GUI-Grenzen, keine Kalibrierwerte.

### Spannungsbereiche und Sense (Blatt 1 / 10)

- Softwarebereiche: Â±5 V und Â±30 V; auf Blatt 1 sind die Teilungen 1:2 und 1:12 eingetragen.
- Umschaltung Ã¼ber U2 HE3621A6012 und `V_RANGE_1_EN`. Die Zuordnung des logischen Pegels zum Bereich wird vor dem realen Hardwaretreiber anhand der Relaiskontaktbelegung festgelegt.
- V_MON-VerstÃ¤rker: U154/U155 OPA192ID, U156 OPA2192ID.
- `OUTPUT_EN` steuert die FORCE-Ausgangstrennung (K5 G2RL-2 DC12); `REMOTE_EN` die Sense-Umschaltung (U73 G6S-2F DC12).
- Korrektur 04.12.2026: Z_HIGH laesst K5 geschlossen und misst am Ausgang. Nur RELAY_OFF oeffnet K5 und waehlt interne Sense-Messung. U/I-Messung bleibt in allen OFF-Modi aktiv; ZERO regelt aktiv auf 0 V. Siehe Zustandstabelle am Dokumentanfang.

### Regelung und drei PI-Konfigurationen (Blatt 2 / 3 / 9)

Die analoge CV-/CC-Auswahl erfolgt im Error-/MinMax-Pfad. Blatt 3 bezeichnet die Stufen als `min(F_V, F_I_LO)` und `max(U1, F_I_HI)`. Software-Source-Modus und tatsÃ¤chlicher CV-/CC-Regelzustand sind getrennte Begriffe; es gibt hier keinen digitalen CV-/CC-Umschalter.

- Fehlerbildung: U149 OPA4192ID; Signale V_SET, V_MON, I_SET, I_SET_N und I_MON.
- MinMax: U150 OPA4192ID, Puffer U25 OPA192ID.
- Anti-Windup/Z-HIGH: U157 DG419DY+; Eingang ZHIGH_EN, Ausgang PI_ERROR.
- PI-VerstÃ¤rker: U12 OPA192ID; Ausgang SET_AMP.
- PI-Umschaltung: U24 ADG1209YRZ, gesteuert Ã¼ber PI_MUX_A0/A1/EN. Je Adresse werden Eingangswiderstand und RÃ¼ckkopplungszweig gemeinsam gewÃ¤hlt.

| PI-Kanal | Eingangswiderstand | RÃ¼ckkopplungswiderstand | Kondensator |
|---|---|---|---|
| S1A / S1B | R39 = 10 kÎ© | R68 = 2 kÎ© | C1 = 1 nF |
| S2A / S2B | R41 = 22 kÎ© | R69 = 2 kÎ© | C2 = 47 nF |
| S3A / S3B | R40 = 47 kÎ© | R74 = 4,7 kÎ© | C3 = 100 nF |
| S4A / S4B | nicht angeschlossen | nicht angeschlossen | kein gÃ¼ltiger PI-Modus |

`PI_RESET_EN` steuert U17 TLP170AM Ã¼ber R66 = 1 kÎ©. Der Resetpfad Ã¼berbrÃ¼ckt den PI-RÃ¼ckkopplungszweig. Die Zuordnung der drei PI-Konfigurationen zu den vier Strombereichen und zu kapazitiven Lasten ist **keine im Schaltplan enthaltene Firmwaretabelle** und bleibt offen. FrÃ¼here LTspice-Zuordnungen nicht stillschweigend Ã¼bernehmen. Eine Bereichsumschaltung muss Ausgangssperre, Relais, Mess-MUX, PI-MUX und Reset koordinieren; reale Wartezeiten sind noch nicht gemessen.

### Sollwertausgabe, Messwerterfassung, Referenz (Blatt 4 / 5 / 8)

| Funktion | Fest im Schaltplan | Softwarebezug |
|---|---|---|
| DAC | U5 DAC80004IPWR | A/B = MSB-/LSB-Zweige fÃ¼r V_SET; C/D = MSB-/LSB-Zweige fÃ¼r I_SET |
| DAC-AusgÃ¤nge | OPA4192-Stufen, je Â±2,5 V beschriftet | Summierung/Feinanteil und Code-Umrechnung vor realem Treiber auswerten; nicht als vier unabhÃ¤ngige Sollwerte behandeln |
| ADC | U165 AD7177-2BRUZ-RL7 | VMON an AIN0, IMON an AIN2; AIN1/AIN3 als zugehÃ¶rige RÃ¼ckleitungen im Schaltplan prÃ¼fen |
| ADC-Aufbereitung | U3 OPA2192IDR | V_MON/I_MON von Â±2,5 V auf 0â€¦2,5 V laut Beschriftung |
| Referenz | U36 ADR1399KHZ | +2V5_REF und âˆ’2V5_REF; die Ã¤ltere ADR4525-Kandidatenangabe ist Ã¼berholt |
| ReferenzverstÃ¤rker | U9 OPA192ID, U1 OPA2192ID | Blatt 8 enthÃ¤lt zusÃ¤tzlich eine LTC2057HV-Notiz; diese ersetzt den bestÃ¼ckten Symbolwert nicht automatisch |

ADC-Rate, Filter, Kalibrierung, DAC-Feinskalierung und Einschwingzeiten sind noch keine aus dem Schaltplan ablesbaren Softwareparameter. Sie bleiben ausdrÃ¼cklich offen. Der Simulationslayer arbeitet zunÃ¤chst mit physikalischen Soll-/Messwerten, ohne erfundene Registerkonfigurationen.

### Digitale Steuerleitungen (Blatt 12)

U178 MCP23017T-E/SO steuert:

| Port | Signal | Port | Signal |
|---|---|---|---|
| GPB0 | I_RANGE_1_EN | GPA0 | REMOTE_EN |
| GPB1 | I_RANGE_2_EN | GPA1 | OUTPUT_EN |
| GPB2 | I_RANGE_3_EN | GPA2 | D_IMON_MUX_EN |
| GPB3 | I_RANGE_4_EN | GPA3 | D_IMON_MUX_A1 |
| GPB4 | V_RANGE_1_EN | GPA4 | D_IMON_MUX_A0 |
| GPB5 | ENDSTUFE_1A_EN | GPA5 | D_PI_MUX_EN |
| GPB6 | PI_RESET_EN | GPA6 | D_PI_MUX_A1 |
| GPB7 | unbeschaltet | GPA7 | D_PI_MUX_A0 |

Pico U32: IÂ²C SDA GP4 / Pin 6; SCL GP5 / Pin 7; D_DAC_CS GP10 / Pin 14; D_ADC_CS GP11 / Pin 15; D_ZHIGH_EN GP13 / Pin 17. Output-Taster BTN_OUTPUT_EN: GP3 / Pin 5; Beeper: GP9 / Pin 12. `D_` kennzeichnet hier digitale Signale vor dem Ãœbergang zur AnalogdomÃ¤ne. Registeradresse des Expanders und endgÃ¼ltige Initialisierungsfolge vor Hardwareansteuerung separat bestÃ¤tigen.

Display gemÃ¤ÃŸ **CN4**: SCK GP14 / Pin 19, MISO GP12 / Pin 16, MOSI GP15 / Pin 20, CS GP17 / Pin 22, PD_N GP20 / Pin 26, INT GP21 / Pin 27. Die Firmware nutzt SPI1. Display, Touch und Beeper wurden vom Nutzer am 19.11.2026 als funktionierend bestÃ¤tigt. Die abweichenden SPI0-Netznamen am Pico sind bereits in Hardware.md dokumentiert. SPI1 wird im Mainboard auch fÃ¼r weitere Teilnehmer verwendet; spÃ¤tere Treiber mÃ¼ssen Chip-Select und Buszugriff gemeinsam verwalten.

### Noch nicht implementierte bzw. abzugleichende Funktionen

- VollstÃ¤ndiger Hardware-Simulationslayer einschlieÃŸlich Output-/FehlerzustÃ¤nden und CV-/CC-Verhalten.
- PI-Kanalzuordnung, MUX-Wahrheitstabellen/Enable-Pegel und Hardware-Umschaltzeiten.
- Physische Skalierung und Kalibrierung der vier Strombereiche.
- OVP/OCP-Einstellungen im Code sind bislang Platzhalter; deren Werte nicht mit Shuntbereichen oder nachgewiesenen Hardware-Schutzschwellen gleichsetzen.
- `OutputOffState::Standard` im Code ist noch nicht eindeutig auf das dokumentierte STANDBY-Konzept abgebildet. Keine neue Hardwarewirkung durch die Bereichserweiterung.

## Output-Off Hardware-Verhalten

Der Output-Off-Zustand beschreibt, wie sich die A-SMU elektrisch verhÃ¤lt, wenn der Benutzer den Ausgang ausschaltet.

Output-Off ist nicht gleichbedeutend mit Power-Off oder SMU-Shutdown. Die SMU bleibt eingeschaltet, die Regelung und Messung kÃ¶nnen weiterhin vorbereitet oder aktiv sein. Der Ausgang wird jedoch in einen definierten sicheren Zustand gebracht.

Es werden drei Output-Off-Modes vorgesehen:

| Mode      | Hardware-Verhalten                                                    | Ziel                          |
| --------- | --------------------------------------------------------------------- | ----------------------------- |
| `Z-HIGH`  | Ausgang wird hochohmig geschaltet, Ausgangsrelais offen, Z-HIGH aktiv | DUT sicher trennen            |
| `ZERO`    | Ausgang bleibt verbunden, Sollwert wird aktiv auf 0 V / 0 A geregelt  | DUT definiert auf Null fÃ¼hren |
| `STANDBY` | Endstufe/Regler deaktiviert, DAC auf Safe-Wert, Ausgang nicht aktiv   | interner Ruhezustand          |

### Z-HIGH

`Z-HIGH` ist der sichere Standardzustand.

Hardware-Verhalten:

- Ausgangsrelais Ã¶ffnen
- Z-HIGH-Schalter aktivieren
- FORCE-Ausgang hochohmig
- DAC auf sicheren Wert setzen
- Integratoren halten oder zurÃ¼cksetzen
- keine aktive Energieabgabe an den DUT

Dieser Zustand wird verwendet bei:

- Power-On
- Fault
- Range-Wechsel
- Open-Sense-Fehler
- Benutzer schaltet Output OFF
- SMU-Shutdown

### ZERO

`ZERO` ist ein aktiver Regelzustand.

Hardware-Verhalten:

- Ausgang bleibt mit DUT verbunden
- Regler bleibt aktiv
- Sollwert wird auf 0 gesetzt
- Limits bleiben aktiv
- Ausgang wird kontrolliert gegen 0 V / 0 A geregelt

Wichtig: `ZERO` ist kein vollstÃ¤ndig sicherer Trennzustand. Bei unbekanntem DUT, externer Energiequelle oder Fehlerzustand ist `Z-HIGH` zu verwenden.

### STANDBY

`STANDBY` ist ein interner Ruhezustand.

Hardware-Verhalten:

- Endstufe gesperrt
- DAC auf Safe-Wert
- Regler deaktiviert oder Integratoren Reset
- Ausgang nicht aktiv
- Z-HIGH je nach Sicherheitsanforderung aktiv

FÃ¼r V1 kann `STANDBY` zunÃ¤chst intern bleiben. Sichtbar fÃ¼r den Benutzer sind zuerst `Z-HIGH` und optional `ZERO`.

## State Ownership

- `SystemClass` is the single source of truth for domain values and settings.
- GUI controls and panels read current domain values from `SystemClass` when displaying them.
- GUI actions write changed domain values through `SystemClass` setters.
- System changes may be triggered by different frontends, such as GUI, SCPI, hardware controls, startup defaults, or automation.
- All frontends must route domain changes through `SystemClass` or system-level APIs that enforce the same rules.
- Domain rules must not live only in GUI callbacks.
- GUI code must not add redundant mirror or pending variables for domain values.
- Local UI state is allowed only for presentation and interaction mechanics, such as formatting, focus, touch handling, text entry, temporary text buffers, and display format state.

## Modes And Ranges

- Source mode is changed through `System.SetSourceMode(...)`.
- Measure mode is changed through `System.SetMeasureMode(...)`.
- Voltage range, current range, and resistance range are owned by `SystemClass`.
- Range buttons display values read from `SystemClass`.
- Range dialogs write changes through the matching `SystemClass` setters.

## Auto Range Mode

- Voltage and current range each have a range mode: `AUTO` or `MANUAL`.
- Voltage and current range each have an actual range value.
- Voltage range values are `5 V` and `30 V`.
- Current range values are `10 uA`, `1 mA`, `100 mA` and `1 A` (user correction, 2026-11-20).
- The default is MANUAL / 100 mA; voltage remains MANUAL / 5 V.
- Source current is bipolar; current compliance is a nonnegative magnitude.
- AUTO resolves the smallest fitting range using the maximum magnitude of current measurement, current source setting and current limit setting. A lower measurement must not select a range below a configured source or limit.
- Switching to a smaller MANUAL range resets out-of-range current source/limit values to zero, as before.
- OCP settings are separate from measurement ranges. The legacy `Off / 100 mA / 1 A` OCP placeholder is not a hardware protection implementation.
- When voltage range mode is `AUTO`, `SystemClass` may switch the voltage range value up or down to fit a requested source, limit, or measure value.
- When current range mode is `AUTO`, `SystemClass` may switch the current range value up or down to fit a requested source, limit, or measure value.
- This automatic range switch happens only while the corresponding range mode is `AUTO`.
- In `MANUAL` range mode, requested source, limit, or measure values must not change the selected range.
- Number pad validation and `SystemClass` setters must reject source or limit values outside the currently allowed range.
- In `AUTO` range mode, the allowed source or limit input range is the largest available range for that quantity.
- In `MANUAL` range mode, the allowed source or limit input range is the selected fixed range.

## GUI Dialog Boundaries

- Source mode and measure mode are separate dialogs.
- The source mode dialog changes only source mode.
- The measure mode dialog changes only measure mode.
- Range dialogs change only the range they are responsible for.

## Display Formatting

- Panels may keep local buffers for rendered text.
- Panels may keep local formatting state for stable display formatting.
- These buffers and formatting states are not domain state and must not become an alternate source of truth.

## Persistent Settings

- Persistent settings are owned by the system layer, not by GUI panels.
- Settings persistence must store domain settings from `SystemClass`, such as source mode, measure mode, range modes, ranges, source values, limit values, and related system settings.
- GUI panels must not save or restore persistent domain settings directly.
- Other frontends, such as SCPI, must use the same system-level persistence rules.
- Domain changes mark persistent settings as dirty.
- User decision, 28.11.2026: confirmed persistent changes are saved immediately by the next main-loop service after input dispatch. Live slider changes defer writes through SystemClass BeginSettingsEdit/EndSettingsEdit until release; unchanged values do not write. A 30-second delay applies only to retries after a storage error.
- Number pad editing must not mark settings dirty while text is being edited; only accepted values written to `SystemClass` may mark settings dirty.
- Persistent storage should use versioning and validation, such as magic value, format version, and checksum or CRC.
- Invalid, missing, or unsupported persisted settings must fall back to safe defaults.

## Output-Bedienung an der Frontplatte â€“ 19.11.2026

Ein physischer Taster mit LED Ã¼bernimmt Output ON/OFF unabhÃ¤ngig von der angezeigten GUI-Seite. Ein dauerhaft sichtbarer GUI-Schalter ist nicht mehr erforderlich. Der Taster muss ZustandsÃ¤nderungen Ã¼ber SystemClass auslÃ¶sen; die LED-Anzeige wird aus dem dort verwalteten Ausgangszustand abgeleitet. Konkrete Verdrahtung und LED-Signalisierung sind noch festzulegen.


### VorlÃ¤ufiger Simulationsbetrieb â€“ 20.11.2026

Die ON/OFF-Schalter auf Haupt- und Trace-Seite sind entfernt. FÃ¼r die GUI-Entwicklung startet der simulierte Ausgang immer auf ON (`System.SetOutputOn(true)` im Setup). Die spÃ¤tere Bedienung erfolgt Ã¼ber den Frontplattentaster mit LED; die vorgesehenen Output-Off-ZustÃ¤nde fÃ¼r die reale Hardware bleiben bestehen.


## GUI-Aufteilung ab 20.11.2026

Wieder 2450-orientiert: Messung dauerhaft oben; Source, Statistics und Graph unten per horizontaler Wischgeste oder Seitenpunkten. Home zeigt Source, Menu oeffnet die vollstaendige MENU-Seite. Die Ansichtsauswahl ist reiner UI-Zustand. Domain-Werte bleiben in SystemClass; Hardware-Simulation, Output ON und die vier Strombereiche bleiben unveraendert. Details und Vorrang gegenueber alten GUI-Entwuerfen stehen am Anfang von ux.md.


## Messstatistik

`SystemClass::GetMeasurementStatistics()` liefert fuer die aktive Messfunktion V/I/P/R die Statistik des aktuellen Ringpufferinhalts (maximal 1024 Messpunkte). Leistung und Widerstand werden pro Messpunkt ausgewertet, nicht aus gemitteltem V und I abgeleitet. Nicht endliche Werte sowie ungueltige Widerstandswerte werden ausgelassen. Span zaehlt die gueltigen Werte. Standard Dev ist die Populationsstandardabweichung (Division durch N), stabil nach Welford berechnet. Bei leerer Statistik zeigt die GUI Striche, bei einem Wert ist die Abweichung null. Clear Active Buffer leert den gemeinsamen Messpuffer ueber SystemClass; bei laufender Simulation fuellt er sich sofort wieder.


## Wiederverwendbare Grafikbibliothek - 22.11.2026

Verbindliche Nutzerfestlegung: Grafikfunktionen werden ueber die `GDClass` aufgebaut. Ziel ist eine leistungsfaehige, fuer spaetere Projekte wiederverwendbare Bibliothek.

Controls und Panels verwenden die Grafik-API der `GDClass`. Direkte EVE-/FT813-Zeichenbefehle und hardwarespezifische Details bleiben in deren Implementierung gekapselt. Allgemeine Funktionen wie abgerundete Rechtecke, einstellbare Radien und Farbverlaeufe werden dort zentral implementiert. Die Grafikbibliothek bleibt unabhaengig von SMU-Fachlogik, `SystemClass` und konkreten Seitenlayouts; Geometrie und Farben werden als Parameter uebergeben.


## Menue-Navigation - 22.11.2026

Die MENU-Seite definiert sechs Gruppen. TRIGGER und SCRIPTS bleiben vorerst ausgeblendet; SOURCE, MEASURE, VIEWS und SYSTEM sind gleichzeitig sichtbar. Alle Menuefunktionen fuehren vorerst nur zu eindeutig betitelten Platzhaltern. BACK zeigt wieder das Menue, HOME die Hauptansicht mit Source. Die Navigation ist UI-Zustand und aendert keine Domain-Werte.


## Graph-Auswertung - 22.11.2026

Die Vollbild-Graph-Seite liest ausschliesslich zeitgestempelte BufferSamples aus SystemClass.Buffer. V/I/P/R stammen aus demselben gespeicherten Sample; I-V verknuepft V und I desselben Zeitpunkts. GraphState verwaltet nur Praesentationszustand (sichtbare Kurven, Achsen, Cursor, Darstellungsart), keine Kopien von SMU-Einstellungen. Einzige Domain-Mutation der Graph-Seite ist das ausdrueckliche Loeschen ueber ClearMeasurementBuffer. Die zentrale Triggersteuerung (AUTO/MANUAL/TIMER) wird unter MENU > Measure > Trigger bedient; siehe Trigger.md. Der 1024-Punkte-Ringpuffer bleibt die einzige Datenquelle; Details stehen in ux.md.

Grafik-Frame-Steuerung: GDClass.BeginFrame prueft den EVE-Coprozessorstatus, bevor ein neuer Frame gesendet wird. Solange der vorherige Frame bearbeitet wird, laeuft die Hauptschleife inklusive Eingabe und System.Execute weiter. Gemeldete Coprozessorfehler werden durch die EVE-Recovery behandelt und mit der Displaylistenlaenge auf Serial protokolliert. Der I-V-/Zeit-Wechsel ist per Host-Test ueber 500 Zyklen geprueft; eine Hardwarebestaetigung des gemeldeten Stillstands steht aus.


### Beeper-Zeitsteuerung (2026-11-22)
- Der aktive Beeper an GP9 wird weiterhin Ã¼ber einen statischen GPIO-Pegel angesteuert (keine tone-Frequenzerzeugung).
- BeeperClass verwendet mbed::Timeout zum Abschalten per Interrupt; die Hauptschleife muss keinen Update-Aufruf mehr ausfÃ¼hren. Klick: 10 ms (Nutzerentscheidung 01.12.2026), Fehler: 80 ms.
- Ein neuer Beep startet seine Laufzeit neu. Stop und Beep(0) lÃ¶schen den Timer und schalten sofort aus. Timer-Neustart und Stop sind gegen den Interrupt geschÃ¼tzt; der Callback schreibt nur den bereits initialisierten GPIO und den Aktivzustand.
- GUI-/SPI-Zeichenzeiten verlÃ¤ngern den Ton nicht mehr durch ausbleibendes Polling. Lange global gesperrte Interrupts kÃ¶nnen die Abschaltung weiterhin verzÃ¶gern.


### Gemeinsame Graph-Einstellungen (2026-11-22)
- SystemClass besitzt GraphSettings (Core/GraphSettings.h). Aktuell enthÃ¤lt dies GraphStyle mit stabilen Werten Lines=0, Points=1, Both=2.
- MENU â†’ Graph â†’ Data Ã¤ndert die Darstellung Ã¼ber SetGraphStyle; GraphPage und MainPage/GraphPanel lesen denselben Wert direkt Ã¼ber GetGraphSettings(). Keine lokale Kopie in GraphState.
- Buffer-LÃ¶schen und Navigation Ã¤ndern diese Einstellung nicht. System.Reset setzt den Standard Lines. Speicherung im Flash ist noch nicht implementiert; die zentrale, UI-unabhÃ¤ngige Struktur ist fÃ¼r eine spÃ¤tere versionierte Speicherung vorgesehen.
- Zoom/Achsenausschnitt bleibt je Ansicht lokaler PrÃ¤sentationszustand.


### Histogramm (2026-11-22)
- SystemClass besitzt die zentralen HistogramSettings: MessgrÃ¶ÃŸe (BufferQuantity), Quelle aktiv/entfernt, 1â€“64 regulÃ¤re Klassen, Grenzen, Methode und feste Y-Obergrenze. SetHistogramSettings validiert Ã„nderungen atomar. Noch keine Flash-Speicherung.
- CalculateHistogram ist unabhÃ¤ngig von der GUI. Es berechnet aus dem aktuellen Ringpuffer gleich breite Klassen, darunter eine Unterlaufklasse und darÃ¼ber eine Ãœberlaufklasse. RegulÃ¤re Intervalle sind [Untergrenze, Obergrenze); die letzte Klasse schlieÃŸt das globale Maximum ein. Nichtendliche Werte und ungÃ¼ltige Widerstandswerte werden gezÃ¤hlt, aber nicht einsortiert.
- Implementierte A-SMU-Methoden: Auto Bin passt X an die Datenextrema an (mit Schutzspanne fÃ¼r identische Werte) und Y an die hÃ¶chste Klasse. Fit behÃ¤lt X-Grenzen und Klassenanzahl und passt nur Y an. Off hÃ¤lt X und Y fest; hÃ¶here Balken werden geclippt. SmartScale wÃ¤hlt Auto Bin, wenn Daten auÃŸerhalb der Grenzen liegen oder weniger als ein Viertel der eingestellten X-Spanne belegen, sonst Fit. Dies ist unsere definierte Auswahlregel, keine behauptete Nachbildung eines proprietÃ¤ren Keithley-Algorithmus.
- AUTO SCALE aktiviert SmartScale. Manuell eingegebene Grenzen wechseln zu Fit; eine manuelle Y-Obergrenze wechselt zu Off. Alle Methoden verwenden die vom Nutzer gewÃ¤hlte Klassenanzahl; Ã„nderungen fÃ¼hren zur Neuberechnung aus dem Puffer.
- Datenquelle ist derzeit ausschlieÃŸlich der existierende Active Buffer; auswÃ¤hlbar sind V/I/P/R. Remove blendet die Quelle aus, CLEAR BUFFER lÃ¶scht den gemeinsamen Messpuffer und betrifft auch Graph/Statistik. Ausgangszustand wird nicht verÃ¤ndert.


### Reading Table (2026-11-22)
- Die Reading Table liest denselben aktiven Messpuffer wie Graph, Histogramm und Statistik. Alle vier MessgrÃ¶ÃŸen V/I/P/R stammen aus den gespeicherten BufferSamples; keine erneute Berechnung aus aktuellen Ausgangseinstellungen.
- BufferClass fÃ¼hrt eine Gesamtzahl der seit Reset hinzugefÃ¼gten Samples und den ersten Zeitstempel. Damit bleiben die angezeigten Messpunktindizes auch beim Ãœberschreiben des Ringpuffers fortlaufend. ClearMeasurementBuffer setzt diese Metadaten zurÃ¼ck.
- ReadingTableState hÃ¤lt eine lokale Momentaufnahme fÃ¼r PrÃ¤sentation und Auswahl (maximal 1024 Samples). LIVE aktualisiert sie und zeigt die letzte Seite; HOLD, BlÃ¤ttern oder Antippen eines Messpunkts friert sie ein. Die Messwerterfassung lÃ¤uft unabhÃ¤ngig weiter. Auch ein zwischenzeitliches LÃ¶schen des echten Puffers verÃ¤ndert die gehaltene Ansicht nicht; LIVE Ã¼bernimmt wieder den aktuellen Puffer.
- Zeitangaben sind relative Millisekunden seit Pufferstart, keine Kalenderzeit. Historische Source-Sollwerte werden derzeit nicht aufgezeichnet und daher nicht als eigene Source-Spalte dargestellt. Die Vorschau liest die zentrale GraphStyle-Einstellung.


## Hardware-Layer und statische Simulation â€“ 22.11.2026
Diese Festlegung ersetzt die frÃ¼here sinusfÃ¶rmige Demo-Simulation.

- `Core/Hardware/HardwareBackend.h` definiert `Hardware::Backend` mit `Apply(Request)` und `Read(now, Measurement&)`. Request enthÃ¤lt Spannungssollwert, Betrag der Strom-Compliance, Spannungs-/Strommessbereich, Ausgangsanforderung und Betriebsart. Ein spÃ¤terer ADC-Treiber darf `false` liefern, solange noch kein vollstÃ¤ndiger Datensatz vorliegt. Der Zeitparameter lÃ¤sst auch zustandsbehaftete dynamische Modelle zu.
- `SimulationBackend` berechnet idealen Spannungsbetrieb mit RESISTOR/OPEN/SHORT. CV: U=Sollwert, I=U/R. Bei Ãœberschreitung der Compliance: symmetrisch begrenzter Strom und U=IÂ·R. OPEN: I=0; SHORT: U=0 und Strom mit Vorzeichen des Sollwerts bis zur Compliance. Bei Sollwert null flieÃŸt auch im Kurzschluss kein Strom. Korrigiert am 04.12.2026: ZERO/Z_HIGH liefern bei passiver Last ohne externe Quelle U=I=0; RELAY_OFF misst die interne Restspannung bei I=0. Keine kÃ¼nstliche Welligkeit und kein Ersatzwert fÃ¼r einen Null-Sollwert.
- `Hardware::Measurement` ist gleichzeitig `BufferSample`: Zeitstempel, U/I/P/R, WiderstandsgÃ¼ltigkeit, CV/CC/OFF, tatsÃ¤chlicher Ausgangsstatus, getrennte Spannungs-/Strom-Overrange-Bits und Fehlercode. Die Statusbytes nutzen bisheriges Alignment-Padding; ein Sample bleibt 24 Byte groÃŸ. Leistung und Widerstand entstehen im Hardware-Layer.
- SystemClass besitzt Backend, SimulationSettings und den aktuellen gemeinsamen Messdatensatz. MainPage liest diesen Datensatz; der Ringpuffer Ã¼bernimmt ihn unverÃ¤ndert fÃ¼r Graph, Histogramm, Statistik und Reading Table. Die noch vorhandenen einzelnen Messwert-Setter dienen nur der alten Host-Test-Injektion; Produktions-Erfassung erfolgt atomar Ã¼ber das Backend.
- Erfassung alle 100 ms; Ã„nderungen an Last, Sollwert, Compliance, Ausgang oder Bereichen lÃ¶sen im nÃ¤chsten Execute-Aufruf eine sofortige Aktualisierung aus. Fehlerhafte Backend-Samples bleiben mit Fehlerstatus im Puffer; Graph/Histogramm/Statistik Ã¼berspringen sie und Reading Table zeigt Striche. Ohne Backend werden keine Messpunkte erfunden.
- Simulationslast und VerfÃ¼gbarkeitsmasken liegen zentral in SystemClass. Standardlast: 1 kOhm, alle Bereiche verfÃ¼gbar. Positive endliche WiderstÃ¤nde sind erlaubt; die GUI-Einheit Ã¤ndert nur Ein-/Ausgabe. Keine Flash-Persistenz.
- VerfÃ¼gbare Bereiche: Â±5/Â±30 V sowie Â±10 ÂµA/Â±1 mA/Â±100 mA/Â±1 A. Aktive Bereiche kÃ¶nnen nicht deaktiviert werden. Setter, AUTO-Auswahl und Widerstandspresets dÃ¼rfen keine deaktivierten Bereiche auswÃ¤hlen. Die normalen GerÃ¤teseiten wÃ¤hlen weiterhin aktive Bereiche.
- Strom-Compliance ist jetzt unabhÃ¤ngig vom Strommessbereich (0 bis 1 A). Ein kleinerer Messbereich lÃ¶scht oder reduziert die Compliance nicht. OVERRANGE ist ein Status und verÃ¤ndert die erzeugten Werte nicht. Dies ersetzt die frÃ¼here Kopplung von CurrentLimitMax an den Messbereich.
- Backend-Wechsel: zunÃ¤chst OFF an den bisherigen Treiber, dann Backend lÃ¶sen/wechseln. SIM OFF bedeutet derzeit NO HARDWARE und OUTPUT OFF; ein reales Backend existiert noch nicht. Beim Aktivieren von SIM wird nach dem Wechsel der simulierte Ausgang gemÃ¤ÃŸ aktuellem Entwicklungsbetrieb wieder eingeschaltet. Es wird kein realer Ausgang aktiviert.
- Die Simulation unterstuetzt Spannungs- und Stromquelle mit dem jeweiligen Compliance-Limit; siehe [Sweep.md](Sweep.md).
- Host-Tests: 5 V/20 mA bei 1 kOhm, 100 Ohm, OPEN, SHORT; CV/CC-Grenze, negative/Null-Sollwerte, Null-Compliance, OFF, NaN/Inf, sehr kleine/groÃŸe Lasten, Overrange ohne BegrenzungsÃ¤nderung, Bereichsmasken, gemeinsame Samples, ZeitstempelÃ¼berlauf und Backend-Wechsel.


### Simulationsrauschen â€“ 22.11.2026
Die Simulation enthÃ¤lt jetzt gleichverteiltes relatives Messrauschen von Â±0,01 % fÃ¼r Spannung und Strom mit getrennten Pseudozufallsfolgen. Es wird nach dem idealen Last-/Compliance-Modell aufgebracht; CV/CC wird weiterhin vom idealen Modell bestimmt. Die gemessenen Werte kÃ¶nnen deshalb geringfÃ¼gig Ã¼ber Sollwert oder Compliance liegen. Leistung und Widerstand werden aus den verrauschten U/I-Werten berechnet; OVERRANGE bezieht sich ebenfalls auf die verrauschten Messwerte. Elektrische Nullwerte bleiben null (zum Beispiel OPEN-Strom und SHORT-Spannung). OUTPUT OFF erzwingt keine Nullwerte; es gilt das jeweilige OFF-Modell am Dokumentanfang.

Die Rauschwerte werden aus Zeitstempel und Kanal abgeleitet: Wiederholte Reads desselben Zeitpunkts bei AUTO-Range liefern identisches Rauschen. Kein zusÃ¤tzlicher Rauschpuffer oder Zufallsgeneratorzustand; die Messkadenz bleibt unverÃ¤ndert. Gemeinsamer Messdatensatz fÃ¼r Anzeige und Auswertungen. Â±0,01 % bezeichnet die Amplitudengrenze relativ zum Messwert, nicht zum Messbereich und nicht den RMS-Wert.


### Stabile Zeitkurven bei laufender Erfassung â€“ 22.11.2026
Fehlerkorrektur: Die bisherige Min/Max-Verdichtung teilte alle sichtbaren Samples bei jedem Frame neu in bis zu 32 gleich groÃŸe Gruppen nach Sampleanzahl ein. Ab dem 33. Punkt konnten dadurch Ã¤ltere Spitzen verschwinden oder anders verbunden werden, obwohl die gespeicherten Daten unverÃ¤ndert waren.

Zeitkurven verwenden jetzt feste Zeitintervalle innerhalb des aktuellen X-Achsenausschnitts. Bei unverÃ¤nderter X-Achse Ã¤ndern angehÃ¤ngte Messpunkte keine bereits abgeschlossenen Intervalle. Das noch offene Intervall darf sich ergÃ¤nzen; bei Scrollen/Zoom oder automatisch wachsender Gesamthistorie wird der verÃ¤nderte Ausschnitt neu abgebildet. Min/Max, DatenlÃ¼cken und Nachbarpunkte zum Clipping bleiben erhalten. Maximal 66 Zeichenpunkte bei 32 Intervallen, weiterhin unter dem vorhandenen 96-Punkte-Limit; keine zusÃ¤tzlichen dauerhaften RAM-Puffer. I-V behÃ¤lt die chronologische Gruppierung, weil Spannung dort nicht monoton sein muss.

Regression: Neun Sekunden echte Simulationsdaten werden schrittweise angehÃ¤ngt; bisherige Buffer-Samples und die Zeichenpunkte abgeschlossener Zeitintervalle werden vor/nach jedem neuen Sample verglichen. Der Test schlug mit der alten Gruppierung fehl und besteht mit der Korrektur.


### Full buffer als Standard und ruhige Achsen â€“ 22.11.2026
MainPage und MENU/Graph starten jetzt mit Full buffer. Die Zeitachse zeigt den vorhandenen Verlauf und erweitert ihre Spanne in 1/2/5-Stufen (standardmÃ¤ÃŸig mindestens 10 s, danach 20/50/100 s). Der linke Rand bleibt beim ersten erhaltenen Messpunkt; nach Ãœberschreiben des Ringpuffers rÃ¼ckt dieser weiterhin vor. Unter SCALE heiÃŸt die bisherige Window-Einstellung in Full buffer nun Min span.

Ursache des verbleibenden Kurvenwanderns: Die zuvor korrigierten Zeitintervalle waren nur bei unverÃ¤nderter X-Achse stabil. Full buffer passte deren Breite bisher bei jedem neuen Sample an. Stufenweise Erweiterung verhindert dieses stÃ¤ndige Umgruppieren. Bei einem tatsÃ¤chlichen Wechsel der Zeitspanne wird die Kurve neu skaliert und verdichtet; dies ist keine Ã„nderung an den Messwerten.

Automatische Y-Achsen behalten ihre Grenzen, solange neue Daten hineinpassen. Nur auÃŸerhalb liegende Werte erweitern die Grenzen mit Reserve. AUTO SCALE passt ausdrÃ¼cklich erneut eng an die Daten an. Konstante Startdaten etablieren noch keine dauerhafte Rauschspanne. Manuelle Achsen bleiben unverÃ¤ndert. Die kleine Reading-Table-Vorschau Ã¼berspannt weiterhin exakt ihre Daten, passend zur Auswahl per Antippen.

Host-Regression prÃ¼ft zusÃ¤tzlich den Full-buffer-Standard, unverÃ¤nderte alte Kurvenpunkte beim AnhÃ¤ngen zwischen 4 und 9 s, gleichbleibende Y-Achsen bei Werten innerhalb der Grenzen, Erweiterung bei AusreiÃŸern und erneutes Einpassen mit AUTO SCALE.


### Schrittweise Zeitachse als Standard â€“ 22.11.2026
Ersetzt den zuletzt gewÃ¤hlten Full-buffer-Standard: Main und MENU/Graph starten mit Step scrolling, 10 s Fensterbreite und 2 s Schrittweite. Bis einschlieÃŸlich t=10 s bleibt der Ausschnitt 0â€“10 s; der erste spÃ¤tere Messwert verschiebt ihn auf 2â€“12 s, anschlieÃŸend 4â€“14 s usw. Bei verzÃ¶gerten Frames werden erforderliche Schritte direkt nachgeholt. Die X-Skalierung bleibt gleich.

SCALE bietet weiterhin Full buffer als Alternative. Window bestimmt im Step-scrolling-Modus die Breite; die Schrittweite betrÃ¤gt 20 % davon (5 s Fenster â†’ 1 s Schritt). Manuelle Skalierung/Pan bleiben bis AUTO SCALE bestehen. Die ruhige Y-Automatik bleibt erhalten.

Die Verdichtung verwendet jetzt am Zeitursprung ausgerichtete Intervalle, damit auch beim Fenstersprung Spitzen im Ã¼berlappenden, vollstÃ¤ndig sichtbaren Bereich gleich bleiben. HÃ¶chstens 33 Intervalle plus Clipping-Nachbarn (68 Punkte), weiterhin innerhalb des bestehenden 96-Punkte-Limits. Messpuffer und Erfassung werden nicht geÃ¤ndert.


### Kompakter Messpuffer: P/R dynamisch â€“ 22.11.2026
Ersetzt die bisherige Speicherung von Leistung und Widerstand: Hardware::Measurement / BufferSample enthÃ¤lt nur noch U, I, Zeitstempel, CV/CC, Ausgangs-/Overrange-Flags und Fehlerstatus. GrÃ¶ÃŸe jetzt 16 statt 24 Byte; der Ringpuffer mit unverÃ¤ndert 1024 Punkten benÃ¶tigt 16 statt 24 KiB. Auch alle Sample-Kopien in den Ansichten sind entsprechend kleiner.

GetPower() berechnet UÂ·I und GetResistance() U/I bei Bedarf zentral im Hardware-Datentyp. WiderstandsgÃ¼ltigkeit wird ebenfalls abgeleitet (endliche Werte, |I| mindestens 1 nA, endlicher Quotient); ein eigener GÃ¼ltigkeitswert wird nicht mehr gespeichert. Die Ansichten prÃ¼fen diese GÃ¼ltigkeit und zeigen bei ungÃ¼ltigem R weiterhin Striche. Fehlerhafte Samples werden von den Auswertungen weiterhin ausgelassen.

Main, Statistik, Graph, Histogramm, Simulation, Reading Table und XY-Vorschau verwenden dieselben dynamischen Berechnungen. Statistik wertet P/R weiterhin pro einzelnem Messpunkt aus, niemals aus gemittelten U/I-Werten. Unbenutzte SetPower/SetResistance und die bisherige Aktualisierung abgeleiteter Cache-Werte wurden entfernt. Keine Ã„nderung an Messrate, Rauschen, Fensterbreite oder RingpufferkapazitÃ¤t. Host-Tests prÃ¼fen 16-Byte-Layout, dynamische Werte nach U/I-Ã„nderung, Null-/ungÃ¼ltige StrÃ¶me sowie alle bisherigen Auswertungen.

Pico-Build nach dem Umbau: 158.132 statt 201.148 Byte statisch belegtes RAM (58,5 % statt 74,4 %). Ersparnis einschlieÃŸlich aller Sample-Kopien: 43.016 Byte, rund 42 KiB. Build und Host-Tests erfolgreich.


### Standardfenster 100 Sekunden â€“ 22.11.2026
Der Standard fÃ¼r MainPage und MENU/Graph betrÃ¤gt jetzt 100 s bei 10 Rasterteilungen, also 10 s/div. Step scrolling verschiebt weiterhin um 20 % der Fensterbreite: 0â€“100 s â†’ 20â€“120 s â†’ 40â€“140 s. Diese Vorgabe ersetzt das frÃ¼here 10-s-Standardfenster. PufferkapazitÃ¤t (1024 Samples), Messrate und ruhige Y-Automatik bleiben unverÃ¤ndert.


### Schrittweite genau eine Rasterteilung â€“ 22.11.2026
Nutzerkorrektur: Step scrolling verschiebt um genau Window / XDivisions, nicht mehr um 20 %. Beim Standardfenster 100 s mit 10 Rasterteilungen sind das 10 s: 0â€“100 â†’ 10â€“110 â†’ 20â€“120 s. Bei anderer Fensterbreite bleibt der Schritt ebenfalls genau eine Rasterteilung. Messrate, Puffer und Y-Automatik bleiben unverÃ¤ndert.


### VollstÃ¤ndige Messpunkte als Pixelkurven â€“ 22.11.2026
Die starke 32-Intervall-Verdichtung fÃ¼hrte bei 100 s Fensterbreite zu nur wenigen dargestellten Werten in den ersten 10 s. Main-Graph, MENU/Graph und Reading-Table-Vorschau verwenden jetzt GDClass::DrawPlotTrace mit einem generischen PlotPointSource. Alle gÃ¼ltigen Samples (maximal 1024) werden gelesen und direkt in ein einfarbiges 1-Bit-Pixelbild gezeichnet. Keine Min/Max-Auswahl in diesen drei Ansichten; nahe Punkte kÃ¶nnen aufgrund der DisplayauflÃ¶sung natÃ¼rlich auf dieselbe Pixelspalte fallen. Line/Points/Both, DatenlÃ¼cken und Clipping bleiben erhalten.

PlotRaster enthÃ¤lt die wiederverwendbare, SMU-unabhÃ¤ngige Rasterisierung. GraphState::Trace liefert daraus nur Koordinaten und GÃ¼ltigkeit aus den gespeicherten Daten. Das Ã¤ltere MakePoints bleibt als begrenzte HÃ¼llkurven-API erhalten, wird von den drei Ansichten aber nicht mehr verwendet. Drei bisherige PlotPoint-Arrays wurden entfernt.

GDClass verwendet einen gemeinsamen 25.600-Byte-Arbeitspuffer, maximal vier Kurven pro Frame, Bitmap-Handles 16â€“19 und zwei wechselnde RAM_G-BÃ¤nke (je vier Slots Ã  25.600 Byte, insgesamt Adressen 0 bis exklusiv 204800). Der Modal-Snapshot ab 0x40000 und ROM-Font-Handles 1/2 bleiben frei. L1-Bitmaps werden per SRC_ALPHA / ONE_MINUS_SRC_ALPHA eingefÃ¤rbt; Nullbits sind transparent. Der aktive Bildspeicher wird wÃ¤hrend des nÃ¤chsten Frame-Aufbaus nicht Ã¼berschrieben. Die Displayliste wÃ¤chst nicht mehr mit der Messpunktzahl. Der Bildtransfer verursacht zusÃ¤tzliche SPI-Zeit, besonders bei vier Kurven.

Host-Tests prÃ¼fen alle 100 Punkte der ersten 10 s im Pixelbild, unverÃ¤nderte Messdaten, Moduswahl, Clipping und Unterbrechungen durch ungÃ¼ltige Daten. EVE-Ausgabe, Farbkomposition und Touch-Reaktionszeit mÃ¼ssen nach Upload am Display geprÃ¼ft werden.


### L1-Transparenz korrigiert â€“ 22.11.2026
Die erste Bitmap-Version verwendete irrtÃ¼mlich ONE/ONE-Blending und zeichnete dadurch eine gefÃ¼llte FlÃ¤che. FT813 L1 enthÃ¤lt ein Alpha-Bit und keine RGB-Farbbits. DrawPlotTrace verwendet jetzt SRC_ALPHA / ONE_MINUS_SRC_ALPHA: Nullbits erhalten Hintergrund und Raster, gesetzte Bits zeichnen die Kurvenfarbe. Quelle: FT81X Series Programmer Guide, BITMAP_LAYOUT-Formattabelle, https://brtchip.com/wp-content/uploads/Support/Documentation/Programming_Guides/ICs/EVE/FT81X_Series_Programmer_Guide.pdf . Die tatsÃ¤chliche Ausgabe muss am Display nachgetestet werden.


### Main-Diagramm ohne Verschieben â€“ 22.11.2026
ZusÃ¤tzlich zum bereits deaktivierten Pinch-Zoom ist nun auch Ein-Finger-Pan im Main-Diagramm deaktiviert. Drags innerhalb der PlotflÃ¤che werden konsumiert und Ã¤ndern weder Achsen noch Ansicht; sie gelten nicht als Tipp. Automatische ZeitfenstersprÃ¼nge und Doppeltipp fÃ¼r AUTO SCALE bleiben erhalten. Die groÃŸe MENU/Graph-Seite behÃ¤lt Zoom und Verschieben.


### Main-Slide Ã¼ber der DiagrammflÃ¤che wiederhergestellt â€“ 22.11.2026
Korrektur der Touch-Zuordnung: Horizontales Wischen Ã¼ber dem Main-Diagramm wechselt wieder Source/Statistics/Graph. Die Kurve selbst bleibt gegen Pan/Zoom gesperrt. SourcePanel Ã¼bernimmt Swipes auch innerhalb der PlotflÃ¤che; kurze Taps gehen weiter an GraphPanel. Vertikale Bewegungen und abgebrochene Gesten wechseln keine Seite. Mehrfingerkontakte bleiben gesperrt.


### Lesbare Diagrammachsen â€“ 22.11.2026
Main und MENU/Graph beschriften die Zeitachse jetzt als MM:SS (100 s â†’ 01:40). Minuten laufen Ã¼ber 59 hinaus; negative manuelle Ausschnitte erhalten ein Minuszeichen. Bei BeschriftungsabstÃ¤nden unter einer Sekunde kommen passend zum Zoom Nachkommastellen hinzu. I-V behÃ¤lt Spannungswerte auf X.

Automatische Werteachsen werden auf 1/2/2,5/5-Schritte pro Dekade mit ausgerichtetem Startwert eingepasst. Die Beschriftung verwendet ein gemeinsames Engineering-PrÃ¤fix pro Achse und zur Rasterweite passende Nachkommastellen statt pauschal vier signifikanter Stellen. So werden bei etwa 100 mV und Â±0,01 % Rauschen unterschiedliche Rasterwerte lesbar (z. B. 99,985 / 99,990 / 99,995 / 100,000 mV). Die ruhige Y-Automatik und manuelle Achseneinstellungen bleiben erhalten.

Host-Tests prÃ¼fen MM:SS inklusive MinutenÃ¼bertrag, negative Zeiten, Subsekundenformat und eindeutig unterschiedliche Ticktexte fÃ¼r den engen 100-mV-Bereich.


### Main-Y-Achse enger eingepasst â€“ 22.11.2026
Nur das kompakte Main-Diagramm verwendet tightYAxis: tatsÃ¤chliches Minimum/Maximum mit 5 % Reserve pro Seite, ohne zusÃ¤tzliches Aufrunden der Achsengrenzen auf schÃ¶ne Rasterwerte. Die Skala bleibt stabil, solange die Werte hineinpassen und mindestens 75 % der HÃ¶he belegen; andernfalls wird neu eingepasst. Die groÃŸe Graph-Seite behÃ¤lt ihre gerundeten RasterabstÃ¤nde. Die Beschriftung berÃ¼cksichtigt auch ungerade Rasterweiten mit begrenzter zusÃ¤tzlicher Genauigkeit, damit die Texte in die Achsenleiste passen.


### Pico-kompatible Zeit-/Indexausgabe â€“ 22.11.2026
Die bisher verwendeten printf-Formate %llu und %02llu wurden auf dem Pico als lu/0lu ausgegeben. Zeitachse und Reading-Table-Index (einschlieÃŸlich Detaildialog) verwenden jetzt DisplayFormat::FormatUnsigned zur direkten dezimalen 64-Bit-Konvertierung, ohne Long-long-UnterstÃ¼tzung der libc vorauszusetzen. Minuten werden darÃ¼ber zweistellig aufgefÃ¼llt; Sekunden bleiben zweistellig. Indizes behalten ihren vollen 64-Bit-Wertebereich. Host-Test umfasst Null, Padding, Werte oberhalb 32 Bit, UINT64_MAX und kleine Zielpuffer; Hardware-Ausgabe nach Upload prÃ¼fen.


### Automatische X-/Y-Zoomgeste â€“ 22.11.2026
MENU/Graph erkennt die Zoomrichtung aus der ersten deutlichen Ã„nderung der Zwei-Finger-AbstÃ¤nde. Ãœberwiegend horizontales Spreizen/SchlieÃŸen zoomt nur X, vertikales nur Y, diagonales beide Achsen. Kein Auswahlbutton. Als Ã¼berwiegend gilt mehr als doppelte Ã„nderung gegenÃ¼ber der anderen Richtung; Bewegungen unter 4 Pixel werden zunÃ¤chst ignoriert. Die erkannte Achse bleibt bis zum vollstÃ¤ndigen Loslassen gesperrt, damit die Geste nicht ungewollt wechselt.

Die anfÃ¤ngliche Fingermitte bleibt der Bezugspunkt. Bei getrenntem Zoom bleiben die Werte der Gegenachse unverÃ¤ndert. Nach Zoom sind die Achsen manuell, AUTO SCALE aktiviert wieder die Automatik. Der Main-Graph bleibt ohne Zoom/Pan, der Seiten-Slide bleibt erhalten. Host-Tests prÃ¼fen horizontale, vertikale und diagonale Gesten, geringe Bewegungen sowie Richtungssperre und unverÃ¤nderte Gegenachse.


### Reading Table zeilenweise live â€“ 22.11.2026
LIVE zeigt jetzt immer die letzten bis zu acht Messpunkte. Nach FÃ¼llen der Ansicht rÃ¼ckt mit jedem neuen Messpunkt eine Zeile nach oben, der neue Wert erscheint unten. Der bisherige Sprung auf eine fast leere neue Seite nach jeweils acht Werten entfÃ¤llt. Dies gilt vor und nach Erreichen der RingpufferkapazitÃ¤t. HOLD behÃ¤lt seine Momentaufnahme; Previous/Next blÃ¤ttern weiterhin in Acht-Zeilen-Schritten, begrenzt auf das letzte vollstÃ¤ndige Fenster. Last und Messpunktauswahl zeigen am Pufferende ebenfalls ein vollstÃ¤ndig gefÃ¼lltes Fenster, sofern mindestens acht Werte existieren.


### Zeitachse nach Clear Buffer â€“ 24.11.2026
ClearMeasurementBuffer leert den zentralen Puffer; BufferClass erhoeht bei jedem Reset eine Generation. Beide Graph-Ansichten erkennen diese unabhaengig von Sichtbarkeit und Sampleanzahl. Der gemeinsame Zeitursprung ist der erste Messpunkt seit Reset (GetStartTimeMs), auch nach Ringpuffer-Ueberschreiben. GraphState setzt beim Reset die Zeitachse auf automatisch, Start 0 und die eingestellte Fensterbreite; manuelle Y- und I-V-Achsen sowie Kurvenauswahl bleiben erhalten.


### RAM-sparende Messwertansichten und 50-Punkte-Seitenspeicher â€“ 24.11.2026

Diese Festlegung ersetzt die bisherigen vollstaendigen Messpuffer-Kopien in den Ansichten und die vollstaendige HOLD-Momentaufnahme der Reading Table.

- SystemClass.Buffer bleibt der einzige Messringpuffer mit 1024 Samples. BufferView referenziert seine bis zu zwei zusammenhaengenden Speicherabschnitte in zeitlicher Reihenfolge und besitzt keine Messdaten. Main-Graph, MENU/Graph, Histogramm und XY-Popup verwenden diesen lesenden Zugriff. Das XY-Popup betrachtet wie bisher die letzten maximal 256 Punkte.
- Ansichten werden nur synchron vor der naechsten Pufferaenderung ausgewertet. System.Execute und Zeichnen laufen derzeit nacheinander in der Hauptschleife; spaetere parallele Erfassung muss den Zugriff explizit koordinieren. Keine Verlagerung der entfernten Kopien auf Stack oder Heap.
- ReadingTableState speichert genau einen Ausschnitt mit maximal 50 Samples (800 Byte Messdaten), der alle acht sichtbaren Zeilen umfasst. LIVE folgt den neuesten acht Werten. HOLD haelt nur den geladenen Ausschnitt samt Zeit-/Indexbezug fest. Beim Blaettern ausserhalb dieses Ausschnitts werden benoetigte Werte aus dem zentralen Puffer nachgeladen; es gibt kein eingefrorenes Archiv des gesamten Verlaufs mehr.
- Gesamtzahl und Indexgrenzen der gehaltenen Ansicht bleiben bis LIVE konstant. Nachladen prueft fortlaufende Indizes und Reset-Generation: ueberschriebene oder geloeschte Daten werden niemals durch neue Werte mit gleich aussehenden Indizes ersetzt. Ist die angeforderte Seite nicht mehr vorhanden, bleibt die aktuelle Seite erhalten und die GUI weist auf LIVE hin. Bereits gespeicherte 50 Punkte bleiben auch nach Clear erhalten.
- Die Vorschau und ihre Messpunktauswahl beziehen sich auf den geladenen Ausschnitt. Clear Buffer und der gemeinsame Graph-Zeitreset bleiben wirksam.
- Host-Tests pruefen direkte Referenzen, Ringumlaeufe, Gleichheit der Graph-/Histogrammauswertung mit einer Referenzkopie, alle sichtbaren Zeilen ueber Cachegrenzen, HOLD, Ablauf von Seiten, Reset-Generationen, LIVE und Vorschau-/Detaildialoge. Groessengrenzen verhindern erneute grosse UI-Puffer.


### NPLC-Profile und Messkadenz – 24.11.2026
SystemClass besitzt den NPLC-Profilindex mit validierendem SetNplcProfile. MeasurementSettings.h definiert die sechs Profile, Standard und feste 50-Hz-Netzfrequenz einmalig. Zeiten entsprechen den nominalen AD7177-2-Sinc5+Sinc1-Einschwingzeiten bei 16 MHz: 200 / 2000 / 10000 / 20016 / 100000 / 200000 us je Kanal. Paarzeit und Rate werden abgeleitet. Quelle: AD7177-2 Datenblatt Rev. B, Tabelle 20, https://www.analog.com/media/en/technical-documentation/data-sheets/ad7177-2.pdf . NPLC bezeichnet hier eine aequivalente Filterzeit, keine garantierte rechteckige Integrationsapertur.

Ersetzt die feste 100-ms-Simulationskadenz: Execute verwendet einen ueberlaufsicheren Mikrosekundenabstand fuer U/I-Paare. Pro Aufruf entsteht hoechstens ein Sample, verpasste Intervalle werden nicht kuenstlich aufgefuellt. Hohe Raten bleiben durch Polling/Rendering begrenzt. Zeitstempel im kompakten Messpuffer bleiben Millisekunden; Sub-ms-Samples koennen gleiche Zeitstempel und damit gleiche simulierte Rauschwerte haben. Die Simulation bildet bislang weder die ADC-Filterantwort noch die NPLC-abhaengige Rauschreduktion oder zwei getrennte Messfenster ab. Bestehende sofortige Aktualisierungen bei Last-/Source-Aenderungen bleiben erhalten. Reale Backends erhalten den Profilindex im Request und liefern erst nach vollstaendigem U/I-Paar ein Sample; ihre Erfassung wird nicht durch den Simulationstimer gedrosselt. Noch keine Flash-Speicherung.

Die fruehere Formulierung von gleichzeitig gemessenem U/I gilt nur fuer das Simulationsmodell: Die reale Hardware multiplexiert beide Kanaele. Ein gemeinsamer Datensatz behauptet keine simultane Wandlung.


### Unabhaengige Erfassung und GUI - 24.11.2026
Ersetzt die reine Main-Loop-Erfassung im Pico-Simulationsbetrieb: SimulationAcquisition besitzt einen Mbed-Thread mit Prioritaet AboveNormal und statischem 4096-Byte-Stack. Ein Ticker weckt ihn im NPLC-Paartakt. Der Interrupt setzt ausschliesslich ein Event; Modellberechnung erfolgt im Thread. Wiederholte unveraenderte Konfigurationen starten den Takt nicht neu. Verpasste Termine erzeugen keine erfundenen Nachholwerte.

SystemClass bleibt Domain-Eigentuemer. Der Worker erhaelt nur Request-/Simulations-Konfigurationsnachrichten und liefert vollstaendige Measurements. Ein Mutex schuetzt Konfigurationswechsel, Berechnung, FIFO und Diagnose. Der Worker beruehrt weder SystemClass, BufferViews, GUI noch SPI. Der einzige aktive Messring bleibt SystemClass.Buffer; das begrenzte Sweep-Archiv liegt ebenfalls in SystemClass auf Core 0; nur die Hauptschleife uebernimmt neue Samples vor dem Zeichnen. Damit bleiben alle direkt referenzierten Ansichten waehrend eines Frames stabil.

AcquisitionCore::Capacity definiert eine feste Transport-FIFO mit 256 noch nicht uebernommenen Samples (4096 Byte), keine Kopie des Messverlaufs. Bei 2500 Paaren/s ueberbrueckt sie 102,4 ms ohne Abnahme. Voll: aeltestes ausstehendes Sample verwerfen, neuesten Wert behalten, queueOverruns erhoehen. Verpasste Erfassungstermine werden als missedDeadlines gezaehlt. GetAcquisitionStats liefert beide Zaehler; GetHardwareStatusText zeigt ACQ OVERRUN. ClearMeasurementBuffer leert auch ausstehende Daten und Diagnose. OFF/Backend- oder Konfigurationswechsel verwerfen alte ausstehende Daten, damit kein alter Zustand nachtraeglich erscheint. Bereits gespeicherte Historie bleibt erhalten.

Die Hauptschleife uebernimmt pro Execute hoechstens die FIFO-Kapazitaet und zeigt den letzten vollstaendigen Messwert. AUTO-Range wird aus dem uebernommenen Wert aufgeloest, die neue Konfiguration gilt ab dem folgenden Erfassungszyklus. Nach Einstellungen beginnt ein neuer Paarzyklus; der asynchrone Betrieb erzeugt keine sofortige kuenstliche Messung. Die synchrone Schnittstelle bleibt fuer bestehende Host-Tests und als gemeldeter Startfehler-Fallback erhalten.

Touch wird unabhaengig von Messung und Frame-Takt alle 10 ms abgefragt, neue Frames fruehestens alle 33 ms. Dies sind Zeitziele, keine garantierten Bild-/Touchraten: EVE/SPI-Zeichenzeit kann die GUI weiter verzoegern, aber der hoeher priorisierte Erfassungsthread kann sie unterbrechen. Keine zusaetzliche Mittelung oder Reduktion gespeicherter Messwerte. Der reale ADC-Treiber fehlt weiterhin; vor parallelem ADC-SPI-Zugriff ist eine gemeinsame Transaktionsarbitrierung mit EVE zwingend erforderlich. Die bestehende ms-Zeitstempelaufloesung und das Simulationsrauschmodell bleiben unveraendert.


### Automatisches Zeitfenster passend zum Messpuffer - 24.11.2026
Ersetzt das feste automatische 100-s-Fenster in Main-Graph und MENU/Graph: Die Fensterbreite wird aus (Pufferkapazitaet - 1) * nominaler U/I-Paarzeit abgeleitet und auf eine passende 1/2/4/5-Dekadenstufe abgerundet. Bei vollem Puffer begrenzt zusaetzlich die tatsaechlich erhaltene Zeitspanne die Breite; so funktioniert auch ein NPLC-Wechsel mit gemischten Abstaenden im Verlauf. Der Zeitursprung bleibt der Pufferstart, die Achse wandert weiterhin in Schritten von einer Rasterteilung.

Bei 1024 Punkten: 0,01 / 0,1 / 0,5 / 1 / 5 / 10 NPLC ergeben nominal 0,4 / 4 / 20 / 40 / 200 / 400 Sekunden Fensterbreite. Bei 1 NPLC zeigt der Start 00:00 bis 00:40 mit 4 s/div. Beim Ueberschreiben alter Werte liegen diese links ausserhalb des automatischen Fensters. Keine Aenderung an Messrate, Speichertiefe oder Erfassungsdaten.

SCALE kennzeichnet die automatische Breite als Auto window. Eine ausdrueckliche Window-/Min-span-Eingabe bleibt auch bei NPLC-Wechseln und Clear erhalten; manuelles X/Pan/Zoom bleibt beim normalen Nachzeichnen erhalten. AUTO SCALE in der Zeitansicht aktiviert die passende automatische Breite wieder. Clear setzt den Zeitursprung weiterhin auf null. AUTO SCALE in I-V veraendert die Zeitfensterwahl nicht.


### Vollbild-Graph: automatische Y-Achse ohne wachsenden Leerraum - 24.11.2026
MENU/Graph passt automatische Y-Grenzen jetzt aus den aktuell sichtbaren Messwerten ein. Die bisherigen bereits gerundeten Achsengrenzen werden bei einer Erweiterung nicht erneut als Messwerte verwendet; dadurch addiert sich kein zusaetzlicher Leerraum. Veraltete grosse Skalen werden bei mindestens 25 % kleinerem passenden Raster zurueckgenommen. Bei mindestens zwei freien Rasterteilungen auf einer Seite und einer moeglichen Verschiebung um mindestens eine Teilung wird neu positioniert. Kleine Aenderungen innerhalb einer weiterhin passenden Skala bleiben ruhig.

Dies ersetzt das bisherige ausschliessliche Erweitern bis zum manuellen AUTO SCALE. Manuelle Y-Achsen, X-Zeitfenster und die engere Main-Graph-Skalierung bleiben erhalten. Regression prueft entfernte Extreme, verschobene Wertebereiche, stabile Wiederholungen, wiederholte obere Grenzueberschreitungen ohne aufsummierte Randerweiterung und manuelle Achsen.


### SYSTEM Settings: KeyClick und Backlight - 25.11.2026
SystemClass besitzt UserInterfaceSettings und validiert Helligkeit 5..100 Prozent sowie Dimmerzeit 0..1440 ganze Minuten. Konstanten werden zentral in UserInterfaceSettings.h definiert. Defaults: KeyClick ON, Backlight 40 Prozent (nahe bisherigem PWM-Wert 50/128), Dimmer 30 Minuten. Keine Flash-Persistenz in diesem Schritt; Neustart/Reset stellt Defaults her.

RegisterUserActivity aktualisiert die Inaktivitaetszeit und hebt Dimmen auf. UpdateUserInterface dimmt nach Ablauf auf den minimalen Backlightwert, ohne die konfigurierte Normalhelligkeit zu aendern. Der abgedimmte Zustand bleibt bis zur Bedienung bzw. einer Settings-Aenderung bestehen, auch ueber den millis-Ueberlauf. 0 Minuten deaktiviert den Dimmer. Alle erkannten Touchkontakte inkl. Multitouch zaehlen als Aktivitaet. WakeTouchGate konsumiert die erste komplette Beruehrung inklusive Loslassen; erst die naechste kann GUI-Aktionen ausloesen. Kein Einfluss auf Ausgang oder Erfassung.

BeeperClass liest die KeyClick-Freigabe ueber einen im Setup registrierten Callback direkt aus SystemClass. Nur Click wird unterdrueckt; Error und direkte Beep-Aufrufe bleiben verfuegbar. GDClass kapselt Backlight-PWM-Konvertierung 0..100 Prozent auf EVE 0..128 und schreibt nur bei geaendertem Hardwarewert. Der Cache ist Hardwarezustand, keine zweite Einstellungsquelle. Alle EVE-Zugriffe bleiben im Hauptthread.


## Geplante RTC und Kalenderzeit - 25.11.2026
Die fruehere Aussage, dass vorerst keine Mainboard-Aenderungen geplant sind, wird fuer folgende Erweiterung ergaenzt: Der Nutzer plant den DS3231 und liefert einen neuen Schaltplan zur gemeinsamen Pruefung. Bis dahin bleibt die bisherige Schaltplanbasis fuer implementierte Hardwarefunktionen massgeblich. Busadressen, Versorgungskonzept und offene Pruefpunkte stehen zentral im RTC-Abschnitt von Hardware.md.

SYSTEM > Settings enthaelt Date / Time als deaktivierte Vorbereitung (Unavailable / RTC not connected). Kein RTC-Treiber, keine I2C-Zugriffe und keine fiktive Kalenderzeit in diesem Schritt. Nach der Schaltplanpruefung sollen Datum/Uhrzeit und deren Gueltigkeitsstatus zentral ueber SystemClass und einen RTC-Hardwarezugriff gelesen/gesetzt werden; die GUI erhaelt keine eigene Uhr. RTC-Fehler bzw. ungueltige Zeit muessen erkennbar bleiben. Kalender-/Schaltjahrvalidierung, OSF-Auswertung und Zeitformat werden bei der Anbindung festgelegt.

Messintervalle, relative Messzeitstempel, Beeper und Backlight-Inaktivitaet bleiben auf monotonen Systemtimern. Stellen der Kalenderuhr darf diese Ablaeufe nicht beeinflussen. Die bisherige Laufzeitanzeige im Header bleibt bis zur RTC-Anbindung unveraendert; keine Kalenderzeit aus der Laufzeit ableiten.


## Source Settings ownership - 25.11.2026
SourceSettingsPage is a read-only presentation of SystemClass state with callbacks for editor requests. Application wiring opens the existing SourceModePopup, SourceRangePopup, NumberPadPopup (LimitValue) and OutputOffStatePopup instances. Source mode determines the displayed source range and opposite compliance quantity. No page-local domain settings, duplicate editors, or additional output enable action.

## Verbindliche Core-Aufteilung â€“ Nutzerfreigabe 27.11.2026

Ein RP2040/Pico, zwei Cores. Diese Festlegung ersetzt den vorangegangenen temporÃ¤ren Single-Core-Timerbetrieb:

- **Core 0:** EVE/GDClass vollstÃ¤ndig, Display/Touch/MenÃ¼s, USB, Beeper und spÃ¤ter W5500. SystemClass bleibt die einzige GUI-Schnittstelle fÃ¼r Domain-Werte und EigentÃ¼mer der Messhistorie. VerÃ¶ffentlichung neuer Messwerte, Statistik, Graphaufbereitung und Zeichnen bleiben synchron auf Core 0.
- **Core 1:** aktuell Simulation; spÃ¤ter reale ADC/DAC-Erfassung, Sweep-Timing und Hardware-Bereichsumschaltung. Keine EVE-/GUI-/USB-Aufrufe, keine direkte Ã„nderung an SystemClass oder der Historie.
- **SPI1 ausschlieÃŸlich Core 0:** EVE/W5500, SCK GP14, MOSI GP15, MISO GP12. **SPI0 ausschlieÃŸlich Core 1:** ADC/DAC Ã¼ber Isolator, SCK GP18, MOSI GP19, MISO GP16, DAC-CS GP10, ADC-CS GP11. **IÂ²C0 ausschlieÃŸlich Core 1:** SDA GP4, SCL GP5, MCP23017. Der aktuelle Simulator aktiviert diese kÃ¼nftigen SMU-Schnittstellen nicht. Teilnehmer eines Busses brauchen weiterhin nacheinander abgeschlossene Transaktionen mit passenden SPI-Einstellungen/CS; kein Buszugriff vom jeweils anderen Core.
- Eine einzige **256 Ã— 16 Byte = 4 KiB Messwert-FIFO** transportiert Samples Core 1 â†’ Core 0. Die 1024-Punkte-Historie bleibt auf Core 0; kein zweiter Live-Ring. Das seit 05.12.2026 separate Sweep-Archiv bleibt ebenfalls auf Core 0. Bei voller FIFO Ã¤ltesten Eintrag verwerfen, neuesten aufnehmen und Verlust zÃ¤hlen. Das ist keine Garantie lÃ¼ckenloser Sweep-Aufzeichnung. Bei Sweeps pausiert die Erfassung dagegen bei voller FIFO und verliert keine Punkte.
- Pico-SDK-Mutex (hardwaregestÃ¼tzt) schÃ¼tzt kurze FIFO-/Steuerzugriffe. Simulation und spÃ¤ter Hardware-I/O laufen auÃŸerhalb der Sperre; kein Zeichnen, Warten auf Messung oder USB unter der Sperre. Die lokale Interruptsperre des Beepers ist dafÃ¼r kein Ersatz.
- Einstellungen gehen als vollstÃ¤ndiger aktueller Datensatz in einer kleinen separaten Mailbox an Core 1. Noch nicht angewendete Sollwerte dÃ¼rfen durch neuere ersetzt werden. OFF ist zusÃ¤tzlich verriegelt, bis Core 1 es Ã¼bernommen hat; OFFâ†’ON zwischen zwei Worker-Aufrufen geht damit nicht verloren. CLEAR leert die FIFO und verwirft durch eine Revision auch bereits laufende Ergebnisse. Requested/Applied-Revision quittieren die Ãœbernahme, nicht einen kÃ¼nftig physisch abgeschlossenen Hardwarevorgang.
- Simulierte Sweeps verwenden explizite Befehls-IDs und quittierten Fortschritt. Reale Hardwaretreiber fehlen weiterhin; siehe [Sweep.md](Sweep.md).
- Kein zusÃ¤tzlicher dynamischer Messpuffer. FÃ¼r Core 1 wird ausdrÃ¼cklich ein separater 8-KiB-Stack reserviert (`core1_separate_stack`), damit Core 0 seinen bisherigen Stack behÃ¤lt.


## Triggersteuerung – 28.11.2026

SystemClass besitzt die Triggerkonfiguration und die gemeinsamen Befehle. TriggerController steuert die vorhandene Erfassung auf Core 1 und den synchronen Fallback; FIFO und aktiver Messring bleiben erhalten; das separate Sweep-Archiv wird ausschliesslich auf Core 0 verwaltet. Architektur, Bedienung und Erweiterung fuer reale Hardware/SCPI/Sweep stehen in [Trigger.md](Trigger.md).


### Graphdarstellung bei manuellen Triggern – 28.11.2026

Im Modus MANUAL zeigen Main-Graph und MENU/Graph jeden Messwert, auch bei Lines/Both. Die gemeinsame Darstellung umgeht dort die Auswahl jedes zweiten Samples, damit jeder Triggerimpuls sichtbar wird. AUTO/TIMER behalten ihre bisherige Reduktion. Die Auswahl betrifft nur die Darstellung, nicht Erfassung oder Messhistorie.


## EEPROM-Konfiguration – 28.11.2026

Die Persistenz für die angeforderten Measure-, Source- und System-Settings ist jetzt implementiert; Details und Grenzen stehen in [Settings.md](Settings.md). SystemClass besitzt SettingsPersistence. Der Service auf Core 0 erkennt Änderungen des serialisierten Domainzustands und speichert bestätigte Änderungen beim nächsten Service sofort; laufende Reglerbearbeitungen werden bis zum Loslassen gebündelt. Validierung erfolgt über Magic, Version, Länge, CRC und Wertebereiche. GUI-Panels greifen nicht auf EEPROM zu. AUTO-Range-Auflösung, Messwerte und unbestätigte Eingaben erzeugen keine Schreibvorgänge. Output-State ist hier Output Off State; Ausgangsfreigabe und Kalibrierung werden nicht persistiert.

Der synchrone AUTO-Fallback plant wieder relativ zur letzten tatsächlichen Messung, einschließlich Zeitüberlauf. Worker-AUTO und TIMER behalten den festen Terminraster.

## Linearer Sweep – 28.11.2026

Core 1 führt nun auch das Sweep-Timing aus. Einstellungen, Befehle, Status und Grenzen sind in [Sweep.md](Sweep.md) beschrieben. Home zeigt CONT, WAIT, RUN oder IDLE aus dem zentralen Systemzustand.


## Verbindliche Hardware-Fehlergleichungen – 29.11.2026

Vom Nutzer bestätigte Grundlage des analogen Regelpfads:

- `F_V = V_MON − V_SET`
- `F_I_HI = I_MON − I_SET`
- `F_I_LO = I_MON + I_SET`

Hier bezeichnen V_SET, I_SET, V_MON und I_MON die analogen, passend skalierten Signale des Schaltplans, nicht ungeprüft die in Volt/Ampere gespeicherten Benutzerwerte. Die Umsetzung von Benutzer-Sollwert und Limit auf diese Hardwarevorgaben folgt der unten beschriebenen Source-Bedienung. Am analogen I_SET wird der nichtnegative Stromgrenzbetrag vorgegeben; U149.1 erzeugt daraus `I_SET_N = −I_SET`. Der Inverter ist keine Absolutwertbildung für einen beliebig vorzeichenbehafteten DAC-Eingang.

Der MIN/MAX-Pfad verknüpft die Fehler gemäß Blatt 3 als `max(min(F_V, F_I_LO), F_I_HI)` und führt den ausgewählten Fehler über den Buffer und den Z-HIGH-Schalter dem PI-Regler zu. Die Analogschaltung besitzt keinen Source-Modusschalter; die Fehlerauswahl bestimmt den wirksamen CV-/CC-Regelpfad. Diese Gleichungen sind bei Simulation und späterer Hardwareansteuerung als gemeinsame Grundlage zu beachten.

Referenzen: [Blatt 2 – Error](<doc/hardware/Main_Board/SCH_MAIN_BOARD 2.0_2-Error_2026-11-10.svg>) und [Blatt 3 – Min_Max](<doc/hardware/Main_Board/SCH_MAIN_BOARD 2.0_3-Min_Max_2026-11-10.svg>).

## Gemeinsame Stellwerte und Source-Bedienung – 29.11.2026

SystemClass besitzt nur zwei zentrale Benutzerstellwerte V_SET und I_SET. Der Source-Modus bestimmt den vorzeichenbehafteten Sollwert und das als Betrag angezeigte Limit:

| Source-Modus | Sollwert | Limit | Analoge Spannungsvorgabe | Analoge Stromgrenze |
| --- | --- | --- | --- | --- |
| Voltage | V_SET | abs(I_SET) | V_SET | ±abs(I_SET) |
| Current | I_SET | abs(V_SET) | abs(V_SET) mit Vorzeichen von I_SET | ±abs(I_SET) |

Die Analogschaltung benötigt keinen Modusschalter. SystemClass übersetzt die Benutzerwerte in die physischen Vorgaben; diese sind nicht mit den unverarbeiteten gespeicherten Werten gleichzusetzen. Der gewöhnliche Backend-Request verwendet dafür die Spannungsvorgabe und eine positive Stromgrenze (voltageMode=true). CV/CC bleibt der tatsächliche Regelzustand, getrennt vom gewählten Source-Modus.

Beim Wechsel bleiben beide Beträge erhalten. Der neu aktive Sollwert übernimmt das Vorzeichen des vorherigen aktiven Sollwerts. Beispiel: Voltage −5 V / Limit 10 mA wird Current −10 mA / Limit 5 V und zurück. Ein vorhandenes gegensätzliches Vorzeichen des bisher inaktiven Werts wird dabei ersetzt. Die resultierenden Hardwarevorgaben bleiben gleich; der Moduswechsel startet die Erfassung nicht neu. Die explizite Änderung des aktiven Sollwertvorzeichens ändert dagegen die Ausgangsrichtung. Bei Null übernimmt copysign das Vorzeichen einschließlich negativer Null; es wird kein dritter Polaritätszustand gespeichert. Die erneute Auswahl desselben Modus verändert nichts. Während eines Sweeps bleibt der Moduswechsel gesperrt.

GetVoltageSetpoint/GetCurrentSetpoint liefern die zentralen Benutzerwerte. Source-Getter liefern den vorzeichenbehafteten Wert, Limit-Getter seinen Betrag. Limit-Setter ändern nur den Betrag und erhalten das gespeicherte Vorzeichen; Source-Setter erlauben die explizite Vorzeichenwahl. Widerstands-Presets schreiben direkt dieses Paar. AUTO berücksichtigt Messwert und Stellwertbetrag. Der manuelle Strommessbereich verändert I_SET nicht; ein Überschreiten bleibt über Overrange sichtbar. Die bisherigen Eingabegrenzen der Source- und Limit-Editoren bleiben bestehen. Der Moduswechsel übernimmt auch vorhandene Limits oberhalb des Strommessbereichs ohne Begrenzung oder Nullsetzen.

Persistenz speichert Version 2 und migriert das aktive Paar aus Version 1; Details in Settings.md. Neue Vorzeichen und Modus werden gemeinsam gespeichert. Keine zusätzliche Messhistorie, keine Änderung der Core-Zuständigkeiten.

Der explizit konfigurierte Strom-Sweep nutzt weiterhin seinen eigenen Stromverlauf und sein Spannungslimit, unabhängig vom GUI-Source-Modus. Reale ADC-/DAC-Treiber sind weiterhin nicht implementiert.

Validierung: Host-Tests Settings, Current Ranges, Hardware/Simulation, Sweep, Acquisition, Multicore und Menu Navigation. Die Simulationstests umfassen alle vier Lastmodelle mit jeweils negativem, positivem und null V_SET/I_SET (36 Kombinationen), Moduswechsel ohne zusätzlichen Messpunkt und explizite Polaritätswechsel im Current-Modus. Weitere Tests prüfen Vorzeichenübernahme in beide Richtungen, negative Null, unveränderte Beträge sowie Migration und gespeicherte Vorzeichen nach Neustart.

Alle genannten Host-Tests und der Pico-Build waren am 29.11.2026 erfolgreich. Build: 91.128 Byte statisches RAM (unverändert gegenüber dem vorherigen Zwischenstand), 183.528 Byte Flash. Kein Firmware-Upload.

## RP2040- und W5500-Pinbelegung – 30.11.2026

Maßgeblich für diese Pinliste ist [Mainboard-Blatt 12 vom 30.11.2026](<doc/hardware/Main_Board/SCH_MAIN_BOARD 2.0_12-RP2040_2026-11-30.svg>). Diese neue Revision ersetzt die ältere Pinbeschreibung von Blatt 12 vom 10.11.2026 oben, soweit sie abweicht. GPIO-Nummern und physische Pico-Pinnummern sind getrennt angegeben. Die Tabelle beschreibt die Schaltung, nicht den Implementierungsstand der Treiber.

| Funktion / Netz | Pico-GPIO | Pico-Pin | Zuständigkeit |
| --- | ---: | ---: | --- |
| Encoder A / `ENC_A` | GP0 | 1 | Frontplatte |
| Encoder B / `ENC_B` | GP1 | 2 | Frontplatte |
| Lüfter-Tachosignal / `FAN_SENSE` | GP2 | 4 | System |
| Ausgangstaster / `BTN_OUTPUT_EN` | GP3 | 5 | Frontplatte |
| `I2C0_SDA` | GP4 | 6 | Core 1: MCP23017 und DS3231 |
| `I2C0_SCL` | GP5 | 7 | Core 1: MCP23017 und DS3231 |
| Lüftersteuerung / `FAN_PWM` | GP6 | 9 | System |
| W5500-Interrupt / `ETH_INT_N` | GP8 | 11 | Core 0; aktiv low |
| `BUZZER` | GP9 | 12 | Core 0 |
| `D_DAC_CS` | GP10 | 14 | Core 1 / SPI0 |
| `D_ADC_CS` | GP11 | 15 | Core 1 / SPI0 |
| `SPI1_MISO` | GP12 | 16 | Core 0: Display und W5500 |
| `D_ZHIGH_EN` | GP13 | 17 | Core 1 |
| `SPI1_CLK` | GP14 | 19 | Core 0: Display und W5500 |
| `SPI1_MOSI` | GP15 | 20 | Core 0: Display und W5500 |
| `SPI0_MISO` | GP16 | 21 | Core 1: ADC/DAC über Isolator |
| Display-CS / `DISP_CS_N` | GP17 | 22 | Core 0 |
| `SPI0_CLK` | GP18 | 24 | Core 1: ADC/DAC über Isolator |
| `SPI0_MOSI` | GP19 | 25 | Core 1: ADC/DAC über Isolator |
| Display-Powerdown / `DISP_PD_N` | GP20 | 26 | Core 0 |
| Display-Interrupt / `DISP_INT` | GP21 | 27 | Core 0 |
| W5500-CS / `ETH_CS_N` | GP22 | 29 | Core 0 |
| Encoder-Taster / `ENC_SW_N` | GP26 | 31 | Frontplatte; aktiv low |
| W5500-Reset / `ETH_RST_N` (Ergänzung 01.12.2026) | GP28 | 34 | Core 0; aktiv low; Verdrahtung am Testboard bestätigt |

GP7 und GP27 bleiben frei. Im Schaltplanstand vom 30.11.2026 ist auch GP28 noch keinem Funktionsnetz und W5500-RST keinem Pico-GPIO zugeordnet. Nutzerfreigabe und Verdrahtungsbestätigung vom 01.12.2026: GP28 ist für `ETH_RST_N` reserviert und auf der Testplatine mit W5500-RST verbunden. Die Firmware aktiviert den Resetablauf (`W5500_RESET_CONNECTED=true` in `src/main.cpp`).

Resetbeschaltung: RSTn mit Pull-up nach 3,3 V (etwa 10 kΩ, sofern nicht bereits auf dem Modul vorhanden); keine direkte Verbindung nach 3,3 V parallel zum GPIO-Ausgang. Normalzustand HIGH, Reset LOW. Der Ablauf hält RSTn 1 ms LOW und wartet nach HIGH 50 ms vor dem ersten W5500-Zugriff. Beide SPI-CS-Leitungen werden zuvor auf HIGH gesetzt. Der Ablauf läuft auf Core 0 vor der Display- und Ethernet-Initialisierung.

Der W5500 an U181 erhält `MOSI`, `SCLK`, `MISO`, `CS` und `INT` über die oben genannten Netze sowie 3,3 V und DGND. W5500 und Display teilen SPI1, haben aber getrennte CS-Leitungen (GP22 bzw. GP17). Die Zugriffe benötigen SPI-Transaktionen und gegenseitige Absicherung auf Core 0, siehe `SharedSpiW5500.h` und den verifizierten LAN-Test in `SCPI.md`.

Hardwaretest 01.12.2026 nach Aktivierung von GP28 und Upload: Initialisierung und Empfang funktionieren. Beim ersten Start nach Hardware-Reset blieb DHCP ohne Wiederholung hängen (TX-Zähler 1). Deshalb bearbeitet Core 0 neben `handlePackets()` auch `sys_check_timeouts()` alle 20 ms unter der Ethernet-Kontextsperre. Nach erneutem Upload erhielt das Board per DHCP `192.168.178.24`; fünf von fünf Pings erfolgreich (2–11 ms), ARP mit MAC `66:07:E3:4F:69:22`. SCPI bleibt im Netzwerk-Diagnosemodus deaktiviert. Reset-Pulsform wurde nicht mit einem Oszilloskop gemessen.


## Direct vector baseline - 2026-12-01

User decision: first measure a simple direct-vector renderer without a graphics cache or software bitmap fallback. This supersedes the older bitmap rendering descriptions above. GDClass streams screen-space coordinates from the sole measurement BufferView into FT813 LINE_STRIP / POINTS commands. The 25,600-byte raster/vertex scratch buffer and bitmap-cache metadata have been removed. No curve vertices are retained between passes or frames; no measurement history is copied.

A first streaming pass counts the exact clipped vertices and strips. Once preceding widgets finish, the renderer checks REG_CMD_DL plus curve commands plus the caller's remaining-UI reserve against 8192 bytes. A fitting curve is streamed in a second pass (separate lines/points passes for Both style). No samples are reduced beyond the established live-display selection; sweep/manual traces retain every sample. Rejected curves are omitted as a whole; the renderer reports rejected and dlneed in timing diagnostics and displays a warning when the remaining budget permits it. There is no automatic bitmap fallback or silent point truncation. Multiple full curves may exceed the display-list budget.

Timing: plot_prepare measures axis preparation; plot_vector measures the counting/coordinate pass; plot_commands measures direct command output including its streamed coordinate calculation and FIFO waits. draw measures the complete page draw; dlmax is the completed display-list high-water mark. plot_raster and plot_upload remain zero. These timings do not isolate pure SPI transfer time from coordinate calculation during direct output. Overlay draws reserve additional space for their controls.

Previous prototype baseline, 1000 sweep readings and U/I curves: about 380 ms redraw (48 ms axes, two 35 ms vector attempts, two 66 ms rasterizations, two 61 ms bitmap uploads). Touch input/dispatch itself was below 1 ms. The same 1000-point hardware scenario must be repeated after upload because restarting clears the history.

Validation of direct-vector baseline: host graph suite passed, including streamed coordinates, clipping/gaps, points-only output, full-capacity traces, manual-trigger/sweep selection and navigation/gesture regressions. Pico build and upload succeeded. Static RAM: 128244 / 262144 bytes (48.9%), down from 154604 bytes with the bitmap cache. Prototype timing capture: tmp/logs/graph-direct-runtime.log.

Prototype measurement after direct-vector upload (1000 sweep points, runtime log UI ms about 114599-121297): page draw about 135-178 ms; axis preparation about 50 ms; preflight about 29.5 ms per curve; an accepted curve output pass about 44.8 ms including streamed coordinate calculation. Raster and bitmap-upload timings are zero. Curves were rejected by the display-list guard; reported dlneed reached 13000 bytes including remaining-UI reserve. This is not a successful full two-curve rendering benchmark: some frames rendered one curve, others rejected both. No further point reduction, caching or axis optimization was added. Ethernet remained INIT OK during capture; COM6 was closed after reading.


## Current graph renderer: separate L1 layers, no DMA - 2026-12-01

User-approved replacement for the direct-vector experiment above: render every supplied point into a separate transparent one-bit image for each visible curve. One shared 25,600-byte CPU raster work buffer is reused sequentially. Sweep/manual traces preserve all measurement points; the established live-display selection is unchanged. No second measurement history, vertex cache or retained curve cache. Four plot slots per bank, two alternating display-RAM banks below the modal snapshot at 0x40000, retain the previous frame until swap; handles 16-19 stay separate from modal/font handles. Curve color and SRC_ALPHA transparency are applied by EVE.

GDClass uploads each bitmap with one blocking SDK SPI block write after the three-byte RAM_G address header. No DMA and no per-byte transfer loop. Fully inside line segments bypass floating-point clipping; crossing segments and invalid-reading gaps retain clipping/break behavior. Geometry and pixel precision otherwise remain unchanged.

Display and touch request 8 MHz SPI mode 0 inside explicit Core-0 SPI access scopes, under the existing Ethernet exclusion guard. The EVE SDK initialization clock is restored to the same target. W5500 transactions retain 4 MHz and their own CS/settings. Runtime timing prints spi_hz from the actual hardware divider (nominal request may round down). Transfers remain blocking in this first version; DMA and graphics caching are deferred.

Pico build: static RAM 153840 / 262144 bytes (58.7%). Host regressions include raster clipping/gaps, extreme ranges, full-capacity point consumption, final endpoint, memory bounds and scratch-buffer clearing on reuse.

Prototype verification after upload: timing reports spi_hz=8000000 at frame entry, with interleaved W5500 activity. Ethernet INIT OK, DHCP 192.168.178.24; a TCP SCPI *IDN? query returned A-SMU,A-SMU,0,0.1. Idle Home draw about 3.4 ms. This idle timing is not a full-history bitmap benchmark; the 1000-point U/I sweep comparison requires a new acquisition after restart. Runtime capture: tmp/logs/graph-bitmap-runtime.log.


## Menu Graph: at most two curves - 2026-12-01

Menu -> Graph now has one main measurement and one optional additional measurement, selected through the existing shared MeasureModePopup instance. On first open, the main quantity follows the current measurement mode and the additional curve defaults to None. It is enabled only by an explicit choice in DATA. Confirmed layout: the colored main-measurement selector stays next to AUTO SCALE; the optional second curve is selected only through the existing Data button. The graph itself shows colored text legends. AUTO SCALE, main measurement, STATS, CURSOR and SIM/buffer count remain on the toolbar; navigation stays top right. Data offers the same second-curve choice instead of arbitrary Add/Remove.

The optional dialog offers Voltage, Current, Power, Resistance and None. The current main quantity is disabled there, preventing duplicate curves. Selecting another additional quantity replaces the previous one; None hides it without clearing measurements. Main-quantity changes preserve the additional curve; selecting the existing additional quantity swaps their roles. At most two curves are enabled. The main trace is drawn last, owns the labeled Y axis, statistics and cursor units. Each trace retains its own Y scale and stable measurement color.

This remains local Menu Graph presentation state, retained across tabs and Graph/I(V) switching during runtime. It does not change SystemClass measurement mode, output, acquisition or history and is not added to EEPROM. Home retains its single-quantity graph; I(V) retains its single current-versus-voltage trace. The shared measurement-mode dialog resets optional/disabled choices when reopened for the normal Home measurement selector.

Pico build: static RAM 153908 / 262144 bytes (58.7%); no additional sample or bitmap buffer.

Validation: graph host suite passed with optional selection, replacement without a third curve, duplicate exclusion, None, Cancel, primary/secondary swap, Graph/I(V) return, modal input blocking, and normal shared-dialog reset. Pico build and upload succeeded. Prototype startup log: tmp/logs/graph-two-curves-runtime.log. Visual selector/dialog layout still needs confirmation on the physical display.


Confirmed Graph layout correction - 2026-12-01: keep the main-measurement selector at (192,52), beside AUTO SCALE, and restore the previous STATS/CURSOR placement. Remove only the additional-curve selector from the plot; its existing selection button is available in DATA. Show both quantities as colored text legends. Main selection remains available directly from Graph; DATA and SCALE continue to use the same main selection. No renderer, acquisition, DMA or caching changes are part of this layout correction.

Touch measurement before this upload, with 1000 retained sweep points and two curves: page draw about 197.7 ms and touch-poll gap about 201 ms. Breakdown: axes 48.0 ms, rasterization 41.1 ms per curve, upload 22.9 ms per curve; remainder about 21.6 ms for statistics/widgets/labels. SPI hardware reports 8000000 Hz. The button placement itself accounts for little of the delay. Log: tmp/logs/graph-two-curves-delay-before.log. This measurement is diagnostic; no further performance optimization was applied without agreeing its scope.
