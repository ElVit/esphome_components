# ESPHome Windhager BIOWIN 2 Component

LON-Sniffer für Windhager BIOWIN 2 Heizungsregelungen. RX ist der
Standardbetrieb; TX ist hardwareseitig und in der Konfiguration vorbereitet,
aber noch nicht implementiert.

> **Status: RX implementiert, Hardware-Verifikation offen.** RMT-Empfänger,
> LonTalk-Parser und SNVT-Dekodierung sind implementiert. TX ist vorbereitet,
> sendet aber nicht. Die Timing-Parameter und NV-Indizes müssen auf echter
> Hardware verifiziert werden.
>
> **Voraussetzung:** ESP-IDF ≥ 5.3 (`en_partial_rx` / `is_last`) für lange
> LON-Frames. Mit älteren Versionen werden lange Frames abgeschnitten.

> **Busphysik (Stand 29.11.2026):** Die ausgewerteten Windhager-Handbücher
> (Bus-Topologie, 1200 m, 0,6 mm² verdrillt, 120 Ω an beiden Enden,
> ca. 38–39 kbit/s) sprechen für **LON TP/RS485-39**, nicht für TP/FT-10.
> Details und Quellen: [`prototypes/windhager_biowin2/lon_bus_fakten.md`](../../prototypes/windhager_biowin2/lon_bus_fakten.md).

## Warum kein `uart:`

Der LON-Bus der BIOWIN 2 ist elektrisch nah an RS-485, verwendet aber eine
eigene Leitungscodierung (Biphase/Manchester, ca. 38 kbit/s). Ein
RS-485-Transceiver liefert nur die Pegel; ein UART würde daraus keine
gültigen Bytes machen. Deshalb braucht die Komponente einen eigenen
RMT-Empfänger, der Flankendauern misst und die Bits rekonstruiert.

Referenzimplementierung: [MESWiFi von g3gg0](https://github.com/g3gg0/MESWiFi)
(ESP32, MAX485, `LON_RMT_Rx.ino`, `LON.ino`).

## Hardware

Empfohlen für den ersten Aufbau:

- **LOLIN S2 Mini (ESP32-S2)** mit ESP-IDF, RX auf **GPIO16** (historische
  Variante). Aktueller Prototyp: XIAO ESP32-C3; Verdrahtung:
  [`prototypes/windhager_biowin2/wiring-windhager-adm2483.md`](../../prototypes/windhager_biowin2/wiring-windhager-adm2483.md)
  und [`wiring-windhager-adum1201.md`](../../prototypes/windhager_biowin2/wiring-windhager-adum1201.md).
- **MAX3485 (3,3 V)** als Empfangs-/Sendestufe.
  Für TX: `DI` an GPIO17, `DE` über Jumper J1 an GPIO18, `RE` an GND.
  **J1 ist standardmäßig offen**; ein 10-kΩ-Pull-down hält den Treiber aus.
  Alternativ MAX485 (5 V) mit 10k/20k-Spannungsteiler an RO.
- 100 nF direkt an Versorgung/GND des Transceivers; optional 100 µF bulk.
- Busabschluss im Kessel **nicht entfernen** und **keinen zusätzlichen
  120-Ω-Widerstand** in der Busmitte ergänzen. 120 Ω/Bias auf dem
  RS-485-Modul entfernen.
- Gemeinsame Masse (GND) gemäß Anlagenunterlage; galvanische Trennung
  (z. B. ADM2587E) bei USB-/Netzteilbetrieb prüfen.

> Der ESP32-S2 nutzt die neue RMT-API (`driver/rmt_rx.h`). Die
> MESWiFi-Referenz arbeitet mit dem Legacy-Treiber und direkten
> Registerzugriffen auf dem klassischen ESP32; das ist nicht 1:1
> übertragbar.

Prototyp: [`prototypes/windhager_biowin2/`](../../prototypes/windhager_biowin2/)

**Sicherheit:** Im Schaltfeld liegen 230 V. Kessel vor Eingriffen stromlos
schalten. Anschluss, Pinbelegung und Busphysik zuerst anhand der konkreten
Platinenrevision verifizieren. Keine unbekannten Busleitungen direkt an GPIOs.
Siehe auch [`prototypes/windhager_biowin2/lon_prototype_notes.md`](../../prototypes/windhager_biowin2/lon_prototype_notes.md).

## Architektur

```text
LON-Bus (BIOWIN 2)
      │
      ▼
MAX3485 (RX/TX)  ──►  GPIO16 (RO), GPIO17 (DI), GPIO18 (DE)
      │
      ├──► LonRmtRx   Flankenerfassung, Biphase-Dekodierung
      └──◄ LonRmtTx   Manchester-Encoder, CSMA, DE-Timing (TODO)
      │
      ▼
lon_frame         CRC16, NPDU/APDU-Parser, NV-Werte
      │
      ▼
WindhagerBiowin2  Frame-Verteilung an Sensoren
      │
      ▼
sensor            ESPHome-Sensoren (nv_index oder nv_selector)
```

### Dateien

| Datei | Zweck | Status |
| --- | --- | --- |
| `__init__.py` | Config-Schema, `rx_pin`, `tx_pin`, `dir_pin`, `allow_tx` | Gerüst |
| `windhager_biowin2.h/.cpp` | Komponente, Frame-Verteilung, TX-Vorbereitung, Diagnose | Gerüst |
| `lon_rmt_rx.h/.cpp` | RMT-Empfänger + Biphase-Dekoder | implementiert, Hardware-Tuning offen |
| `lon_rmt_tx.h/.cpp` | TX-Stub, DIR-Steuerung, sichere Defaults | **Senden nicht implementiert** |
| `lon_frame.h/.cpp` | Frame-Typ, CRC16, LonTalk-Parser | implementiert |
| `sensor/` | NV → ESPHome-Sensor, SNVT-Skalierung | implementiert |

## YAML

```yaml
external_components:
  - source:
      type: local
      path: components
    components: [ windhager_biowin2 ]

esp32:
  board: lolin_s2_mini
  framework:
    type: esp-idf

windhager_biowin2:
  id: biowin
  rx_pin: GPIO16
  tx_pin: GPIO17
  dir_pin: GPIO18
  allow_tx: false
  log_raw_frames: true

sensor:
  - platform: windhager_biowin2
    windhager_biowin2_id: biowin
    name: "Kesseltemperatur"
    nv_index: 0x23
    source_node: 60
    value_type: temp
    accuracy_decimals: 1
    device_class: temperature
    state_class: measurement
    unit_of_measurement: "°C"
```

Ein Sensor wird entweder über `nv_index` + `source_node` (Antwort auf eine
NV-Abfrage) **oder** über `nv_selector` (Broadcast/Selector-APDU) ausgewählt.
Genau eine der beiden Varianten ist erlaubt.

> **Passiv heißt passiv:** Ohne aktive Abfragen sieht der Sniffer nur den
> Verkehr, den andere Busteilnehmer erzeugen. `nv_index`-Sensoren füllen sich
> nur, wenn ein anderes Gerät (z. B. das InfoWIN) diese NV gerade abfragt.
> `nv_selector`-Sensoren funktionieren nur, wenn die Anlage Selector-
> Broadcasts sendet. Welcher Fall zutrifft, zeigt der Rohframe-Mitschnitt.

Unterstützte `value_type`-Werte: `temp`, `temp_p`, `count`, `rpm`,
`time_hour`, `mass_kilo`, `lev_percent`, `lev_cont`, `display`.
`display` ist als Zahlen-Sensor nicht sinnvoll und für ein späteres
`text_sensor`-Platform vorgesehen.

### TX vorbereitet (noch nicht implementiert)

Die TX-Hardware ist vorbereitet, aber es wird noch nichts gesendet:

| Option | Bedeutung |
| --- | --- |
| `tx_pin` | DI des MAX3485 (z. B. GPIO17) |
| `dir_pin` | DE des MAX3485 (z. B. GPIO18), über Jumper J1 |
| `allow_tx` | Default `false`; muss explizit freigeschaltet werden |

- `tx_pin` und `dir_pin` müssen **gemeinsam** gesetzt werden.
- `allow_tx: true` ohne Pins wird bei der Validierung abgelehnt.
- Beim Start werden die Pins als Ausgänge initialisiert und `DIR` auf
  **low** gesetzt (Treiber aus).
- `transmit_frame()` prüft `allow_tx` und ruft den TX-Stub auf; der Stub
  verweigert das Senden und loggt eine Warnung.
- Zusätzlich zur Software-Sperre bleibt **J1 offen**. Erst wenn RX stabil
  läuft und die TX-Software verifiziert ist, J1 schließen.

> **Schreiben ist gefährlich:** Falsche Telegramme können die
> Heizungsregelung stören. Erst lesende NV-Abfragen, keine Schreibzugriffe
> auf Sollwerte, und nur mit ausdrücklicher Freigabe.

## Protokollnotizen

- Biphase/Manchester, ca. 78 kHz Signal → ca. 38 kbit/s.
- Bit-Synchronisation: mehrere Einsen, danach Datenbits.
- Frame beginnt mit `FF FE`, endet mit CRC16-CCITT
  (Init `0xFFFF`, finales XOR `0xFFFF`).
- PDU-Format 1: NV-Fetch-Antwort (`nv_index`, Quellknoten).
- PDU-Format 3: Selector-Broadcast (`selector = 16 Bit & 0x3FFF`).
- Der Parser muss alle Lesezugriffe gegen die Framelänge prüfen; die
  MESWiFi-Referenz macht das nicht überall.

## Bekannte NV-Indizes (unbestätigt für BIOWIN 2)

Vollständige, quellenspezifische Tabelle mit Vertrauensstufe:
[`prototypes/windhager_biowin2/nv_referenz.md`](../../prototypes/windhager_biowin2/nv_referenz.md).

Die Werte stammen aus MESWiFi (PMX 150) und einem Forum-Bericht zu einer
BioWIN Exklusiv BWE 210 (MES/LON). **Vor der Verwendung mit dem Display
abgleichen** – die Indizes unterscheiden sich je nach Anlage und
Softwarestand. Derselbe Index kann bei unterschiedlichen Regelungen eine
andere Bedeutung haben (z. B. `0x1B`).

### PMX 150 – NV-Fetch (MESWiFi)

| NV | Bedeutung | Typ |
| --- | --- | --- |
| `0x07` | Fehlercode | count |
| `0x10` | Zustand / Display | display |
| `0x12` | Drehzahl | rpm |
| `0x15` | Fördermenge/h Soll | mass_kilo |
| `0x1B` | Fördermenge/h berechnet | mass_kilo |
| `0x23` | Leistung Soll | lev_cont |
| `0x25` | Leistung Ist | lev_cont |
| `0x2A` | Betriebsstunden | time_hour |
| `0x2B` | Anheizzähler | count |
| `0x2F` | Brennkammertemperatur | temp |
| `0x30` | Schaltfeldtemperatur | temp_p |
| `0x31` | Abgastemperatur | temp |
| `0x32` | Kesselsolltemperatur | temp_p |

### PMX 150 – Selector-Broadcast (MESWiFi)

| Selector | Bedeutung | Typ |
| --- | --- | --- |
| `0x000` | Außentemperatur | temp_p |
| `0x010` | Vorlauf Soll Heizkörper | temp_p |
| `0x012` | Vorlauf Soll Warmwasser | temp_p |
| `0x01B` | Speichertemperatur | temp_p |
| `0x072` | Warmwasser Soll | temp_p |
| `0x101` | Fehlercode | count |
| `0x110` | Kesseltemperatur | temp_p |

### BioWIN Exklusiv BWE 210 – NV-Fetch (Forum)

| NV | Bedeutung | Typ |
| --- | --- | --- |
| `0x05` | Fehlercode (`32767` = kein Fehler) | count |
| `0x0F` | Gebläse Ist | lev_cont |
| `0x10` | Gebläse Soll | lev_cont |
| `0x12` | Fördermenge kg/h | mass_kilo |
| `0x13` | Pelletverbrauch gesamt (10 kg) | mass_kilo |
| `0x17` | Leistung (0,5 %) | lev_cont |
| `0x1B` | Betriebsstunden | time_hour |
| `0x1C` | Anheizvorgänge | count |
| `0x1E` | Brennraumtemperatur | temp |
| `0x23` | Kesseltemperatur | temp |
| `0x2B` | Abgastemperatur | temp |
| `0x33` | Stunden bis Reinigung | time_hour |
| `0x35` | Kesselstatus (letzte 2 Byte) | count |

## Dokumente

Die ausgewerteten Handbücher sind **nicht Teil dieses Repos**.
Die daraus abgeleiteten Bus-Fakten stehen in
[`prototypes/windhager_biowin2/lon_bus_fakten.md`](../../prototypes/windhager_biowin2/lon_bus_fakten.md).
Die Projekt-TODO steht in
[`prototypes/windhager_biowin2/TODO.md`](../../prototypes/windhager_biowin2/TODO.md).

| Dokument | Relevanz |
| --- | --- |
| `Echelon_LonTalk_Protocol_Specification_v3.0.pdf` | LonTalk, Manchester, CRC, Adressierung |
| `LonMark_Layer1-6_Interoperability_Guidelines_v3.4.pdf` | TP-RS485-39: 39 kbps, 1200 m, 120 Ω beidseitig, 0 m Stichleitung |
| `LonMark_SNVT_Master_List_v15.pdf` | SNVT-Größen, Skalierung, Invalid-Werte |
| `LonMark_Application_Layer_Guidelines_v3.4.pdf` | Netzwerkvariablen und funktionale Profile |
| `LonMark_XIF_Reference_Guide_v4.501.pdf` | Format der XIF-Datei |
| `091654_UML_C1_IT.pdf` | Klemmen Y9–Y11 = LON, Y6/Y7 = Anwendungsbus |
| `024304_INF_F01_Pufferladung_Brenner_DE.pdf` | LON-Verdrahtung, 120 Ω beidseitig, Lon A/B |
| `024252_UMLplus_MES_PLUS_FR.pdf` | LON-Kabel, Binden, 120 Ω |
| `093404_MA_BioWIN2_klassik_FR.pdf` | Kessel X17 = Lon-/Lon+/GND/+12V, Schaltpläne |
| `024206_BA_InfoWIN_Touch_DE_2016.pdf` | 4-poliger LON-Anschluss am Bedienteil |

## Roadmap

1. **Empfänger:** RMT-Erfassung und Biphase-Dekodierung sind implementiert
   (ESP32-S2, `driver/rmt_rx.h`); auf Hardware verifizieren und Timing
   nachjustieren.
2. **Parser:** NPDU/APDU dekodieren, Selector- und NV-Antworten trennen –
   implementiert, auf Hardware verifizieren.
3. **Sensoren:** SNVT-Dekodierung mit Randfällen – implementiert, Werte mit
   dem Servicemenü abgleichen.
4. **Diagnose:** Sensoren für Frames/s, CRC-Fehlerquote, letzter Fehlercode.
5. **Optional:** aktive, rein lesende NV-Abfragen (standardmäßig aus).
6. **Optional später:** Schreiben (TX). Hardware ist vorbereitet
   (`DI`=GPIO17, `DE`=GPIO18 über Jumper J1, Standard offen). Erst nach
   vollständiger CSMA-/Timing-Verifikation und mit `allow_tx: false` als
   Default.

## Offene Punkte

- Platinenrevision, Stecker und Busphysik der konkreten BIOWIN 2 verifizieren.
- RMT-RX auf Hardware prüfen: Symbolverluste an Puffergrenzen, Idle-Timeout,
  Schwellwerte (18/40 µs) und CRC-Quote.
- Klären, ob die Anlage Selector-Broadcasts, NV-Antworten oder beides liefert.
- RMT-Implementierung für ESP32-S2 mit der neuen `driver/rmt_rx.h`-API
  umsetzen (Legacy-Treiber nur für klassischen ESP32).
- NV-Indizes und Skalierungen mit dem Servicemenü abgleichen.
- TX-Software (Manchester-Encoding, CSMA, DE-Timing) erst nach stabiler
  RX-Dekodierung umsetzen; J1 bleibt bis dahin offen.
- XIF-Datei der konkreten Regelung beschaffen, falls verfügbar.
