# Verdrahtungsplan – ADM2483 + B0505S (ADuM1201 optional)

**Status:** Plan, noch nicht aufgebaut/getestet.

Grafischer Verdrahtungsplan:
[`variant1_adm2483_wiring.svg`](variant1_adm2483_wiring.svg) ·
[`variant1_adm2483_wiring.png`](variant1_adm2483_wiring.png)

## Wichtig zuerst

**ADM2483 und ADuM1201 sind Alternativen, keine Ergänzung.**

- Der **ADM2483** ist ein isolierter RS-485-Transceiver: Die Signalisolierung
  (iCoupler, 2,5 kV) ist bereits im Chip.
- Der **ADuM1201** ist ein reiner Digitalisolator ohne RS-485-Transceiver.
- Beide zusammen ergeben eine **doppelte Isolierung** mit zwei isolierten
  DC-DC-Wandlern. Das ist technisch möglich, aber unnötig, teurer und
  reintroduziert das ADuM1201-Boot-Problem (VOB geht bei VDD1-Ausfall HIGH).

**Empfehlung:**

| Ziel | Lösung |
| --- | --- |
| Sauber, wenig Bauteile | **ADM2483 + B0505S** (Plan A) |
| ADuM1201 unbedingt verwenden | **ADuM1201 + MAX485 + B0505S** (Plan C) |
| ADM2483 + ADuM1201 kombinieren | nur als Experiment (Plan B), nicht empfohlen |

---

## Plan A – empfohlen: ADM2483 + B0505S

### Blockbild

```text
ESP32-S2 (USB, 3,3 V)        ADM2483                    X17 / LON
─────────────────────       ─────────────────────       ─────────────
3,3 V / GND1 ────────────── VDD1 / GND1
GPIO16 ◄─────────────────── RxD (3)
GPIO17 ───────────────────► TxD (6)
GPIO18 ── J1 ──────────────► DE (5)
GND1 ────────────────────── RE (4)
3,3 V ── 10k ────────────── PV (7)
                            │  Isolationsbarriere  │
5V_ISO / GND2 ───────────── VDD2 (16) / GND2 (9,15)
                            A (12) ─────────────────► Lon+
                            B (13) ─────────────────► Lon−
                            GND2 ───────────────────► Lon GND

USB 5 V / GND1 ── B0505S ── 5V_ISO / GND2
```

### ADM2483-Pinbelegung

| Pin | Name | Verbindung |
| --- | --- | --- |
| 1 | VDD1 | 3,3 V (ESP32) |
| 2, 8 | GND1 | GND1 (ESP32) |
| 3 | RxD | GPIO16 (RX) |
| 4 | RE | GND1 (Empfänger immer an) |
| 5 | DE | J1 ← GPIO18 |
| 6 | TxD | GPIO17 (TX) |
| 7 | PV | 3,3 V über 10 kΩ |
| 9, 15 | GND2 | GND2 (Bus) |
| 10, 11, 14 | NC | nicht verbinden |
| 12 | A | X17 Lon+ |
| 13 | B | X17 Lon− |
| 16 | VDD2 | 5V_ISO (B0505S) |

**RE** ist active-low und liegt auf der Logikseite. Auf GND1 legen →
Empfänger bleibt auch während des Sendens aktiv (Listen-while-talk).

**DE** über J1 von GPIO18. 10 kΩ Pull-down von DE nach GND1.
J1 offen = DE low = Treiber aus.

**PV (Power_Valid):** über 10 kΩ auf 3,3 V. Der ADM2483 hat zwar
chatter-free Power-up, aber PV sollte laut Datenblatt während des
Hochlaufens low sein. Für einen einfachen Prototyp ist 10 kΩ nach 3,3 V
pragmatisch; sauberer wäre ein Reset-Supervisor (z. B. ADM809Z).

### B0505S-1W

| B0505S | Verbindung |
| --- | --- |
| +Vin | 5 V USB |
| −Vin | GND1 |
| +Vout | 5V_ISO |
| −Vout | GND2 |

- 10 µF + 100 nF am Ausgang.
- 100 nF am Eingang.
- **330 Ω Vorlast** an 5V_ISO/GND2 (ca. 15 mA), weil der B0505S
  ungeregelt ist und bei Leerlauf über 5,5 V steigen kann.
- Alternative: R1SE-0505/H2 (2 kV, geregelt) statt B0505S.

### Isolation

- ADM2483: 2,5 kV
- B0505S: 1 kV
- **Gesamt: 1 kV**
- GND1 und GND2 nicht verbinden.
- Trennschlitz auf der Lochrasterplatine, ≥ 8 mm Kriechstrecke.
- Kein 120-Ω-Widerstand ergänzen.
- X17 +12 V nicht anschließen.

---

## Plan B – ADM2483 + ADuM1201 (nicht empfohlen)

Nur, wenn der ADuM1201 unbedingt mit verwendet werden soll.

### Warum das problematisch ist

- Der ADM2483 isoliert bereits. Der ADuM1201 fügt eine **zweite**
  Isolationsbarriere hinzu.
- Die Logikseite des ADM2483 muss dann **eigene isolierte 3,3 V** haben
  (z. B. B0503S-1W). Sonst sind GND1 (ESP32) und die ADM2483-Logikseite
  verbunden, und die ADuM1201-Isolierung ist überbrückt.
- Es werden **zwei isolierte DC-DC-Wandler** benötigt: B0503S für die
  ADM2483-Logikseite, B0505S für die Busseite.
- Der ADuM1201 #2 treibt DE. Fällt VDD1 (ESP32) aus, geht VOB HIGH →
  DE HIGH → der ADM2483-Treiber wird aktiv. Das Boot-Problem bleibt.

### Blockbild

```text
ESP32 (3,3 V/GND1)
   │
   ├── ADuM1201 #1 (RO/DI) ── ADM2483-Logikseite (3,3V_ISO2/GND_ISO2)
   ├── ADuM1201 #2 (DE)    ── ADM2483 DE
   │
B0503S: 5 V/GND1 → 3,3V_ISO2/GND_ISO2   (ADM2483 VDD1/GND1)
B0505S: 5 V/GND1 → 5V_ISO/GND2          (ADM2483 VDD2/GND2)
```

### ADuM1201 #1 – RO/DI

| ADuM1201 #1 | Verbindung |
| --- | --- |
| Pin 1 VDD1 | 3,3 V (ESP32) |
| Pin 4 GND1 | GND1 |
| Pin 8 VDD2 | 3,3V_ISO2 (B0503S) |
| Pin 5 GND2 | GND_ISO2 |
| Pin 7 VIA | ADM2483 RxD (Pin 3) |
| Pin 2 VOA | ESP32 GPIO16 |
| Pin 3 VIB | ESP32 GPIO17 |
| Pin 6 VOB | ADM2483 TxD (Pin 6) |

### ADuM1201 #2 – DE

| ADuM1201 #2 | Verbindung |
| --- | --- |
| Pin 1 VDD1 | 3,3 V |
| Pin 4 GND1 | GND1 |
| Pin 8 VDD2 | 3,3V_ISO2 |
| Pin 5 GND2 | GND_ISO2 |
| Pin 3 VIB | J1 ← GPIO18; 10 kΩ nach GND1 |
| Pin 6 VOB | ADM2483 DE (Pin 5); 10 kΩ nach GND_ISO2 |
| Pin 7 VIA | GND_ISO2 |
| Pin 2 VOA | nicht verbunden |

### ADM2483 in Plan B

| Pin | Verbindung |
| --- | --- |
| 1 VDD1 | 3,3V_ISO2 |
| 2, 8 GND1 | GND_ISO2 |
| 3 RxD | ADuM1201 #1 VIA |
| 4 RE | GND_ISO2 |
| 5 DE | ADuM1201 #2 VOB |
| 6 TxD | ADuM1201 #1 VOB |
| 7 PV | 3,3V_ISO2 über 10 kΩ |
| 9, 15 GND2 | GND2 |
| 12 A | Lon+ |
| 13 B | Lon− |
| 16 VDD2 | 5V_ISO |

### Drei getrennte Massebereiche

- **GND1** = ESP32/USB
- **GND_ISO2** = ADM2483-Logikseite (B0503S-Ausgang)
- **GND2** = LON-Busseite (B0505S-Ausgang)

Alle drei getrennt halten, Trennschlitze, ≥ 8 mm Kriechstrecke.

---

## Plan C – bessere Verwendung der ADuM1201

Wenn du die ADuM1201 nutzen willst, dann ohne ADM2483:

- **ADuM1201 + MAX485 + B0505S**
- Siehe [`wiring_adum1201.md`](wiring_adum1201.md).

Das ist die sinnvolle Kombination für die vorhandenen Teile. Der ADM2483
ist die kompaktere Alternative ohne ADuM1201.

---

## Einkaufsliste Plan A

| Menge | Bauteil |
| --- | --- |
| 1 | ADM2483BRWZ (SOIC-16 wide) |
| 1 | SOIC-16-wide-auf-DIP-16-Adapter + DIP-Sockel |
| 1 | B0505S-1W (SIP-4) oder R1SE-0505/H2 |
| 1 | 10 kΩ (DE Pull-down) |
| 1 | 10 kΩ (PV Pull-up) |
| 1 | 330 Ω (B0505S-Vorlast) |
| 2 | 100 nF |
| 1 | 10 µF / 16 V |
| 1 | Jumper J1 |
| 1 | 4-polige Schraubklemme |

## Inbetriebnahme

1. J1 offen.
2. 3,3 V Logikseite und 5 V USB versorgen.
3. Spannung zwischen GND1 und GND2 messen: nicht verbunden.
4. X17 GND/Lon+/Lon− anschließen, +12 V isolieren.
5. ESPHome flashen, Rohframes/CRC prüfen.
6. Bei keinen Daten: A/B tauschen.
7. Erst danach J1 schließen und TX testen.
8. DE-Timing mit Logikanalysator prüfen.

## Sicherheit

- 230 V im Schaltfeld: nur spannungslos arbeiten.
- X17 +12 V nicht an den ESP32 führen.
- Isolationsbarriere einhalten.
- Keine zusätzliche Bus-Terminierung.
- Nur lesen, solange TX nicht verifiziert ist.
