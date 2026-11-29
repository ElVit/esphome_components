# NV-Referenz (Prototyp)

Konsolidierte Netzwerkvariablen aus öffentlichen Quellen. Keine
Handbuchkopien; die Dokumente liegen nur lokal außerhalb des Repos.

**Regel:** NV-Index, Quellknoten und SNVT-Typ immer gemeinsam prüfen.
Derselbe Index kann bei unterschiedlichen Modellen/Firmware-Ständen eine
andere Bedeutung haben.

## SNVT-Typen

| SNVT | Index | Größe | Skalierung | Invalid |
| --- | --- | --- | --- | --- |
| `SNVT_count` | 8 | 2 Byte | `raw` | – |
| `SNVT_lev_cont` | 21 | 2 Byte | `raw × 0,5 %` | – |
| `SNVT_lev_percent` | 81 | 2 Byte | `raw × 0,005 %` | `32767` |
| `SNVT_mass_kilo` | 24 | 2 Byte | `raw / 10` kg | – |
| `SNVT_temp` | 39 | 2 Byte | `(raw − 2740) / 10` °C | – |
| `SNVT_rpm` | 102 | 2 Byte | `raw` | `65535` |
| `SNVT_temp_p` | 105 | 2 Byte | `raw / 100` °C | `32767` |
| `SNVT_time_hour` | 124 | 2 Byte | `raw` h | – |

> `SNVT_temp` rechnet mit −274,0 °C als Nullpunkt, nicht mit −273,15 °C.
> Die MESWiFi-Referenz liegt damit ca. 0,85 °C daneben.

## PMX 150 – NV-Fetch (MESWiFi)

Am PMX 150 verifiziert; Indizes können bei anderen Modellen abweichen.

| Knoten | NV | Bedeutung | SNVT |
| --- | --- | --- | --- |
| 60 | `0x07` | Fehlercode | `SNVT_count` |
| 60 | `0x10` | Zustand/Display | herstellerspezifisch |
| 60 | `0x12` | Drehzahl | `SNVT_rpm` |
| 60 | `0x15` | Fördermenge/h Soll | `SNVT_mass_kilo` |
| 60 | `0x1B` | Fördermenge/h berechnet | `SNVT_mass_kilo` |
| 60 | `0x23` | Leistung Soll | `SNVT_lev_cont` |
| 60 | `0x25` | Leistung Ist | `SNVT_lev_cont` |
| 60 | `0x2A` | Betriebsstunden | `SNVT_time_hour` |
| 60 | `0x2B` | Anheizzähler | `SNVT_count` |
| 60 | `0x2F` | Brennkammertemperatur | `SNVT_temp` |
| 60 | `0x30` | Schaltfeldtemperatur | `SNVT_temp_p` |
| 60 | `0x31` | Abgastemperatur | `SNVT_temp` |
| 60 | `0x32` | Kesselsolltemperatur | `SNVT_temp_p` |
| 10 | `0x1B` | Speichertemperatur | `SNVT_temp_p` |
| 10 | `0x1C` | Speichertemperatur Soll | `SNVT_temp_p` |
| 10 | `0x1D` | Warmwasserpumpe | `SNVT_lev_cont` |
| 10 | `0x1E` | Warmwasser-Ladeventil | `SNVT_lev_cont` |
| 10 | `0x24` | Fußbodenheizung-Pumpe | `SNVT_lev_cont` |
| 10 | `0x25` | Fußbodenheizung-Mischer | `SNVT_lev_percent` |
| 11 | `0x24` | Heizkörper-Pumpe | `SNVT_lev_cont` |
| 11 | `0x25` | Heizkörper-Mischer | `SNVT_lev_percent` |

## PMX 150 – Selector-Broadcasts

| Selector | Bedeutung | SNVT |
| --- | --- | --- |
| `0x000` | Außentemperatur | `SNVT_temp_p` |
| `0x010` | Vorlauf Soll Heizkörper | `SNVT_temp_p` |
| `0x012` | Vorlauf Soll Warmwasser | `SNVT_temp_p` |
| `0x01B` | Speichertemperatur | `SNVT_temp_p` |
| `0x072` | Warmwasser Soll | `SNVT_temp_p` |
| `0x101` | Fehlercode | `SNVT_count` |
| `0x110` | Kesseltemperatur | `SNVT_temp_p` |

## BioWIN BWE 210 (Forum, anlagenspezifisch)

| NV | Bedeutung | SNVT (vermutet) |
| --- | --- | --- |
| `0x05` | Fehlercode (`32767` = kein Fehler) | `SNVT_count` |
| `0x0F` | Gebläse Ist | `SNVT_lev_cont` |
| `0x10` | Gebläse Soll | `SNVT_lev_cont` |
| `0x12` | Fördermenge kg/h | `SNVT_mass_kilo` |
| `0x13` | Pelletverbrauch gesamt (10 kg) | `SNVT_mass_kilo` |
| `0x17` | Leistung (0,5 %) | `SNVT_lev_cont` |
| `0x1B` | Betriebsstunden | `SNVT_time_hour` |
| `0x1C` | Anheizvorgänge | `SNVT_count` |
| `0x1E` | Brennraumtemperatur | `SNVT_temp` |
| `0x23` | Kesseltemperatur | `SNVT_temp` |
| `0x2B` | Abgastemperatur | `SNVT_temp` |
| `0x33` | Stunden bis Reinigung | `SNVT_time_hour` |
| `0x35` | Kesselstatus | `SNVT_count` |

Kesselstatus: `02xx` Bereitschaft, `0320` Start, `0340` Zündung,
`0350` Flamme stabilisieren, `04xx` Leistungsbetrieb, `05xx` Ausbrand.

## BioWIN 2 Touch – NV-Namen (wiesi12/windhager-tools)

Namen verifiziert, Indizes nicht dokumentiert. SNVT-Typen aus dem
Namensschema abgeleitet.

| Name | Bedeutung | SNVT (vermutet) |
| --- | --- | --- |
| `PMX_eeBetrStd` | Brenner Betriebsstunden | `SNVT_time_hour` |
| `PMX_eeNbrAnhz` | Anheizvorgänge | `SNVT_count` |
| `PMX_Status` / `PMX_state` | Brennerstatus | `SNVT_state`/hex |
| `PMX_nviLstg` / `PMX_nvoLstg` | Leistung Soll/Ist | `SNVT_lev_cont` |
| `PMX_avgTb_Tk` | Kesseltemperatur Mittelwert | `SNVT_temp_p` |
| `FS_nviMfoerder` / `FS_nviMsoll` | Pellet Fördermenge/Soll | `SNVT_mass_kilo` |
| `FS_ioMsum` | Pellet Fördermenge Summe | `SNVT_count` |
| `GB_nviNsoll` / `GB_nvoNist` | Gebläse Drehzahl Soll/Ist | `SNVT_rpm` |
| `RG_nvoTemp` | Rauchgastemperatur | `SNVT_temp` |
| `TK_nvoTemp` / `TK_nviSetP` | Kesseltemperatur/Soll | `SNVT_temp_p` |
| `FWN_nviRunTm2Cln` | Laufzeit bis Reinigung | `SNVT_time_hour` |
| `FA_nvoError` | Fehlercode | `SNVT_count` |
| `M_nvoPump` / `M_nvoValve` | Pumpe/Mischer | `SNVT_lev_cont`/`lev_percent` |

## Index-Konflikte

| Index | PMX 150 | BioWIN BWE 210 |
| --- | --- | --- |
| `0x10` | Zustand/Display | Gebläse Soll |
| `0x12` | Drehzahl | Fördermenge kg/h |
| `0x1B` | Fördermenge berechnet | Betriebsstunden |
| `0x23` | Leistung Soll | Kesseltemperatur |
| `0x2B` | Anheizzähler | Abgastemperatur |

## Quellen (ohne Handbuchkopien)

- MESWiFi (`g3gg0/MESWiFi`, `src/LON.ino`)
- heizungsforum.de, BioWIN-BWE-210-Nachbau
- wiesi12/windhager-tools (`nv_names.py`, `lib/nv_groups.py`)
- mikrocontroller.net, Thread 353671 (peter2003)
