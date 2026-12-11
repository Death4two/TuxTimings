# AMD SMU PM Table — consolidated layout map

Generated view of the runtime registry in `Linux/src/pm_layouts.c`. That file
is the single source of truth for the decoder; this document mirrors it with
source citations and the full conflict record. The detailed registry below is derived from the runtime field declarations, including macro expansion.

## Methodology

- PM Table = contiguous float32-LE telemetry buffer DMA'd by the SMU into
  DRAM; fetched read-only via the `ryzen_smu` driver
  (`/sys/kernel/ryzen_smu_drv/pm_table{,_version}`). No SMU writes anywhere.
- **Normalization**: every index below is a float index;
  `byte_offset = float_index * 4`. The two are never mixed.
- Layout selection is EXACT version match; there is no family/size fallback.
  Unknown versions → all telemetry reported unavailable, raw dump preserved.
- Sources were cross-checked against each other; disagreements are recorded
  in the conflict registry below, never silently resolved. Controlled exact-version hardware evidence takes priority. Shared ancestry is not independent confirmation.

## Sources

| Key | Repository / commit | License | Used for |
|---|---|---|---|
| ZS | ZenStates-Core `869b7e8257` `Hardware/PowerTable.cs` | GPL-3.0 | per-version sizes, clock/rail/SVI3 byte offsets |
| GN | gnr-smu `def79d66d5` `gnr_smu/profiles.py`, `docs/` | MIT | live-validated Granite Ridge (0x6201xx/0x6202xx) + Vermeer 0x380905, confidence semantics, fused-slot methodology |
| ZM | ZenMaster wiki “PM Table and Telemetry” | (docs) | per-arch per-core base offsets, size matrix, fused-core thresholds |
| LHM | LibreHardwareMonitor `9e2d677cef` `RyzenSMU.cs`, `Cpu/Amd17Cpu.cs` | MPL-2.0 | Raven/Matisse/Vermeer sensor indexes; 0x621202 per-core bases |
| RA | RyzenAdj `44438e1ba2` | LGPL-3.0 | cross-checks (Strix clocks, Van Gogh size) |
| TX | TuxTimings author map (`docs/PM_TABLE_INDICES.md`, git history) | GPL-3.0 | legacy zone-0 fields; live 9950X-verified Granite rows |
| LV | live DEBUG dumps on this machine (9950X, PM `0x00620205`) | — | confirmation of TX rows 2/3/8/9/10/63/71/75/79/259/261/269/271/301/317/333/349 |

## Confidence levels

- **confirmed** — live-validated on real hardware and/or cross-corroborated
  by an independent source with coherent behaviour. Shown in the GUI.
- **documented** — published for exactly this table version by a reference
  implementation, not independently re-validated. Shown in the GUI.
- **CANDIDATE** — plausible only; selected legacy fields may be displayed separately with an asterisk.
- **CONFLICTED** — unresolved source disagreement; diagnostic only.
- **REJECTED** — disproved mapping; diagnostic evidence only.

## GUI-visible vs debug-only rules

Only CONFIRMED and SOURCE_DOCUMENTED are trusted. CONFLICTED and REJECTED are excluded from both trusted and unverified GUI paths. TX-only legacy mappings without separate evidence are candidates. Confirmed and documented values take priority. Selected legacy scalar
readings (PPT, VID, VSOC, VDDP, UCLK, MCLK, Vcore, VDDG and IOD temperature) can be
displayed with an explicit unverified label when normal values are absent.
The separate `pm_table_read_unverified()` output is never used for derived
telemetry or hardware decisions. Legacy Vermeer and dual-CCD Matisse voltage/temperature blocks
are shown as raw slots, not Linux core IDs, preserving the original lane
ranges (Vermeer 16/16/6, Matisse 16). Other uncertain fields remain excluded from normal telemetry.
Unknown PM table versions are identified in the GUI; OS cpufreq remains
available as a core-clock fallback.

## Nominal size disagreements

ZenStates-Core sizes are retained as nominal metadata; RyzenAdj reports the following alternatives. The decoder uses the actual received word count for bounds checks and never requires the nominal size to match.

| Version | RyzenAdj bytes (hex) |
|---|---|
| 0x1E0001 | 0x568 |
| 0x1E0003 | 0x578 |
| 0x370000 | 0x794 |
| 0x370001 | 0x884 |
| 0x370002 | 0x88C |
| 0x370003 | 0x8AC |
| 0x370004 | 0x8AC |
| 0x5D0009 | 0xD54 |
| 0x5D000B | 0xD54 |

Van Gogh has four physical cores; the published family-level array bases are candidates until verified on the exact table. Do not extrapolate two-lane mappings.

## Supported layouts (85 versions)

| PM version | Size (B) | Layout | Family | Slots / cores |
|---|---:|---|---|---|
| `0x001E0001` | 1392 | Raven Ridge APU (earliest) | Raven/Picasso | 4/4 |
| `0x001E0002` | 1408 | Raven Ridge APU (early) | Raven/Picasso | 4/4 |
| `0x001E0003` | 1544 | Picasso APU (3200G/3400G) | Raven/Picasso | 4/4 |
| `0x001E0004` | 1544 | Raven Ridge (2200G-2700U) | Raven/Picasso | 4/4 |
| `0x001E0005` | 1544 | Picasso APU refresh | Raven/Picasso | 4/4 |
| `0x001E000A` | 1544 | Picasso Embedded APU | Raven/Picasso | 4/4 |
| `0x001E0101` | 1544 | Picasso revision | Raven/Picasso | 4/4 |
| `0x00240003` | 6316 | Castle Peak / Matisse multi-CCD | Matisse | 8/16 |
| `0x00240503` | 3452 | Castle Peak / Matisse | Matisse | 8/16 |
| `0x00240603` | 2736 | Castle Peak / Matisse | Matisse | 8/16 |
| `0x00240703` | 2020 | Castle Peak / Matisse | Matisse | 8/16 |
| `0x00240802` | 2016 | Matisse 02-rev | Matisse | 8/16 |
| `0x00240803` | 2020 | Matisse Dual-CCD (3900X/3950X) | Matisse | 8/16 |
| `0x00240902` | 1300 | Matisse single-CCD 02-rev | Matisse | 8/8 |
| `0x00240903` | 1304 | Matisse Single-CCD (3600/3700X/3800X) | Matisse | 8/8 |
| `0x002D0008` | 6832 | Milan / Chagall multi-CCD | Milan | 8/16 |
| `0x002D0803` | 2196 | Milan / Chagall | Milan | 8/16 |
| `0x002D0903` | 2020 | Milan / Chagall single-CCD | Milan | 8/8 |
| `0x00370000` | 2180 | Renoir 00-rev | Renoir | 8/8 |
| `0x00370001` | 2188 | Renoir 01-rev | Renoir | 8/8 |
| `0x00370002` | 2220 | Renoir 02-rev | Renoir | 8/8 |
| `0x00370003` | 2248 | Renoir / Lucienne | Renoir | 8/8 |
| `0x00370004` | 2248 | Renoir 04-rev | Renoir | 8/8 |
| `0x00370005` | 2248 | Renoir v2 APU | Renoir | 8/8 |
| `0x00380005` | 7088 | Chagall / Vermeer multi-CCD | Vermeer | 8/16 |
| `0x00380505` | 3888 | Vermeer / Chagall | Vermeer | 8/16 |
| `0x00380605` | 3088 | Vermeer / Chagall | Vermeer | 8/16 |
| `0x00380705` | 2288 | Vermeer / Chagall | Vermeer | 8/16 |
| `0x00380804` | 2212 | Vermeer Dual-CCD (older BIOS) | Vermeer | 8/16 |
| `0x00380805` | 2288 | Vermeer Dual-CCD (newer BIOS) | Vermeer | 8/16 |
| `0x00380904` | 1444 | Vermeer Single-CCD (older BIOS) | Vermeer | 8/8 |
| `0x00380905` | 1488 | Vermeer Single-CCD (newer BIOS) | Vermeer | 8/8 |
| `0x003F0000` | 1964 | Van Gogh (Steam Deck) | Van Gogh | 4/4 |
| `0x00400001` | 2320 | Cezanne 01-rev | Cezanne | 8/8 |
| `0x00400002` | 2344 | Cezanne 02-rev | Cezanne | 8/8 |
| `0x00400003` | 2380 | Cezanne 03-rev | Cezanne | 8/8 |
| `0x00400004` | 2372 | Cezanne 04-rev | Cezanne | 8/8 |
| `0x00400005` | 2372 | Cezanne / Barcelo | Cezanne | 8/8 |
| `0x00450004` | 2724 | Rembrandt | Rembrandt | 8/8 |
| `0x00450005` | 2736 | Rembrandt 05-rev | Rembrandt | 8/8 |
| `0x004C0001` | 2840 | Phoenix 01 (ZS: placeholder, unverified) | Hawk/Phoenix | 8/8 |
| `0x004C0003` | 2840 | Phoenix Point | Hawk/Phoenix | 8/8 |
| `0x004C0004` | 2844 | Phoenix Point | Hawk/Phoenix | 8/8 |
| `0x004C0005` | 2808 | Phoenix Point | Hawk/Phoenix | 8/8 |
| `0x004C0006` | 2812 | Phoenix Point | Hawk/Phoenix | 8/8 |
| `0x004C0007` | 2816 | Phoenix Point | Hawk/Phoenix | 8/8 |
| `0x004C0008` | 2800 | Phoenix Point desktop | Hawk/Phoenix | 8/8 |
| `0x004C0009` | 2816 | Hawk Point (Phoenix2 desktop) | Hawk/Phoenix | 8/8 |
| `0x00540000` | 2088 | Raphael Dual-CCD (ES/early) | Raphael | 16/16 |
| `0x00540001` | 2092 | Raphael Dual-CCD | Raphael | 16/16 |
| `0x00540002` | 2172 | Raphael Dual-CCD | Raphael | 16/16 |
| `0x00540003` | 2204 | Raphael Dual-CCD | Raphael | 16/16 |
| `0x00540004` | 2236 | Raphael Dual-CCD | Raphael | 16/16 |
| `0x00540005` | 2248 | Raphael Dual-CCD | Raphael | 16/16 |
| `0x00540100` | 1560 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540101` | 1564 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540102` | 1644 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540103` | 1676 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540104` | 1704 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540105` | 1716 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540108` | 1724 | Raphael Single-CCD / Dragon Range | Raphael | 8/8 |
| `0x00540208` | 2256 | Raphael Dual-CCD rev | Raphael | 16/16 |
| `0x005C0002` | 7740 | Storm Peak 12-CCD | Storm Peak | 8/16 |
| `0x005C0003` | 7752 | Storm Peak 12-CCD | Storm Peak | 8/16 |
| `0x005C0102` | 6676 | Storm Peak 8-CCD | Storm Peak | 8/16 |
| `0x005C0103` | 6688 | Storm Peak 8-CCD | Storm Peak | 8/16 |
| `0x005C0202` | 5612 | Storm Peak 6-CCD | Storm Peak | 8/16 |
| `0x005C0203` | 5624 | Storm Peak 6-CCD | Storm Peak | 8/16 |
| `0x005C0302` | 3484 | Storm Peak 4-CCD | Storm Peak | 8/16 |
| `0x005C0303` | 3496 | Storm Peak 4-CCD | Storm Peak | 8/16 |
| `0x005C0402` | 2420 | Storm Peak 2-CCD | Storm Peak | 8/16 |
| `0x005C0403` | 2432 | Storm Peak 2-CCD | Storm Peak | 8/16 |
| `0x005D0008` | 3412 | Strix Point 12C | Strix Point | 12/12 |
| `0x005D0009` | 3416 | Strix Point 12C rev | Strix Point | 12/12 |
| `0x005D000A` | 3424 | Strix Point rev A | Strix Point | 12/12 |
| `0x005D000B` | 3424 | Strix Point rev B | Strix Point | 12/12 |
| `0x00620105` | 1828 | Granite Ridge Single-CCD (X3D) | Granite Ridge | 8/8 |
| `0x00620205` | 2452 | Granite Ridge Dual-CCD | Granite Ridge | 16/16 |
| `0x00621102` | 1828 | Granite Ridge Single-CCD (rev) | Granite Ridge | 8/8 |
| `0x00621202` | 2452 | Granite Ridge Dual-CCD (X3D rev) | Granite Ridge | 16/16 |
| `0x00650004` | 2932 | Krackan Point | Krackan Point | 8/8 |
| `0x00650005` | 2936 | Krackan Point | Krackan Point | 8/8 |
| `0x00650006` | 2944 | Krackan Point | Krackan Point | 8/8 |
| `0x00650007` | 2944 | Krackan Point | Krackan Point | 8/8 |
| `0x00650008` | 2944 | Krackan Point (SMU 101.72) | Krackan Point | 8/8 |

## Conflict registry (explicit — nothing silently chosen)

1. **Granite zone-0 pair semantics** — GN documents `(LIMIT, VALUE)` pairs at
   2/3 (PPT), 8/9 (TDC), 10/11 (thermal), 63/64 (EDC), corrected
   2026-07-30; older lore mislabeled 8/10. Adopted (live 9950X values agree).
2. **Index 64 “EDC current”** — confirmed by behavioural validation on
   9950X (0x620205): 16–22 A video, 35–45 A single-core, 180 A all-core.
   Independent instrument comparison remains outstanding.
3. **Index 11** — GN 9800X3D/9950X3D: Tctl (k10temp-matched, confirmed for
   0x6201xx/0x6202xx). TX author: “IOD hotspot” everywhere. LHM 0x1E0004:
   “EDC”. Vermeer fixture reads 1.09 at index 11 (a voltage, not °C).
   → Tctl confirmed on Granite and Raphael 0x540104; other legacy IOD mappings remain conflicted.
4. **Socket power** — TX used index 220 on Granite (321 W at idle — the
   plausibility failure that motivated this audit). GN: 26 on 0x620205
   (≈PPT current at idle), 20 on 0x620105, 1 on 0x380905 (RAPL-corroborated).
   220 dropped; GN indices used. On Vermeer both 1 and 29 track the same
   value in fixtures.
5. **VSOC** — exact-version ZS measured-rail offsets replace unsupported TX guesses on Raphael (52), Vermeer/Matisse (45), Cezanne (103), Renoir (102), Phoenix 0008 (110) and 0009 (111). Granite 620205/620105 retain separately identified field 83; SVI3 measured voltage remains a separate metric.
6. **VDDP** — exact ZS offsets Matisse 125, Renoir 370003/004 529 and 370005 539, Raphael 268, Phoenix 0008 474 and 0009 477. 620105 index 269 is REJECTED as VDDP based on GN evidence; 620205 retains the validated mapping.
7. **Clock order** — ZS exact definitions: Matisse 240503/603/703 and 240803/903 UCLK 50, MCLK 51; Raphael 74/78. Storm Peak 101/106/111 or 103/108/113. Synthetic unequal clocks validate decoding; physical 2:1 validation remains outstanding.
8. **Block at 349 on 0x620205/0x621202** — 0x620205 confirmed on 9950X: pinned loads on both CCDs agree with APERF/MPERF within 1–5 MHz; idle semantics remain unresolved. Block 365 agrees with effective frequency under rapid duty cycling (2353 vs 2347 MHz at 40.98% busy); measurement window remains unknown. 0x621202 is documented by LHM; physical validation remains outstanding.

9. **0x620105 residency lanes** — GN exact 9800X3D load sweep supports C0=341 and complement=349 (documented CC1). The 357 block is provisional CC6, not shown in normal telemetry: C0+CC1 already reaches 100%. Independent availability counts prevent missing CC6 from appearing as 0%. ZM alternative is not corroborated by the load data. Source: [GN PM table research](https://github.com/Kyworn/gnr-smu/blob/def79d66d5/docs/architectures/granite_ridge/9800X3D_PM_TABLE_0x620105.md).
10. **Vermeer dual-CCD per-core volt/temp** — TX 185/201 (0x380804), 188/204
    (0x380805), 177/183 (0x380904) vs ZS `CoresPower` per revision (147/172/169)
    + ZM block order (volt=+8, temp=+16). Raw legacy slots remain CANDIDATE, not Linux core identities. Only
    0x380905 has a live-validated map (GN, 15-snapshot 5600X dataset).
11. **Matisse dual-CCD per-core** — TX 163/179 = ZM's TEMP base +0/+16;
    second-CCD block placement unpublished; raw legacy slots remain CANDIDATE.
12. **Table sizes** — 0x1E0001: ZS 0x570 vs ZM 0x568; 0x370000-02: ZS rows
    shifted one revision vs ZM; 0x2D0903: ZS 0x7E4 vs ZM 0x594. ZS sizes used
    (they are what the reference decoder requests), conflicts recorded here.
13. **Picasso per-core (ZM)** — ZM temp base 0x624 exceeds 0x1E tables
    (0x608); treated as a ZM typo — Renoir-style per-core temp unmapped there,
    LHM's 108..111 used for 0x1E0004 instead.
14. **VID** — TX 275 (Zen4/5 “aggregate VID”) vs ZS SVI3 VDD VID 46/48.
    Different names/offsets; SVI3 mapped as its own metric; legacy 275 remains CANDIDATE only.

## Unsupported (deliberately)

- **Zen 1/2 desktop (Summit/Pinnacle Ridge)** — no layout published for their
  exact versions; ZS master only offers *pseudo-version* generic fallbacks
  (0x100/0x101), which the no-fallback rule rejects. Raven/Picasso APUs (0x1E)
  are supported as published.
- **Strix Halo (0x640xxx)** — ZS lists versions+sizes but every offset is -1.
- **FireFlight (0x260001)** — ZS offsets (float index 4/10/11/12) implausible;
  excluded rather than mapped as garbage.
- **Threadripper server variants (Rome/Milan/Genoa/Turin/…), Storm Peak
  per-core** — versions known, but per-core geometry is not published;
  clocks/rails/SVI3 decoded only where ZS gives them.
- **STAPM / skin-temp limits, GFX on Renoir+, explicit throttle flags,
  boost-limit globals** — no published offsets in any listed source for the
  relevant tables; metric ids exist, no layout references them (unavailable,
  never guessed).
- For 0x380905, infer active slots from consistent power, voltage and clock
  blocks and require the physical core count to match. The real 5600X fixture
  and synthetic eight-core topology are covered; other SKUs need real dumps.

## Pre-PR compatibility regression matrix

The baseline is upstream `ffd12bf` (`Linux/src/pm_table.c`): all 15
explicit versions are exercised by fixed synthetic scalar and core-lane
tests. Corrected indices and display-only fallbacks are tested separately.
The original unknown-version Granite fallback is intentionally not restored.
The old Raphael socket-power index 29 remains unavailable without evidence.
Index 11 on 0x540004 is documented as package temperature by LHM; the old IOD mapping is REJECTED.
Synthetic tests establish decoder behavior, not sensor identity.
Unverified lanes cannot influence trusted core topology; zero power or clock
alone does not imply a fused slot outside the strict 0x380905 layout.

## Remaining unresolved mappings (audit disposition)

- Vermeer 380905: PPT at 1 and IOD at 11 are rejected for this exact revision. Earlier versions retain diagnostic conflicts; do not extrapolate the 5600X results to other revisions.
- Matisse 240903: ZM publishes clock base 187 for the single-CCD family. Lack of a legacy mapping is not conflicting evidence. Documented only.
- Matisse 240803: second-CCD block geometry remains unresolved. Candidate raw slots are not numbered physical cores. Trusted core decoding refuses incomplete geometry.
- Matisse IOD 11 and Raven 1E0004 VCORE 61 remain diagnostic conflicts: no exact independent sensor evidence. Do not select an arbitrary winner.
- GN 620105 CC6 remains candidate, and Raphael rail/clock ambiguities remain documented in their respective sections.

## Required real-hardware validation (promote documented → confirmed)

1. 0x620105 residency lane order (conflict #9) — pin-a-core load dataset.
2. 0x620205 index 64 = EDC current (independent instrument comparison).
3. Vermeer 380804/380805 per-core volt/temp (conflict #10) — 5950X dataset.
4. Matisse dual-CCD per-core (conflict #11) — 3950X dataset.
5. Any 12-core (9900X/7900X/5900X) fused-slot pattern: confirm the
   present-slot-by-consensus heuristic keeps slots aligned with Linux cores.
6. Raphael vsoc/vddp family conflicts (#5/#6) — 7950X dataset with AOD and
   k10temp cross-reference.
7. Strix/Krackan/Rembrandt/Van Gogh — any owner with an `SMU Info` + PM raw
   dump (debug button) to corroborate ZS/ZM bases.

## Layout detail

### `0x001E0001` — Raven Ridge APU (earliest)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 280 | 0x460 | 1 | documented | SRC_ZS " (0x460)" |
| UCLK | 281 | 0x464 | 1 | documented | SRC_ZS " (0x464)" |
| MCLK | 282 | 0x468 | 1 | documented | SRC_ZS " (0x468)" |
| VDDCR_SOC | 67 | 0x10C | 1 | documented | SRC_ZS " (0x10C)" |
| CLDO_VDDP | 62 | 0x0F8 | 1 | documented | SRC_ZS " (0xF8)" |

### `0x001E0002` — Raven Ridge APU (early)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 285 | 0x474 | 1 | documented | SRC_ZS " (0x474)" |
| UCLK | 286 | 0x478 | 1 | documented | SRC_ZS " (0x478)" |
| MCLK | 287 | 0x47C | 1 | documented | SRC_ZS " (0x47C)" |
| VDDCR_SOC | 67 | 0x10C | 1 | documented | SRC_ZS " (0x10C)" |
| CLDO_VDDP | 62 | 0x0F8 | 1 | documented | SRC_ZS " (0xF8)" |

### `0x001E0003` — Picasso APU (3200G/3400G)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 166 | 0x298 | 1 | documented | SRC_ZS " (0x298)" |
| UCLK | 167 | 0x29C | 1 | documented | SRC_ZS " (0x29C)" |
| MCLK | 168 | 0x2A0 | 1 | documented | SRC_ZS " (0x2A0)" |
| VDDCR_SOC | 65 | 0x104 | 1 | documented | SRC_ZS " (0x104)" |
| CLDO_VDDP | 60 | 0x0F0 | 1 | documented | SRC_ZS " (0xF0)" |

### `0x001E0004` — Raven Ridge (2200G-2700U)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 11 | 0x02C | 1 | REJECTED | SRC_TX, "LHM names 11 'EDC' current on 0x1E0004" |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 57 | 0x0E4 | 1 | CANDIDATE | SRC_TX |
| CLDO_VDDP | 60 | 0x0F0 | 1 | documented | SRC_ZS " (0xF0); " SRC_TX |
| VCORE | 61 | 0x0F4 | 1 | CONFLICTED | SRC_TX, "same index doubles as IOD temp in the author map" |
| VDDCR_SOC | 65 | 0x104 | 1 | documented | SRC_ZS " (0x104); " SRC_TX |
| Core Power | 96 | 0x180 | 4 | documented | SRC_ZM " (0x180)" |
| Core Voltage | 104 | 0x1A0 | 4 | documented | SRC_TX "; " SRC_ZM " (0x1A0)" |
| Core Temp | 108 | 0x1B0 | 4 | documented | SRC_TX "; " SRC_LH |
| GFX Voltage | 150 | 0x258 | 1 | documented | SRC_LH |
| GFX Temp | 151 | 0x25C | 1 | documented | SRC_LH |
| GFX Clock | 154 | 0x268 | 1 | documented | SRC_LH |
| FCLK | 166 | 0x298 | 1 | documented | SRC_ZS " (0x298); " SRC_LH "; " SRC_TX |
| UCLK | 167 | 0x29C | 1 | documented | SRC_ZS " (0x29C); " SRC_TX |
| MCLK | 168 | 0x2A0 | 1 | documented | SRC_ZS " (0x2A0); " SRC_TX |

### `0x001E0005` — Picasso APU refresh

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 166 | 0x298 | 1 | documented | SRC_ZS " (0x298)" |
| UCLK | 167 | 0x29C | 1 | documented | SRC_ZS " (0x29C)" |
| MCLK | 168 | 0x2A0 | 1 | documented | SRC_ZS " (0x2A0)" |
| VDDCR_SOC | 65 | 0x104 | 1 | documented | SRC_ZS " (0x104)" |
| CLDO_VDDP | 60 | 0x0F0 | 1 | documented | SRC_ZS " (0xF0)" |

### `0x001E000A` — Picasso Embedded APU

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 166 | 0x298 | 1 | documented | SRC_ZS " (0x298)" |
| UCLK | 167 | 0x29C | 1 | documented | SRC_ZS " (0x29C)" |
| MCLK | 168 | 0x2A0 | 1 | documented | SRC_ZS " (0x2A0)" |
| VDDCR_SOC | 65 | 0x104 | 1 | documented | SRC_ZS " (0x104)" |
| CLDO_VDDP | 60 | 0x0F0 | 1 | documented | SRC_ZS " (0xF0)" |

### `0x001E0101` — Picasso revision

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 166 | 0x298 | 1 | documented | SRC_ZS " (0x298)" |
| UCLK | 167 | 0x29C | 1 | documented | SRC_ZS " (0x29C)" |
| MCLK | 168 | 0x2A0 | 1 | documented | SRC_ZS " (0x2A0)" |
| VDDCR_SOC | 65 | 0x104 | 1 | documented | SRC_ZS " (0x104)" |
| CLDO_VDDP | 60 | 0x0F0 | 1 | documented | SRC_ZS " (0xF0)" |

### `0x00240003` — Castle Peak / Matisse multi-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| UCLK | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8)" |
| MCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| VDDCR_SOC | 41 | 0x0A4 | 1 | documented | SRC_ZS " (0xA4)" |
| CLDO_VDDP | 121 | 0x1E4 | 1 | documented | SRC_ZS " (0x1E4)" |
| CLDO_VDDG_IOD | 122 | 0x1E8 | 1 | documented | SRC_ZS " (0x1E8)" |

### `0x00240503` — Castle Peak / Matisse

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 125 | 0x1F4 | 1 | documented | SRC_ZS " (0x1F4)" |
| CLDO_VDDG_IOD | 126 | 0x1F8 | 1 | documented | SRC_ZS " (0x1F8)" |
| Core Power | 147 | 0x24C | 8 | documented | SRC_ZS " (0x24C); " SRC_ZM " (0x24C)" |
| Core Voltage | 155 | 0x26C | 8 | documented | SRC_ZM " (0x26C)" |
| Core Temp | 163 | 0x28C | 8 | documented | SRC_ZM " (0x28C)" |
| Core Clock | 187 | 0x2EC | 8 | documented | SRC_ZM " (0x2EC)" |

### `0x00240603` — Castle Peak / Matisse

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 125 | 0x1F4 | 1 | documented | SRC_ZS " (0x1F4)" |
| CLDO_VDDG_IOD | 126 | 0x1F8 | 1 | documented | SRC_ZS " (0x1F8)" |
| Core Power | 147 | 0x24C | 8 | documented | SRC_ZS " (0x24C); " SRC_ZM " (0x24C)" |
| Core Voltage | 155 | 0x26C | 8 | documented | SRC_ZM " (0x26C)" |
| Core Temp | 163 | 0x28C | 8 | documented | SRC_ZM " (0x28C)" |
| Core Clock | 187 | 0x2EC | 8 | documented | SRC_ZM " (0x2EC)" |

### `0x00240703` — Castle Peak / Matisse

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 125 | 0x1F4 | 1 | documented | SRC_ZS " (0x1F4)" |
| CLDO_VDDG_IOD | 126 | 0x1F8 | 1 | documented | SRC_ZS " (0x1F8)" |
| Core Power | 147 | 0x24C | 8 | documented | SRC_ZS " (0x24C); " SRC_ZM " (0x24C)" |
| Core Voltage | 155 | 0x26C | 8 | documented | SRC_ZM " (0x26C)" |
| Core Temp | 163 | 0x28C | 8 | documented | SRC_ZM " (0x28C)" |
| Core Clock | 187 | 0x2EC | 8 | documented | SRC_ZM " (0x2EC)" |

### `0x00240802` — Matisse 02-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| UCLK | 49 | 0x0C4 | 1 | documented | SRC_ZS " (0xC4)" |
| MCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| VDDCR_SOC | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| CLDO_VDDP | 124 | 0x1F0 | 1 | documented | SRC_ZS " (0x1F0)" |
| CLDO_VDDG_IOD | 125 | 0x1F4 | 1 | documented | SRC_ZS " (0x1F4)" |

### `0x00240803` — Matisse Dual-CCD (3900X/3950X)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| Core Voltage | 163 | 0x28C | 16 | CANDIDATE | SRC_TX, "original dual-CCD voltage slots; identity unresolved" |
| Core Temp | 179 | 0x2CC | 16 | CANDIDATE | SRC_TX, "original dual-CCD temperature slots; identity unresolved" |
| IOD Hotspot? | 11 | 0x02C | 1 | CONFLICTED | SRC_TX,  "zone-0 pair pattern (GN): 10/11 = thm/tctl" |
| PPT Current | 1 | 0x004 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS "; " SRC_LH |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS "; " SRC_LH |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 125 | 0x1F4 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 126 | 0x1F8 | 1 | documented | SRC_ZS " (0x1F8); " SRC_TX |
| VCORE | 40 | 0x0A0 | 1 | CANDIDATE | SRC_TX, NULL |
| Core Power | 147 | 0x24C | 8 | documented | SRC_ZS " (0x24C); " SRC_ZM " (0x24C)" |
| Core Voltage | 155 | 0x26C | 8 | CONFLICTED | SRC_ZM " (0x26C)", "author used 163/179 for voltage/temp on dual-CCD Matisse — that is " "ZM's TEMP base; second-CCD block placement unpublished" |
| Core Temp | 163 | 0x28C | 8 | CONFLICTED | SRC_ZM " (0x28C)", "see CORE_VOLTAGE conflict" |

### `0x00240902` — Matisse single-CCD 02-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| UCLK | 49 | 0x0C4 | 1 | documented | SRC_ZS " (0xC4)" |
| MCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| VDDCR_SOC | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| CLDO_VDDP | 124 | 0x1F0 | 1 | documented | SRC_ZS " (0x1F0)" |
| CLDO_VDDG_IOD | 125 | 0x1F4 | 1 | documented | SRC_ZS " (0x1F4)" |

### `0x00240903` — Matisse Single-CCD (3600/3700X/3800X)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 11 | 0x02C | 1 | CONFLICTED | SRC_TX,  "zone-0 pair pattern (GN): 10/11 = thm/tctl" |
| PPT Current | 1 | 0x004 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS "; " SRC_LH |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS "; " SRC_LH |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 125 | 0x1F4 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 126 | 0x1F8 | 1 | documented | SRC_ZS " (0x1F8); " SRC_TX |
| VCORE | 39 | 0x09C | 1 | CANDIDATE | SRC_TX, NULL |
| Core Power | 147 | 0x24C | 8 | documented | SRC_ZS " (0x24C); " SRC_ZM " (0x24C)" |
| Core Voltage | 155 | 0x26C | 8 | documented | SRC_ZM " (0x26C)" |
| Core Temp | 163 | 0x28C | 8 | documented | SRC_ZM " (0x28C)" |
| Core Clock | 187 | 0x2EC | 8 | documented | ZM single-CCD family layout; physical validation outstanding |

### `0x002D0008` — Milan / Chagall multi-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| UCLK | 49 | 0x0C4 | 1 | documented | SRC_ZS " (0xC4)" |
| MCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| VDDCR_SOC | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| CLDO_VDDP | 136 | 0x220 | 1 | documented | SRC_ZS " (0x220)" |
| CLDO_VDDG_IOD | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |

### `0x002D0803` — Milan / Chagall

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| UCLK | 49 | 0x0C4 | 1 | documented | SRC_ZS " (0xC4)" |
| MCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| VDDCR_SOC | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| CLDO_VDDP | 136 | 0x220 | 1 | documented | SRC_ZS " (0x220)" |
| CLDO_VDDG_IOD | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |

### `0x002D0903` — Milan / Chagall single-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC)" |
| UCLK | 49 | 0x0C4 | 1 | documented | SRC_ZS " (0xC4)" |
| MCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| VDDCR_SOC | 44 | 0x0B0 | 1 | documented | SRC_ZS " (0xB0)" |
| CLDO_VDDP | 136 | 0x220 | 1 | documented | SRC_ZS " (0x220)" |
| CLDO_VDDG_IOD | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |

### `0x00370000` — Renoir 00-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 301 | 0x4B4 | 1 | documented | SRC_ZS " (0x4B4)" |
| UCLK | 302 | 0x4B8 | 1 | documented | SRC_ZS " (0x4B8)" |
| MCLK | 303 | 0x4BC | 1 | documented | SRC_ZS " (0x4BC)" |
| VDDCR_SOC | 100 | 0x190 | 1 | documented | SRC_ZS " (0x190)" |
| CLDO_VDDP | 459 | 0x72C | 1 | documented | SRC_ZS " (0x72C)" |

### `0x00370001` — Renoir 01-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 361 | 0x5A4 | 1 | documented | SRC_ZS " (0x5A4)" |
| UCLK | 362 | 0x5A8 | 1 | documented | SRC_ZS " (0x5A8)" |
| MCLK | 363 | 0x5AC | 1 | documented | SRC_ZS " (0x5AC)" |
| VDDCR_SOC | 100 | 0x190 | 1 | documented | SRC_ZS " (0x190)" |
| CLDO_VDDP | 519 | 0x81C | 1 | documented | SRC_ZS " (0x81C)" |

### `0x00370002` — Renoir 02-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 363 | 0x5AC | 1 | documented | SRC_ZS " (0x5AC)" |
| UCLK | 364 | 0x5B0 | 1 | documented | SRC_ZS " (0x5B0)" |
| MCLK | 365 | 0x5B4 | 1 | documented | SRC_ZS " (0x5B4)" |
| VDDCR_SOC | 102 | 0x198 | 1 | documented | SRC_ZS " (0x198)" |
| CLDO_VDDP | 521 | 0x824 | 1 | documented | SRC_ZS " (0x824)" |

### `0x00370003` — Renoir / Lucienne

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VCORE | 97 | 0x184 | 1 | CANDIDATE | SRC_TX |
| VDDCR_SOC | 102 | 0x198 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 529 | 0x844 | 1 | documented | SRC_ZS |
| FCLK | 371 | 0x5CC | 1 | documented | SRC_ZS " (0x5CC); " SRC_TX |
| UCLK | 372 | 0x5D0 | 1 | documented | SRC_ZS " (0x5D0); " SRC_TX |
| MCLK | 373 | 0x5D4 | 1 | documented | SRC_ZS " (0x5D4); " SRC_TX |
| Core Power | 192 | 0x300 | 8 | documented | SRC_ZM " (0x300)" |
| Core Voltage | 200 | 0x320 | 8 | documented | SRC_TX "; " SRC_ZM " (0x320)" |
| Core Temp | 208 | 0x340 | 8 | documented | SRC_TX "; " SRC_ZM " (0x340)" |
| Core Clock | 232 | 0x3A0 | 8 | documented | SRC_ZM " (0x3A0)" |

### `0x00370004` — Renoir 04-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VCORE | 97 | 0x184 | 1 | CANDIDATE | SRC_TX |
| VDDCR_SOC | 102 | 0x198 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 529 | 0x844 | 1 | documented | SRC_ZS |
| FCLK | 371 | 0x5CC | 1 | documented | SRC_ZS " (0x5CC); " SRC_TX |
| UCLK | 372 | 0x5D0 | 1 | documented | SRC_ZS " (0x5D0); " SRC_TX |
| MCLK | 373 | 0x5D4 | 1 | documented | SRC_ZS " (0x5D4); " SRC_TX |
| Core Power | 192 | 0x300 | 8 | documented | SRC_ZM " (0x300)" |
| Core Voltage | 200 | 0x320 | 8 | documented | SRC_TX "; " SRC_ZM " (0x320)" |
| Core Temp | 208 | 0x340 | 8 | documented | SRC_TX "; " SRC_ZM " (0x340)" |
| Core Clock | 232 | 0x3A0 | 8 | documented | SRC_ZM " (0x3A0)" |

### `0x00370005` — Renoir v2 APU

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VCORE | 97 | 0x184 | 1 | CANDIDATE | SRC_TX |
| VDDCR_SOC | 102 | 0x198 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 539 | 0x86C | 1 | documented | SRC_ZS |
| FCLK | 378 | 0x5E8 | 1 | documented | SRC_ZS " (0x5E8); " SRC_TX |
| UCLK | 379 | 0x5EC | 1 | documented | SRC_ZS " (0x5EC); " SRC_TX |
| MCLK | 380 | 0x5F0 | 1 | documented | SRC_ZS " (0x5F0); " SRC_TX |
| Core Power | 199 | 0x31C | 8 | documented | SRC_ZM " (0x31C rev)" |
| Core Voltage | 207 | 0x33C | 8 | documented | SRC_TX "; " SRC_ZM " (0x33C rev)" |
| Core Temp | 215 | 0x35C | 8 | documented | SRC_TX "; " SRC_ZM " (0x35C rev)" |
| Core Clock | 239 | 0x3BC | 8 | documented | SRC_ZM " (0x3BC rev)" |

### `0x00380005` — Chagall / Vermeer multi-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228)" |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C)" |

### `0x00380505` — Vermeer / Chagall

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228)" |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C)" |

### `0x00380605` — Vermeer / Chagall

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228)" |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C)" |

### `0x00380705` — Vermeer / Chagall

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0)" |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8)" |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC)" |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS " (0xB4)" |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224)" |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228)" |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C)" |

### `0x00380804` — Vermeer Dual-CCD (older BIOS)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 1 | 0x004 | 1 | CONFLICTED | SRC_TX,  "GN measured index 1 = socket power (RAPL-corroborated) on 0x380905" |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX " (legacy ZenStates port)" |
| IOD Hotspot? | 11 | 0x02C | 1 | CONFLICTED | SRC_TX,  "0x380905 real fixture reads 1.09 V; identity on other revisions unverified" |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8); " SRC_LH "; " SRC_TX |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC); " SRC_LH "; " SRC_TX |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224); " SRC_TX |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228); " SRC_TX |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C); " SRC_TX |
| VCORE | 40 | 0x0A0 | 1 | CANDIDATE | SRC_TX, "805 revision uses 39" |
| Core Voltage | 185 | 0x2E4 | 16 | CANDIDATE | SRC_TX, "ZS power base 0x24C/147 + ZM block order predict volt=155/temp=163; " "author used 185/201 — unresolved for dual-CCD parts" |
| Core Temp | 201 | 0x324 | 16 | CANDIDATE | SRC_TX, "see CORE_VOLTAGE conflict" |

### `0x00380805` — Vermeer Dual-CCD (newer BIOS)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 1 | 0x004 | 1 | CONFLICTED | SRC_TX,  "GN measured index 1 = socket power (RAPL-corroborated) on 0x380905" |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX " (legacy ZenStates port)" |
| IOD Hotspot? | 11 | 0x02C | 1 | CONFLICTED | SRC_TX,  "0x380905 real fixture reads 1.09 V; identity on other revisions unverified" |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8); " SRC_LH "; " SRC_TX |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC); " SRC_LH "; " SRC_TX |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224); " SRC_TX |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228); " SRC_TX |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C); " SRC_TX |
| VCORE | 39 | 0x09C | 1 | CANDIDATE | SRC_TX, NULL |
| Core Voltage | 188 | 0x2F0 | 16 | CANDIDATE | SRC_TX, "ZS 0x2B0/172 power + ZM pattern predict volt=180/temp=188; author " "188/204 — unresolved for dual-CCD parts" |
| Core Temp | 204 | 0x330 | 16 | CANDIDATE | SRC_TX, "see CORE_VOLTAGE conflict" |

### `0x00380904` — Vermeer Single-CCD (older BIOS)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 1 | 0x004 | 1 | CONFLICTED | SRC_TX,  "GN measured index 1 = socket power (RAPL-corroborated) on 0x380905" |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX " (legacy ZenStates port)" |
| IOD Hotspot? | 11 | 0x02C | 1 | CONFLICTED | SRC_TX,  "0x380905 real fixture reads 1.09 V; identity on other revisions unverified" |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8); " SRC_LH "; " SRC_TX |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC); " SRC_LH "; " SRC_TX |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224); " SRC_TX |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228); " SRC_TX |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C); " SRC_TX |
| VCORE | 40 | 0x0A0 | 1 | CANDIDATE | SRC_TX, NULL |
| Core Voltage | 177 | 0x2C4 | 6 | CANDIDATE | SRC_TX, "ZS power 0x2A4/169 + pattern predict volt=177/temp=185; author " "177/183 — temp disagrees" |
| Core Temp | 183 | 0x2DC | 6 | CANDIDATE | SRC_TX, "see CORE_VOLTAGE conflict" |

### `0x00380905` — Vermeer Single-CCD (newer BIOS)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 1 | 0x004 | 1 | REJECTED | GN RAPL validates socket power; PPT not established |
| VID (Aggregate) | 10 | 0x028 | 1 | CANDIDATE | SRC_TX " (legacy ZenStates port)" |
| IOD Hotspot? | 11 | 0x02C | 1 | REJECTED | exact fixture reads 1.09 V, not temperature |
| Socket Power | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| FCLK | 48 | 0x0C0 | 1 | documented | SRC_ZS " (0xC0); " SRC_LH "; " SRC_TX |
| UCLK | 50 | 0x0C8 | 1 | documented | SRC_ZS " (0xC8); " SRC_LH "; " SRC_TX |
| MCLK | 51 | 0x0CC | 1 | documented | SRC_ZS " (0xCC); " SRC_LH "; " SRC_TX |
| VDDCR_SOC | 45 | 0x0B4 | 1 | documented | SRC_ZS |
| CLDO_VDDP | 137 | 0x224 | 1 | documented | SRC_ZS " (0x224); " SRC_TX |
| CLDO_VDDG_IOD | 138 | 0x228 | 1 | documented | SRC_ZS " (0x228); " SRC_TX |
| CLDO_VDDG_CCD | 139 | 0x22C | 1 | documented | SRC_ZS " (0x22C); " SRC_TX |
| Socket Power | 1 | 0x004 | 1 | **confirmed** | SRC_GN, "validated against RAPL package power" |
| VCORE | 39 | 0x09C | 1 | CANDIDATE | SRC_TX, NULL |
| Core Power | 172 | 0x2B0 | 8 | documented | SRC_GN "; " SRC_ZS " (0x2B0)" |
| Core Voltage | 180 | 0x2D0 | 8 | documented | SRC_GN |
| Core Temp | 188 | 0x2F0 | 8 | documented | SRC_GN " (live vs k10temp Tccd1)" |
| Core Clock | 212 | 0x350 | 8 | documented | SRC_GN |
| Core Eff. Clock | 220 | 0x370 | 8 | documented | SRC_GN |
| C0 Residency | 228 | 0x390 | 8 | documented | SRC_GN |
| CC1 Residency | 236 | 0x3B0 | 8 | documented | SRC_GN |
| CC6 Residency | 244 | 0x3D0 | 8 | documented | SRC_GN |

### `0x003F0000` — Van Gogh (Steam Deck)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 239 | 0x3BC | 1 | documented | SRC_ZS " (0x3BC)" |
| UCLK | 240 | 0x3C0 | 1 | documented | SRC_ZS " (0x3C0)" |
| MCLK | 241 | 0x3C4 | 1 | documented | SRC_ZS " (0x3C4)" |
| VDDCR_SOC | 104 | 0x1A0 | 1 | documented | SRC_ZS " (0x1A0)" |
| Core Power | 142 | 0x238 | 4 | CANDIDATE | SRC_ZM " (0x238)" |
| Core Voltage | 146 | 0x248 | 4 | CANDIDATE | SRC_ZM " (0x248)" |
| Core Temp | 150 | 0x258 | 4 | CANDIDATE | SRC_ZM " (0x258)" |
| Core Clock | 162 | 0x288 | 4 | CANDIDATE | SRC_ZM " (0x288)" |

### `0x00400001` — Cezanne 01-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 393 | 0x624 | 1 | documented | SRC_ZS " (0x624)" |
| UCLK | 394 | 0x628 | 1 | documented | SRC_ZS " (0x628)" |
| MCLK | 395 | 0x62C | 1 | documented | SRC_ZS " (0x62C)" |
| CLDO_VDDP | 551 | 0x89C | 1 | documented | SRC_ZS " (0x89C)" |

### `0x00400002` — Cezanne 02-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 399 | 0x63C | 1 | documented | SRC_ZS " (0x63C)" |
| UCLK | 400 | 0x640 | 1 | documented | SRC_ZS " (0x640)" |
| MCLK | 401 | 0x644 | 1 | documented | SRC_ZS " (0x644)" |
| CLDO_VDDP | 557 | 0x8B4 | 1 | documented | SRC_ZS " (0x8B4)" |

### `0x00400003` — Cezanne 03-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 408 | 0x660 | 1 | documented | SRC_ZS " (0x660)" |
| UCLK | 409 | 0x664 | 1 | documented | SRC_ZS " (0x664)" |
| MCLK | 410 | 0x668 | 1 | documented | SRC_ZS " (0x668)" |
| CLDO_VDDP | 564 | 0x8D0 | 1 | documented | SRC_ZS " (0x8D0)" |

### `0x00400004` — Cezanne 04-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VCORE | 98 | 0x188 | 1 | CANDIDATE | SRC_TX |
| VDDCR_SOC | 103 | 0x19C | 1 | documented | SRC_ZS |
| FCLK | 409 | 0x664 | 1 | documented | SRC_ZS " (0x664); " SRC_TX |
| UCLK | 410 | 0x668 | 1 | documented | SRC_ZS " (0x668); " SRC_TX |
| MCLK | 411 | 0x66C | 1 | documented | SRC_ZS " (0x66C); " SRC_TX |
| CLDO_VDDP | 565 | 0x8D4 | 1 | documented | SRC_ZS " (0x8D4); " SRC_TX |
| Core Power | 200 | 0x320 | 8 | documented | SRC_ZM " (0x320)" |
| Core Voltage | 208 | 0x340 | 8 | documented | SRC_TX "; " SRC_ZM " (0x340)" |
| Core Temp | 216 | 0x360 | 8 | documented | SRC_TX "; " SRC_ZM " (0x360)" |
| Core Clock | 240 | 0x3C0 | 8 | documented | SRC_ZM " (0x3C0)" |

### `0x00400005` — Cezanne / Barcelo

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| IOD Hotspot? | 29 | 0x074 | 1 | CANDIDATE | SRC_TX |
| PPT Current | 5 | 0x014 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VCORE | 98 | 0x188 | 1 | CANDIDATE | SRC_TX |
| VDDCR_SOC | 103 | 0x19C | 1 | documented | SRC_ZS |
| FCLK | 409 | 0x664 | 1 | documented | SRC_ZS " (0x664); " SRC_TX |
| UCLK | 410 | 0x668 | 1 | documented | SRC_ZS " (0x668); " SRC_TX |
| MCLK | 411 | 0x66C | 1 | documented | SRC_ZS " (0x66C); " SRC_TX |
| CLDO_VDDP | 565 | 0x8D4 | 1 | documented | SRC_ZS " (0x8D4); " SRC_TX |
| Core Power | 200 | 0x320 | 8 | documented | SRC_ZM " (0x320)" |
| Core Voltage | 208 | 0x340 | 8 | documented | SRC_TX "; " SRC_ZM " (0x340)" |
| Core Temp | 216 | 0x360 | 8 | documented | SRC_TX "; " SRC_ZM " (0x360)" |
| Core Clock | 240 | 0x3C0 | 8 | documented | SRC_ZM " (0x3C0)" |

### `0x00450004` — Rembrandt

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 409 | 0x664 | 1 | documented | SRC_ZS " (0x664)" |
| UCLK | 410 | 0x668 | 1 | documented | SRC_ZS " (0x668)" |
| MCLK | 411 | 0x66C | 1 | documented | SRC_ZS " (0x66C)" |
| CLDO_VDDP | 565 | 0x8D4 | 1 | documented | SRC_ZS " (0x8D4)" |
| Core Power | 200 | 0x320 | 8 | documented | SRC_ZM " (0x320)" |
| Core Voltage | 208 | 0x340 | 8 | documented | SRC_ZM " (0x340)" |
| Core Temp | 216 | 0x360 | 8 | documented | SRC_ZM " (0x360)" |
| Core Clock | 240 | 0x3C0 | 8 | documented | SRC_ZM " (0x3C0)" |

### `0x00450005` — Rembrandt 05-rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | documented | SRC_TX " 1.0.6" |
| Tctl | 17 | 0x044 | 1 | documented | SRC_TX " 1.0.6 / issue #10" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8); " SRC_TX " 1.0.6" |
| FCLK | 428 | 0x6B0 | 1 | documented | SRC_ZS " (0x6B0)" |
| UCLK | 429 | 0x6B4 | 1 | documented | SRC_ZS " (0x6B4)" |
| MCLK | 430 | 0x6B8 | 1 | documented | SRC_ZS " (0x6B8)" |
| CLDO_VDDP | 565 | 0x8D4 | 1 | CANDIDATE | SRC_ZS, "Zero in issue #10 dump; unverified" |
| Core Power | 219 | 0x36C | 8 | documented | "upstream issue #10 (0x36C)", "Single 6900HS dump; needs workload validation" |
| Core Voltage | 227 | 0x38C | 8 | documented | "upstream issue #10 (0x38C)", "Single 6900HS dump; needs workload validation" |
| Core Temp | 235 | 0x3AC | 8 | documented | "upstream issue #10 (0x3AC)", "Single 6900HS dump; needs workload validation" |
| Core Clock | 251 | 0x3EC | 8 | documented | "upstream issue #10 (0x3EC)", "Single 6900HS dump; needs workload validation" |

### `0x004C0001` — Phoenix 01 (ZS: placeholder, unverified)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0003` — Phoenix Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0004` — Phoenix Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0005` — Phoenix Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0006` — Phoenix Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0007` — Phoenix Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174)" |
| UCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184)" |
| MCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| VDDCR_SOC | 114 | 0x1C8 | 1 | documented | SRC_ZS " (0x1C8, SVI3 SOC V)" |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| SVI3 VDD VID | 109 | 0x1B4 | 1 | documented | SRC_ZS " (0x1B4 block)" |
| SVI3 VDD Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 113 | 0x1C4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 115 | 0x1CC | 1 | documented | SRC_ZS |

### `0x004C0008` — Phoenix Point desktop

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 89 | 0x164 | 1 | documented | SRC_ZS " (0x164); " SRC_TX |
| UCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174); " SRC_TX |
| MCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184); " SRC_TX |
| CLDO_VDDP | 474 | 0x768 | 1 | documented | SRC_ZS " (0x768)" |
| VDDCR_SOC | 110 | 0x1B8 | 1 | documented | SRC_ZS " (0x1B8)" |
| SVI3 VDD VID | 105 | 0x1A4 | 1 | documented | SRC_ZS " (0x1A4 block)" |
| SVI3 VDD Volt | 106 | 0x1A8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 107 | 0x1AC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 109 | 0x1B4 | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 111 | 0x1BC | 1 | documented | SRC_ZS |

### `0x004C0009` — Hawk Point (Phoenix2 desktop)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 89 | 0x164 | 1 | documented | SRC_ZS " (0x164); " SRC_TX |
| UCLK | 93 | 0x174 | 1 | documented | SRC_ZS " (0x174); " SRC_TX |
| MCLK | 97 | 0x184 | 1 | documented | SRC_ZS " (0x184); " SRC_TX |
| CLDO_VDDP | 477 | 0x774 | 1 | documented | SRC_ZS " (0x774); " SRC_TX |
| VDDCR_SOC | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| SVI3 VDD VID | 105 | 0x1A4 | 1 | documented | SRC_ZS " (0x1A4 block)" |
| SVI3 VDD Volt | 106 | 0x1A8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 107 | 0x1AC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 110 | 0x1B8 | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 111 | 0x1BC | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 112 | 0x1C0 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| Socket Power | 38 | 0x098 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 28 | 0x070 | 1 | CANDIDATE | SRC_TX |
| Core Power | 200 | 0x320 | 8 | documented | SRC_ZM " (0x320)" |
| Core Voltage | 208 | 0x340 | 8 | documented | SRC_ZM " (0x340)" |
| Core Temp | 216 | 0x360 | 8 | documented | SRC_ZM " (0x360)" |
| Core Clock | 240 | 0x3C0 | 8 | documented | SRC_ZM " (0x3C0)" |

### `0x00540000` — Raphael Dual-CCD (ES/early)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |

### `0x00540001` — Raphael Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |

### `0x00540002` — Raphael Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |

### `0x00540003` — Raphael Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |

### `0x00540004` — Raphael Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |
| Tctl | 11 | 0x02C | 1 | documented | SRC_LH |
| PPT Current | 3 | 0x00C | 1 | documented | SRC_LH |
| IOD Hotspot? | 11 | 0x02C | 1 | REJECTED | SRC_TX, "LHM 0x540004 identifies index 11 as package temperature" |

### `0x00540005` — Raphael Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX |
| VDD_MISC | 56 | 0x0E0 | 1 | CANDIDATE | SRC_TX " (56=SVI3 MISC VID)" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 16 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 309 | 0x4D4 | 16 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Temp | 325 | 0x514 | 16 | documented | SRC_TX "; " SRC_ZM " (0x514)" |
| Core Clock | 341 | 0x554 | 16 | documented | SRC_TX "; " SRC_ZM " (0x554)" |
| Core Eff. Clock | 357 | 0x594 | 16 | documented | SRC_ZM " (0x594)" |
| C0 Residency | 373 | 0x5D4 | 16 | documented | SRC_ZM " (0x5D4)" |
| CC1 Residency | 389 | 0x614 | 16 | documented | SRC_ZM " (0x614)" |
| CC6 Residency | 405 | 0x654 | 16 | documented | SRC_ZM " (0x654)" |

### `0x00540100` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540101` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540102` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540103` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540104` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Limit | 2 | 0x008 | 1 | **confirmed** | SRC_RAP7700 |
| PPT Current | 3 | 0x00C | 1 | **confirmed** | SRC_RAP7700 |
| TDC Limit | 8 | 0x020 | 1 | **confirmed** | SRC_RAP7700 |
| TDC Current | 9 | 0x024 | 1 | **confirmed** | SRC_RAP7700 |
| Thermal Limit | 10 | 0x028 | 1 | **confirmed** | SRC_RAP7700 |
| Tctl | 11 | 0x02C | 1 | **confirmed** | SRC_RAP7700 |
| SVI3 VDD Power | 49 | 0x0C4 | 1 | **confirmed** | SRC_RAP7700 |
| SVI3 SOC Power | 54 | 0x0D8 | 1 | **confirmed** | SRC_RAP7700 |
| SVI3 MISC Current | 58 | 0x0E8 | 1 | **confirmed** | SRC_RAP7700 |
| SVI3 MISC Power | 59 | 0x0EC | 1 | **confirmed** | SRC_RAP7700 |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS, "published ZS order; 2:1 untested" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS, "published ZS order; 2:1 untested" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| Socket Power | 26 | 0x068 | 1 | documented | SRC_ZM; SRC_RAP7700; rail sum plus 2 W |
| CPU Rail Power | 20 | 0x050 | 1 | **confirmed** | equals 49 |
| SoC Rail Power | 21 | 0x054 | 1 | **confirmed** | equals 54 |
| VDDIO Mem Power | 22 | 0x058 | 1 | CANDIDATE | equals MISC power 59; rail identity not independently established |
| VDD_18 Power | 23 | 0x05C | 1 | CANDIDATE | physical rail unverified |
| EDC Limit | 61 | 0x0F4 | 1 | CANDIDATE | constant 150; no limit sweep |
| Boost Limit | 365 | 0x5B4 | 8 | documented | fixed 5.35 GHz in both runs |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | **confirmed** | SRC_TX "; " SRC_ZM " (0x4B4)"; SRC_RAP7700 |
| Core Temp | 309 | 0x4D4 | 8 | **confirmed** | SRC_TX "; " SRC_ZM " (0x4D4)"; SRC_RAP7700 |
| Core Clock | 317 | 0x4F4 | 8 | **confirmed** | SRC_TX "; " SRC_ZM " (0x4F4)"; SRC_RAP7700 |
| Core Eff. Clock | 325 | 0x514 | 8 | **confirmed** | SRC_ZM " (0x514)"; SRC_RAP7700 |
| C0 Residency | 333 | 0x534 | 8 | **confirmed** | SRC_ZM " (0x534)"; SRC_RAP7700 |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

#### Independent Raphael 7700 snapshots (upstream issues #6 and #13)

Sources: https://github.com/Death4two/TuxTimings/issues/6 and https://github.com/Death4two/TuxTimings/issues/13 — same Ryzen 7 7700, SMU 4.84.4.0, PM table 0x00540104, 426 floats (1704 bytes). These are two uncontrolled snapshots, not a workload sweep or independent sensor validation.

Residency: in both snapshots, lanes 333+n + 341+n + 349+n sum to 100% within rounding for all eight cores. In issue #13, 349–356 are nonzero (0.018–60.148%), whereas 357–364 remain zero. This corroborates the corrected third-block index 349 (0x574). The individual CC1/CC6 labels remain source-documented, not empirically distinguished.

SVI3: indices 49/54/59 equal 20/21/22 respectively in both snapshots. SoC and MISC power agree with measured voltage times current to within 0.001 W; VDD within 2%. Enable these native power fields and MISC current 58 for exact version 0x00540104 only. Confidence here refers to numeric cross-field corroboration from public hardware snapshots, not independent instrumentation or full platform validation. Other Raphael layouts are unchanged. In the PR branch these additional rail fields are debug-only until the later SVI3 GUI backend is integrated.

| Index | Issue #6 | Issue #13 | Interpretation |
|---:|---:|---:|---|
| 49 | 5.041712 | 5.123826 | VDD power W |
| 54 | 14.003204 | 15.320994 | SoC power W |
| 58 | 6.694435 | 6.825328 | MISC current A |
| 59 | 7.363881 | 7.507863 | MISC power W |
| 50 | 41 | 42 | VDD rail temperature candidate |
| 55 | 42 | 44.964203 | SoC rail temperature candidate |
| 60 | 67 | 69 | MISC rail temperature candidate |
| 365–372 | 5.350039 each | 5.550024 each | Per-core Fmax candidate; matches 27–36; +200 MHz, BIOS setting unknown |
| 373–380 | 3.029535 each | 3.009034 each | Unknown frequency-like block |
| 381–388 | 0.039–0.717 | 0.129–0.656 | Unknown per-core block |
| 389–396 | 28.3–385.3 | 21.2–206.5 | Unknown per-core block |

Temperature, Fmax and unknown blocks remain candidates only. UCLK/MCLK remain ambiguous (74 and 78 both 3100 MHz in both snapshots). FCLK changes from 1860 to 2000 MHz. SoC setpoint versus measured rail and VDDP 268/269 remain unresolved. Next: collect PM Profiler workload report and independent temperature/clock readings; use 2:1 memory controller configuration if available.


#### Controlled profiler cross-audit (2026-12-03)

Source: [issue #6 profiler archive](https://github.com/user-attachments/files/35820620/tmp.zip), G2RSZ3 (222 rows) and QX0SZ3 (226 rows), each 19 phases, exact 0x540104. Decode hex words as IEEE-754 binary32. Compare per-phase median lane maxima with pinned core; do not treat two runs on the same machine as independent hardware.

- Tctl 11 vs hwmon: Pearson r 0.959/0.953, MAE 1.313/1.439 C. Transient maximum errors 11.00/12.24 C.
- Voltage 301, temperature 309, frequency 317, effective-frequency 325 and C0 333 identify 16/16 pinned core phases. Power 293 identifies 14/16 (core 0/1 reversed in QX0SZ3). Keep power documented.
- Effective frequency minus frequency times C0/100: median absolute error 0.00890/0.01054 GHz; 95th percentile 0.09589/0.09260 GHz. Timing-window mismatch remains possible.
- Residency sums: maximum deviation 1.240/0.326 percentage points. CC1 vs CC6 labels remain documented only.
- 20=49, 21=54, 22=59 exactly in all 448 samples. SoC V*I error <=0.037%; MISC <=0.0012%. VDD median relative error <0.026%, transient maximum 29.48%; not independent instrumentation.
- 26 tracks PPT (r >0.9989) and equals sum(20..23)+2 W within 0.00016 W. Documented socket power, not RAPL-confirmed. 365..372 fixed near 5.35 GHz. EDC 61=150 is a candidate only.
- 74=78=3100 MHz in both runs; 268=0.94717 V and 269 approximately 0.85 V. No 2:1 or voltage sweep: do not promote UCLK/MCLK or VDDP. FCLK matches capture header (2000 MHz).


### `0x00540105` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540108` — Raphael Single-CCD / Dragon Range

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| FCLK | 70 | 0x118 | 1 | documented | SRC_ZS " (0x118); " SRC_TX |
| VDDCR_SOC | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C); " SRC_TX, NULL |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414); " SRC_TX |
| SVI3 VDD VID | 46 | 0x0B8 | 1 | documented | SRC_ZS " (0xB8 block)" |
| SVI3 VDD Volt | 47 | 0x0BC | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 51 | 0x0CC | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 56 | 0x0E0 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| PPT Current | 3 | 0x00C | 1 | CANDIDATE | SRC_TX |
| UCLK | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128); " SRC_TX " 1.0.6" |
| MCLK | 78 | 0x138 | 1 | documented | SRC_ZS " (0x138); " SRC_TX " 1.0.6" |
| CLDO_VDDP | 268 | 0x430 | 1 | documented | SRC_ZS " (0x430); " SRC_TX " 1.0.6" |
| VCORE | 271 | 0x43C | 1 | CANDIDATE | SRC_TX |
| Core Power | 293 | 0x494 | 8 | documented | SRC_ZM " (0x494)" |
| Core Voltage | 301 | 0x4B4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4B4)" |
| Core Temp | 309 | 0x4D4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4D4)" |
| Core Clock | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_ZM " (0x4F4)" |
| Core Eff. Clock | 325 | 0x514 | 8 | documented | SRC_ZM " (0x514)" |
| C0 Residency | 333 | 0x534 | 8 | documented | SRC_ZM " (0x534)" |
| CC1 Residency | 341 | 0x554 | 8 | documented | SRC_ZM " (0x554)" |
| CC6 Residency | 349 | 0x574 | 8 | documented | SRC_ZM " (0x574)" |

### `0x00540208` — Raphael Dual-CCD rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 71 | 0x11C | 1 | documented | SRC_ZS " (0x11C)" |
| UCLK | 75 | 0x12C | 1 | documented | SRC_ZS " (0x12C)" |
| MCLK | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C)" |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414)" |
| CLDO_VDDP | 269 | 0x434 | 1 | documented | SRC_ZS " (0x434)" |
| SVI3 VDD VID | 47 | 0x0BC | 1 | documented | SRC_ZS " (0xBC block)" |
| SVI3 VDD Volt | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 49 | 0x0C4 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 54 | 0x0D8 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 58 | 0x0E8 | 1 | documented | SRC_ZS " (0xE8)" |

### `0x005C0002` — Storm Peak 12-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0003` — Storm Peak 12-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0102` — Storm Peak 8-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0103` — Storm Peak 8-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0202` — Storm Peak 6-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0203` — Storm Peak 6-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 103 | 0x19C | 1 | documented | SRC_ZS " (0x19C, verified on 7985WX report)" |
| UCLK | 108 | 0x1B0 | 1 | documented | SRC_ZS " (0x1B0)" |
| MCLK | 113 | 0x1C4 | 1 | documented | SRC_ZS " (0x1C4)" |
| VDDCR_SOC | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128, SVI3 SOC V)" |
| SVI3 VDD VID | 63 | 0x0FC | 1 | documented | SRC_ZS " (0xFC block)" |
| SVI3 VDD Volt | 64 | 0x100 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 65 | 0x104 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 75 | 0x12C | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 78 | 0x138 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |

### `0x005C0302` — Storm Peak 4-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 101 | 0x194 | 1 | documented | SRC_ZS " (0x194)" |
| UCLK | 106 | 0x1A8 | 1 | documented | SRC_ZS " (0x1A8)" |
| MCLK | 111 | 0x1BC | 1 | documented | SRC_ZS " (0x1BC)" |
| VDDCR_SOC | 72 | 0x120 | 1 | documented | SRC_ZS " (0x120, SVI3 SOC V)" |
| SVI3 VDD VID | 61 | 0x0F4 | 1 | documented | SRC_ZS " (0xF4 block)" |
| SVI3 VDD Volt | 62 | 0x0F8 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 63 | 0x0FC | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 71 | 0x11C | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 76 | 0x130 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 77 | 0x134 | 1 | documented | SRC_ZS " (0x134)" |

### `0x005C0303` — Storm Peak 4-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 103 | 0x19C | 1 | documented | SRC_ZS " (0x19C, verified on 7985WX report)" |
| UCLK | 108 | 0x1B0 | 1 | documented | SRC_ZS " (0x1B0)" |
| MCLK | 113 | 0x1C4 | 1 | documented | SRC_ZS " (0x1C4)" |
| VDDCR_SOC | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128, SVI3 SOC V)" |
| SVI3 VDD VID | 63 | 0x0FC | 1 | documented | SRC_ZS " (0xFC block)" |
| SVI3 VDD Volt | 64 | 0x100 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 65 | 0x104 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 75 | 0x12C | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 78 | 0x138 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |

### `0x005C0402` — Storm Peak 2-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 103 | 0x19C | 1 | documented | SRC_ZS " (0x19C, verified on 7985WX report)" |
| UCLK | 108 | 0x1B0 | 1 | documented | SRC_ZS " (0x1B0)" |
| MCLK | 113 | 0x1C4 | 1 | documented | SRC_ZS " (0x1C4)" |
| VDDCR_SOC | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128, SVI3 SOC V)" |
| SVI3 VDD VID | 63 | 0x0FC | 1 | documented | SRC_ZS " (0xFC block)" |
| SVI3 VDD Volt | 64 | 0x100 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 65 | 0x104 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 75 | 0x12C | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 78 | 0x138 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |

### `0x005C0403` — Storm Peak 2-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 103 | 0x19C | 1 | documented | SRC_ZS " (0x19C, verified on 7985WX report)" |
| UCLK | 108 | 0x1B0 | 1 | documented | SRC_ZS " (0x1B0)" |
| MCLK | 113 | 0x1C4 | 1 | documented | SRC_ZS " (0x1C4)" |
| VDDCR_SOC | 74 | 0x128 | 1 | documented | SRC_ZS " (0x128, SVI3 SOC V)" |
| SVI3 VDD VID | 63 | 0x0FC | 1 | documented | SRC_ZS " (0xFC block)" |
| SVI3 VDD Volt | 64 | 0x100 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 65 | 0x104 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 73 | 0x124 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 75 | 0x12C | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 78 | 0x138 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |

### `0x005D0008` — Strix Point 12C

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 312 | 0x4E0 | 1 | documented | SRC_ZS " (0x4E0)" |
| UCLK | 313 | 0x4E4 | 1 | documented | SRC_ZS " (0x4E4)" |
| MCLK | 315 | 0x4EC | 1 | documented | SRC_ZS " (0x4EC)" |
| Core Power | 629 | 0x9D4 | 12 | documented | SRC_ZM " (0x9D4)" |
| Core Voltage | 641 | 0xA04 | 12 | documented | SRC_ZM " (0xA04)" |
| Core Temp | 653 | 0xA34 | 12 | documented | SRC_ZM " (0xA34)" |
| Core Clock | 665 | 0xA64 | 12 | documented | SRC_ZM " (0xA64)" |
| Core Eff. Clock | 677 | 0xA94 | 12 | documented | SRC_ZM " (0xA94)" |
| C0 Residency | 685 | 0xAB4 | 12 | documented | SRC_ZM " (0xAB4)" |
| CC1 Residency | 693 | 0xAD4 | 12 | documented | SRC_ZM " (0xAD4)" |
| CC6 Residency | 701 | 0xAF4 | 12 | documented | SRC_ZM " (0xAF4)" |

### `0x005D0009` — Strix Point 12C rev

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 312 | 0x4E0 | 1 | documented | SRC_ZS " (0x4E0)" |
| UCLK | 313 | 0x4E4 | 1 | documented | SRC_ZS " (0x4E4)" |
| MCLK | 315 | 0x4EC | 1 | documented | SRC_ZS " (0x4EC)" |
| Core Power | 629 | 0x9D4 | 12 | documented | SRC_ZM " (0x9D4)" |
| Core Voltage | 641 | 0xA04 | 12 | documented | SRC_ZM " (0xA04)" |
| Core Temp | 653 | 0xA34 | 12 | documented | SRC_ZM " (0xA34)" |
| Core Clock | 665 | 0xA64 | 12 | documented | SRC_ZM " (0xA64)" |
| Core Eff. Clock | 677 | 0xA94 | 12 | documented | SRC_ZM " (0xA94)" |
| C0 Residency | 685 | 0xAB4 | 12 | documented | SRC_ZM " (0xAB4)" |
| CC1 Residency | 693 | 0xAD4 | 12 | documented | SRC_ZM " (0xAD4)" |
| CC6 Residency | 701 | 0xAF4 | 12 | documented | SRC_ZM " (0xAF4)" |

### `0x005D000A` — Strix Point rev A

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 312 | 0x4E0 | 1 | documented | SRC_ZS " (0x4E0)" |
| UCLK | 313 | 0x4E4 | 1 | documented | SRC_ZS " (0x4E4)" |
| MCLK | 315 | 0x4EC | 1 | documented | SRC_ZS " (0x4EC)" |
| Core Power | 629 | 0x9D4 | 12 | documented | SRC_ZM " (0x9D4)" |
| Core Voltage | 641 | 0xA04 | 12 | documented | SRC_ZM " (0xA04)" |
| Core Temp | 653 | 0xA34 | 12 | documented | SRC_ZM " (0xA34)" |
| Core Clock | 665 | 0xA64 | 12 | documented | SRC_ZM " (0xA64)" |
| Core Eff. Clock | 677 | 0xA94 | 12 | documented | SRC_ZM " (0xA94)" |
| C0 Residency | 685 | 0xAB4 | 12 | documented | SRC_ZM " (0xAB4)" |
| CC1 Residency | 693 | 0xAD4 | 12 | documented | SRC_ZM " (0xAD4)" |
| CC6 Residency | 701 | 0xAF4 | 12 | documented | SRC_ZM " (0xAF4)" |

### `0x005D000B` — Strix Point rev B

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 312 | 0x4E0 | 1 | documented | SRC_ZS " (0x4E0)" |
| UCLK | 313 | 0x4E4 | 1 | documented | SRC_ZS " (0x4E4)" |
| MCLK | 315 | 0x4EC | 1 | documented | SRC_ZS " (0x4EC)" |
| Core Power | 629 | 0x9D4 | 12 | documented | SRC_ZM " (0x9D4)" |
| Core Voltage | 641 | 0xA04 | 12 | documented | SRC_ZM " (0xA04)" |
| Core Temp | 653 | 0xA34 | 12 | documented | SRC_ZM " (0xA34)" |
| Core Clock | 665 | 0xA64 | 12 | documented | SRC_ZM " (0xA64)" |
| Core Eff. Clock | 677 | 0xA94 | 12 | documented | SRC_ZM " (0xA94)" |
| C0 Residency | 685 | 0xAB4 | 12 | documented | SRC_ZM " (0xAB4)" |
| CC1 Residency | 693 | 0xAD4 | 12 | documented | SRC_ZM " (0xAD4)" |
| CC6 Residency | 701 | 0xAF4 | 12 | documented | SRC_ZM " (0xAF4)" |

### `0x00620105` — Granite Ridge Single-CCD (X3D)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | CANDIDATE | SRC_TX |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | CANDIDATE | SRC_TX |
| VID (Aggregate) | 275 | 0x44C | 1 | CANDIDATE | SRC_TX |
| PPT Limit | 2 | 0x008 | 1 | **confirmed** | SRC_GN |
| PPT Current | 3 | 0x00C | 1 | **confirmed** | SRC_GN |
| TDC Limit | 8 | 0x020 | 1 | **confirmed** | SRC_GN |
| TDC Current | 9 | 0x024 | 1 | **confirmed** | SRC_GN |
| Thermal Limit | 10 | 0x028 | 1 | **confirmed** | SRC_GN |
| Tctl | 11 | 0x02C | 1 | **confirmed** | SRC_GN |
| EDC Limit | 63 | 0x0FC | 1 | **confirmed** | SRC_GN |
| FCLK | 71 | 0x11C | 1 | documented | SRC_ZS " (0x11C)" |
| UCLK | 75 | 0x12C | 1 | documented | SRC_ZS " (0x12C)" |
| MCLK | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |
| VCORE | 18 | 0x048 | 1 | documented | SRC_GN, "GN vcore_telemetry_peak (9800X3D)" |
| Socket Power | 20 | 0x050 | 1 | documented | SRC_GN |
| SoC Rail Power | 21 | 0x054 | 1 | documented | SRC_GN |
| VDD_MISC | 58 | 0x0E8 | 1 | documented | SRC_GN, "9800X3D names 58 vddio_mem_voltage; meaning differs from 620205" |
| VDDCR_SOC | 83 | 0x14C | 1 | documented | SRC_GN, "GN lists it provisional (no independent measurement)" |
| CLDO_VDDP | 269 | 0x434 | 1 | REJECTED | SRC_TX " (vddp)", "GN 9800X3D: 269 is vddcr_cpu_vid; ZS vddp 0x434/269 untested here" |
| Core Voltage | 309 | 0x4D4 | 8 | documented | SRC_GN "; " SRC_ZM " (0x4D4)", "author map used 301 — rejected by GN/ZM" |
| Core Temp | 317 | 0x4F4 | 8 | documented | SRC_TX "; " SRC_GN "; " SRC_ZM " (0x4F4)" |
| Core Clock | 325 | 0x514 | 8 | documented | SRC_TX "; " SRC_GN "; " SRC_ZM " (0x514)" |
| Core Power | 333 | 0x534 | 8 | documented | SRC_GN "; " SRC_ZM " (0x534)" |
| C0 Residency | 341 | 0x554 | 8 | **confirmed** | GN exact-version load sweep |
| CC1 Residency | 349 | 0x574 | 8 | documented | GN C0 complement; exact state semantics unverified |
| CC6 Residency | 357 | 0x594 | 8 | CANDIDATE | provisional GN block; not an additive partition |
| Boost Limit | 373 | 0x5D4 | 8 | documented | SRC_GN " (boost_limit_confident=True)" |
| CCD Local Temp | 448 | 0x700 | 1 | CANDIDATE | SRC_GND, "GN L3-coupling evidence for 9800X3D" |

### `0x00620205` — Granite Ridge Dual-CCD

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| PPT Limit | 2 | 0x008 | 1 | **confirmed** | SRC_GN "; " SRC_LV |
| PPT Current | 3 | 0x00C | 1 | **confirmed** | SRC_GN "; " SRC_LV |
| TDC Limit | 8 | 0x020 | 1 | **confirmed** | SRC_GN "; " SRC_LV |
| TDC Current | 9 | 0x024 | 1 | **confirmed** | SRC_GN "; " SRC_LV |
| Thermal Limit | 10 | 0x028 | 1 | **confirmed** | SRC_GN "; " SRC_LV |
| Tctl | 11 | 0x02C | 1 | **confirmed** | SRC_GN, "author map called 11 'IOD hotspot'; GN matched it to k10temp Tctl" |
| EDC Limit | 63 | 0x0FC | 1 | **confirmed** | SRC_GN |
| EDC Current | 64 | 0x100 | 1 | **confirmed** | SRC_GND "; " SRC_LV, "9950X 0x620205: 16-22 A video, 35-45 A single-core, 180 A all-core; behavioural validation" |
| FIT Metric | 16 | 0x040 | 1 | documented | SRC_GN |
| VID Limit | 18 | 0x048 | 1 | documented | SRC_GN |
| VID (Aggregate) | 19 | 0x04C | 1 | documented | SRC_GN |
| CPU Rail Power | 20 | 0x050 | 1 | documented | SRC_GN |
| SoC Rail Power | 21 | 0x054 | 1 | documented | SRC_GN |
| VDDIO Mem Power | 22 | 0x058 | 1 | documented | SRC_GN |
| VDD_18 Power | 23 | 0x05C | 1 | documented | SRC_GN |
| Socket Power | 26 | 0x068 | 1 | documented | SRC_GN, "author map used index 220 for socket power (321 W at idle — rejected)" |
| FCLK | 71 | 0x11C | 1 | **confirmed** | SRC_ZS " (0x11C); " SRC_LV |
| UCLK | 75 | 0x12C | 1 | **confirmed** | SRC_ZS " (0x12C); " SRC_LV |
| MCLK | 79 | 0x13C | 1 | **confirmed** | SRC_ZS " (0x13C); " SRC_LV |
| SVI3 VDD VID | 48 | 0x0C0 | 1 | documented | SRC_ZS |
| SVI3 VDD Volt | 49 | 0x0C4 | 1 | documented | SRC_ZS |
| SVI3 VDD Current | 50 | 0x0C8 | 1 | documented | SRC_ZS |
| SVI3 VDD VRM Temp | 52 | 0x0D0 | 1 | documented | SRC_ZS |
| SVI3 SOC VID | 53 | 0x0D4 | 1 | documented | SRC_ZS |
| SVI3 SOC Volt | 54 | 0x0D8 | 1 | documented | SRC_ZS |
| SVI3 SOC Current | 55 | 0x0DC | 1 | documented | SRC_ZS |
| SVI3 SOC VRM Temp | 57 | 0x0E4 | 1 | documented | SRC_ZS |
| SVI3 MISC VID | 58 | 0x0E8 | 1 | documented | SRC_ZS |
| SVI3 MISC Volt | 59 | 0x0EC | 1 | documented | SRC_ZS |
| VDD_MISC | 58 | 0x0E8 | 1 | **confirmed** | SRC_TX "; " SRC_GN, "ZS SVI3 MISC_VOLT sits at 59 — 58 is the rail VID, both mapped" |
| VDDCR_SOC | 83 | 0x14C | 1 | **confirmed** | SRC_TX "; " SRC_GN |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | **confirmed** | SRC_ZS " (0x40C); " SRC_GN |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | **confirmed** | SRC_ZS " (0x414); " SRC_GN |
| CLDO_VDDP | 269 | 0x434 | 1 | **confirmed** | SRC_ZS " (0x434); " SRC_GN |
| VCORE | 271 | 0x43C | 1 | documented | SRC_TX, "no ZS/GN field at 271; kept on author's live coherence" |
| Core Power | 301 | 0x4B4 | 16 | **confirmed** | SRC_GN "; " SRC_LHa " (0x621202); " SRC_ZM " (0x4B4)" |
| Core Voltage | 317 | 0x4F4 | 16 | **confirmed** | SRC_TX "; " SRC_GN "; " SRC_LHa "; " SRC_ZM " (0x4F4)" |
| Core Temp | 333 | 0x534 | 16 | **confirmed** | SRC_TX "; " SRC_GN "; " SRC_LHa "; " SRC_ZM " (0x534)" |
| Core Clock | 349 | 0x574 | 16 | **confirmed** | SRC_LHa " (Frequency=349); " SRC_ZM " (0x574); " SRC_LV, "9950X 0x620205: pinned loads on both CCDs agree with APERF/MPERF within 1-5 MHz; idle semantics unresolved" |
| Core Eff. Clock | 365 | 0x5B4 | 16 | **confirmed** | SRC_ZM " (0x5B4); " SRC_LV, "9950X: 2353 MHz vs turbostat Avg_MHz 2347 at 40.98% busy; short-window semantics provisional" |
| C0 Residency | 381 | 0x5F4 | 16 | **confirmed** | SRC_GN "; " SRC_ZM " (0x5F4); C0+CC1+CC6 ~= 100% live check" |
| CC1 Residency | 397 | 0x634 | 16 | **confirmed** | SRC_GN "; " SRC_ZM " (0x634)" |
| CC6 Residency | 413 | 0x674 | 16 | **confirmed** | SRC_GN "; " SRC_ZM " (0x674)" |
| Boost Limit | 445 | 0x6F4 | 16 | **confirmed** | SRC_GN "; " SRC_LV, "Configured Fmax: 5.75 GHz stock, 5.95 GHz with +200 MHz override; not dynamic" |
| CCD Local Temp | 595 | 0x94C | 2 | documented | SRC_GND "; " SRC_LV, "9950X: selective CCD load ~60 C vs neighbour ~40 C; exact sensor location unknown" |
| Unknown Temp Pair | 611 | 0x98C | 2 | CANDIDATE | SRC_GND, "GN: NOT CCD-selective — shared package/fabric heat" |

### `0x00621102` — Granite Ridge Single-CCD (rev)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 71 | 0x11C | 1 | documented | SRC_ZS " (0x11C)" |
| UCLK | 75 | 0x12C | 1 | documented | SRC_ZS " (0x12C)" |
| MCLK | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |
| VDDCR_SOC | 54 | 0x0D8 | 1 | documented | SRC_ZS " (0xD8, SVI3 SOC V)" |
| CLDO_VDDP | 269 | 0x434 | 1 | documented | SRC_ZS " (0x434)" |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C)" |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414)" |

### `0x00621202` — Granite Ridge Dual-CCD (X3D rev)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 71 | 0x11C | 1 | documented | SRC_ZS " (0x11C)" |
| UCLK | 75 | 0x12C | 1 | documented | SRC_ZS " (0x12C)" |
| MCLK | 79 | 0x13C | 1 | documented | SRC_ZS " (0x13C)" |
| VDDCR_SOC | 54 | 0x0D8 | 1 | documented | SRC_ZS " (0xD8, SVI3 SOC V)" |
| CLDO_VDDP | 269 | 0x434 | 1 | documented | SRC_ZS " (0x434)" |
| CLDO_VDDG_IOD | 259 | 0x40C | 1 | documented | SRC_ZS " (0x40C)" |
| CLDO_VDDG_CCD | 261 | 0x414 | 1 | documented | SRC_ZS " (0x414)" |
| Core Power | 301 | 0x4B4 | 16 | documented | SRC_LHa |
| Core Voltage | 317 | 0x4F4 | 16 | documented | SRC_LHa |
| Core Temp | 333 | 0x534 | 16 | documented | SRC_LHa |
| Core Clock | 349 | 0x574 | 16 | documented | SRC_LHa, "exact 0x621202 published mapping; local 0x620205 load validation does not establish this revision" |

### `0x00650004` — Krackan Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 306 | 0x4C8 | 1 | CANDIDATE | SRC_ZS " (0x4C8)", "ZS marks all Krackan offsets CANDIDATE" |
| UCLK | 307 | 0x4CC | 1 | CANDIDATE | SRC_ZS " (0x4CC)", "as above" |
| MCLK | 308 | 0x4D0 | 1 | CANDIDATE | SRC_ZS " (0x4D0)", "as above" |
| VDDCR_SOC | 29 | 0x074 | 1 | CANDIDATE | SRC_ZS " (0x74)", "as above" |

### `0x00650005` — Krackan Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 306 | 0x4C8 | 1 | CANDIDATE | SRC_ZS " (0x4C8)", "ZS marks all Krackan offsets CANDIDATE" |
| UCLK | 307 | 0x4CC | 1 | CANDIDATE | SRC_ZS " (0x4CC)", "as above" |
| MCLK | 308 | 0x4D0 | 1 | CANDIDATE | SRC_ZS " (0x4D0)", "as above" |
| VDDCR_SOC | 29 | 0x074 | 1 | CANDIDATE | SRC_ZS " (0x74)", "as above" |

### `0x00650006` — Krackan Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 306 | 0x4C8 | 1 | CANDIDATE | SRC_ZS " (0x4C8)", "ZS marks all Krackan offsets CANDIDATE" |
| UCLK | 307 | 0x4CC | 1 | CANDIDATE | SRC_ZS " (0x4CC)", "as above" |
| MCLK | 308 | 0x4D0 | 1 | CANDIDATE | SRC_ZS " (0x4D0)", "as above" |
| VDDCR_SOC | 29 | 0x074 | 1 | CANDIDATE | SRC_ZS " (0x74)", "as above" |

### `0x00650007` — Krackan Point

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 306 | 0x4C8 | 1 | CANDIDATE | SRC_ZS " (0x4C8)", "ZS marks all Krackan offsets CANDIDATE" |
| UCLK | 307 | 0x4CC | 1 | CANDIDATE | SRC_ZS " (0x4CC)", "as above" |
| MCLK | 308 | 0x4D0 | 1 | CANDIDATE | SRC_ZS " (0x4D0)", "as above" |
| VDDCR_SOC | 29 | 0x074 | 1 | CANDIDATE | SRC_ZS " (0x74)", "as above" |

### `0x00650008` — Krackan Point (SMU 101.72)

| Metric | Index | Byte offset | Lanes | Confidence | Source / note |
|---|---:|---:|---:|---|---|
| FCLK | 306 | 0x4C8 | 1 | CANDIDATE | SRC_ZS " (0x4C8)", "ZS marks all Krackan offsets CANDIDATE" |
| UCLK | 307 | 0x4CC | 1 | CANDIDATE | SRC_ZS " (0x4CC)", "as above" |
| MCLK | 308 | 0x4D0 | 1 | CANDIDATE | SRC_ZS " (0x4D0)", "as above" |
| VDDCR_SOC | 29 | 0x074 | 1 | CANDIDATE | SRC_ZS " (0x74)", "as above" |

