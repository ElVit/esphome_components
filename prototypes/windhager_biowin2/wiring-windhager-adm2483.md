# Verdrahtung – ADM2483 + B0505S mit XIAO ESP32-C3

**Status:** Aufbauplan, noch nicht aufgebaut/getestet.
**Ziel:** Isolierter LON-Empfänger für den BIOWIN-2-Bus auf Lochraster,
RX zuerst; TX über J1 erst nach Verifikation.

- Schaltplan/Aufbau: [`wiring-windhager-adm2483.png`](wiring-windhager-adm2483.png)
- Cirkit-Projekt: [`wiring-windhager-adm2483.ckt`](wiring-windhager-adm2483.ckt)

> **ADM2483 und ADU1201 sind Alternativen, keine Ergänzung.**
> Dieses Dokument beschreibt die ADM2483-Variante (isoliert, kompakt).
> Die ADU1201-Variante (2× ADuM1201 + MAX485 + B0505S) steht in
> [`wiring-windhager-adum1201.md`](wiring-windhager-adum1201.md). Beide zusammen ergeben eine
> doppelte Isolierung mit zwei DC-DC-Wandlern und sind nicht sinnvoll.

## 1. Blockbild

```text
XIAO ESP32-C3 (USB, 3,3 V)      ADM2483                  X17 / LON
──────────────────────────      ───────────────────      ─────────────
3,3 V / GND1 ─────────────────  VDD1 (1) / GND1 (2,8)
D1  GPIO3 ◄───────────────────  RxD (3)
D2  GPIO4 ────────────────────► TxD (6)
D3  GPIO5 ── J1 ──────────────► DE (5)
GND1 ─────────────────────────  RE (4)
3,3 V ── 10 kΩ ───────────────  PV (7)
                                │ Isolationsbarriere │
5V_ISO / GND2 ────────────────  VDD2 (16) / GND2 (9,15)
                                A (12) ──────────────► Lon+
                                B (13) ──────────────► Lon−
                                GND2 ────────────────► Lon GND

USB 5 V / GND1 ── B0505S ── 5V_ISO / GND2
```

## 2. Bauteile

| Menge | Bauteil | Bemerkung |
| --- | --- | --- |
| 1 | Seeed XIAO ESP32-C3 | 21 × 17,5 mm, 2 × 7 Pins, USB-C |
| 1 | ADM2483BRWZ | SOIC-16 wide |
| 1 | SOIC-16-wide-auf-DIP-16-Adapter | + DIP-16-Sockel |
| 1 | B0505S-1W | SIP-4, isoliert |
| 1 | 10 kΩ (R1) | DE-Pull-down nach GND1 |
| 1 | 10 kΩ (R2) | PV-Pull-up nach 3V3 |
| 1 | 330 Ω (R3) | Vorlast 5V_ISO/GND2 |
| 3 | 100 nF (C1–C3) | VDD1, 5V_USB, 5V_ISO |
| 1 | 10 µF / 16 V (C4) | 5V_ISO |
| 1 | Jumper J1, 2-polig | TX EN, Standard offen |
| 1 | Stiftleiste J2, 1×6 | Controller-Anschluss |
| 1 | Schraubklemme X17, 4-polig | 5,08 mm Raster |
| – | Draht 0,9 mm, isoliert | für die Lötseite |
| – | 6-adriges Kabel | XIAO → J2 |

## 3. ADM2483-Pinbelegung

| Pin | Name | Verbindung |
| --- | --- | --- |
| 1 | VDD1 | 3,3 V (XIAO) |
| 2, 8 | GND1 | GND1 |
| 3 | RxD | XIAO D1 (GPIO3), RX |
| 4 | RE | GND1 (Empfänger immer an) |
| 5 | DE | J1 ← XIAO D3 (GPIO5); 10 kΩ nach GND1 |
| 6 | TxD | XIAO D2 (GPIO4), TX |
| 7 | PV | 3,3 V über 10 kΩ |
| 9, 15 | GND2 | GND2 (Bus) |
| 10, 11, 14 | NC | nicht verbinden |
| 12 | A | X17 Lon+ |
| 13 | B | X17 Lon− |
| 16 | VDD2 | 5V_ISO (B0505S) |

**RE** ist active-low und liegt auf der Logikseite. Auf GND1 gelegt bleibt
der Empfänger auch während des Sendens aktiv (Listen-while-talk, siehe
Abschnitt 13).

**DE** über J1 von D3/GPIO5. 10 kΩ Pull-down von DE nach GND1.
J1 offen = DE low = Treiber aus.

**PV (Power_Valid):** über 10 kΩ auf 3,3 V. Der ADM2483 hat chatter-free
Power-up; für den Prototyp ist der Pull-up pragmatisch, sauberer wäre ein
Reset-Supervisor (z. B. ADM809Z).

## 4. B0505S-1W

| B0505S | Verbindung |
| --- | --- |
| +Vin | 5 V USB (XIAO 5V) |
| −Vin | GND1 |
| +Vout | 5V_ISO |
| −Vout | GND2 |

- 10 µF + 100 nF am Ausgang.
- 100 nF am Eingang.
- **330 Ω Vorlast** an 5V_ISO/GND2 (~15 mA), weil der B0505S ungeregelt
  ist und bei Leerlauf über 5,5 V steigen kann.
- Alternative: R1SE-0505/H2 (2 kV, geregelt) statt B0505S.

## 5. Isolation

- **GND1 und GND2 nicht verbinden.**
- ADM2483 und B0505S überbrücken die Barriere; keine Leiterbahn sonst.
- Trennschlitz ≥ 8 mm Kriechstrecke.
- Kein 120-Ω-Widerstand ergänzen – der Bus ist bereits terminiert.
- X17 +12 V bleibt NC.
- Isolationswerte: ADM2483 2,5 kV, B0505S 1 kV → **gesamt 1 kV**.

## 6. XIAO ESP32-C3 – Pinbelegung

USB-C oben, linke Seite von oben nach unten D0…D6, rechte Seite 5V…D7.

| XIAO-Pin | GPIO | Funktion | Hinweis |
| --- | --- | --- | --- |
| D0 | GPIO2 | ADC1_CH2 | Strapping, nicht nach GND ziehen |
| D1 | GPIO3 | ADC1_CH3 | **RX** |
| D2 | GPIO4 | ADC1_CH4 | **TX**, JTAG MTMS |
| D3 | GPIO5 | digital | **DIR**, JTAG MTDI |
| D4 | GPIO6 | I2C SDA | frei |
| D5 | GPIO7 | I2C SCL | frei |
| D6 | GPIO21 | UART0 TX | Boot-Meldungen |
| 5V | – | VBUS | **5V_USB** |
| GND | – | GND | **GND1** |
| 3V3 | – | 3,3 V out | **3V3**, 500 mA |
| D10 | GPIO10 | SPI MOSI | frei |
| D9 | GPIO9 | SPI MISO, BOOT | Strapping, nicht belegen |
| D8 | GPIO8 | SPI SCK | Strapping, nicht belegen |
| D7 | GPIO20 | UART0 RX | frei |

**Wichtig:** Der XIAO ist **nicht 5-V-tolerant**. Alle Signale sind 3,3 V.
D0, D8 und D9 sind Boot-Strapping-Pins und bleiben hier unbenutzt.

## 7. J2-Belegung (XIAO → Board)

| J2 | Netz | XIAO-Pin | GPIO | Richtung |
| --- | --- | --- | --- | --- |
| 1 | 3V3 | 3V3 | – | Versorgung |
| 2 | GND1 | GND | – | Masse |
| 3 | RX | D1 | GPIO3 | XIAO-Eingang |
| 4 | TX | D2 | GPIO4 | XIAO-Ausgang |
| 5 | DIR | D3 | GPIO5 | XIAO-Ausgang |
| 6 | 5V_USB | 5V | – | Versorgung |

Kabel 1:1 auf J2 stecken. GND zuerst, dann 3V3, dann die Signale.
Das Kabel kurz halten (< 20 cm).

## 8. Platine und Bestückung

| Eigenschaft | Wert |
| --- | --- |
| Größe | 80 × 100 mm |
| Raster | 2,54 mm |
| Bohrungen | 31 × 39 (i = 0…30, j = 0…38) |
| Bestückung | oben |
| Verdrahtung | unten, Kreuzungen oben überbrücken |

Koordinaten: `i` = Spalte, `j` = Reihe, jeweils ab 1.
Hole (i,j) liegt bei x = 2,54·(i+1) mm, y = 2,54·(j+1) mm.

| Bauteil | Position | Hinweis |
| --- | --- | --- |
| U1 ADM2483 | linke Reihe i10, rechte i13, j14…j21 | Pin 1 oben links |
| PS1 B0505S | i10…i13, j33 | Pin 1 = +Vin |
| J2 | i2, j14…j19 | Pin 1 oben |
| X17 | i27, j14/16/18/20 | 5,08-mm-Raster |
| J1 | i4/i5, j18 | TX EN |
| R1 10k | i6, j24…j27 | DE → GND1 |
| R2 10k | i4, j24…j27 | PV → 3V3 |
| C1 100n | i8, j24…j25 | VDD1/GND1 |
| C2 100n | i10, j24…j25 | 5V_USB/GND1 |
| C3 100n | i16, j24…j25 | 5V_ISO/GND2 |
| C4 10µ | i18, j24…j25 | 5V_ISO/GND2 |
| R3 330 | i20, j24…j27 | Vorlast |

## 9. Verdrahtung (Netze)

| Netz | Verbindungen |
| --- | --- |
| 3V3 | J2-1, U1-1 (VDD1), R2-1, C1-1 |
| GND1 | J2-2, U1-2, U1-4 (/RE), U1-8, R1-2, C1-2, C2-2, PS1-2 (−Vin) |
| 5V_USB | J2-6, PS1-1 (+Vin), C2-1 |
| RX | J2-3, U1-3 (RxD) |
| TX | J2-4, U1-6 (TxD) |
| DIR | J2-5, J1-2 |
| DE | U1-5, J1-1, R1-1 |
| PV | U1-7, R2-2 |
| 5V_ISO | PS1-3 (+Vout), U1-16 (VDD2), C3-1, C4-1, R3-1 |
| GND2 | X17-2, U1-9, U1-15, PS1-4 (−Vout), C3-2, C4-2, R3-2 |
| Lon+ | X17-3, U1-12 (A) |
| Lon− | X17-4, U1-13 (B) |
| +12 V | X17-1, **nicht anschließen** |

## 10. Aufbau-Reihenfolge

1. DIP-16-Sockel und Adapter setzen; Pin 1 des Adapters = U1-1.
2. Stromversorgung zuerst: PS1, C2, C3, C4, R3.
   - 5 V an PS1-1/2 anlegen, 5V_ISO an PS1-3/4 messen (~5 V).
3. ADM2483 einsetzen, dann R1, R2, C1.
4. J1, J2 und X17 bestücken.
5. Lötseite nach Netzen verdrahten; Kreuzungen auf der Bestückungsseite
   überbrücken, nicht durch das Loch löten.
6. Isolationsschlitz zwischen GND1- und GND2-Bereich prüfen.

## 11. ESPHome (RX zuerst)

```yaml
esp32:
  board: seeed_xiao_esp32c3
  framework:
    type: esp-idf

windhager_biowin2:
  id: lon
  rx_pin: GPIO3        # XIAO D1
  # TX erst nach Verifikation:
  # tx_pin: GPIO4      # XIAO D2
  # dir_pin: GPIO5     # XIAO D3
  allow_tx: false
  log_raw_frames: true
```

Falls ESPHome die Board-ID nicht kennt: `board: esp32-c3-devkitm-1`
(gleicher C3, gleiche Pins).

`allow_tx: false` und **J1 offen** lassen den Treiber aus. Erst wenn RX
stabil läuft, `tx_pin`/`dir_pin` aktivieren, `allow_tx: true` setzen und J1
schließen.

## 12. Inbetriebnahme

1. **J1 offen.**
2. XIAO per USB versorgen; 3V3 und 5V_USB am Board messen.
3. 5V_ISO gegen GND2 messen (~5 V); GND1 gegen GND2 darf nicht leiten.
4. X17 GND/Lon+/Lon− anschließen; +12 V isoliert lassen.
5. ESPHome flashen, Rohframes und CRC-Quote prüfen.
6. Bei keinen Daten: A/B tauschen (Lon+ ↔ Lon−).
7. Erst danach J1 schließen und TX testen.
8. DE-Timing mit Logikanalysator/Oszilloskop prüfen.

## 13. Warum /RE auf GND bleibt

`RE` ist active-low. Mit `RE = GND1` bleibt der Empfänger **immer** aktiv,
auch während gesendet wird (*Listen-while-talk*). Das ist für LON wichtig:

- Der Controller kann während des Sendens den Bus mitlesen.
- Kollisionen anderer Teilnehmer werden erkennbar.
- Der eigene TX erscheint als Echo auf RO; die Software muss das
  berücksichtigen.

Würde man `DE` und `RE` gemeinsam über einen GPIO steuern, wäre der
Empfänger während des Sendens aus – Kollisionserkennung wäre nicht möglich.

## 14. TX-Software (offen)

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

## 15. Sicherheit

- 230 V im Schaltfeld: nur spannungslos arbeiten.
- X17 +12 V nicht an den ESP32 führen.
- Isolationsbarriere sauber einhalten.
- Keine zusätzliche Bus-Terminierung.
- Nur lesen, solange TX nicht verifiziert ist.
- Schreiben kann die Heizungsregelung stören.

## 16. Quellen

- LONMark TP-RS485-39: `LonMark_Layer1-6_Interoperability_Guidelines_v3.4.pdf`
- LonTalk (Manchester, CRC, CSMA): `Echelon_LonTalk_Protocol_Specification_v3.0.pdf`
- X17-Belegung: `093404_MA_BioWIN2_klassik_FR.pdf`
- UML-C1-Klemmen: `091654_UML_C1_IT.pdf`
- Bus-Fakten: [`lon_bus_fakten.md`](lon_bus_fakten.md)
- NV-Referenz: [`nv_referenz.md`](nv_referenz.md)

Die Handbücher sind nicht Teil dieses Repos.

## 17. Hinweise

- Der XIAO 5V-Pin ist VBUS; der B0505S zieht ca. 200 mA. USB-versorgt ist
  das unkritisch.
- Der XIAO 3V3-Regler liefert ca. 500 mA; ADM2483 + Pull-ups brauchen nur
  wenige mA.
- D1/D2/D3 sind beim C3 auch JTAG-Pins. Solange kein JTAG genutzt wird,
  ist die Verwendung als GPIO unkritisch.
- Der Schaltplan zeigt bereits den XIAO mit D1/D2/D3; die J2-Tabelle oben
  ist für den Aufbau maßgeblich.
