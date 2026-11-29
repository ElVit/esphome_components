# LON-Prototyp – technische Notizen

## Busphysik

- LON TP/RS485-39: **39 kbps**, Bus-Topologie, max. **1200 m**,
  0,6 mm² verdrillt, **120 Ω an beiden Enden**.
- Maximale Stichleitung laut Spezifikation: **0 m** – Abgriff kurz halten.
- Differentielle Manchester-Codierung:
  - `1` = ein langer Puls (ca. 25,6 µs)
  - `0` = zwei kurze Pulse (ca. 12,8 µs)
- Schwellwerte im Decoder: 0 = 3…18 µs, 1 = 18…40 µs,
  Idle > 100 µs, RMT-Abbruch bei 150 µs.
- Kein UART: Der MAX3485 liefert nur Pegel, keine Bytes.

## RMT-Empfänger

- ESP32-S2, neue API `driver/rmt_rx.h`.
- Auflösung 1 MHz → 1 Tick = 1 µs.
- Puffer: 128 Symbole, Fallback 64.
- `en_partial_rx` / `is_last` für lange Frames (ESP-IDF ≥ 5.3).
- Der ISR dekodiert Flankendauern und legt fertige Frames in eine
  FreeRTOS-Queue; der Hauptloop verarbeitet sie.
- Idle-Fallback: Wenn 50 ms keine Symbole mehr kommen, wird ein
  unvollständiger Frame abgeschlossen.
- Der Treiber wird im RX-Callback sofort neu bewaffnet.

## Frame-Aufbau

```
FF FE | NPDU | APDU/SPDU | ... | CRC16
```

- CRC16-CCITT: Polynom `0x1021`, Init `0xFFFF`, finales XOR `0xFFFF`.
- PDU-Format 1: NV-Fetch-Antwort (`nv_index`, Quellknoten).
- PDU-Format 3: Selector-Broadcast (`selector & 0x3FFF`).
- Parser prüft alle Offsets gegen die Framelänge.

## SNVT-Skalierung

| SNVT | Umrechnung |
| --- | --- |
| `SNVT_temp` | `(raw − 2740) / 10` °C |
| `SNVT_temp_p` | `raw / 100` °C, `32767` = invalid |
| `SNVT_count` | `raw` |
| `SNVT_rpm` | `raw`, `65535` = invalid |
| `SNVT_time_hour` | `raw` h |
| `SNVT_mass_kilo` | `raw / 10` kg |
| `SNVT_lev_percent` | `raw / 200` %, `32767` = invalid |
| `SNVT_lev_cont` | `raw / 2` % |

## TX (vorbereitet, nicht implementiert)

- `DI` = GPIO17, `DE` = GPIO18 über **J1 (TX EN)**, `RE` = GND.
- 10 kΩ Pull-down auf DE: Treiber bei offenem J1 sicher aus.
- `RE` bleibt auf GND → Empfänger läuft auch während TX
  (Listen-while-talk, Kollisionserkennung).
- `allow_tx: false` ist der Software-Default; der TX-Stub verweigert das
  Senden.
- Für echtes Senden fehlen: Manchester-Encoder, CSMA/Backoff,
  Kollisionserkennung, DE-Timing, Frame-Builder.
- Erst nach stabiler RX-Dekodierung und Protokollprüfung aktivieren.

## Sicherheit

- 230 V im Schaltfeld: nur spannungslos arbeiten.
- X17 +12 V nicht an den ESP32 führen.
- Keine zusätzliche 120-Ω-Terminierung in der Busmitte.
- Nur lesen, solange TX nicht verifiziert ist.
- Schreiben kann die Heizungsregelung stören.

## Offene Punkte

- RMT-RX auf Hardware verifizieren (Symbolverluste, CRC-Quote).
- Timing-Schwellwerte und Puffergröße nachziehen.
- NV-Indizes mit dem Servicemenü abgleichen.
- X17-Pinreihenfolge am Gerät prüfen.
- XIF beim Windhager-Kundendienst anfragen.
