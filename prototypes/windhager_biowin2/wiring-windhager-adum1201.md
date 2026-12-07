# Verdrahtungsplan – 2× ADuM1201 + MAX485 + B0505S + BC547

**Status:** Plan, noch nicht aufgebaut/getestet.
**Ziel:** Isolierter LON-Empfänger/Sender für den BIOWIN-2-Bus, RX zuerst,
TX später über J1 freigeschaltet.

> **Alternative zur ADM2483-Variante.** Dieses Dokument beschreibt
> 2× ADuM1201 + MAX485 + B0505S (BC547, 2N7000 alternativ). Die
> ADM2483-Variante steht in [`wiring-windhager-adm2483.md`](wiring-windhager-adm2483.md).
> Nicht kombinieren – beide sind eigenständige, isolierte Lösungen.

**Controller:** XIAO ESP32-C3. Die älteren Angaben `GPIO16/17/18` in diesem
Dokument entsprechen **D1/D2/D3 (GPIO3/4/5)**. Die vollständige
Verbindungstabelle steht in [Abschnitt 11](#11-verbindungstabelle-xiao-esp32-c3).

## 1. Blockbild

```text
Busseite (isoliert)                         Logikseite (ESP32)
─────────────────────                       ─────────────────────
X17 Lon+/Lon−/GND ──► MAX485CPA
                         │
                         │ RO ──► ADuM1201 #1 VIA ──► VOA ──► GPIO16 (RX)
                         │ DI ◄── ADuM1201 #1 VOB ◄── VIB ◄── GPIO17 (TX)
                         │ DE ◄── 2N7000 Drain
                         │           ▲
                         │       10k Pull-up nach 5V_ISO
                         │           │
                         │      ADuM1201 #2 VOB ── 1k ── Gate
                         │           ▲
                         │      VIB ◄── J1 ◄── GPIO18 (DIR)
                         │      VIB ── 10k Pull-up nach 3,3 V
                         └ /RE ── GND2

USB 5 V / GND1 ── B0505S ── 5V_ISO / GND2
```

Die gestrichelte Linie ist die Isolationsbarriere. `GND1` (Logik) und
`GND2` (Bus) dürfen **nicht** verbunden werden.

> **Wichtig:** Der 2N7000 invertiert DE. Deshalb hat VIB einen
> **Pull-up** (nicht Pull-down) und die Software steuert GPIO18
> **active-low**. J1 offen → VIB high → VOB high → 2N7000 an →
> DE low → Treiber aus.

## 2. Bauteile

| Menge | Bauteil | Gehäuse |
| --- | --- | --- |
| 2 | ADuM1201 | SOIC-8 + 2× SOIC-8-auf-DIP-Adapter (oder 2× CJMCU-1201) |
| 1 | MAX485CPA | DIP-8, 5 V |
| 1 | 2N7000 (oder BC547) | TO-92 |
| 1 | B0505S-1W | SIP-4 |
| 1 | 10 kΩ | Pull-up VIB nach 3,3 V |
| 1 | 10 kΩ | Pull-up DE nach 5V_ISO |
| 1 | 1 kΩ | Gate-Widerstand (BC547: 4,7 kΩ Basis) |
| 1 | 330 Ω | Vorlast am B0505S-Ausgang |
| 4 | 100 nF | je ADuM1201-Seite + MAX485 + B0505S |
| 1 | 10 µF / 16 V | B0505S-Ausgang |
| 1 | Jumper J1, 2-polig | TX EN |
| 1 | 4-polige Schraubklemme | X17 |
| optional | SM712 | TVS an A/B |

> **Variante mit MAX3485CPA (3,3 V):** Statt B0505S einen **B0503S-1W**
> (5 V → 3,3 V isoliert) verwenden oder hinter dem B0505S einen
> 3,3-V-LDO (z. B. LM1117-3.3, TO-220) setzen. Dann ADuM1201 VDD2 und
> MAX3485 VCC auf 3,3 V.

## 3. ADuM1201 #1 – RO und DI

ADuM1201-Pinbelegung (Datenblatt):

| Pin | Name | Richtung |
| --- | --- | --- |
| 1 | VDD1 | Versorgung Logikseite |
| 2 | VOA | Ausgang Kanal A (Seite 1) |
| 3 | VIB | Eingang Kanal B (Seite 1) |
| 4 | GND1 | Logik-GND |
| 5 | GND2 | Bus-GND |
| 6 | VOB | Ausgang Kanal B (Seite 2) |
| 7 | VIA | Eingang Kanal A (Seite 2) |
| 8 | VDD2 | Versorgung Busseite |

Kanal A: **Seite 2 → Seite 1** (Bus → Logik) → für RO.
Kanal B: **Seite 1 → Seite 2** (Logik → Bus) → für DI.

| ADuM1201 #1 | Verbindung |
| --- | --- |
| Pin 1 VDD1 | 3,3 V (ESP32) |
| Pin 4 GND1 | GND1 (ESP32) |
| Pin 8 VDD2 | isolierte 5 V (B0505S) |
| Pin 5 GND2 | GND2 (Bus) |
| Pin 7 VIA | MAX485 RO (Pin 1) |
| Pin 2 VOA | ESP32 GPIO16 (RX) |
| Pin 3 VIB | ESP32 GPIO17 (TX) |
| Pin 6 VOB | MAX485 DI (Pin 4) |

## 4. ADuM1201 #2 – DE mit 2N7000-Inverter

| ADuM1201 #2 | Verbindung |
| --- | --- |
| Pin 1 VDD1 | 3,3 V |
| Pin 4 GND1 | GND1 |
| Pin 8 VDD2 | isolierte 5 V |
| Pin 5 GND2 | GND2 |
| Pin 3 VIB | J1 ← ESP32 GPIO18 (DIR); **10 kΩ Pull-up nach 3,3 V** |
| Pin 6 VOB | 1 kΩ → 2N7000 Gate |
| Pin 7 VIA | GND2 (freier Kanal A, Eingang auf Low) |
| Pin 2 VOA | nicht verbunden |

**2N7000 (oder BC547):**

| Transistor | Verbindung |
| --- | --- |
| Gate (Basis) | 1 kΩ ← ADuM1201 #2 VOB |
| Source (Emitter) | GND2 |
| Drain (Kollektor) | MAX485 DE (Pin 3); **10 kΩ Pull-up nach 5V_ISO** |

**J1 (TX EN):**

- GPIO18 → J1 → ADuM1201 #2 Pin 3 (VIB).
- **10 kΩ von Pin 3 (VIB) nach 3,3 V** (Pull-up, nicht Pull-down!).
- **10 kΩ von MAX485 DE (Pin 3) nach 5V_ISO** (Pull-up).
- 1 kΩ zwischen VOB und 2N7000-Gate.
- J1 offen → VIB high → VOB high → 2N7000 an → DE low → Treiber aus.
- J1 geschlossen + GPIO18 **low** → VIB low → VOB low → 2N7000 aus →
  DE high → Treiber an.

### Wahrheitstabelle

| Zustand | GPIO18 | VIB | VOB | 2N7000 | DE | Treiber |
| --- | --- | --- | --- | --- | --- | --- |
| Idle | HIGH | H | H | an | **L** | aus |
| **Senden** | **LOW** | L | L | aus | H | **an** |
| Boot, J1 zu | weak pull-up | H | H | an | L | aus |
| **J1 offen** | egal | H (10k) | H | an | **L** | **aus** |
| **VDD1-Ausfall** | – | – | H (Chip-Default) | an | **L** | **aus** |

> **Software:** GPIO18 ist in dieser Variante **active-low**. Zum Senden
> auf LOW ziehen, Idle HIGH. Der TX-Stub der Komponente ist noch nicht
> implementiert; J1 bleibt bis dahin offen.
>
> **Achtung:** Der aktuelle TX-Stub geht von **active-high** aus. Bei
> dieser Variante muss `set_driver_enabled()` invertiert werden. J1 erst
> schließen, wenn die Software angepasst ist – sonst kann
> `set_driver_enabled(false)` den Treiber einschalten.

## 5. MAX485CPA

| MAX485 | Verbindung |
| --- | --- |
| Pin 1 RO | ADuM1201 #1 Pin 7 (VIA) |
| Pin 2 /RE | GND2 (Empfänger immer an) |
| Pin 3 DE | 2N7000 Drain + 10 kΩ Pull-up nach 5V_ISO |
| Pin 4 DI | ADuM1201 #1 Pin 6 (VOB) |
| Pin 5 GND | GND2 |
| Pin 6 A | X17 Lon+ |
| Pin 7 B | X17 Lon− |
| Pin 8 VCC | isolierte 5 V |

**Wichtig:** `/RE` auf GND2 lassen. Damit bleibt der Empfänger auch während
des Sendens aktiv (Listen-while-talk).

## 6. B0505S-1W

| B0505S | Verbindung |
| --- | --- |
| Pin 1 +Vin | 5 V (ESP32-Board) |
| Pin 2 −Vin | GND1 |
| Pin 3 +Vout | isolierte 5 V |
| Pin 4 −Vout | GND2 |

- 10 µF + 100 nF zwischen Pin 3 und Pin 4.
- 100 nF zwischen Pin 1 und Pin 2.
- **330 Ω Vorlast** zwischen Pin 3 und Pin 4 (~15 mA), weil der B0505S
  ungeregelt ist und bei Leerlauf über 5,5 V steigen kann.
- Pinbelegung je Hersteller prüfen; die SIP-4-Belegung ist meist
  `+Vin / −Vin / +Vout / −Vout`.

## 7. Isolation

- **GND1 und GND2 nicht verbinden.**
- Trennschlitz in der Lochrasterplatine zwischen Logik- und Busseite.
- Mindestens **8 mm Kriechstrecke**; für 2,5 kV eher mehr.
- Keine Leiterbahnen über die Barriere.
- ADuM1201 und B0505S über die Barriere setzen.
- 100 nF je ADuM1201-Seite direkt an VDD/GND.

**Isolationswerte:**

- ADuM1201: 2,5 kV
- B0505S: 1 kV
- **Gesamt: 1 kV**, begrenzt durch den B0505S.

Für 2,5 kV: R1SE-0505/H2 (2 kV) oder ADM2587E.

## 8. Anschluss X17

| X17 | Signal | Verbindung |
| --- | --- | --- |
| 1 | +12 V | **nicht anschließen** |
| 2 | GND | GND2 (Busseite) |
| 3 | Lon+ | MAX485 A |
| 4 | Lon− | MAX485 B |

Alternativ am UML C1: Klemme 11 = GND, 12 = LON+, 13 = LON−.
Der 120-Ω-Abschluss bleibt gesteckt; **keinen zusätzlichen 120 Ω** einbauen.

## 9. Inbetriebnahme

1. **J1 offen.**
2. Logikseite mit 3,3 V versorgen, Busseite über B0505S mit 5 V.
3. Spannung zwischen GND1 und GND2 messen: darf nicht verbunden sein.
4. X17 GND/Lon+/Lon− anschließen, +12 V isolieren.
5. ESPHome flashen, Rohframes und CRC-Quote prüfen.
6. Bei keinen Daten: A/B tauschen.
7. Erst wenn RX stabil läuft: J1 schließen und TX testen.
   GPIO18 ist **active-low**: LOW = senden, HIGH = idle.
8. DE-Timing mit Logikanalysator prüfen: DE muss vor dem ersten
   Präambel-Bit an und nach dem letzten Bit aus sein.

## 10. Sicherheit

- 230 V im Schaltfeld: nur spannungslos arbeiten.
- X17 +12 V nicht an den ESP32 führen.
- Isolationsbarriere sauber einhalten.
- Keine zusätzliche Bus-Terminierung.
- Nur lesen, solange TX nicht verifiziert ist.
- Schreiben kann die Heizungsregelung stören.

## 11. Verbindungstabelle (XIAO ESP32-C3)

Alle Verbindungen, gruppiert nach Bauteil. Gleiche Netznamen sind
miteinander verbunden. `RX_BUS`/`TX_BUS` liegen auf der Busseite,
`RX`/`TX` auf der Logikseite; getrennt durch den ADuM1201.

### 11.1 Controller

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| XIAO ESP32-C3 | 3V3 | 3V3 | ADuM #1 Pin 1, ADuM #2 Pin 1, R1 Pin 1 | Logikversorgung |
| XIAO ESP32-C3 | GND | GND1 | ADuM #1 Pin 4, ADuM #2 Pin 4, B0505S Pin 2, C1/C3/C6 Pin 2 | Logikmasse |
| XIAO ESP32-C3 | D1 (GPIO3) | RX | ADuM #1 Pin 2 (VOA) | RX-Eingang |
| XIAO ESP32-C3 | D2 (GPIO4) | TX | ADuM #1 Pin 3 (VIB) | TX-Ausgang |
| XIAO ESP32-C3 | D3 (GPIO5) | DIR | J1 Pin 1 | active-low |
| XIAO ESP32-C3 | 5V | 5V_USB | B0505S Pin 1 (+Vin), C6 Pin 1 | VBUS |

### 11.2 ADuM1201 #1 (RO/DI)

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| ADuM #1 | 1 VDD1 | 3V3 | XIAO 3V3, C1 Pin 1 | Logikseite |
| ADuM #1 | 2 VOA | RX | XIAO D1 (GPIO3) | Ausgang Bus → Logik |
| ADuM #1 | 3 VIB | TX | XIAO D2 (GPIO4) | Eingang Logik → Bus |
| ADuM #1 | 4 GND1 | GND1 | XIAO GND, C1 Pin 2 | Logikmasse |
| ADuM #1 | 5 GND2 | GND2 | C2 Pin 2 | Busmasse |
| ADuM #1 | 6 VOB | TX_BUS | MAX485 Pin 4 (DI) | |
| ADuM #1 | 7 VIA | RX_BUS | MAX485 Pin 1 (RO) | |
| ADuM #1 | 8 VDD2 | 5V_ISO | B0505S Pin 3 (+Vout), C2 Pin 1 | Busseite |

### 11.3 ADuM1201 #2 (DE)

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| ADuM #2 | 1 VDD1 | 3V3 | XIAO 3V3, C3 Pin 1 | Logikseite |
| ADuM #2 | 2 VOA | – | nicht verbunden | NC |
| ADuM #2 | 3 VIB | DIR_VIB | J1 Pin 2, R1 Pin 2 | 10 kΩ Pull-up nach 3V3 |
| ADuM #2 | 4 GND1 | GND1 | XIAO GND, C3 Pin 2 | Logikmasse |
| ADuM #2 | 5 GND2 | GND2 | C4 Pin 2 | Busmasse |
| ADuM #2 | 6 VOB | GATE | R3 Pin 1 | über 1 kΩ zum Gate |
| ADuM #2 | 7 VIA | GND2 | GND2 | freier Eingang auf Low |
| ADuM #2 | 8 VDD2 | 5V_ISO | B0505S Pin 3 (+Vout), C4 Pin 1 | Busseite |

### 11.4 MAX485CPA

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| MAX485 | 1 RO | RX_BUS | ADuM #1 Pin 7 (VIA) | |
| MAX485 | 2 /RE | GND2 | GND2 | Empfänger immer an |
| MAX485 | 3 DE | DE | 2N7000 Drain, R2 Pin 2 | 10 kΩ Pull-up nach 5V_ISO |
| MAX485 | 4 DI | TX_BUS | ADuM #1 Pin 6 (VOB) | |
| MAX485 | 5 GND | GND2 | GND2, C5 Pin 2 | |
| MAX485 | 6 A | LON+ | X17 Pin 3 | Bus A |
| MAX485 | 7 B | LON− | X17 Pin 4 | Bus B |
| MAX485 | 8 VCC | 5V_ISO | B0505S Pin 3 (+Vout), C5 Pin 1 | |

### 11.5 2N7000

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| 2N7000 | Gate | GATE_MOS | R3 Pin 2 | |
| 2N7000 | Source | GND2 | GND2 | |
| 2N7000 | Drain | DE | MAX485 Pin 3 (DE), R2 Pin 2 | invertiert DE |

### 11.6 B0505S-1W

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| B0505S | 1 +Vin | 5V_USB | XIAO 5V, C6 Pin 1 | USB-5-V |
| B0505S | 2 −Vin | GND1 | XIAO GND, C6 Pin 2 | Logikmasse |
| B0505S | 3 +Vout | 5V_ISO | ADuM #1 Pin 8, ADuM #2 Pin 8, MAX485 Pin 8, C7 Pin 1, R2 Pin 1, R4 Pin 1 | isolierte 5 V |
| B0505S | 4 −Vout | GND2 | X17 Pin 2, C7 Pin 2, R4 Pin 2 | Busmasse |

### 11.7 X17-Schraubklemme

| X17 | Signal | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| 1 | +12 V | – | **nicht anschließen** | NC |
| 2 | GND | GND2 | B0505S Pin 4, MAX485 Pin 5 | Busmasse |
| 3 | Lon+ (A) | LON+ | MAX485 Pin 6 (A) | |
| 4 | Lon− (B) | LON− | MAX485 Pin 7 (B) | |

### 11.8 J1 und Passives

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| J1 | 1 | DIR | XIAO D3 (GPIO5) | TX EN |
| J1 | 2 | DIR_VIB | ADuM #2 Pin 3 (VIB), R1 Pin 2 | |
| R1 10 kΩ | 1 | 3V3 | XIAO 3V3 | Pull-up VIB |
| R1 10 kΩ | 2 | DIR_VIB | ADuM #2 Pin 3, J1 Pin 2 | |
| R2 10 kΩ | 1 | 5V_ISO | B0505S Pin 3 | Pull-up DE |
| R2 10 kΩ | 2 | DE | MAX485 Pin 3, 2N7000 Drain | |
| R3 1 kΩ | 1 | GATE | ADuM #2 Pin 6 (VOB) | Gate-Widerstand |
| R3 1 kΩ | 2 | GATE_MOS | 2N7000 Gate | |
| R4 330 Ω | 1 | 5V_ISO | B0505S Pin 3 | Vorlast |
| R4 330 Ω | 2 | GND2 | B0505S Pin 4 | ~15 mA |

### 11.9 Kondensatoren

| Bauteil | Pin | Netz | Verbunden mit | Bemerkung |
| --- | --- | --- | --- | --- |
| C1 100 nF | 1 | 3V3 | ADuM #1 Pin 1 | Abblockung Logikseite |
| C1 100 nF | 2 | GND1 | ADuM #1 Pin 4 | |
| C2 100 nF | 1 | 5V_ISO | ADuM #1 Pin 8 | Abblockung Busseite |
| C2 100 nF | 2 | GND2 | ADuM #1 Pin 5 | |
| C3 100 nF | 1 | 3V3 | ADuM #2 Pin 1 | Abblockung Logikseite |
| C3 100 nF | 2 | GND1 | ADuM #2 Pin 4 | |
| C4 100 nF | 1 | 5V_ISO | ADuM #2 Pin 8 | Abblockung Busseite |
| C4 100 nF | 2 | GND2 | ADuM #2 Pin 5 | |
| C5 100 nF | 1 | 5V_ISO | MAX485 Pin 8 | Abblockung MAX485 |
| C5 100 nF | 2 | GND2 | MAX485 Pin 5 | |
| C6 100 nF | 1 | 5V_USB | B0505S Pin 1 | Eingang |
| C6 100 nF | 2 | GND1 | B0505S Pin 2 | |
| C7 10 µF | 1 | 5V_ISO | B0505S Pin 3 | Ausgang, gepolt |
| C7 10 µF | 2 | GND2 | B0505S Pin 4 | |

> Die Stückliste in Abschnitt 2 nennt 4 × 100 nF. Für jede der sechs
> Versorgungsstellen (ADuM #1/#2 je Seite, MAX485, B0505S-Eingang) ist
> eine eigene 100-nF-Abblockung sinnvoll; C1–C4 sind das Minimum.

### 11.10 Netze auf einen Blick

| Netz | Verbunden |
| --- | --- |
| 3V3 | XIAO 3V3, ADuM #1 Pin 1, ADuM #2 Pin 1, R1 Pin 1, C1/C3 Pin 1 |
| GND1 | XIAO GND, ADuM #1 Pin 4, ADuM #2 Pin 4, B0505S Pin 2, C1/C3/C6 Pin 2 |
| 5V_USB | XIAO 5V, B0505S Pin 1, C6 Pin 1 |
| 5V_ISO | B0505S Pin 3, ADuM #1 Pin 8, ADuM #2 Pin 8, MAX485 Pin 8, R2 Pin 1, R4 Pin 1, C2/C4/C5/C7 Pin 1 |
| GND2 | X17 Pin 2, ADuM #1 Pin 5, ADuM #2 Pin 5/7, MAX485 Pin 2/5, 2N7000 Source, B0505S Pin 4, R4 Pin 2, C2/C4/C5/C7 Pin 2 |
| RX | XIAO D1, ADuM #1 Pin 2 |
| RX_BUS | ADuM #1 Pin 7, MAX485 Pin 1 |
| TX | XIAO D2, ADuM #1 Pin 3 |
| TX_BUS | ADuM #1 Pin 6, MAX485 Pin 4 |
| DIR | XIAO D3, J1 Pin 1 |
| DIR_VIB | J1 Pin 2, ADuM #2 Pin 3, R1 Pin 2 |
| GATE | ADuM #2 Pin 6, R3 Pin 1 |
| GATE_MOS | R3 Pin 2, 2N7000 Gate |
| DE | MAX485 Pin 3, 2N7000 Drain, R2 Pin 2 |
| LON+ | MAX485 Pin 6, X17 Pin 3 |
| LON− | MAX485 Pin 7, X17 Pin 4 |
