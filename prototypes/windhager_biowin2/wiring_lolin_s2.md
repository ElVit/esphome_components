# Schaltplan – LON-Sniffer mit Lese-/Schreiboption (LOLIN S2 Mini)

**Stand:** 29.11.2026
**Status:** Hardware kann lesen **und** schreiben. Die Software implementiert
RX (RMT, LonTalk-Parser, SNVT-Dekodierung); Senden ist vorbereitet, aber noch
nicht implementiert. **TX ist hardwareseitig standardmäßig gesperrt**
(Jumper J1 offen + 10k-Pull-down).

> Die frühere Schaltplan-Grafik (MAX3485) wurde entfernt. Die aktuellen
> grafischen Pläne sind die beiden isolierten Varianten im
> [`README.md`](README.md).

## 1. Bauteile

| Menge | Bauteil | Bemerkung |
| --- | --- | --- |
| 1 | LOLIN S2 Mini (ESP32-S2) | USB-C, 3,3 V, RMT |
| 1 | MAX3485 (3,3 V) | RX + TX; Modul oder IC |
| 1 | 100 nF Keramik | direkt an VCC/GND |
| 1 | 10 kΩ | Pull-down auf DE (TX sicher aus) |
| 1 | 2-poliger Jumper / DIP-Schalter | **J1 = TX EN**, Standard offen |
| 1 | 4-poliger Stecker | JST-XH oder Schraubklemme für X17 |
| – | verdrilltes Adernpaar | Lon+ / Lon−, plus GND |
| optional | 33 Ω | Serieserwiderstand auf DI/RO |
| optional | SM712 TVS | ESD/Surge an A/B |
| optional | ADM2587E | galvanisch getrennte Variante |

## 2. Verdrahtung

### Kessel X17 → Transceiver

| X17 | Signal | MAX3485 | Hinweis |
| --- | --- | --- | --- |
| 1 | +12 V | – | **nicht anschließen**, isolieren |
| 2 | GND | GND (Pin 5) | Bezugspotential |
| 3 | Lon+ (Lon A) | A (Pin 6) | differentiell |
| 4 | Lon− (Lon B) | B (Pin 7) | differentiell |

> Alternativer Abgriff am UML C1: Klemme 11 = GND, 12 = LON+, 13 = LON−.
> Der Abschlusswiderstand zwischen 12/13 bleibt gesteckt.

### Transceiver → LOLIN S2 Mini

| MAX3485 | Signal | S2 Mini | Hinweis |
| --- | --- | --- | --- |
| VCC (Pin 8) | 3,3 V | 3V3 | 100 nF nach GND |
| GND (Pin 5) | GND | GND | gemeinsame Masse |
| RO (Pin 1) | RX | **GPIO16** | 3,3-V-Pegel |
| DI (Pin 4) | TX | **GPIO17** | Manchester-Ausgabe |
| DE (Pin 3) | Treiber enable | **J1 → GPIO18** | 10k Pull-down auf DE |
| RE (Pin 2) | Empfänger enable | GND | Low = Empfänger an |

**J1 (TX EN):**

- **Offen (Standard):** DE wird über 10 kΩ auf GND gehalten → Treiber aus.
  Auch wenn die Software GPIO18 versehentlich high schaltet, sendet nichts.
- **Geschlossen:** GPIO18 kann DE high schalten und den Treiber aktivieren.
- Der Pull-down sitzt auf der **Transceiver-Seite** von J1, nicht auf der
  GPIO-Seite.

## 3. Warum RE auf GND bleibt

`RE` ist active-low. Mit `RE = GND` bleibt der Empfänger **immer** aktiv,
auch während gesendet wird. Das nennt sich *Listen-while-talk* und ist für
LON wichtig:

- Der Controller kann während des Sendens den Bus mitlesen.
- Kollisionen anderer Teilnehmer werden erkennbar.
- Der eigene TX erscheint als Echo auf RO; die Software muss das
  berücksichtigen.

Würde man `DE` und `RE` gemeinsam über einen GPIO steuern, wäre der
Empfänger während des Sendens aus – Kollisionserkennung wäre nicht möglich.

## 4. Was die Software leisten muss

Die Hardware liefert nur Pegel und Richtung. Für echtes LON-Schreiben fehlt
noch:

1. **Manchester-Codierung** (Differential Manchester) der Nutzbits.
2. **Präambel/Bit-Sync** und Frame-Aufbau (NPDU/APDU).
3. **CRC16** (Polynom `0x1021`, Init `0xFFFF`, finales XOR `0xFFFF`).
4. **CSMA:** Bus vor dem Senden abhören, Backoff, Kollisionen erkennen.
5. **DE-Timing:** Treiber erst bei freiem Bus aktivieren, nach dem letzten
   Bit sofort wieder freigeben.
6. **Wiederholung** bei Kollision/CRC-Fehler.

Der RMT-TX-Kanal kann die Flankenfolge ausgeben; die Richtungssteuerung
(`DE`) und das Bus-Arbitration bleiben Software-Aufgaben. Ohne saubere
CSMA-Logik darf nicht gesendet werden.

## 5. Sicherheit

- **TX ist standardmäßig aus.** J1 offen lassen, solange nur gelesen wird.
- **Nicht schreiben**, solange Protokoll, NV-Indizes und Timing nicht
  verifiziert sind. Ein falsches Telegramm kann die Heizungsregelung
  stören.
- **Nur lesende NV-Abfragen** sind der erste sinnvolle Schritt, nicht
  Schreibzugriffe auf Sollwerte.
- Bei USB-/Netzteilbetrieb **galvanische Trennung** verwenden
  (ADM2587E oder ADM2483 + B0505S).
- 230 V im Schaltfeld: Arbeiten nur im spannungslosen Zustand.
- Keine zusätzliche 120-Ω-Terminierung und keine Bias-Widerstände in der
  Busmitte.

## 6. Varianten

### A) MAX3485 an 3,3 V (im Schaltplan)

- Einfachste Variante, kein Pegelwandler.
- Nicht isoliert; gemeinsame Masse.

### B) MAX485 an 5 V

- VCC an 5 V, Logikpegel 3,3 V sind für DI/DE/RE ausreichend (VIH ≥ 2,0 V).
- **RO liefert 5 V** → Spannungsteiler 10 kΩ / 20 kΩ vor GPIO16.
- Für TX: DI direkt an GPIO17, DE über J1 an GPIO18, RE an GND.

### C) Galvanisch getrennt

- **ADM2587E** (integriertes isoliertes DC-DC) oder **ADM2483 + B0505S-1W**.
- Logikseite 3,3 V, Busseite isoliert.
- **GND von Bus und ESP32 nicht verbinden.**
- DE/RE/DI/RO über den Isolator; Verdrahtung nach Datenblatt.

## 7. Inbetriebnahme

1. **J1 offen** lassen (TX aus).
2. Kessel stromlos schalten, X17/UML-C1 abgreifen, +12 V isolieren.
3. 120 Ω/Bias auf dem RS-485-Modul entfernen.
4. ESP32 per USB-C versorgen.
5. Spannung an A/B gegen GND messen.
6. ESPHome flashen, Rohframes und CRC-Quote prüfen.
7. A/B bei Bedarf tauschen.
8. Erst wenn RX stabil läuft: J1 schließen und TX-Software entwickeln.
9. DE-Timing mit Logikanalysator/Oszilloskop prüfen, bevor gesendet wird.

## 8. ESPHome – TX-Konfiguration

Die TX-Pins sind in der Komponente vorbereitet; **gesendet wird noch nicht**.
Der TX-Stub verweigert das Senden und loggt eine Warnung.

```yaml
windhager_biowin2:
  id: biowin
  rx_pin: GPIO16
  tx_pin: GPIO17
  dir_pin: GPIO18
  allow_tx: false
```

- `tx_pin` und `dir_pin` müssen gemeinsam gesetzt werden.
- `allow_tx` ist standardmäßig `false`; `true` ohne Pins wird abgelehnt.
- Beim Start wird `DIR` auf low gesetzt (Treiber aus).
- Zusätzlich zur Software-Sperre bleibt **J1 offen**.

## 9. Quellen

- LONMark TP-RS485-39: `LonMark_Layer1-6_Interoperability_Guidelines_v3.4.pdf`
- LonTalk (Manchester, CRC, CSMA): `Echelon_LonTalk_Protocol_Specification_v3.0.pdf`
- X17-Belegung: `093404_MA_BioWIN2_klassik_FR.pdf`
- UML-C1-Klemmen: `091654_UML_C1_IT.pdf`

Die Handbücher sind nicht Teil dieses Repos.
- Bus-Fakten: [`lon_bus_fakten.md`](lon_bus_fakten.md)
- NV-Referenz: [`nv_referenz.md`](nv_referenz.md)
