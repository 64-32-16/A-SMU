# A-SMU

## Sweep-Rueckkehr und Graph - 05.12.2026

OUTPUT ON nach einem Sweep fuehrt zentral ueber SystemClass den aktiven
Messpuffer und seine Zeitachse fort. Jeder neue Sweep startet mit CLEAR BUFFER
und beginnt wieder bei t=0. Der Sweep bleibt separat im RAM erhalten, bis CLEAR,
Reset oder ein neuer Sweep ihn ersetzt. HOME, Graph und SCPI verwenden denselben
Geraetezustand; BootManager-Sperren gelten auch fuer diesen Uebergang.
Details: [Sweep.md](Sweep.md), [SCPI.md](SCPI.md), [system.md](system.md).

## Aktueller Entwicklungsweg – 04.12.2026

Zuerst wird die gesamte GUI auf Raspberry Pi Pico 2 / RP2350 mit dem Riverdi RVT50UQFNWC03 V2 fertiggestellt. Die SMU-Funktionen werden durch einen Hardware-Simulationslayer auf Core 1 abgebildet; die reale SMU-Anbindung folgt danach.

PlatformIO verwendet standardmäßig `pico2` (150 MHz). Build: `pio run`.
Upload: `pio run -e pico2 -t upload`. Der USB-Port wird automatisch erkannt;
bei mehreren Geräten `--upload-port COMx` ergänzen.
Alternativ beim USB-Anstecken BOOTSEL gedrückt halten, dann loslassen und
`.pio/build/pico2/firmware.uf2` auf das BOOTSEL-Laufwerk kopieren.

`scripts/eve_pico2.py` ergänzt die Pico-2-Erkennung der EVE-5.x-Bibliothek,
damit das Display den konfigurierten SPI1 über den Pico-SDK-Treiber verwendet.
Eine Build-Prüfung in GDClass verhindert den Rückfall auf den generischen SPI0-Treiber.

Komponenten und offene Abgleiche: [Hardware.md](Hardware.md). Weitere Projektdokumente: [system.md](system.md), [ux.md](ux.md), [smu_backlog.md](smu_backlog.md).

Die nachfolgende ursprüngliche Architekturübersicht enthält ältere Bauteil-, Bereichs- und Potentialangaben. Für konkrete Hardwareentscheidungen gelten der aktuelle Mainboard-Schaltplan und die konsolidierte Basis in [system.md](system.md) vom 20.11.2026.


## Floating High-Voltage Analog Source Measure Unit (Simulation)

# Was ist eine SMU?

Eine **Source Measure Unit (SMU)** ist ein Messgerät, das gleichzeitig:

-   Spannung oder Strom liefern (Source)
-   Spannung oder Strom aufnehmen (Sink)
-   Spannung und Strom messen (Measure)
-   nahtlos zwischen CV (Constant Voltage) und CC (Constant Current)
    wechseln

Eine SMU vereint damit:

-   Netzgerät
-   elektronische Last
-   Präzisionsmultimeter

in einem einzigen geschlossenen Regelkreis. Für eine detailiert Beschreibung schau bitte hier. [https://en.wikipedia.org/wiki/Source_measure_unit](https://en.wikipedia.org/wiki/Source_measure_unit)  

------------------------------------------------------------------------


# Motivation

Dieses Projekt ist inspiriert durch die Projekte von:

-  [J-SMU von Jaromir Sukuba](https://github.com/jaromir-sukuba/J-SMU) 
-  [DIY-SMU von Dave Erickson](https://www.djerickson.com/diy_smu/) 
  

Beide Projekte orientieren sich an einer klassischen Architektur der Keithley-SMUs 236 mit den Konzept, das ein Clamp-Blöcken in dem Summenknoten vom PI eingreifen.

Die A-SMU verfolgt jedoch ein anderes Konzept:

- Die A-SMU arbeitet als Spannungsregler (CV) mit symmetrischer Strombegrenzung (CC). Ein einziger invertierender PI-Regler    erhält über analoge min/max-Blöcke automatisch den begrenzenden Fehler. Keine digitale Modusumschaltung.
- Nahtlos zwischen CV (Constant Voltage) und CC (Constant Current) wechseln
- Die Hardware sieht keinen Unterschied zwischen CV und CC — der Modus ist eine reine GUI-Abstraktion. ±I_LIMIT symmetrisch.
- Deterministische Endstufenabschaltung über Z-HIGH
- Galvanisch getrennte, vollständig floating Reglerdomäne
- High-Voltage-Endstufe ±30 V (perspektivisch erweiterbar)
- Noch kein GUARD, da ich das Konzept noch nicht verstanden habe.

Dieses ist ein Hobby-Projekt, jedoch mit einer ambitionieren Zielsetzung. 

## Zielparameter

- Ausgangsspannung: ±30 V (HV-Domain isoliert)
- Strom:
    - Range 1: ±0-1 A
    - Range 1: ±0-100 mA
- Spannung:
    - Range 1:  ±0-5V (1:2)
    - Range 2:  ±0-30V (1:12)
- OVP: 12-Bit DAC-gesteuert
- Reglerdomäne: ±15 V (floating)
- CV-Regler: PI, analog


------------------------------------------------------------------------

# Projektübersicht

Die **A-SMU (Analog Source Measure Unit)** ist eine vollständig diskret
aufgebaute, analog geregelte SMU-Architektur mit klar getrennter
Hochvolt- und Reglerdomäne.\
Das Projekt befindet sich aktuell im Simulationsstadium (LTspice) und
dient als Grundlage für meine A-SMU.
Teile der Systemarchitektur und Dokumentation wurden unter Verwendung von Sonnet 4.6 entwickelt.

  ![3d](LTSpice/images/3d_pcb.png)
------------------------------------------------------------------------
# Gesamtformel

Aus drei Fehlersignalen wird durch analoge Min/Max-Verknüpfung der begrenzende Fehler selektiert:

```
error = max( min(f_V, f_I_LO), f_I_HI )
```

| Signal | Formel | Aktiv wenn... |
|---|---|---|
| f_V | V_MON − V_SET | Spannung weicht vom Sollwert ab (CV) |
| f_I_HI | I_MON − I_LIMIT | Strom überschreitet +Compliance (CC) |
| f_I_LO | I_MON − (−I_LIMIT) | Strom unterschreitet −Compliance (CC) |

Der Block implementiert eine symmetrische Strombegrenzung: Überschreitet der Ausgangsstrom die positive oder negative Compliance, übernimmt automatisch der entsprechende Stromregler -- der Spannungsregler tritt in den Hintergrund.
# Architektur

## 1. Domänentrennung

### HV-Domain

-   ±30 V (perspektivisch ±100 V)
-   Versorgung der MOSFET-Endstufe
-   galvanisch isoliert

### Control / Regler-Domain

-   ±15 V Steuerspannung (galvanisch getrennt)
-   AGND floatet auf FORCE_LO
-   enthält CV-Regler, Min/Max, OVP
-   keine Verbindung zu PE, USB oder System-GND

Diese Struktur verhindert Masseschleifen und ermöglicht echtes Floating.
Auf meiner ToDo-Liste steht noch eine Floating-Überwachung gegen PE.
Da ich kein Profi bin, sollte meine A-SMU auch gegen eine Fehlbedienung ausgelegt sein.

------------------------------------------------------------------------

# Funktionsblöcke

## 2. Ausgangsstufe

Diskrete Push-Pull-Endstufe mit:

-   IRFP250 (N-Kanal)
-   IRFP9240 (P-Kanal)
-   Source-Shunts: 0,1 Ω und 10R

Eigenschaften:

-   Linearbetrieb
-   symmetrisches Verhalten
-   Ruhestrom von ca. 50mA (Offset)
-   aktive Gate-Abschaltung über ZHIGH

  ![Endstufe](LTSpice/images/Endstufe.png)

------------------------------------------------------------------------

## 3. ZHIGH -- deterministisches Abschalten

ZHIGH ist eine Hardware-Sicherheitsfunktion.

Im aktiven Zustand:

-   Gate N-MOS → −15 V
-   Gate P-MOS → +15 V

Damit wird die Endstufe aktiv deaktiviert.\
Keine schwebenden Gates, kein undefiniertes Verhalten.

------------------------------------------------------------------------

## 4. CV-Regler (Spannungsregelung)

-   Ein PI-Regler
-   arbeitet vollständig in der floating Domain
-   Min/Max Fließend-Fehler-Umschaltung

Der Regler ist bewusst einfach und deterministisch ausgelegt.

### High-Capacitance-Mode

DG412 schaltet C2 (9nF) parallel zu C1 → Ki sinkt um Faktor 10 für kapazitive Lasten. Umschaltbar über RP2040-GPIO.

| Modus | C gesamt | Ki | Anwendung |
|-------|----------|-----|-----------|
| Normal | 1nF | 100.000 rad/s | Ohmsche Lasten |
| High-Cap | 10nF | 10.000 rad/s | Kapazitive Lasten |


## 5. Min/Max-Block -- automatische CV/CC-Arbitration

Der Min/Max-Block ist das Herzstück der A-SMU-Regelarchitektur. Er entscheidet automatisch, welches Fehlersignal den PI-Regler steuert -- ohne digitale Modusumschaltung.

### Funktion

Aus drei Fehlersignalen wird durch analoge Min/Max-Verknüpfung der begrenzende Fehler selektiert:

```
error = max( min(f_V, f_I_LO), f_I_HI )
```

| Signal | Formel | Aktiv wenn... |
|---|---|---|
| f_V | V_MON − V_SET | Spannung weicht vom Sollwert ab (CV) |
| f_I_HI | I_MON − I_LIMIT | Strom überschreitet +Compliance (CC) |
| f_I_LO | I_MON − (−I_LIMIT) | Strom unterschreitet −Compliance (CC) |

Der Block implementiert eine symmetrische Strombegrenzung: Überschreitet der Ausgangsstrom die positive oder negative Compliance, übernimmt automatisch der entsprechende Stromregler -- der Spannungsregler tritt in den Hintergrund.

### Implementierung

Realisiert mit Standard-Operationsverstärkern in Diodenlogik:

-   OPA140 als schneller, präziser Op-Amp
-   1N4148 Schaltdioden
-   100 Ω Serienwiderstände (zur Entkopplung der Diodenzweige)
-   Buffer-Stufe am Ausgang (OPA140) zur Lastunabhängigkeit

### Betriebsmodi

| Modus | Aktives Signal | Bedingung |
|---|---|---|
| CV | f_V | −I_LIMIT < I_MON < +I_LIMIT |
| CC+ | f_I_HI | I_MON ≥ +I_LIMIT |
| CC− | f_I_LO | I_MON ≤ −I_LIMIT |

Der Übergang zwischen den Modi ist stufenlos und vollständig analog -- es gibt keine Schaltschwelle, keinen Komparator und kein digitales Steuersignal.

  <!-- Min/Max-Abbildung fehlt im Repository. -->



------------------------------------------------------------------------

## 6. IMON -- Strommessung

Skalierung:

- ±1 V =>  ±1 A
- ±1 V =>  ±100 mA

Direkte analoge Repräsentation des Ausgangsstroms.

------------------------------------------------------------------------

## 7. VMON -- Spannungsmessung

Umschaltbare Skalierung:

-   1:2 =>  ±0..5V
-   1:12 => ±0..30V

Gebufferte Ausgabe für:

-   ADC
-   OVP-Vergleich
-   externe Messung

  ![Endstufe](LTSpice/images/umon_imon.png)
  
------------------------------------------------------------------------

## 8. OVP -- Überspannungsschutz

-   getrennte positive/negative Komparatoren
-   Latch-Logik
-   manuelles Reset erforderlich
-   kann ZHIGH auslösen

Verhindert automatisches Wiederanlaufen nach Fehler.

  ![ovp](LTSpice/images/ovp.png)



------------------------------------------------------------------------
## 9. DAC-Zuordnung

Zwei DACs, keine Analogschalter für Moduswahl. Der RP2040 rechnet die GUI-Parameter auf Hardware-Werte um.

### Source Voltage (CV-Mode)

```
V_SET   = Sollspannung
I_LIMIT = Compliance-Strom
```

### Source Current (CC-Mode)

```
V_SET   = sign(I_SET) × V_LIMIT
I_LIMIT = |I_SET|
```

Die Hardware sieht keinen Unterschied zwischen CV und CC — der Modus ist eine reine GUI-Abstraktion. `±I_LIMIT` symmetrisch wie bei Keithley 2450.
------------------------------------------------------------------------

## Betriebsverhalten in allen Quadranten

### Q1 (V > 0, I > 0) — SOURCE

`V_SET = +1V`, `I_LIMIT = 100mA`, `Rload = 10Ω`

CV regelt auf 1V, I_MON = 100mA. Der Spannungsfehler `f_V` dominiert, beide Stromfehler sind inaktiv (`f_I_HI < 0`, `f_I_LO > 0`).

**Compliance-Fall:** Bei `Rload = 5Ω` würde der Strom 200mA erreichen → `f_I_HI` wird positiv → `max()` wählt `f_I_HI` → PI regelt Strom exakt auf +100mA, V_MON sinkt auf 0.5V.

### Q2 (V > 0, I < 0) — SINK

`V_SET = +1V`, `I_LIMIT = 100mA`, `Vext = +2V`

V_MON = 2V (durch Vext fixiert), `f_V = 2.0 − 1.0 = +1.0` → PI treibt SET_AMP negativ → SINK wird aktiv → Strom wird negativ.

Bei `I_MON = −100mA`: `f_I_LO = −0.1 − (−0.1) = 0` → `min(f_V, f_I_LO) = 0` → `error = 0` → PI findet Gleichgewicht. Strom exakt auf −100mA geregelt.

### Q3 (V < 0, I < 0) — SINK

`V_SET = −1V`, `I_LIMIT = 100mA`, `Rload = 10Ω`

CV regelt auf −1V, I_MON = −100mA. Der Spannungsfehler `f_V` dominiert.

**Compliance-Fall:** Bei `Rload = 5Ω` würde der Strom −200mA erreichen → `f_I_LO` wird negativ → `min()` wählt `f_I_LO` → PI regelt Strom exakt auf −100mA.

### Q4 (V < 0, I > 0) — SOURCE

`V_SET = −1V`, `I_LIMIT = 100mA`, `Vext = −2V`

V_MON = −2V (durch Vext fixiert), `f_V = −2.0 − (−1.0) = −1.0` → PI treibt SET_AMP positiv → SOURCE wird aktiv → Strom wird positiv.

Bei `I_MON = +100mA`: `f_I_HI = 0.1 − 0.1 = 0` → `max(min(f_V, f_I_LO), 0) = 0` → PI findet Gleichgewicht. Strom exakt auf +100mA geregelt.

### Zusammenfassung

> In jedem Quadranten integriert der PI den aktiven Fehler auf Null.
> Kein proportionaler Clamp, keine stationäre Abweichung, kein Priority-Bit.
> `f_V = V_MON − V_SET` hat inhärent das richtige Vorzeichen in allen vier Quadranten — deshalb ist kein Priority-Bit nötig.

------------------------------------------------------------------------
# Aktueller Stand im Repository

Simulation umfasst:

-   vollständige analoge Architektur
-   MOSFET-Endstufe
-   CV-Regler
-   Min/Max-Block
-   ZHIGH-Logik
-   OVP-Latch
-   IMON / VMON Skalierung

Simulationsplattform: LTspice

------------------------------------------------------------------------

# Status

Projekt befindet sich aktuell in der Simulationsphase.

Geplante nächste Schritte:

-   PCB-Layout der analogen Regelung inkl. Endstufe
    - Geplante Umsetzung mit easyeda pro   
-   Digital-Board ADC/DAC Lm199 und MCU
-   Spannungsversorgung
-   Software Touchdisplay mit EVE2 Diaplay 5 Zoll



------------------------------------------------------------------------

# Lizenz

Dieses Projekt steht unter der MIT-Lizenz.
