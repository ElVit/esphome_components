# Windhager BIOWIN 2 – LON-Prototyp

Passiver LON-Sniffer auf Basis eines **XIAO ESP32-C3** mit **ADM2483 +
B0505S**. RX ist implementiert; TX ist hardwareseitig vorbereitet und
softwaremäßig gesperrt.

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
| 1 | Seeed XIAO ESP32-C3 |
| 1 | ADM2483BRWZ + SOIC-16-auf-DIP-16-Adapter |
| 1 | B0505S-1W (isolierte 5 V) |
| 2 | 10 kΩ (DE-Pull-down, PV-Pull-up) |
| 1 | 330 Ω (B0505S-Vorlast) |
| 3 | 100 nF (VDD1, 5V_USB, 5V_ISO) |
| 1 | 10 µF (5V_ISO) |
| 1 | Jumper J1 (TX EN), Standard offen |
| 1 | Stiftleiste J2 (1×6) für den Controller |
| 1 | Schraubklemme X17 (4-polig) |
| – | verdrilltes Adernpaar Lon+/Lon− + GND |

## Aufbau

- **Schaltplan:** [`wiring-windhager-adm2483.png`](wiring-windhager-adm2483.png)
- **Cirkit-Projekt:** [`wiring-windhager-adm2483.ckt`](wiring-windhager-adm2483.ckt)
- **Verdrahtung/Aufbau (Perfboard, XIAO ESP32-C3):**
  [`wiring-windhager-adm2483.md`](wiring-windhager-adm2483.md)
- **Alternative Variante:** [`wiring-windhager-adum1201.md`](wiring-windhager-adum1201.md)
  (2× ADuM1201 + MAX485) – nicht mit ADM2483 kombinieren.

Kurzbelegung des Controllers:

| Signal | XIAO-Pin | GPIO |
| --- | --- | --- |
| RX | D1 | GPIO3 |
| TX | D2 | GPIO4 |
| DIR / DE | D3 | GPIO5 |
| 3V3 | 3V3 | – |
| GND1 | GND | – |
| 5V_USB | 5V | – |

**J1 offen** = DE über 10 kΩ auf GND1, Treiber aus. Erst schließen, wenn
TX-Software verifiziert ist.

## Isolation und Sicherheit

- **GND1 und GND2 nicht verbinden.** Trennschlitz ≥ 8 mm.
- ADM2483 und B0505S überbrücken die Barriere; keine Leiterbahn sonst.
- **X17 +12 V bleibt NC.**
- **Kein 120 Ω ergänzen** – der Bus ist bereits terminiert.
- 230 V im Schaltfeld: nur spannungslos arbeiten.
- Nur lesen, solange TX nicht verifiziert ist.

## Dateien

| Datei | Inhalt |
| --- | --- |
| `wiring-windhager-adm2483.md` | Verdrahtung/Aufbau ADM2483 (XIAO ESP32-C3) |
| `wiring-windhager-adm2483.png` | Schaltplan/Aufbau ADM2483 (Cirkit) |
| `wiring-windhager-adm2483.ckt` | Cirkit-Projekt ADM2483 |
| `wiring-windhager-adum1201.md` | Alternative: 2× ADuM1201 + MAX485 |
| `wiring-windhager-adum1201.png` | Schaltplan/Aufbau ADU1201 (Cirkit) |
| `wiring-windhager-adum1201.ckt` | Cirkit-Projekt ADU1201 |
| `windhager-biowin2-prototype.yaml` | ESPHome-Prototyp |
| `nv_referenz.md` | NV-Indizes, SNVT-Typen, Index-Konflikte |
| `lon_bus_fakten.md` | Busphysik, Anschlüsse, Terminierung, Quellen |
| `lon_prototype_notes.md` | Busphysik, RMT, Parser, TX-Notizen |
| `TODO.md` | Projekt-TODO |

## Nächste Schritte

1. Perfboard aufbauen, **J1 offen**, XIAO flashen, Rohframes und CRC-Quote
   prüfen.
2. RMT-Puffer/Timing bei Symbolverlusten oder CRC-Fehlern nachziehen.
3. NV-Indizes mit dem Servicemenü abgleichen.
4. TX erst danach: Manchester-Encoder, CSMA, DE-Timing.
