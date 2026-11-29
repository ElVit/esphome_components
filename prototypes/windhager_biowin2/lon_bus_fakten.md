# Windhager BIOWIN 2 – gesicherte LON-Bus-Fakten

**Stand:** 29.11.2026
**Grundlage:** Ausgewertete Handbücher (nicht Teil dieses Repos), MESWiFi-Referenz und
Forum-Mitschnitte. Quellenangaben beziehen sich auf die lokalen PDFs.

## 1. Kurzfassung

- Der Bus ist ein **LON-Feldbus** (LonTalk) auf **RS-485-Pegeln** mit
  **Differential-Manchester-Codierung**, ca. **38–39 kbit/s**.
- Es ist **kein UART** und **kein Standard-RS-485-Datenstrom**. Ein MAX485
  liefert nur die Pegel; die Bits müssen per RMT/Software dekodiert werden.
- Die Handbuchdaten (Bus-Topologie, 1200 m, 0,6 mm² verdrillt, **120 Ω an
  beiden Enden**) entsprechen exakt der LONMark-Spezifikation für
  **TP-RS485-39**: 39 kbps, 1200 m, 120 Ω an beiden Enden, Bus-Topologie.
  Die Kanalzuordnung ist damit technisch bestätigt; eine
  Windhager-spezifische Herstellerbestätigung steht noch aus.
- Kessel und Bedienteil sind über **4 Adern** verbunden: `Lon-`, `Lon+`,
  `GND`, `+12 V`. Die LON-Datenleitungen sind `Lon A`/`Lon B`.
- **Nicht verwechseln** mit dem „Anwendungsbus“ (Y6/Y7 am UML C1, 9–12 V,
  Ein-Draht). Das ist der Bus der Raumbedienteile, nicht der LON-Bus.

## 2. Busphysik

| Eigenschaft | Wert | Quelle |
| --- | --- | --- |
| Protokoll | LonTalk / ANSI-CTA-709.1 | `Echelon_LonTalk_Protocol_Specification_v3.0.pdf` |
| Kanaltyp | **TP-RS485-39** | `LonMark_Layer1-6_Interoperability_Guidelines_v3.4.pdf`, Kap. 2.3 |
| Codierung | Differential Manchester (Biphase) | Echelon, Kap. 5.6 |
| Bitrate | 39 kbps (Messung: 78 kHz Signal → ca. 38–39 kbit/s) | LONMark 2.3.1, MESWiFi |
| Pegel | RS-485 (differentiell A/B) | LONMark 2.3, MESWiFi |
| Topologie | Bus (Linie) | LONMark 2.3.1, `024304_INF_F01...` |
| Geräte pro Kanal | max. 32 | LONMark 2.3.1 |
| Leitung | max. 1200 m, 0,6 mm², verdrillt | LONMark, `091654_UML_C1_IT.pdf`, `024304...` |
| Stichleitung | **max. 0 m** | LONMark 2.3.1 |
| Abschluss | 120 Ω an **beiden** Enden | LONMark 2.3.1, `024304...`, `024252...` |
| Isolierung | keine Angabe; Bus ist niederfrequent | – |

### Warum TP/RS485-39 und nicht TP/FT-10?

| Merkmal | TP/FT-10 | TP/RS485-39 | Windhager-Handbücher |
| --- | --- | --- | --- |
| Bitrate | 78 kbit/s | 39 kbit/s | ~38–39 kbit/s (Messung) |
| Topologie | frei (Stern/Ring/Bus) | Bus | „Bus Topologie“ |
| Abschluss | ein Abschluss, frei platzierbar | 120 Ω an beiden Enden | „Abschluss beidseitig 120 Ohm“ |
| Transceiver | spezieller FT-Transceiver | RS-485 | MAX485/MAX1487 in MESWiFi |

**Konsequenz:** Ein MAX485/MAX3485 ist als Empfangsstufe richtig. Ein
TP/FT-10-Transceiver (z. B. Echelon FT-X1) wäre die falsche Hardware.
Die LONMark-Spezifikation bestätigt für TP-RS485-39 ausdrücklich:
39 kbps, 1200 m, 32 Teilnehmer, **Abschluss an beiden Enden** und
**maximale Stichleitung 0 m**.

> **Wichtig für den Abgriff:** Die Spezifikation nennt **0 m Stichleitung**.
> In der Praxis den Abgriff daher möglichst kurz und direkt an der Busader
> realisieren, nicht als langen Abzweig. Ein kurzer Abgriff direkt am
> Klemmblock (wie im Forum-Bericht) ist praktisch üblich, aber nicht
> spezifikationskonform.

## 3. Anschlüsse und Klemmen

### 3.1 Kessel BioWIN 2 klassisch – X17

Im Schaltplan `093404_MA_BioWIN2_klassik_FR.pdf` (Kap. 6.3) ist der
Anschluss **X17** mit folgenden Signalen eingezeichnet:

```
Lon-
Lon+
GND
+12V
```

- `Lon-` = LON Data B
- `Lon+` = LON Data A
- `GND` = Bezugspotential
- `+12V` = Versorgung des Bedienteils (InfoWIN PLUS)

Die **Signalnamen** sind gesichert. Die physische Pin-Reihenfolge am
Stecker ist aus dem Plan abgeleitet und muss am konkreten Gerät geprüft
werden.

### 3.2 UML C1 (MES-Heizkreismodul) – Klemmen Y

Aus `091654_UML_C1_IT.pdf`, Kap. 12 „Assegnazione contatti“:

| Klemme | Funktion |
| --- | --- |
| Y14 | Versorgung +12 VDC |
| Y13 | Versorgung GND |
| Y12 | nicht belegt |
| **Y11** | **LON, Masse GND** |
| **Y10** | **LON, Daten +** |
| **Y9** | **LON, Daten −** |
| Y7 | Anwendungsbus, Signal + (9–12 V) |
| Y6 | Anwendungsbus, Masse GND |
| Y5 | Außenfühler |
| Y4 | Warmwasserspeicherfühler |
| Y3 | nicht belegt |
| Y2 | Vorlauffühler |
| Y1 | Fühler, Masse GND |

Wichtig: **Y9–Y11 ist der LON-Bus**, **Y6/Y7 ist der Anwendungsbus**.
Das Tasmota-Projekt `aJunk/tasmota-biowin` liest den Anwendungsbus, nicht
den LON-Bus.

### 3.3 MES INFINITY / MES PLUS – LON-Stecker

Aus `024304_INF_F01_Pufferladung_Brenner_DE.pdf`, Kap. 4.2 und 6:

- Verbindung zum Kessel mit **3-poligem LON-Kabel**: `[GND; Lon A; Lon B]`
- Variante mit Versorgung: **4-polig** `[12V; GND; Lon A; Lon B]`
- **`+12 V` darf nicht verbunden werden**, wenn Kessel und Modul jeweils
  eine eigene 12-V-Versorgung haben.
- Nomenklatur im Anschlussplan: **`Lon+ = Lon A`**, **`Lon- = Lon B`**.

Aus `024252_UMLplus_MES_PLUS_FR.pdf`, Kap. 4.1.2: Der Anschluss an den
Kessel erfolgt mit einem **3-poligen LON-Kabel**; `+12 V` nicht anschließen.

### 3.4 InfoWIN / InfoWIN Touch

Aus `024206_BA_InfoWIN_Touch_DE_2016.pdf`, Kap. 3:

> „Mit einem 4-poligen Kabel wird die InfoWIN Touch mit dem Kesselschaltfeld
> verbunden. Über diese Leitung werden die Versorgungsspannung und der
> LON-Feldbus (Datenbus für die Kommunikation der Regelungskomponenten)
> verbunden.“

- 4-polig: `12 V`, `GND`, `Lon A`, `Lon B`
- Betriebsspannung 12 VDC
- Der LON-Controller ist im InfoWIN integriert; seine Firmware wird mit der
  InfoWIN-Software aktualisiert (`093404...`, Kap. 4.4).

## 4. Kabel und Terminierung

| Parameter | Wert | Quelle |
| --- | --- | --- |
| Länge | max. 1200 m | `091654_UML_C1_IT.pdf`, `024304...` |
| Querschnitt | 0,6 mm² (3 Adern) | `091654...`, `024252...` |
| Typ | verdrillt, Bus-Topologie | `024304...` |
| Abschluss | 120 Ω an beiden Enden | `024304...`, `024252...` |
| Fühlerleitungen | max. 100 m, 0,75 mm² | `091654...` |
| Anwendungsbus | max. 100 m, 0,75 mm² | `091654...` |

**Für den passiven Abgriff:**

- Der Abschluss bleibt im Kessel bzw. an den Busenden. **Keinen zusätzlichen
  120-Ω-Widerstand** in der Mitte des Busses ergänzen.
- Ein passiver Empfänger ist hochohmig; er darf den Bus nicht belasten.
- Bei einer Stichleitung zum ESP32 kurz halten und verdrillt führen.
- Falls der Bus bereits an beiden Enden abgeschlossen ist, nicht erneut
  terminieren. Der Forum-Bericht zur BioWIN BWE 210 nennt einen
  Abschlusswiderstand zwischen Klemme 12/13 am UML C1; dieser bleibt
  gesteckt.

## 5. Spannungsversorgung und Sicherheit

- Im Schaltfeld liegen **230 V AC**. Kessel vor Eingriffen stromlos schalten.
- MES-Module arbeiten mit **12 VDC ±5 %**; UML C1 max. **180 mA**.
- LON- und Fühlerleitungen sind **Kleinspannung (5–12 VDC)** und dürfen
  nicht mit 230-V-Leitungen in einem Kanal geführt werden
  (`091654...`, `024252...`).
- **+12 V aus dem InfoWIN-Kabel nicht an den ESP32** führen. Nur
  `Lon A`, `Lon B` und `GND` verwenden.
- MAX485 mit 5 V versorgt: `RO` über Spannungsteiler auf 3,3 V.
- Für einen reinen Empfänger: `DE`/`RE` so beschalten, dass der Treiber
  dauerhaft aus und der Empfänger aktiv ist.
- Galvanische Trennung ist bei unbekannter Anlagenmasse empfehlenswert
  (z. B. isolierter RS-485-Transceiver).
- **Phase 1: ausschließlich empfangen.** Keine Telegramme senden.

## 6. Protokoll

### 6.1 Codierung

Differential Manchester (Echelon, Kap. 5.6):

- **1**: ein Übergang am Bitanfang
- **0**: zwei Übergänge, einer am Bitanfang und einer in der Bitmitte

MESWiFi wertet die Flankendauern aus: kurze Pulse = 0, lange Pulse = 1.
Das ist dieselbe Information in anderer Darstellung.

### 6.2 Frame-Aufbau (MESWiFi-Referenz)

```
FF FE | NPDU | APDU/SPDU | ... | CRC16
```

- Präambel `FF FE` (MESWiFi)
- CRC16-CCITT, Polynom `0x1021`, Init `0xFFFF`, finales XOR `0xFFFF`
- 16-Bit-CRC ist auch in der LonTalk-Spezifikation vorgesehen
- Frames mit 8–9 Startbits, danach Nutzdaten (MESWiFi/Forum)

### 6.3 Adressierung und Nutzdaten

LonTalk adressiert über **Domain**, **Subnet**, **Node** und **Group**;
Netzwerkvariablen werden über einen **Selektor** oder **NV-Index**
angesprochen (Echelon, Kap. 3 und 11).

MESWiFi unterscheidet:

- **PDU-Format 1**: Antwort auf eine NV-Abfrage → `nv_index` + Quellknoten
- **PDU-Format 3**: Selector-Broadcast → 16-Bit-Selektor, maskiert mit `0x3FFF`

Beobachtung aus dem Forum (anlagenspezifisch, nicht aus Handbüchern):

- Domain `0x54`, Subnet `1`
- Knoten `60` = Kessel/Feuerungsautomat
- Knoten `90` = UML C1

Diese Werte müssen am eigenen Bus verifiziert werden.

### 6.4 SNVT-Skalierung

Aus `LonMark_SNVT_Master_List_v15.pdf` (Größe, Skalierung, Invalid-Wert):

| SNVT | Größe | Rohwert → Wert | Bereich | Invalid |
| --- | --- | --- | --- | --- |
| `SNVT_temp` | 2 Byte, unsigned | `(raw − 2740) / 10` °C | 0…65535 | – |
| `SNVT_temp_p` | 2 Byte, signed | `raw / 100` °C | −273,17…327,67 | `32767` |
| `SNVT_count` | 2 Byte, unsigned | `raw` | 0…65535 | – |
| `SNVT_rpm` | 2 Byte, unsigned | `raw` | 0…65535 | `65535` |
| `SNVT_time_hour` | 2 Byte, unsigned | `raw` Stunden | 0…65535 | – |
| `SNVT_mass_kilo` | 2 Byte, unsigned | `raw / 10` kg | 0…65535 | – |
| `SNVT_lev_percent` | 2 Byte, signed | `raw × 0,005` % | −32768…32767 | `32767` |
| `SNVT_lev_cont` | 2 Byte, unsigned | `raw × 0,5` % | 0…200 → 0…100 % | – |

**Zwei Stolperfallen:**

1. `SNVT_temp` rechnet laut LONMark mit **−274,0 °C** als Nullpunkt
   (`(raw − 2740) / 10`), nicht mit −273,15 °C. Die MESWiFi-Referenz
   verwendet `raw / 10 − 273,15` und liegt damit ca. 0,85 °C daneben.
   Für die eigene Komponente gilt die LONMark-Definition.
2. `SNVT_lev_cont` ist **2 Byte** breit. MESWiFi liest nur `payload[0]`
   (1 Byte). Das kann bei der konkreten Windhager-Belegung richtig sein,
   muss aber am Mitschnitt geprüft werden.

### 6.5 Interface-Daten (XIF)

Windhager veröffentlicht **keine XIF-Dateien**. Die NV-Definitionen stecken
in der Service-Software, im Gerät selbst (LON-Netzmanagement) oder – bei
MES INFINITY – im RC7030-Webserver. Für die klassische MES-Anlage bleibt
der Weg über Mitschnitte und Display-Abgleich.

Eine konsolidierte NV-Referenz aus öffentlichen Quellen (MESWiFi,
BioWIN-BWE-210-Nachbau, wiesi12/windhager-tools, peter2003) steht in
[`nv_referenz.md`](nv_referenz.md). Sie ersetzt keine XIF, dokumentiert aber
die bekannten NV-Indizes, Namen und SNVT-Typen samt Vertrauensstufe.

**Wichtig:** NV-Indizes sind modell- und firmwareabhängig. Derselbe Index
kann bei PMX 150 und BioWIN BWE 210 unterschiedliche Bedeutung haben
(z. B. `0x1B`, `0x23`, `0x2B`). Immer Index + Quellknoten + SNVT-Typ
gemeinsam prüfen.

XIF-Format (LONMark Referenz Guide):

```
VAR <name> <index> <avgRate> <maxRate> <arraySize>
<snvtIndex> * <elementCount>
```

## 7. Abgrenzung: LON-Bus vs. Anwendungsbus

| Bus | Wo | Pegel | Protokoll | Zweck |
| --- | --- | --- | --- | --- |
| **LON** | X17, Y9–Y11, LON-Stecker | RS-485, differentiell | LonTalk, Manchester | Kessel ↔ Module ↔ InfoWIN |
| **Anwendungsbus** | Y6/Y7 am UML C1 | 9–12 V, Ein-Draht | RS-232-artig, 1 Byte Checksum | Raumbedienteil (FB 5210/FB 5410) |

Das Tasmota-Projekt `aJunk/tasmota-biowin` und die InfoWIN-Bedienteile
nutzen teilweise den Anwendungsbus. Für die ESPHome-Komponente ist
ausschließlich der LON-Bus relevant.

## 8. Konsequenzen für die ESPHome-Komponente

- **Kein `uart:`-Modul.** Der Empfänger muss Flankendauern erfassen und
  Differential Manchester dekodieren.
- **ESP32 mit RMT** ist der richtige Ansatz. Die MESWiFi-Referenz nutzt den
  Legacy-RMT-Treiber (`driver/rmt.h`) und direkte Registerzugriffe.
- Klassischer ESP32 (WROOM/WROVER) ist am einfachsten; ESP32-S3/C3 brauchen
  die neue `driver/rmt_rx.h`-API.
- Empfangsbeschaltung: MAX485/MAX3485, `RO` → GPIO (3,3-V-tauglich),
  `DE`/`RE` → Empfang, `A`/`B` → `Lon A`/`Lon B`, `GND` → `GND`.
- Der Frame-Parser muss NPDU/APDU und NV-Werte dekodieren; CRC16 ist bereits
  in der Komponente implementiert.
- NV-Indizes sind modell- und softwareabhängig. Die Tabelle in
  `components/windhager_biowin2/README.md` ist ein Startpunkt, keine Zusage.

## 9. Offene Punkte

1. **X17-Pinreihenfolge** am eigenen Kessel prüfen (Signalnamen sind klar).
2. **Windhager-spezifisch** bestätigen, dass der Bus mit 39 kbps und
   120 Ω beidseitig betrieben wird (Messung/Busmonitor). Der Kanaltyp
   TP-RS485-39 selbst ist durch LONMark belegt.
3. **NV-Indizes** der eigenen Anlage mit dem Servicemenü abgleichen.
4. **BUL C1**-Handbuch beschaffen (Feuerungsmodul; kein freies PDF gefunden).
5. **Deutsches Original** der klassischen BioWIN-2-Montageanleitung
   beschaffen (bisher nur FR/EN).
6. Klären, ob die Anlage Selector-Broadcasts, NV-Antworten oder beides
   liefert; davon hängt ab, ob passive Sensoren ohne aktive Abfragen Werte
   sehen.

## 10. Quellenmatrix

| Aussage | Primärquelle |
| --- | --- |
| Manchester-Codierung, CRC, Adressierung | `Echelon_LonTalk_Protocol_Specification_v3.0.pdf` |
| TP-RS485-39: 39 kbps, 1200 m, 32 Geräte, 120 Ω beidseitig, 0 m Stichleitung | `LonMark_Layer1-6_Interoperability_Guidelines_v3.4.pdf` |
| SNVT-Größen, Skalierung, Invalid-Werte | `LonMark_SNVT_Master_List_v15.pdf` |
| Netzwerkvariablen, funktionale Profile | `LonMark_Application_Layer_Guidelines_v3.4.pdf` |
| Y9–Y11 LON, Y6/Y7 Anwendungsbus, 1200 m, 0,6 mm² | `091654_UML_C1_IT.pdf` |
| 120 Ω beidseitig, Bus-Topologie, 3-/4-poliges LON-Kabel | `024304_INF_F01_Pufferladung_Brenner_DE.pdf` |
| Lon+ = Lon A, Lon- = Lon B, +12 V nicht verbinden | `024304...`, `024252_UMLplus_MES_PLUS_FR.pdf` |
| X17 = Lon-/Lon+/GND/+12V | `093404_MA_BioWIN2_klassik_FR.pdf` |
| 4-poliges InfoWIN-Kabel = 12 V + LON | `024206_BA_InfoWIN_Touch_DE_2016.pdf` |
| LON-Controller im InfoWIN | `093404...`, `094842_BA_InfoWIN_PLUS_FR.pdf` |
| 38 kbit/s, 78 kHz, RMT-Dekodierung | MESWiFi: <https://github.com/g3gg0/MESWiFi> |
| Domain 0x54, Subnet 1, Knoten 60/90 | Forum-Bericht (anlagenspezifisch) |
