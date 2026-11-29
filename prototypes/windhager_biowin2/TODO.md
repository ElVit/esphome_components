# TODO – Windhager BIOWIN 2

## Empfang (Priorität 1)

- [x] RMT-Empfänger für ESP32-S2 (`driver/rmt_rx.h`) implementiert
- [x] Differential-Manchester-Dekodierung (Flankendauern → Bits)
- [x] Frame-Synchronisation auf Präambel/Bit-Sync
- [x] CRC16 prüfen (Polynom `0x1021`, Init `0xFFFF`, finales XOR `0xFFFF`)
- [ ] RMT-RX auf Hardware verifizieren (Puffergrenzen, Idle-Timeout, Schwellwerte)
- [x] NPDU/APDU-Parser (PDU-Format 1 und 3)
- [x] Rohframe-Logging und Diagnosezähler (Frames, CRC-Fehler)
- [x] SNVT-Dekodierung (`temp`, `temp_p`, `count`, `rpm`, `time_hour`,
      `mass_kilo`, `lev_percent`, `lev_cont`)
- [x] Sensoren über `nv_index` + `source_node` bzw. `nv_selector`
- [ ] NV-Indizes mit dem Servicemenü der eigenen Anlage abgleichen

## Optional: aktive, rein lesende Abfragen (Priorität 2)

- [ ] Bus-Idle-Erkennung
- [ ] NV-Fetch-Request bauen (nur lesend)
- [ ] Antwortzuordnung und Timeout
- [ ] Standardmäßig deaktiviert (`allow_polling: false`)

## Schreiben / TX (Priorität 3, nur nach stabilem RX)

Hardware ist vorbereitet, aber **J1 (TX EN) bleibt offen**, bis die
Software fertig und geprüft ist.

- [x] TX-Konfiguration (`tx_pin`, `dir_pin`, `allow_tx: false`) und TX-Stub
- [ ] RMT-TX-Implementierung
- [ ] Manchester-Encoder für TX
- [ ] Frame-Builder inkl. Präambel und CRC16
- [ ] CSMA/Backoff und Kollisionserkennung (Listen-while-talk)
- [ ] DE-Timing: Treiber nur bei freiem Bus aktivieren, danach sofort aus
- [ ] Echo auf RO während des Sendens behandeln
- [ ] `allow_tx: false` als sicherer Default
- [ ] Erst nur lesende NV-Fetch-Requests senden, keine Schreibzugriffe
- [ ] DE-Timing mit Logikanalysator/Oszilloskop verifizieren
- [ ] Schreibzugriffe auf Sollwerte nur mit ausdrücklicher Freigabe

## Hardware / Dokumentation

- [x] LON-Protokolldokumente beschaffen
- [x] NV-Referenz konsolidieren
- [x] Schaltplan RX/TX mit Jumper-Sperre
- [ ] Platinenrevision und X17-Pinreihenfolge am Gerät prüfen
- [ ] Busphysik messtechnisch bestätigen (39 kbps, 120 Ω beidseitig)
- [ ] XIF beim Windhager-Kundendienst anfragen
