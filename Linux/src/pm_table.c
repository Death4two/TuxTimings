#include "pm_table.h"
#include <stdbool.h>
#include <string.h>
#include <math.h>

/* Named PM table index entry */
typedef struct { int index; int field_offset; } pm_entry_t;

/* Field offsets into smu_metrics_t for named entries */
enum {
    F_FCLK, F_UCLK, F_MCLK, F_VSOC, F_VDDP, F_VDDG_IOD, F_VDDG_CCD,
    F_VDD_MISC, F_VCORE, F_IOD_HOTSPOT
};

typedef struct {
    pm_entry_t named[12];
    int named_count;
    int vid_idx, ppt_idx, socket_power_idx;
    int core_voltage_start, core_temp_start, core_clock_start;
    int max_cores;
    /* Tctl / CPU temperature index; -1 = unknown (generic fallback is used,
     * skipping any index this map already assigns to another metric). */
    int cpu_temp_idx;
} pm_family_map_t;

/* Vermeer 0x380804 (5900X/5950X 16-core, older BIOS) */
static const pm_family_map_t VERMEER_380804 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {137, F_VDDP}, {138, F_VDDG_IOD}, {139, F_VDDG_CCD},
        {40, F_VCORE}
    },
    .named_count = 9,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 185, .core_temp_start = 201, .core_clock_start = -1,
    .max_cores = 16,
    .cpu_temp_idx = 5
};

/* Vermeer 0x380805 (5950X 16-core, newer BIOS) */
static const pm_family_map_t VERMEER_380805 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {137, F_VDDP}, {138, F_VDDG_IOD}, {139, F_VDDG_CCD},
        {39, F_VCORE}
    },
    .named_count = 9,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 188, .core_temp_start = 204, .core_clock_start = -1,
    .max_cores = 16,
    .cpu_temp_idx = 5
};

/* Vermeer 0x380904 (5600X 6-core, older BIOS) */
static const pm_family_map_t VERMEER_380904 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {137, F_VDDP}, {138, F_VDDG_IOD}, {139, F_VDDG_CCD},
        {40, F_VCORE}
    },
    .named_count = 9,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 177, .core_temp_start = 183, .core_clock_start = -1,
    .max_cores = 6,
    .cpu_temp_idx = 5
};

/* Vermeer 0x380905 (5600X 6-core, newer BIOS) */
static const pm_family_map_t VERMEER_380905 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {137, F_VDDP}, {138, F_VDDG_IOD}, {139, F_VDDG_CCD},
        {39, F_VCORE}
    },
    .named_count = 9,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 180, .core_temp_start = 186, .core_clock_start = -1,
    .max_cores = 6,
    .cpu_temp_idx = 5
};

/* Cezanne 0x400005 (5700G APU) */
static const pm_family_map_t CEZANNE_400005 = {
    .named = {
        {29, F_IOD_HOTSPOT}, {409, F_FCLK}, {410, F_UCLK}, {411, F_MCLK},
        {102, F_VSOC}, {565, F_VDDP}, {98, F_VCORE}
    },
    .named_count = 7,
    .vid_idx = 28, .ppt_idx = 5, .socket_power_idx = 38,
    .core_voltage_start = 208, .core_temp_start = 216, .core_clock_start = -1,
    .max_cores = 8,
    .cpu_temp_idx = 17
};

/* Raphael 0x540104 (7800X3D 8-core, PM table 0x00540104) */
static const pm_family_map_t RAPHAEL_540104 = {
    /* UCLK 0x128 / MCLK 0x138 / CLDO_VDDP 0x430 per ZenStates-Core
     * (PowerTable.cs, 0x540104) and matching RAPHAEL_540004; previously
     * UCLK/MCLK were swapped (visible only in 2:1 mode) and VDDP was read
     * one entry too far. Checked against the Ryzen 7 7700 dump in issue #6. */
    .named = {
        {11, F_IOD_HOTSPOT}, {56, F_VDD_MISC}, {70, F_FCLK}, {74, F_UCLK},
        {78, F_MCLK}, {82, F_VSOC}, {259, F_VDDG_IOD}, {261, F_VDDG_CCD},
        {268, F_VDDP}, {271, F_VCORE}
    },
    .named_count = 10,
    .vid_idx = 275, .ppt_idx = 3, .socket_power_idx = 29,
    .core_voltage_start = 301, .core_temp_start = 309, .core_clock_start = 317,
    .max_cores = 8,
    .cpu_temp_idx = -1
};

/* Raphael 0x540004 (7950X/7900X 16-core, PM table 0x00540004) */
static const pm_family_map_t RAPHAEL_540004 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {56, F_VDD_MISC}, {70, F_FCLK}, {74, F_UCLK},
        {78, F_MCLK}, {82, F_VSOC}, {259, F_VDDG_IOD},
        {261, F_VDDG_CCD}, {268, F_VDDP}, {271, F_VCORE}
    },
    .named_count = 10,
    .vid_idx = 275, .ppt_idx = 3, .socket_power_idx = 29,
    .core_voltage_start = 309, .core_temp_start = 325, .core_clock_start = 341,
    .max_cores = 16,
    .cpu_temp_idx = -1
};

/* Matisse 0x240903 (3700X/3800X 8-core) */
static const pm_family_map_t MATISSE_240903 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {125, F_VDDP}, {126, F_VDDG_IOD}, {39, F_VCORE}
    },
    .named_count = 8,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 155, .core_temp_start = 163, .core_clock_start = -1,
    .max_cores = 8,
    .cpu_temp_idx = 5
};

/* Matisse 0x240803 (3950X 16-core) */
static const pm_family_map_t MATISSE_240803 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {48, F_FCLK}, {50, F_UCLK}, {51, F_MCLK},
        {44, F_VSOC}, {125, F_VDDP}, {126, F_VDDG_IOD}, {40, F_VCORE}
    },
    .named_count = 8,
    .vid_idx = 10, .ppt_idx = 1, .socket_power_idx = 29,
    .core_voltage_start = 163, .core_temp_start = 179, .core_clock_start = -1,
    .max_cores = 16,
    .cpu_temp_idx = 5
};

/* Renoir 0x370003 (4800U APU) */
static const pm_family_map_t RENOIR_370003 = {
    .named = {
        {29, F_IOD_HOTSPOT}, {371, F_FCLK}, {372, F_UCLK}, {373, F_MCLK},
        {101, F_VSOC}, {527, F_VDDP}, {97, F_VCORE}
    },
    .named_count = 7,
    .vid_idx = 28, .ppt_idx = 5, .socket_power_idx = 38,
    .core_voltage_start = 200, .core_temp_start = 208, .core_clock_start = -1,
    .max_cores = 8,
    .cpu_temp_idx = 17
};

/* Renoir 0x370005 (Renoir v2 APU) */
static const pm_family_map_t RENOIR_370005 = {
    .named = {
        {29, F_IOD_HOTSPOT}, {378, F_FCLK}, {379, F_UCLK}, {380, F_MCLK},
        {101, F_VSOC}, {534, F_VDDP}, {97, F_VCORE}
    },
    .named_count = 7,
    .vid_idx = 28, .ppt_idx = 5, .socket_power_idx = 38,
    .core_voltage_start = 207, .core_temp_start = 215, .core_clock_start = -1,
    .max_cores = 8,
    .cpu_temp_idx = 17
};

/* Granite Ridge 0x620205 (Ryzen 9000, e.g. 9950X) */
static const pm_family_map_t GRANITE_620205 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {58, F_VDD_MISC}, {71, F_FCLK}, {75, F_UCLK},
        {79, F_MCLK}, {83, F_VSOC}, {259, F_VDDG_IOD}, {261, F_VDDG_CCD},
        {269, F_VDDP}, {271, F_VCORE}
    },
    .named_count = 10,
    .vid_idx = 275, .ppt_idx = 3, .socket_power_idx = 220,
    .core_voltage_start = 309, .core_temp_start = 333, .core_clock_start = 349,
    .max_cores = 16,
    .cpu_temp_idx = -1
};

/* Granite Ridge 0x620105 (Ryzen 9000 X3D, e.g. 9850X3D) */
static const pm_family_map_t GRANITE_620105 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {58, F_VDD_MISC}, {71, F_FCLK}, {75, F_UCLK},
        {79, F_MCLK}, {83, F_VSOC}, {259, F_VDDG_IOD}, {261, F_VDDG_CCD},
        {269, F_VDDP}, {271, F_VCORE}
    },
    .named_count = 10,
    .vid_idx = 275, .ppt_idx = 3, .socket_power_idx = 220,
    .core_voltage_start = 301, .core_temp_start = 317, .core_clock_start = 325,
    .max_cores = 8,
    .cpu_temp_idx = -1
};

/* Raven Ridge 0x1E0004 (2500U APU) */
static const pm_family_map_t RAVEN_1E0004 = {
    .named = {
        {11, F_IOD_HOTSPOT}, {166, F_FCLK}, {167, F_UCLK}, {168, F_MCLK},
        {65, F_VSOC}, {60, F_VDDP}, {61, F_VCORE}
    },
    .named_count = 7,
    .vid_idx = 57, .ppt_idx = 5, .socket_power_idx = 38,
    .core_voltage_start = 104, .core_temp_start = 108, .core_clock_start = -1,
    .max_cores = 4,
    .cpu_temp_idx = -1
};

/* Hawk Point 0x4C0009 (Ryzen 8700G, 8-core Phoenix APU) */
static const pm_family_map_t HAWK_POINT_4C0009 = {
    .named = {
        {89, F_FCLK}, {93, F_UCLK}, {97, F_MCLK},
        {101, F_VSOC}, {477, F_VDDP}
    },
    .named_count = 5,
    .vid_idx = 28, .ppt_idx = 3, .socket_power_idx = 38,
    .core_voltage_start = -1, .core_temp_start = -1, .core_clock_start = -1,
    .max_cores = 8,
    .cpu_temp_idx = 17
};

/* Rembrandt 0x450005 (Ryzen 6000 mobile, e.g. 6900HS).
 * FCLK/UCLK/MCLK/VDDCR_SOC/CLDO_VDDP from ZenStates-Core (0x6B0/0x6B4/0x6B8/
 * 0x1C8/0x8D4). Per-core voltage/temperature/clock ranges and Tctl (17)
 * checked against the 6900HS dump in issue #10: 0.71-0.77 V, ~58 C,
 * 2.0-3.37 GHz, Tctl 58.9 C. VID, socket power and IOD hotspot unknown. */
static const pm_family_map_t REMBRANDT_450005 = {
    .named = {
        {114, F_VSOC}, {428, F_FCLK}, {429, F_UCLK}, {430, F_MCLK},
        {565, F_VDDP}
    },
    .named_count = 5,
    .vid_idx = -1, .ppt_idx = 3, .socket_power_idx = -1,
    .core_voltage_start = 227, .core_temp_start = 235, .core_clock_start = 251,
    .max_cores = 8,
    .cpu_temp_idx = 17
};

/* Used for PM table families with no known layout: decode nothing rather
 * than misreading another family's indices (previously unknown families got
 * the Granite Ridge map, e.g. Rembrandt showed FCLK 3 MHz and VSOC 50 V). */
static const pm_family_map_t UNKNOWN_LAYOUT = {
    .named_count = 0,
    .vid_idx = -1, .ppt_idx = -1, .socket_power_idx = -1,
    .core_voltage_start = -1, .core_temp_start = -1, .core_clock_start = -1,
    .max_cores = 0,
    .cpu_temp_idx = -1
};

/* Highest table index a map reads for per-core data, +1. */
static int map_extent(const pm_family_map_t *m)
{
    int ext = 0;
    int starts[3] = { m->core_voltage_start, m->core_temp_start, m->core_clock_start };
    for (int i = 0; i < 3; i++)
        if (starts[i] >= 0 && starts[i] + m->max_cores > ext)
            ext = starts[i] + m->max_cores;
    return ext;
}

/* Choose between a dual-CCD (16-core) and single-CCD (8/6-core) layout of the
 * same family for an unrecognised table version. Prefer the layout matching
 * the physical core count, but never one whose per-core ranges overrun the
 * table actually read. */
static const pm_family_map_t *pick_by_cores(const pm_family_map_t *big,
                                            const pm_family_map_t *small,
                                            int physical_cores, int count)
{
    const pm_family_map_t *pref, *alt;
    if (physical_cores > small->max_cores || physical_cores <= 0) {
        pref = big; alt = small;
    } else {
        pref = small; alt = big;
    }
    if (map_extent(pref) <= count) return pref;
    if (map_extent(alt) <= count) return alt;
    return small;
}

static const pm_family_map_t *get_family_map(uint32_t version, int physical_cores,
                                             int count)
{
    switch (version) {
    case 0x620205: return &GRANITE_620205;
    case 0x620105: return &GRANITE_620105;
    case 0x540004: return &RAPHAEL_540004;
    case 0x540104: return &RAPHAEL_540104;
    case 0x380804: return &VERMEER_380804;
    case 0x380805: return &VERMEER_380805;
    case 0x380904: return &VERMEER_380904;
    case 0x380905: return &VERMEER_380905;
    case 0x400005: return &CEZANNE_400005;
    case 0x240903: return &MATISSE_240903;
    case 0x240803: return &MATISSE_240803;
    case 0x370003: return &RENOIR_370003;
    case 0x370005: return &RENOIR_370005;
    case 0x4C0009: return &HAWK_POINT_4C0009;
    case 0x450005: return &REMBRANDT_450005;
    case 0x1E0004: return &RAVEN_1E0004;
    default:       break;
    }

    /* Unknown exact version: fall back to the closest map of the same
     * family (version >> 16); unknown families decode nothing. */
    uint32_t minor = version & 0xFF;
    switch (version >> 16) {
    case 0x62:
        return pick_by_cores(&GRANITE_620205, &GRANITE_620105, physical_cores, count);
    case 0x54:
        return pick_by_cores(&RAPHAEL_540004, &RAPHAEL_540104, physical_cores, count);
    case 0x38:
        if (minor <= 0x04)
            return pick_by_cores(&VERMEER_380804, &VERMEER_380904, physical_cores, count);
        return pick_by_cores(&VERMEER_380805, &VERMEER_380905, physical_cores, count);
    case 0x24:
        return pick_by_cores(&MATISSE_240803, &MATISSE_240903, physical_cores, count);
    case 0x40: return &CEZANNE_400005;
    case 0x37: return minor <= 0x03 ? &RENOIR_370003 : &RENOIR_370005;
    case 0x4C: return &HAWK_POINT_4C0009;
    case 0x45: return &REMBRANDT_450005;
    case 0x1E: return &RAVEN_1E0004;
    default:   return &UNKNOWN_LAYOUT;
    }
}

static inline float safe_get(const float *t, int count, int idx)
{
    return (idx >= 0 && idx < count) ? t[idx] : 0.0f;
}

static void apply_named(const pm_family_map_t *map, const float *t, int count, smu_metrics_t *m)
{
    for (int i = 0; i < map->named_count; i++) {
        float v = safe_get(t, count, map->named[i].index);
        switch (map->named[i].field_offset) {
        case F_FCLK:       m->fclk_mhz = v; break;
        case F_UCLK:       m->uclk_mhz = v; break;
        case F_MCLK:       m->mclk_mhz = v; break;
        case F_VSOC:       m->vsoc = v; break;
        case F_VDDP:       m->vddp = v; break;
        case F_VDDG_IOD:   m->vddg_iod = v; break;
        case F_VDDG_CCD:   m->vddg_ccd = v; break;
        case F_VDD_MISC:   m->vdd_misc = v; break;
        case F_VCORE:      m->vcore = v; break;
        case F_IOD_HOTSPOT: {
            if (v >= 1.0f && v <= 150.0f) {
                m->iod_hotspot_c = v;
                m->has_iod_hotspot = true;
            }
            break;
        }
        }
    }
}

static bool index_used_by_map(const pm_family_map_t *map, int idx)
{
    if (idx == map->ppt_idx || idx == map->socket_power_idx || idx == map->vid_idx)
        return true;
    for (int i = 0; i < map->named_count; i++)
        if (map->named[i].index == idx)
            return true;
    return false;
}

static float try_plausible_temp(const pm_family_map_t *map, const float *t, int count)
{
    if (map->named_count == 0)      /* UNKNOWN_LAYOUT: don't guess */
        return 0.0f;
    if (map->cpu_temp_idx >= 0) {
        float v = safe_get(t, count, map->cpu_temp_idx);
        return (v >= 1.0f && v <= 150.0f) ? v : 0.0f;
    }

    /* Unknown temperature index: probe generic candidates, but never one the
     * map already assigns to power/voltage/clock (e.g. PPT at index 1). */
    static const int candidates[] = {1, 448, 449};
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (index_used_by_map(map, candidates[i]))
            continue;
        float v = safe_get(t, count, candidates[i]);
        if (v >= 1.0f && v <= 150.0f) return v;
    }
    return 0.0f;
}

/* Derive aggregate core clock in MHz from per-core clocks in GHz */
static void compute_core_clock_from_clocks(smu_metrics_t *m)
{
    if (m->core_clocks_count <= 0) return;

    float max_ghz = 0.0f;
    for (int i = 0; i < m->core_clocks_count; i++) {
        float ghz = m->core_clocks_ghz[i];
        if (ghz > max_ghz)
            max_ghz = ghz;
    }
    if (max_ghz >= 0.5f && max_ghz <= 6.5f)
        m->core_clock_mhz = max_ghz * 1000.0f;
}

void pm_table_read(uint32_t version, const float *table, int count,
                   int physical_cores, smu_metrics_t *out)
{
    memset(out, 0, sizeof(*out));
    if (!table || count < 4) return;

    /* All families use the version-based map for named entries */
    const pm_family_map_t *map = get_family_map(version, physical_cores, count);
    apply_named(map, table, count, out);

    /* Per-core temps and voltages — clamp to physical core count. */
    int nc = map->max_cores;
    if (physical_cores > 0 && physical_cores < nc)
        nc = physical_cores;
    if (nc > MAX_CORES) nc = MAX_CORES;

    /*
     * Which PM-table core slots belong to real cores.
     *
     * Some SKUs (e.g. 7900X/9900X: 6 of 8 cores per CCD) leave fused-off
     * core slots in the 8/16-slot per-core arrays permanently at 0 V, so the
     * per-core arrays must be compacted to the slots of existing cores, and
     * temperatures/voltages/clocks must all use the SAME slots or they end
     * up on different labels. A core in a deep C-state can also momentarily
     * read 0 V, so a slot is considered present once it has ever reported a
     * voltage; positions then stay stable. Without voltage data, fall back
     * to the first nc slots.
     */
    int slot_of[MAX_CORES];
    int nslots = 0;
    {
        static uint32_t seen_mask = 0;
        static uint32_t seen_version = 0;
        static int warmup_ticks = 0;
        if (version != seen_version) {
            seen_mask = 0; seen_version = version; warmup_ticks = 0;
        }
        if (warmup_ticks < 5)
            warmup_ticks++;

        int slots = map->max_cores;
        if (slots > 32) slots = 32;
        if (map->core_voltage_start >= 0) {
            for (int i = 0; i < slots && map->core_voltage_start + i < count; i++)
                if (table[map->core_voltage_start + i] != 0.0f)
                    seen_mask |= 1u << i;
        }
        /* Until every core has reported a voltage once, a core that read
         * 0 V on the first samples would be missing and shift later cores
         * onto wrong labels. Show no per-core rows for a few ticks while the
         * mask fills; after that, use what has been seen (fused-off slots
         * never report, so the mask may legitimately stay below nc). */
        if (seen_mask && __builtin_popcount(seen_mask) < nc && warmup_ticks < 5) {
            nslots = 0;
        } else if (seen_mask) {
            for (int i = 0; i < slots && nslots < nc; i++)
                if (seen_mask & (1u << i))
                    slot_of[nslots++] = i;
        } else {
            for (int i = 0; i < nc; i++)
                slot_of[nslots++] = i;
        }
    }

    /* Copy one per-core array using the shared slot list. Returns count,
     * or 0 if the family has no such array / the table is too short. */
    #define READ_PER_CORE(start, dst) ({                                  \
        int _n = 0;                                                       \
        if ((start) >= 0) {                                               \
            for (int _i = 0; _i < nslots; _i++) {                         \
                int _idx = (start) + slot_of[_i];                         \
                if (_idx >= count) { _n = 0; break; }                     \
                (dst)[_i] = table[_idx];                                  \
                _n++;                                                     \
            }                                                             \
        }                                                                 \
        _n; })

    out->core_temps_count    = READ_PER_CORE(map->core_temp_start,    out->core_temps_c);
    out->core_voltages_count = READ_PER_CORE(map->core_voltage_start, out->core_voltages);

    /* VID — always read directly from vid_idx (never in named arrays) */
    float vid_v = safe_get(table, count, map->vid_idx);
    if (vid_v > 0) out->vid = vid_v;

    /* PPT — always read directly from ppt_idx */
    float ppt_v = safe_get(table, count, map->ppt_idx);
    if (ppt_v >= 0.5f && ppt_v <= 400.0f) out->ppt_w = ppt_v;

    /* Socket power */
    float sp = safe_get(table, count, map->socket_power_idx);
    if (sp >= 0.5f && sp <= 400.0f) out->package_power_w = sp;

    out->cpu_temp_c = try_plausible_temp(map, table, count);

    /* Per-core clocks from family map (if available) */
    out->core_clocks_count = READ_PER_CORE(map->core_clock_start, out->core_clocks_ghz);
    #undef READ_PER_CORE

    /* Derive aggregate core_clock_mhz from per-core clocks */
    compute_core_clock_from_clocks(out);
}
