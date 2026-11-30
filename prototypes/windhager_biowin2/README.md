# Windhager BIOWIN 2 – LON-Prototyp

Prototyp für einen passiven LON-Sniffer auf Basis eines **LOLIN S2 Mini
(ESP32-S2)** mit **MAX3485**. RX ist implementiert; TX ist hardwareseitig
vorbereitet und softwaremäßig gesperrt.

> **Keine Handbücher in diesem Ordner.** Die ausgewerteten Windhager- und
> LON-Dokumente sind nicht Teil dieses Repos und werden nicht
> mitversioniert.

## Status

| Teil | Status |
| --- | --- |
| Hardware RX/TX | entworfen, ungetestet |
| RMT-Empfänger (`driver/rmt_rx.h`) | implementiert, Hardware-Tuning offen |
| Differential-Manchester-Dekodierung | implementiert, ungetestet |
| LonTalk-Parser (NPDU/APDU) | implementiert, ungetestet |
| SNVT-Dekodierung | implementiert, Werte abzugleichen |
| TX (Manchester, CSMA, DE-Timing) | vorbereitet, **nicht implementiert** |

Komponente: [`components/windhager_biowin2/`](../../components/windhager_biowin2/)

## Hardware

| Menge | Bauteil |
| --- | --- |
| 1 | LOLIN S2 Mini (ESP32-S2) |
| 1 | MAX3485 (3,3 V) |
| 1 | 100 nF |
| 1 | 10 kΩ Pull-down auf DE |
| 1 | Jumper J1 (TX EN), Standard offen |
| 1 | 4-poliger Stecker für X17 |
| – | verdrilltes Adernpaar Lon+/Lon− + GND |
| optional | SM712 TVS, ADM2587E (isoliert) |

## Verdrahtung

### Kessel X17 → MAX3485

| X17 | Signal | MAX3485 |
| --- | --- | --- |
| 1 | +12 V | **nicht anschließen** |
| 2 | GND | GND (Pin 5) |
| 3 | Lon+ (Lon A) | A (Pin 6) |
| 4 | Lon− (Lon B) | B (Pin 7) |

Alternativ am UML C1: Klemme 11 = GND, 12 = LON+, 13 = LON−.
Der Abschlusswiderstand zwischen 12/13 bleibt gesteckt.

### MAX3485 → LOLIN S2 Mini

| MAX3485 | Signal | S2 Mini |
| --- | --- | --- |
| VCC (8) | 3,3 V | 3V3 |
| GND (5) | GND | GND |
| RO (1) | RX | GPIO16 |
| DI (4) | TX | GPIO17 |
| DE (3) | Treiber enable | J1 → GPIO18 |
| RE (2) | Empfänger enable | GND |

**J1 offen** = DE über 10 kΩ auf GND, Treiber aus. Erst schließen, wenn
TX-Software verifiziert ist.

## Isolierte Varianten – grafische Verdrahtung

Beide Pläne zeigen jeden Draht. Gleiche Netz-Codes (`G1`, `G2`, `5I`, `3V`,
`5U`, `RX`, `TX`, `DIR`) sind elektrisch verbunden.

### Variante 1 – ADM2483 + B0505S

Kompakt, Signalisolierung im ADM2483 (2,5 kV), Versorgung isoliert über
B0505S (1 kV). Kein ADuM1201 nötig.

[![Variante 1](variant1_adm2483_wiring.png)](variant1_adm2483_wiring.svg)

- [SVG](variant1_adm2483_wiring.svg) · [PNG](variant1_adm2483_wiring.png)
- Details: [`wiring_adm2483.md`](wiring_adm2483.md)

### Variante 2 – 2× ADuM1201 + MAX485 + B0505S + 2N7000

Für die vorhandenen Bauteile. Der 2N7000 invertiert DE; GPIO18 ist
**active-low** (LOW = senden). J1 offen → VIB high → DE low → Treiber aus.

[![Variante 2](variant2_adum1201_wiring.png)](variant2_adum1201_wiring.svg)

- [SVG](variant2_adum1201_wiring.svg) · [PNG](variant2_adum1201_wiring.png)
- Details: [`wiring_adum1201.md`](wiring_adum1201.md)

## Dateien

| Datei | Inhalt |
| --- | --- |
| `wiring_lolin_s2.md` | Ausführliche Verdrahtung, Varianten, Inbetriebnahme |
| `wiring_adm2483.md` | Verdrahtungsplan ADM2483 + B0505S, Plan B/C |
| `variant1_adm2483_wiring.svg/.png` | Grafischer Verdrahtungsplan ADM2483 + B0505S |
| `wiring_adum1201.md` | Verdrahtungsplan 2× ADuM1201 + MAX485 + B0505S + 2N7000 |
| `variant2_adum1201_wiring.svg/.png` | Grafischer Verdrahtungsplan 2× ADuM1201 + MAX485 |
| `windhager-biowin2-prototype.yaml` | ESPHome-Prototyp für S2 |
| `nv_referenz.md` | NV-Indizes, SNVT-Typen, Index-Konflikte |
| `lon_bus_fakten.md` | Busphysik, Anschlüsse, Terminierung, Quellen |
| `lon_prototype_notes.md` | Busphysik, RMT, Parser, TX-Notizen |
| `TODO.md` | Projekt-TODO |

## Sicherheit

- Im Schaltfeld liegen 230 V AC. Nur spannungslos arbeiten.
- X17 +12 V nicht an den ESP32 führen.
- Keine zusätzliche 120-Ω-Terminierung in der Busmitte.
- Nur empfangen, solange TX nicht verifiziert ist.
- Schreiben kann die Heizungsregelung stören.

## Nächste Schritte

1. S2 flashen, **J1 offen**, Rohframes und CRC-Quote prüfen.
2. RMT-Puffer/Timing bei Symbolverlusten oder CRC-Fehlern nachziehen.
3. NV-Indizes mit dem Servicemenü abgleichen.
4. TX erst danach: Manchester-Encoder, CSMA, DE-Timing.
