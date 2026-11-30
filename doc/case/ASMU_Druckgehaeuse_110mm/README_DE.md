# A-SMU – Druckgehäuse 110 mm, Revision 28.11.2026, Stand 3 – Rückplatte

**Außenmaße B × H × T: 240 × 110 × 300 mm.** Einheiten mm.
Diese Revision ersetzt die 100-mm-Druckvariante. Sie ändert keine Metall-CAD-Dateien.

## Umgesetzte Änderungen

| Anforderung | Umsetzung |
| --- | --- |
| Displayrahmen 97 mm hoch | Gehäusehöhe auf 110 mm erhöht; innen zwischen ebenen Boden-/Deckelflächen 104 mm |
| Front und Rückseite eingelassen | Weiterhin 2 mm zurückgesetzt, jeweils 233,6 × 103,6 × 3 mm in Führungsnuten |
| Symmetrische Aufteilung | Boden und Deckel bei Y = 150 mm geteilt, alle vier Schalenstücke exakt 150 mm tief |
| Je zwei Befestigungen pro Hälfte am Seitensteg | Y = 35 / 115 mm vorne, 185 / 265 mm hinten; am Boden Z = 47 mm, am Deckel Z = 63 mm |
| Einschalter Ø 9 mm links unten höher | Mittelpunkt exakt 10 mm über der vorherigen 100-mm-Version |
| SENSE-/OUTPUT-Block höher | Ganze Vierergruppe 10 mm tiefer als in der vorherigen 110-mm-Version; Raster und Konturen unverändert |
| Stege auch an Boden und Deckel | Je ein durchgehender innerer Quersteg 210 × 50 × 6 mm über der Teilfuge |
| Zwei Befestigungen pro Teilhälfte an diesen Stegen | Vier Bohrungen je Quersteg: X = 90 / 150 mm, Y = 135 / 165 mm |
| M3-Messinghülsen in den Stegen | Alle vier Stege mit runden Hülsenaufnahmen; keine Mutterntaschen mehr |

Die Tabelle vergleicht weiterhin mit der ursprünglichen 100-mm-Version.
Die Buchsengruppe ist jetzt gegenüber der ersten 110-mm-Revision um 10 mm tiefer,
also noch 10 mm über der 100-mm-Version. Der Schalter bleibt unverändert.
Die Verschiebungen beziehen sich auf die Positionen über der Gehäuseunterkante. Die zusätzliche
Gehäusehöhe wird **nicht zusätzlich** auf diese Werte aufgeschlagen.
Das Displayfenster wird bei gleichbleibenden Abmessungen 124 × 79 mm um 5 mm
nach oben in die höhere Front gesetzt. Die obere Ø-7-/Ø-9-mm-Bohrung rechts
bleibt auf ihrer zuletzt festgelegten absoluten Höhe.

## Frontmaße zur Kontrolle

Mittelpunkte in der Frontansicht: X ab linker Gehäusekante, Z ab Unterkante.
Die Frontplatte beginnt bei X = Z = 3,2 mm; für Maße ab Plattenkante jeweils
3,2 mm abziehen. Die Zahlen sind auf 0,001 mm gerundete CAD-Koordinaten,
keine zugesicherten Drucktoleranzen.

| Ausschnitt | X [mm] | Z vorher [mm] | Z neu [mm] |
| --- | ---: | ---: | ---: |
| Displayfenster 124 × 79 | 96,335 | 49,500 | 54,500 |
| Einschalter Ø 9 links | 17,805 | 10,000 | 20,000 |
| Buchse links oben | 194,201 | 34,458 | 44,458 |
| Buchse rechts oben | 213,251 | 34,458 | 44,458 |
| Buchse links unten | 194,201 | 15,408 | 25,408 |
| Buchse rechts unten | 213,251 | 15,408 | 25,408 |
| Ø 7 rechts oben | 188,449 | 76,605 | 76,605 |
| Ø 9 rechts oben | 216,256 | 76,605 | 76,605 |

Der Displaykörper wird mit 97 mm Rahmenhöhe geprüft. Seine Breite von 136 mm
und die Lage des Rahmens zum Fenster stammen weiterhin aus der alten Skizze.
Die Geometrieprüfung ergibt rund 3,5 mm Freiraum ober- und unterhalb des Rahmens
zu den ebenen inneren Schalenflächen. Frontverstärkungen sind dahinter
freigestellt. Das reale Modul mit Halterungen, Platine und Kabeln ist dadurch
nicht vollständig abgebildet.

## Stege, Schrauben und Messinghülsen

- Zwei seitliche Stege je 260 × 30 × 6 mm; sie überbrücken die Fuge zwischen
  Boden und Deckel und zusätzlich die Teilfuge bei Y = 150 mm.
- Je acht M3-Verbindungen pro Seitensteg: zwei pro Teilhälfte am Boden und
  zwei pro Teilhälfte am Deckel. **16 seitliche Schrauben und Hülsen** insgesamt.
- Ein durchgehender Steg im Boden und einer im Deckel, je 210 × 50 × 6 mm.
  Je zwei Schrauben von der vorderen und zwei von der hinteren Schalenhälfte.
  **8 weitere Schrauben und Hülsen** insgesamt.
- Gesamt: **24 M3-Messing-Gewindeeinsätze für Kunststoff und 24 M3-Schrauben**.
  Keine M3-Muttern vorgesehen.
- Hülsenaufnahmen vorläufig **Ø 3,8 mm × 5,7 mm tief**, von den Schalenkontaktflächen
  zugänglich. Ihre tatsächlichen Maße müssen zum gewählten Hülsentyp passen.
  Messing-Einschmelzhülsen verschiedener Hersteller benötigen unterschiedliche
  Aufnahmebohrungen. Die Einsätze und Schrauben sind keine zusätzlichen CAD-Körper.
- Die Schalenbohrungen haben Ø 3,4 mm. M3 × 8 ist die vorläufige Schraubenlänge
  ohne zusätzliche dicke Unterlagen. Mit den tatsächlichen Einsätzen und
  Unterlegscheiben prüfen, dass die Schrauben halten und nicht im Sackloch aufsetzen.
- Der Deckelsteg hat zu den äußeren Lüftungsschlitzen passende Durchbrüche;
  er verschließt die Lüftung nicht. Die Schlitze bleiben 2 × 40 mm groß.

## Rückplatte: Netzbuchse und Lüfter

**Maßbezug ist die Rückansicht von außen**, also links/rechts wie beim Blick
auf die Rückseite des Geräts. Alle Abstände gelten ab Gehäuseaußenkante,
nicht ab der um 3,2 mm eingerückten Plattenkante.

| Element | Ausführung und Lage |
| --- | --- |
| Kaltgeräte-Ausschnitt | 61 mm waagerecht × 30 mm hoch, vier Ecken R 2,5 mm |
| Ausschnitt unten | Unterkante 20 mm über dem Gehäuseboden |
| Ausschnitt links | Linke Kante 20 mm von links; dieser nicht angegebene Abstand wurde angenommen |
| Lüfterreferenz | 60 × 60 mm, Mittelpunkt 45 mm über Boden und 60 mm von rechts |
| Lüftungsfeld | 70 × 70 mm um diesen Mittelpunkt, von 10 bis 80 mm Höhe |
| Einzelschlitze | 18 waagerechte, abgerundete Schlitze, 70 mm lang und 2 mm breit; 2 mm Materialstege dazwischen |

Für den Kaltgeräteanschluss werden die vom Nutzer genannten 61 × 30 mm als
**Ausschnittmaße** verwendet. Rastnasen, Schraublaschen und Einbautiefe des
konkreten Steckertyps sind nicht angegeben und daher nicht modelliert.
Ebenso fehlen Lochabstand und Bohrungsdurchmesser des Lüfters; dessen
Befestigungsbohrungen sind noch zu ergänzen. Das gestrichelte 60-mm-Quadrat
in der Vorschau zeigt nur die Lüfter-Kontur, keinen zusätzlichen Ausschnitt.

Im globalen CAD-Koordinatensystem ist die Rückansicht gespiegelt: Für den
Abstand u von links in Rückansicht gilt global X = 240 − u. Deshalb liegt
der Netzbuchsenausschnitt bei global X = 159 … 220 mm, Z = 20 … 50 mm;
der Lüftermittelpunkt bei global X = 60 mm und Z = 45 mm.

Die Rückplatte hat 19 geschlossene Durchbrüche: einen für die Kaltgerätebuchse
und 18 für die Lüftung. Ausschnittmaße, Rundungsradius, Positionen, Freiraum
zueinander und zu den Plattenrändern sowie entnommenes Volumen wurden geprüft.
Die angegebene Lüftergröße ersetzt keine thermische oder Luftdurchsatzprüfung.

`CAD/ASMU_Rueckplatte_Vorschau.png` ist eine bemaßte Rückansicht aus der
aktuell modellierten Plattengeometrie. `CAD/Rueckplatte.step` und
`STL/Rueckplatte.stl` enthalten die aktualisierte Platte.

## Drucksatz

Der Ordner `STL` enthält zehn Hauptteile und ein kleines Hülsen-Teststück.
Jede STL enthält ein geschlossenes Einzelteil und ist bereits für den Druck
mit Unterseite bei Z = 0 ausgerichtet.

| Datei | Anzahl | Drucklage |
| --- | ---: | --- |
| Boden_vorne.stl, Boden_hinten.stl | je 1 | Große Außenfläche auf dem Bett |
| Deckel_vorne.stl, Deckel_hinten.stl | je 1 | Große Außenfläche auf dem Bett |
| Frontplatte.stl, Rueckplatte.stl | je 1 | Flach |
| Steg_links.stl, Steg_rechts.stl | je 1 | Diagonal, Hülsenöffnungen nach oben |
| Steg_Boden.stl, Steg_Deckel.stl | je 1 | Hülsenöffnungen nach oben |
| Teststueck_M3_Huelsen.stl | zuerst 1 | Flach |

Alle Teile sind gegen den zuletzt zugrunde gelegten INDX-Bauraum
248 × 205 × 270 mm mit zusätzlichem 3-mm-Brim-Rand geprüft. Die vier
Schalenstücke sind jeweils 240 × 150 × 54,85 mm groß. Die beiden Seitenstege
belegen diagonal etwa 218,46 × 190,11 mm, die beiden Querstege je 210 × 50 mm.
Die Trennflächen treffen ohne konstruktiven Spalt bei Y = 150 mm aufeinander.
Es gibt keine überstehenden Steckzungen, daher auch keine zusätzliche Länge.

Zuerst das Hülsen-Teststück drucken: Bohrungen von links nach rechts
Ø 3,6 / 3,7 / 3,8 mm, jeweils 5,7 mm tief. Mit den tatsächlichen Hülsen probieren.
Falls deren Abmessungen andere Aufnahmegrößen erfordern, `insert_bore` und
`insert_depth` vor dem Druck der großen Teile anpassen.
**Die Hülsenmaße 3,8 × 5,7 mm stammen vom Nutzer. Die Aufnahme Ø 3,8 mm
ist ein Nennmaß; das nötige Press- oder Einschmelzmaß am Teststück bestimmen.
Bei 6 mm Stegdicke bleiben hinter einer 5,7 mm langen Hülse nur 0,3 mm Restwand.** Der Test ist keine
allgemeingültige Zusage für beliebige M3-Einsätze.

Keine automatische Skalierung im Slicer verwenden. Kein G-Code oder fertiges
Druckprofil enthalten. Die CAD-Baugruppe zeigt die Montagepositionen;
im Slicer die Einzel-STLs verwenden.

## Montage

1. Hülsen-Probestück drucken und gegebenenfalls die Bohrungsparameter anpassen.
2. Alle Hauptteile drucken, 24 Messing-Gewindeeinsätze in die vier Stege einsetzen.
   Die seitlichen Stege nehmen je acht, die Querstege je vier Einsätze auf.
3. Die beiden Bodenhälften mit dem Bodensteg verbinden: zwei Schrauben pro Hälfte.
4. Die beiden Deckelhälften ebenso mit dem durchbrochenen Deckelsteg verbinden.
5. Die Seitenstege mit jeweils zwei Schrauben pro Bodenhälfte befestigen.
6. Front und Rückplatte von oben in die Führungsnuten einschieben.
7. Den verbundenen Deckel aufsetzen und mit jeweils zwei Schrauben pro
   Deckelhälfte und Seite befestigen, insgesamt acht obere seitliche Schrauben.

Zum Öffnen die acht oberen Seitenschrauben lösen und den Deckel samt seinem
Quersteg nach oben abheben. Die Platten können danach aus den Nuten gezogen werden.
Die Rückplatte enthält jetzt den Kaltgeräte-Ausschnitt und das Lüftungsschlitzfeld.
Das Lüfter-Bohrbild ist noch nicht angegeben; es wurden keine Befestigungslöcher erfunden.

## CAD, Quellparameter und Prüfung

- `CAD/ASMU_Druckgehaeuse_110mm.step`: farbige Gesamtbaugruppe mit zehn Körpern.
- `CAD/ASMU_Explosionsansicht.step`: Deckel und Platten abgehoben.
- `CAD/*.step`: alle Einzelteile; ungeteilte Boden-/Deckelreferenzen zusätzlich.
- `CAD/ASMU_Vorschau.png`: aus den tatsächlichen CAD-Körpern berechnete Vorschau.
- `CAD/Pruefprotokoll.json`: Form-, Kollisions-, Bewegungs-, Export- und Maßprüfung.
- `parameter.json` und die Python-Dateien: parametrische CadQuery-Modellquelle.
- `Front_Vorversion_100mm.json`: Ausschnittdaten der Vorgängerversion zur Prüfung
  der absoluten Frontpositionen zur 100-mm-Version.
- `Front_Vorversion_110mm_R1.json`: Ausschnittdaten der ersten 110-mm-Revision;
  Nachweis, dass nur die Buchsengruppe um genau 10 mm abgesenkt wird.
- `Front_Quelle.sc`: unveränderte alte SolidCraft-Profilquelle. Die aktuelle
  Front ist die erzeugte STEP/STL; die alte `.sc` ist nicht die aktuelle Front.

Neuaufbau in einer vorhandenen CadQuery-Umgebung:

```sh
python3 ASMU_Druckgehaeuse.py
```

Prüfumfang: zehn gültige zusammenhängende CAD-Körper; keine gegenseitigen
Volumenüberschneidungen; Deckelabheben mit eingesetzten Platten; Einschieben
der Platten bei offenem Deckel; STEP-Export und Rücklesen; geschlossene
STL-Netze; Druckmaße; 97-mm-Displayrahmen; exakt 150 mm tiefe Schalenhälften;
Frontverschiebungen und unveränderte Ausschnittformen sowie Buchsenraster.
Die vier Stege sind jetzt jeweils 6 mm dick; bei den Seitenstegen ist der
0,2-mm-Auflageüberstand darin enthalten, der Grundkörper daher 5,8 mm dick.
Alle Passungen beziehen sich auf die ideale CAD-Geometrie und sind mit einem
Probedruck abzugleichen. Die Tragfähigkeit für den Ringkern ist nicht nachgewiesen;
Trafo-, Platinen- und Netzanschlussbefestigungen sind noch nicht ausgelegt.

## Bearbeiten in SolidCraft

`CAD/ASMU_Druckgehaeuse_110mm.step` über **File → Open** öffnen.
Für eine einzelne Änderung der Front lässt sich direkt `CAD/Frontplatte.step`
öffnen. Auf dem importierten Volumenkörper können neue Skizzen, Bohrungen,
Ausschnitte und weitere Modellieroperationen aufgebaut werden. Danach als
natives `.sc`-Projekt speichern. Der STEP-Import übernimmt keine ursprüngliche
CadQuery-Parameterliste oder Konstruktionshistorie; vorhandene Bohrungspositionen
sind daher keine direkt editierbaren Skizzenmaße aus meiner Modellquelle.

Offizielle Dokumentation: https://docs.solidcraft.io/dev/step-import.html
und https://docs.solidcraft.io/guide/files.html
