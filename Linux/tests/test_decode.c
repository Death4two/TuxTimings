#include <stddef.h>
/*
 * test_decode.c — unit tests for the pure register decoder (dram_decode.c).
 * Synthetic register values, expected ZenStates-Core semantics. Build & run:
 *   make test
 */

#include "../src/dram_decode.h"
#include "../src/pm_table.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static int failures = 0;
static int checks = 0;

#define EXPECT(cond, fmt, ...)                                        \
    do {                                                               \
        checks++;                                                      \
        if (!(cond)) {                                                 \
            failures++;                                                \
            printf("FAIL %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        }                                                              \
    } while (0)

static void expect_u32(uint32_t got, uint32_t want, const char *what)
{
    EXPECT(got == want, "%s: got %u want %u", what, got, want);
}

static void test_ddr5_primary(void)
{
    umc_raw_regs_t raw;
    dram_channel_t d;
    memset(&raw, 0, sizeof(raw));
    memset(&d, 0, sizeof(d));

    /* channel enabled (bit19=0) + both DIMMs present */
    raw.enabled = 0x00000000u;
    raw.dimm0_config = 1;
    raw.dimm1_config = 0;

    /* DDR5-6000: ratio 30.00 -> bits[15:0]=3000; Cmd2T=1T, GDM=0, BGSel=1 */
    raw.umcratio = 3000u | (0u << 16) | (0u << 17) | (0u << 18) | (1u << 31);

    /* 0x50204: CL=30 [5:0], tRAS=36 [14:8], tRCDRD=36 [21:16], tRCDWR=48 [29:24] */
    raw.reg204 = 30u | (36u << 8) | (36u << 16) | (48u << 24);
    /* 0x50208: tRC=72 [7:0], tRCpb=8 [15:8], tRP=36 [21:16], tRPpb=8 [29:24] */
    raw.reg208 = 72u | (8u << 8) | (36u << 16) | (8u << 24);
    /* 0x5020C: tRRDS=4, tRRDL=8, tRTP=8 */
    raw.reg20C = 4u | (8u << 8) | (8u << 24);
    raw.reg210 = 24;                       /* tFAW */
    raw.reg214 = 14u | (2u << 8) | (16u << 16); /* CWL, tWTRS, tWTRL */
    raw.reg218 = 60;                       /* tWR */
    raw.reg21C = 5u | (1200u << 20);       /* PPD + tRCPAGE */
    raw.reg220 = 4u | (8u << 8) | (0u << 16) | (10u << 24); /* DD SD SC SCL */
    raw.reg224 = 4u | (8u << 8) | (1u << 16) | (10u << 24);
    raw.reg228 = 4u | (28u << 8) | (1u << 24); /* WRRD RDWR MW */
    raw.reg230 = 57150u | (0u << 20);      /* tREFI + OdtsReadInterval=0 */
    raw.reg234 = 4u | (16u << 8) | (4u << 16) | (8u << 24); /* MRD MOD MRDPDA MODPDA */
    raw.reg250 = 128u | (8u << 16);        /* STAGsb STAG */
    raw.reg254 = 5u | (8u << 8) | (4u << 16) | (3u << 24);  /* XP CACSH CPDED CKE */
    raw.reg258 = 32u | (8u << 8) | (32u << 16) | (1u << 24);/* PHYWRL PHYRDL PHYWRD */
    raw.reg2A4 = 1u | (2u << 4) | (3u << 8) | (1u << 12);   /* RDPRE RDPOST WRPRE WRPOST */
    /* tRFC: 0x260 default, 0x264 has tRFC=495, tRFC2=138 */
    raw.trfc[0] = 0x00C00138u;
    raw.trfc[1] = (495u) | (138u << 16);
    /* tRFCsb: first non-zero in 0x2C0.. */
    raw.rfcsb[0] = 123u;
    /* Nitro 0x284: ctrl=1 tx=2 rx=3, modes rx=1 tx=1 ctrl=0 */
    raw.reg284 = 1u | (2u << 4) | (3u << 8) | (0u << 16) | (1u << 17) | (1u << 18);
    /* refresh: FGR=2 ([18:16]), per-bank bit1=0 -> FGR mode */
    raw.pwrdownctrl = (2u << 16) | (1u << 28) | (0u << 29) | (0u << 30);
    /* ECC on, BL16 (3), burst ctrl dynamic (0) */
    raw.ecc_burst = (1u << 12) | (3u << 8) | (0u << 10);
    /* BGS: non-sentinel -> enabled */
    raw.bgs0 = 0x12345678u;
    raw.bgs1 = 0x87654321u;
    raw.bgs_alt0 = 0x000000F0u; /* bits[7:4]=0xF > 0 */
    raw.bgs_alt1 = 0;
    /* rank mask: DR per 0x07FFFBFE pattern */
    raw.rank0_mask[0] = 0x07FFFBFEu;
    raw.rank0_mask[1] = 0x07FFFBFFu;
    /* address config: 32 banks(2h<<20...), per GetAddressConfig */
    raw.addr_cfg0 = 0x0025060cu; /* numBanks=2(->32), col=5, row=6, BG=3h */

    umc_regs_decode(&raw, true, &d);

    EXPECT(d.present, "channel should be present");
    expect_u32(d.rp_pb, 8, "tRPpb");
    expect_u32(d.rc_pb, 8, "tRCpb");
    expect_u32(d.mw, 1, "MW");
    expect_u32(d.cacsh, 8, "tCACSH");
    expect_u32(d.cpded, 4, "tCPDED");
    expect_u32(d.ppd, 5, "tPPD");
    /* RDPRE raw=1 <2 -> 2; WRPRE raw=3 -> 4 */
    expect_u32(d.rdpost, 2, "tRDPOST");
    expect_u32(d.wrpost, 1, "tWRPOST");

    EXPECT(d.uclk_gt_fclk == 1, "UclkGtFclk");
    EXPECT(strcmp(d.wck_ck_ratio, "N/A") == 0, "WCK:CK N/A on DDR5");
    EXPECT(strcmp(d.refresh_mode, "FGR") == 0, "RefreshMode FGR: got %s", d.refresh_mode);
    expect_u32(d.fgr, 2, "FGR");
    EXPECT(strcmp(d.power_down_mode, "Full") == 0, "PowerDownMode Full");
    EXPECT(d.ecc_enabled, "ECC enabled");
    EXPECT(strcmp(d.burst_length, "BL16") == 0, "BL16");
    EXPECT(strcmp(d.burst_ctrl, "Dynamic BL/BC") == 0, "BurstCtrl dynamic");
    EXPECT(d.bgs, "BGS enabled (non-sentinel)");
    EXPECT(d.bgs_alt, "BGSAlt (bgs_alt0[7:4]>0)");
    EXPECT(strcmp(d.nitro_rx_tx_ctrl, "3/2/1") == 0, "Nitro rx/tx/ctrl: got %s",
           d.nitro_rx_tx_ctrl);
    EXPECT(strcmp(d.nitro_dly_mode, "rx:1 tx:1 ctrl:0") == 0, "Nitro modes: got %s",
           d.nitro_dly_mode);

    /* ranks: mask0 matches DR pattern, mask1 bits[9:2]=0xFF...>3 -> 1 rank counted?
     * 0x07FFFBFF: bits[9:2] = (0xFF>>2)&0xFF = 0x3F = 63 -> not <3, not sentinel
     * So only rank0 counted -> 1. */
    expect_u32(d.ranks[0], 1, "rank count DIMM0");

    /* frequency: ratio 30 * 100MHz BCLK * 2 = 6000 MT/s */
    /* tREFI ns = 57150 * 2000 / 6000 = 19050 */
    /* FGR mode -> displayed tRFC(ns) is tRFC2: 138*2000/6000 = 46 */

    /* address config */
    EXPECT(d.has_addr_cfg, "addr cfg present");
    expect_u32(d.num_bank_groups, 3, "num bank groups field");
    expect_u32(d.num_col, 5 + 5, "num col");
    expect_u32(d.num_row, 10 + 6, "num row");
}

static void test_absent_channel(void)
{
    umc_raw_regs_t raw;
    dram_channel_t d;
    memset(&raw, 0, sizeof(raw));
    memset(&d, 0, sizeof(d));

    /* channel disabled: bit 19 set */
    raw.enabled = 1u << 19;
    raw.dimm0_config = 0;
    raw.dimm1_config = 0;

    umc_regs_decode(&raw, true, &d);
    EXPECT(!d.present, "channel must be absent");
    EXPECT(!d.has_config, "no config decoded for absent channel");

    memset(&d, 0, sizeof(d));
    raw.enabled = 0;
    raw.dimm0_config = UINT32_MAX;
    raw.dimm1_config = UINT32_MAX;
    umc_regs_decode(&raw, true, &d);
    EXPECT(!d.present && !d.has_dimm[0] && !d.has_dimm[1],
           "all-ones DIMM sentinel is not presence");
    memset(&d, 0, sizeof(d));
    raw.enabled = UINT32_MAX;
    raw.dimm0_config = 1;
    umc_regs_decode(&raw, true, &d);
    EXPECT(!d.present, "all-ones UMC enable sentinel is invalid");
}

static void test_partial_umc_config(void)
{
    umc_raw_regs_t raw = {0};
    dram_channel_t d = {0};
    raw.dimm0_config = 1;
    raw.reg284 = UINT32_MAX;
    umc_regs_decode(&raw, true, &d);
    EXPECT(d.present && d.has_dimm[0], "optional Nitro failure preserves DIMM presence");
    EXPECT(!d.has_config, "invalid DDR5 config not presented as valid");
    memset(&d, 0, sizeof(d));
    umc_regs_decode(&raw, false, &d);
    EXPECT(d.present && d.has_config, "DDR5-only failure irrelevant on DDR4");
    memset(&d, 0, sizeof(d));
    raw.rank0_mask[0] = UINT32_MAX;
    umc_regs_decode(&raw, true, &d);
    EXPECT(d.present && !d.has_ranks, "unknown rank not mistaken for absent DIMM");
}

static void test_bgs_sentinel(void)
{
    umc_raw_regs_t raw;
    dram_channel_t d;
    memset(&raw, 0, sizeof(raw));
    memset(&d, 0, sizeof(d));
    raw.enabled = 0;
    raw.dimm0_config = 1;
    raw.bgs0 = 0x87654321u;
    raw.bgs1 = 0x87654321u;
    umc_regs_decode(&raw, true, &d);
    EXPECT(!d.bgs, "BGS off with both sentinels");
    EXPECT(!d.bgs_alt, "BGSAlt off");
}

static void test_ddr4_path(void)
{
    umc_raw_regs_t raw;
    dram_channel_t d;
    memset(&raw, 0, sizeof(raw));
    memset(&d, 0, sizeof(d));
    raw.enabled = 0;
    raw.cs0_cfg = 1;  /* DIMM0 CS0 enabled */
    raw.cs1_cfg = 1;  /* DIMM0 CS1 enabled -> DR */
    raw.dimm0_config = raw.cs0_cfg;
    raw.umcratio = (9u << 10) | (1u << 11) | (12u); /* 2T, GDM, ratio bits[7:0]=12 */
    /* DDR4 tRFC: 0x260 != 0x21060138 -> [10:0] / [21:11] */
    raw.trfc[0] = 0x00A30157u; /* RFC=0x157=343? bits10:0=0x157, bits21:11=0x14 */
    umc_regs_decode(&raw, false, &d);
    EXPECT(d.present, "DDR4 channel present via CS0");
    expect_u32(d.ranks[0], 2, "DDR4 DR via two chip selects");
}

static void test_electrical_decoders(void)
{
    char buf[48];
    EXPECT(strcmp(proc_odt_decode(12), "60.0 Ω") == 0, "ProcODT 12");
    EXPECT(strcmp(proc_odt_decode(0), "Hi-Z") == 0, "ProcODT 0");
    EXPECT(strcmp(proc_odt_decode(45), "N/A") == 0, "ProcODT invalid -> N/A");
    EXPECT(strcmp(dram_data_ds_decode(1), "40.0 Ω") == 0, "DramDS 1");
    EXPECT(strcmp(cad_bus_ds_decode(40), "40.0 Ω") == 0, "CADBUS 40");
    EXPECT(strcmp(proc_impedance_decode(0), "Off") == 0, "impedance 0");
    rtt_decode(0, buf, sizeof(buf));
    EXPECT(strcmp(buf, "Off") == 0, "RTT 0");
    rtt_decode(4, buf, sizeof(buf));
    EXPECT(strcmp(buf, "RZQ/4 (60 Ω)") == 0, "RTT 4: got %s", buf);
    rtt_decode(3, buf, sizeof(buf));
    EXPECT(strcmp(buf, "RZQ/3 (80 Ω)") == 0, "RTT 3: got %s", buf);
    rtt_decode(9, buf, sizeof(buf));
    EXPECT(strcmp(buf, "N/A") == 0, "RTT invalid");
}

static void test_aod_parse(void)
{
    /* Synthesize a Granite Ridge AOD table: zero 0x24BB bytes, plant the
     * MemClk u16 (3000 = 0x0BB8) at two places (last must win), then the
     * new-layout fields at last+4.. per the ported dictionary. */
    int len = 0x24BB;
    uint8_t *t = calloc(1, len);
    aod_mem_info_t info;

    int wrong = 4000;
    t[wrong] = 0xB8; t[wrong + 1] = 0x0B;
    int base = 8900;
    t[base] = 0xB8; t[base + 1] = 0x0B;
    int last = base + 104;
    /* cadbus at base+104: 40 ohm code 40 */
    uint32_t v;
    v = 40; memcpy(t + base + 104, &v, 4);
    v = 4;  memcpy(t + last + 4, &v, 4);   /* RttNomWr = RZQ/4 */
    v = 3;  memcpy(t + last + 8, &v, 4);   /* RttNomRd */
    v = 0;  memcpy(t + last + 12, &v, 4);  /* RttWr */
    v = 5;  memcpy(t + last + 16, &v, 4);  /* RttPark */
    v = 6;  memcpy(t + last + 20, &v, 4);  /* RttParkDqs */
    v = 14; memcpy(t + last + 132, &v, 4); /* ProcOdt (no-RMP layout!) */
    v = 30; memcpy(t + last + 136, &v, 4); /* ProcOdtPullDown */
    v = 1;  memcpy(t + last + 140, &v, 4); /* DramDataDrvStren */
    v = 30; memcpy(t + last + 144, &v, 4); /* ProcCsDs */
    v = 30; memcpy(t + last + 148, &v, 4); /* ProcCkDs */
    v = 30; memcpy(t + last + 152, &v, 4); /* ProcDataDrvStren */
    v = 28; memcpy(t + last + 156, &v, 4); /* ProcDqDsPullDown */

    /* has_rmp=true must NOT match these offsets (planted at no-RMP positions),
     * sanity should prefer the no-RMP candidate when both decode. */
    aod_mem_parse_granite_ridge(t, len, 3000, true /*patch*/, false /*no RMP*/, &info);
    EXPECT(info.available, "AOD parse available");
    EXPECT(info.base == base, "found LAST MCLK occurrence: base=%d", info.base);
    EXPECT(info.has_rtt_nom_wr && info.rtt_nom_wr_raw == 4, "RttNomWr=4");
    EXPECT(info.has_rtt_nom_rd && info.rtt_nom_rd_raw == 3, "RttNomRd=3");
    EXPECT(info.has_rtt_wr && info.rtt_wr_raw == 0, "RttWr=0");
    EXPECT(info.has_proc_odt && info.proc_odt_raw == 14, "ProcOdt=14");
    EXPECT(info.has_proc_odt_pd && info.proc_odt_pd_raw == 30, "ProcOdtPD=30");
    EXPECT(info.has_dram_data_ds && info.dram_data_ds_raw == 1, "DramDS=1");
    EXPECT(info.has_cad_bus_ds && info.cad_bus_ds_raw == 40, "CADBUS=40");
    EXPECT(aod_mem_info_sanity(&info), "sanity passes for planted table");

    /* Wrong MCLK hint must fail cleanly, not crash */
    aod_mem_info_t bad;
    aod_mem_parse_granite_ridge(t, len, 9999, true, false, &bad);
    EXPECT(!bad.available, "wrong MCLK -> unavailable");

    /* Zero MCLK hint -> unavailable with layout note */
    aod_mem_parse_granite_ridge(t, len, 0, true, false, &bad);
    EXPECT(!bad.available && strstr(bad.layout, "no MCLK") != NULL,
           "zero MCLK -> 'no MCLK' layout: %s", bad.layout);

    free(t);
}

/* ── unified PM table decoder tests ────────────────────────────────────
 * Layout registry: src/pm_layouts.c; golden values from live dumps and
 * gnr-smu fixtures (tests/fixtures/vermeer/, MIT, see LICENSE.gnr-smu). */

static void fill_gnr620205(float *t)
{
    memset(t, 0, 613 * sizeof(float));
    /* zone 0 — live 9950X DEBUG values */
    t[2] = 200.0f;  t[3] = 32.152691f;
    t[8] = 160.0f;  t[9] = 3.657917f;
    t[10] = 95.0f;  t[11] = 54.221508f;
    t[63] = 225.0f; t[64] = 11.75f;          /* confirmed EDC current */
    t[16] = 1.2f;   t[18] = 1.0f;  t[19] = 0.9f;
    t[20] = 25.0f;  t[21] = 4.0f;  t[22] = 1.0f; t[23] = 0.5f;
    t[26] = 32.162151f;                       /* socket power */
    /* SVI3 block @48, stride 5: VID, V, I, I2, temp */
    for (int r = 0; r < 3; r++) {
        t[48 + r * 5] = 0.90f + 0.01f * r;    /* VID      */
        t[49 + r * 5] = 0.91f + 0.01f * r;    /* voltage  */
        t[50 + r * 5] = 30.0f + r;            /* current  */
        t[52 + r * 5] = 55.0f + r;            /* VRM temp */
    }
    t[71] = 2000.0f; t[75] = 3000.0f; t[79] = 3000.0f;
    t[83] = 1.1f;
    t[259] = 0.75f; t[261] = 0.75f; t[269] = 0.85f; t[271] = 0.92f;
    for (int i = 0; i < 16; i++) {
        t[301 + i] = 0.05f + 0.01f * i;       /* core power    */
        t[317 + i] = 0.85f + 0.005f * i;      /* core voltage  */
        t[333 + i] = 45.0f + i;               /* core temp     */
        t[349 + i] = 3.5f + 0.05f * i;        /* core clock    */
        t[365 + i] = 2.0f;                    /* activity/eff  */
        t[381 + i] = 1.0f + 0.1f * i;         /* C0  %         */
        t[397 + i] = 2.0f + 0.1f * i;         /* CC1 %         */
        t[413 + i] = 96.5f - 0.2f * i;        /* CC6 %         */
    }
    t[445] = 5.7f;                            /* configured Fmax */
    t[595] = 50.0f; t[596] = 49.0f;           /* CCD local temp */
    t[611] = 48.0f; t[612] = 48.0f;
}

static void test_pm_gnr620205_golden(void)
{
    float t[613];
    smu_metrics_t m;
    int refused = -1;
    fill_gnr620205(t);

    const pm_layout_t *L = pm_table_decode(0x620205, t, 613, 16, &m, &refused);
    EXPECT(L && strcmp(L->name, "Granite Ridge Dual-CCD") == 0, "layout name");
    EXPECT(refused == 0, "fused check must pass on golden table");
    EXPECT(m.has_ppt_limit && fabsf(m.ppt_limit_w - 200.0f) < 0.01f, "PPT limit %.2f", m.ppt_limit_w);
    EXPECT(fabsf(m.ppt_w - 32.152691f) < 0.01f, "PPT current %.4f", m.ppt_w);
    EXPECT(m.has_tdc_limit && fabsf(m.tdc_limit_a - 160.0f) < 0.01f, "TDC limit");
    EXPECT(m.has_tdc_current && fabsf(m.tdc_current_a - 3.657917f) < 0.01f, "TDC current");
    EXPECT(m.has_thermal_limit && fabsf(m.thermal_limit_c - 95.0f) < 0.01f, "Thermal limit");
    EXPECT(m.has_tctl && fabsf(m.tctl_c - 54.221508f) < 0.01f, "Tctl from PM 11");
    EXPECT(m.has_edc_limit && fabsf(m.edc_limit_a - 225.0f) < 0.01f, "EDC limit");
    EXPECT(m.has_edc_current && fabsf(m.edc_current_a - 11.75f) < 0.01f, "EDC current");
    EXPECT(m.has_socket_power && fabsf(m.package_power_w - 32.162f) < 0.01f, "socket power 26");
    EXPECT(fabsf(m.vid - 0.9f) < 0.005f, "VID agg 19 = %.3f", m.vid);
    EXPECT(fabsf(m.fclk_mhz - 2000.0f) < 0.5f, "FCLK");
    EXPECT(fabsf(m.uclk_mhz - 3000.0f) < 0.5f, "UCLK");
    EXPECT(fabsf(m.mclk_mhz - 3000.0f) < 0.5f, "MCLK");
    EXPECT(fabsf(m.vddp - 0.85f) < 0.005f, "VDDP 269");
    EXPECT(fabsf(m.vcore - 0.92f) < 0.005f, "VCORE 271");
    EXPECT(fabsf(m.vdd_misc - 0.92f) < 0.005f, "VDD_MISC 58 (MISC VID)");
    EXPECT(m.core_power_count == 16, "core power count %d", m.core_power_count);
    EXPECT(fabsf(m.core_power_w[5] - 0.10f) < 0.005f, "core power [5]");
    EXPECT(fabsf(m.core_voltages[15] - 0.925f) < 0.005f, "core volt [15]");
    /* Confirmed Granite Ridge SMU clock block, in GHz. */
    EXPECT(m.core_clocks_count == 16, "core clock count %d", m.core_clocks_count);
    for (int i = 0; i < 16; i++)
        EXPECT(fabsf(m.core_clocks_ghz[i] - (3.5f + 0.05f * i)) < 0.001f,
               "core %d clock %.3f", i, m.core_clocks_ghz[i]);
    EXPECT(fabsf(m.core_clock_mhz - 4250.0f) < 0.5f, "aggregate max clock MHz");
    EXPECT(m.has_ccd_local[0] && fabsf(m.ccd_local_c[0] - 50.0f) < 0.01f,
           "CCD0 local temperature");
    EXPECT(m.has_ccd_local[1] && fabsf(m.ccd_local_c[1] - 49.0f) < 0.01f,
           "CCD1 local temperature");
    EXPECT(m.core_res_count == 16, "residency count %d", m.core_res_count);
    for (int i = 0; i < 16; i++) {
        EXPECT(m.core_c0_pct[i] == t[381+i], "GNR C0 lane %d",i);
        EXPECT(m.core_cc1_pct[i] == t[397+i], "GNR CC1 lane %d",i);
        EXPECT(m.core_cc6_pct[i] == t[413+i], "GNR CC6 lane %d",i);
        float sum = m.core_c0_pct[i] + m.core_cc1_pct[i] + m.core_cc6_pct[i];
        EXPECT(sum > 94.0f && sum < 106.0f, "core %d residency sum %.2f", i, sum);
    }
}

static void test_pm_unsupported_bounds_nan(void)
{
    float t[613];
    smu_metrics_t m;
    int refused = 0;

    /* Unknown version → no layout, nothing decoded, NO fallback */
    fill_gnr620205(t);
    const pm_layout_t *L = pm_table_decode(0x00000042, t, 613, 16, &m, &refused);
    EXPECT(L == NULL, "unknown version must be unsupported");
    EXPECT(!m.has_ppt_limit && m.fclk_mhz == 0.0f && m.core_voltages_count == 0,
           "unknown version must leave everything unavailable");

    /* Truncated table: scalars beyond the cut stay unavailable, per-core
     * blocks (base 301) are refused entirely rather than invented */
    fill_gnr620205(t);
    L = pm_table_decode(0x620205, t, 200, 16, &m, &refused);
    EXPECT(L != NULL, "version still supported");
    EXPECT(m.has_socket_power, "socket power 26 inside truncation");
    EXPECT(m.vddp == 0.0f, "vddp 269 outside truncation must be N/A");
    EXPECT(refused == 1, "per-core refused on truncated table");
    EXPECT(m.core_power_count == 0 && m.core_voltages_count == 0,
           "truncated per-core counts must be 0");

    /* NaN / Inf / out-of-range scalars never surface */
    fill_gnr620205(t);
    t[2] = NAN; t[3] = INFINITY; t[11] = NAN; t[63] = 70000.0f;
    pm_table_decode(0x620205, t, 613, 16, &m, &refused);
    EXPECT(!m.has_ppt_limit, "NaN limit rejected");
    EXPECT(m.ppt_w == 0.0f, "Inf current rejected");
    EXPECT(!m.has_tctl, "NaN Tctl rejected");
    EXPECT(!m.has_edc_limit, "implausible EDC limit rejected");

    /* NaN lane: row stays listed, cell becomes 0 → UI renders N/A */
    fill_gnr620205(t);
    t[333 + 7] = NAN;
    pm_table_decode(0x620205, t, 613, 16, &m, &refused);
    EXPECT(m.core_temps_c[7] == 0.0f, "NaN temp lane zeroed for UI");
}

static void test_pm_gnr620105_single(void)
{
    float t[457];
    smu_metrics_t m;
    int refused = -1;
    memset(t, 0, sizeof(t));
    t[2] = 162.0f; t[3] = 20.0f; t[8] = 120.0f; t[9] = 2.0f;
    t[10] = 89.0f; t[11] = 40.0f; t[63] = 180.0f;
    t[20] = 18.0f;                       /* pkg power (single-CCD) */
    t[71] = 2100.0f; t[75] = 3200.0f; t[79] = 3200.0f;
    for (int i = 0; i < 8; i++) {
        t[309 + i] = 0.88f + 0.005f * i; /* voltage (309, NOT author 301) */
        t[317 + i] = 40.0f + i;          /* temp     */
        t[325 + i] = 3.6f + 0.05f * i;   /* clock    */
        t[333 + i] = 0.2f + 0.05f * i;   /* power    */
        t[341 + i] = 8.0f;               /* C0 */
        t[349 + i] = 92.0f;              /* documented complement */
        t[357 + i] = 16.0f;              /* provisional overlapping block */
    }
    const pm_layout_t *L = pm_table_decode(0x620105, t, 457, 8, &m, &refused);
    EXPECT(L != NULL && refused == 0, "single-CCD layout + fused check");
    EXPECT(m.core_voltages_count == 8, "X3D volt count %d", m.core_voltages_count);
    EXPECT(fabsf(m.core_voltages[0] - 0.88f) < 0.005f, "X3D volt base must be 309");
    EXPECT(fabsf(m.core_power_w[1] - 0.25f) < 0.005f, "X3D power base 333");
    EXPECT(m.core_res_count == 8 && m.core_c0_count == 8 && m.core_cc1_count == 8,
           "9800X3D documented residency extent");
    EXPECT(m.core_cc6_count == 0, "provisional CC6 must stay unavailable");
    EXPECT(m.core_c0_pct[0] == 8.0f && m.core_cc1_pct[0] == 92.0f,
           "9800X3D exact C0 and CC1 lanes");
    t[341] = NAN;
    pm_table_read(0x620105, t, 457, 8, &m);
    EXPECT(isnan(m.core_c0_pct[0]) && m.core_c0_pct[1] == 8.0f,
           "invalid residency lane is unavailable, not zero percent");
    EXPECT(m.vddp == 0.0f, "VDDP@269 conflicted → N/A");
    EXPECT(m.has_socket_power && fabsf(m.package_power_w - 18.0f) < 0.01f,
           "X3D socket power @20");
}

static int load_fixture(const char *rel, float *t, int max)
{
    char paths[2][512];
    snprintf(paths[0], sizeof(paths[0]), "%s", rel);
    snprintf(paths[1], sizeof(paths[1]), "%s/%s",
             getenv("TUXTEST_DIR") ? getenv("TUXTEST_DIR") : ".", rel);
    for (int i = 0; i < 2; i++) {
        FILE *f = fopen(paths[i], "rb");
        if (!f) continue;
        int n = (int)fread(t, sizeof(float), (size_t)max, f);
        fclose(f);
        return n;
    }
    return -1;
}

static void test_pm_vermeer_fixture(void)
{
    float t[372];
    smu_metrics_t m;
    int refused = -1;
    int n = load_fixture("tests/fixtures/vermeer/idle_01.bin", t, 372);
    if (n != 372) {
        printf("SKIP vermeer fixture (not found, got %d)\n", n);
        return;
    }
    const pm_layout_t *L = pm_table_decode(0x380905, t, n, 6, &m, &refused);
    EXPECT(L != NULL && refused == 0, "5600X layout accepted on validated fixture");
    EXPECT(m.has_socket_power && fabsf(m.package_power_w - 26.938f) < 0.05f,
           "socket power (RAPL-validated index 1) = %.3f", m.package_power_w);
    EXPECT(m.vid == 0.0f, "legacy VID index 10 not trusted");
    EXPECT(fabsf(m.fclk_mhz - 1800.0f) < 1.0f, "FCLK 48");
    EXPECT(!m.has_tctl, "Vermeer tctl must stay unmapped (index 11 is not °C)");
    EXPECT(!m.has_ppt_limit, "Vermeer limits unpublished → N/A");
    /* slots 2-3 fused: 6 present cores; Linux core 2 = SMU slot 4 */
    EXPECT(m.core_voltages_count == 6, "5600X volt count %d", m.core_voltages_count);
    EXPECT(fabsf(m.core_voltages[2] - 0.9392f) < 0.005f,
           "linux core2 must map to slot 4 (0.9392V), got %.4f", m.core_voltages[2]);
    EXPECT(fabsf(m.core_temps_c[2] - 38.18f) < 0.1f, "slot-mapped temp");
    for (int i = 0; i < m.core_res_count; i++) {
        float sum = m.core_c0_pct[i] + m.core_cc1_pct[i] + m.core_cc6_pct[i];
        EXPECT(sum > 98.0f && sum < 102.0f, "5600X core %d residency sum %.2f", i, sum);
    }

    /* Fail-closed: a mapped slot reading zero disagrees with the fused
     * layout → refuse per-core entirely */
    float bad[372];
    memcpy(bad, t, sizeof(bad));
    bad[172 + 4] = 0.0f;                 /* present slot core-2 power zero */
    refused = -1;
    pm_table_decode(0x380905, bad, 372, 6, &m, &refused);
    EXPECT(refused == 1 && m.core_voltages_count == 0,
           "must refuse per-core on slot-map mismatch");
    memcpy(bad, t, sizeof(bad));
    bad[172 + 2] = 5.0f;                 /* fused slot non-zero */
    refused = -1;
    pm_table_decode(0x380905, bad, 372, 6, &m, &refused);
    EXPECT(refused == 1, "must refuse inconsistent liveness blocks");
    /* Synthetic eight-core topology: all eight slots consistently live. */
    memcpy(bad, t, sizeof(bad));
    for (int s = 2; s <= 3; s++) {
        bad[172+s] = t[172];
        bad[180+s] = t[180];
        bad[188+s] = t[188];
        bad[212+s] = t[212];
    }
    pm_table_decode(0x380905, bad, 372, 8, &m, &refused);
    EXPECT(refused == 0 && m.core_voltages_count == 8, "eight-core Vermeer topology");
    pm_table_decode(0x380905, bad, 372, 6, &m, &refused);
    EXPECT(refused == 1, "reject physical core count mismatch");
}

static void dbg_cb(void *ctx, const char *fmt, ...)
{
    char *buf = (char *)ctx;
    size_t off = strlen(buf);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + off, 65536 - off, fmt, ap);
    va_end(ap);
}

static void test_pm_debug_emit(void)
{
    float t[613];
    char buf[65536];
    fill_gnr620205(t);
    buf[0] = '\0';
    pm_debug_emit(dbg_cb, buf, 0x620205, t, 613, 16);
    EXPECT(strstr(buf, "Granite Ridge Dual-CCD") != NULL, "debug: layout name");
    EXPECT(strstr(buf, "confirmed") != NULL, "debug: confirmed rows");
    EXPECT(strstr(buf, "CANDIDATE") != NULL, "debug: candidate rows shown");
    EXPECT(strstr(buf, "CONFLICTED") != NULL ||
           strstr(buf, "conflict") != NULL, "debug: conflicts listed");
    EXPECT(strstr(buf, "0x0008") != NULL, "debug: byte offset of index 2");
    buf[0] = '\0';
    pm_debug_emit(dbg_cb, buf, 0x00000001, t, 613, 16);
    EXPECT(strstr(buf, "UNSUPPORTED") != NULL, "debug: unsupported version");
}

/* Numeric excerpts of public Ryzen 7700 dumps, issues #6 and #13.
 * These are sparse regression inputs, not complete hardware captures. */
static void test_pm_raphael_7700(void)
{
    static const float power[2][8] = {
        {0.450024f,0.461927f,0.289495f,0.311207f,0.319584f,0.280015f,0.279945f,0.295571f},
        {0.350948f,0.437722f,0.151856f,0.401139f,0.302023f,0.296835f,0.268005f,0.388257f}
    };
    static const float voltage[2][8] = {
        {0.835767f,0.834020f,0.815947f,0.835139f,0.826659f,0.827743f,0.823187f,0.833129f},
        {0.849485f,0.853004f,0.827368f,0.856375f,0.846085f,0.825674f,0.835426f,0.858843f}
    };
    static const float temp[2][8] = {
        {36.400066f,36.117146f,35.884861f,35.809658f,35.480450f,35.680817f,35.575035f,36.063839f},
        {38.023869f,37.955849f,37.450180f,37.604713f,37.212414f,37.406029f,37.306087f,37.893200f}
    };
    static const float clock[2][8] = {
        {3.786225f,3.773430f,3.650134f,3.761799f,3.730394f,3.712947f,3.672238f,3.733885f},
        {4.063813f,4.093552f,3.904513f,4.087178f,4.025582f,3.885398f,3.923628f,4.057441f}
    };
    static const float c0[2][8] = {
        {7.538797f,5.349051f,1.170268f,2.101538f,1.801311f,0.833142f,1.280575f,1.480402f},
        {6.661434f,4.697521f,1.832794f,2.703058f,1.763438f,2.764059f,2.253128f,2.672031f}
    };
    static const float b341[2][8] = {
        {92.461220f,94.650955f,98.829735f,97.898460f,98.198685f,99.166840f,98.719421f,98.519600f},
        {70.905754f,94.063271f,38.019485f,97.216782f,81.946381f,66.441544f,63.681084f,97.309616f}
    };
    static const float b349[2][8] = {
        {0},
        {22.432819f,1.239188f,60.147739f,0.080167f,16.290215f,30.795467f,34.065800f,0.018353f}
    };
    static const float rail[2][4] = {
        {5.041712f,14.003204f,6.694435f,7.363881f},
        {5.123826f,15.320994f,6.825328f,7.507863f}
    };
    static const int indices[] = {49,54,58,59};
    static const int metrics[] = {PM_M_SVI3_VDD_POWER,PM_M_SVI3_SOC_POWER,PM_M_SVI3_MISC_CURR,PM_M_SVI3_MISC_POWER};
    for (int d = 0; d < 2; d++) {
        float t[426] = {0};
        smu_metrics_t m;
        int refused = -1;
        memcpy(t+293,power[d],sizeof(power[d]));
        memcpy(t+301,voltage[d],sizeof(voltage[d]));
        memcpy(t+309,temp[d],sizeof(temp[d]));
        memcpy(t+317,clock[d],sizeof(clock[d]));
        memcpy(t+333,c0[d],sizeof(c0[d]));
        memcpy(t+341,b341[d],sizeof(b341[d]));
        memcpy(t+349,b349[d],sizeof(b349[d]));
        for (int j=0;j<4;j++) t[indices[j]]=rail[d][j];
        const pm_layout_t *L = pm_table_decode(0x540104,t,426,8,&m,&refused);
        EXPECT(L != NULL && refused == 0, "7700 snapshot %d layout",d);
        if (!L) continue;
        EXPECT(m.core_res_count == 8,"7700 residency count %d",m.core_res_count);
        for (int i=0;i<8;i++) {
            EXPECT(fabsf(m.core_cc6_pct[i]-b349[d][i])<0.001f,"7700 snapshot %d core %d third lane",d,i);
            EXPECT(fabsf(m.core_c0_pct[i]-c0[d][i])<0.001f,"7700 snapshot %d core %d C0 lane",d,i);
            EXPECT(fabsf(m.core_cc1_pct[i]-b341[d][i])<0.001f,"7700 snapshot %d core %d CC1 lane",d,i);
            /* Real SMU snapshots need not sum to exactly 100 percent.
             * Snapshot 1/core 5 sums to 100.001070 before float rounding. */
            EXPECT(fabsf(m.core_c0_pct[i]+m.core_cc1_pct[i]+m.core_cc6_pct[i]-100.0f)<0.01f,"7700 snapshot %d core %d residency sum",d,i);
        }
        for (int j=0;j<4;j++) {
            bool found=false;
            for (size_t k=0;k<L->field_count;k++) {
                const pm_field_t *f=&L->fields[k];
                if (f->metric==metrics[j] && f->index==indices[j] && f->confidence==PM_CONFIRMED) found=true;
            }
            EXPECT(found,"7700 SVI3 mapping %d",indices[j]);
        }
    }
}

static void test_pm_unverified_legacy(void)
{
    float t[426] = {0};
    smu_metrics_t normal, uv;
    t[3] = 50.0f;
    t[268] = 0.95f;
    t[269] = 1.05f;
    t[275] = 1.2f;
    pm_table_read(0x540104, t, 426, 8, &normal);
    pm_table_read_unverified(0x540104, t, 426, &uv);
    EXPECT(normal.ppt_w == 50.0f && uv.ppt_w == 0.0f, "confirmed PPT stays separate");
    EXPECT(fabsf(normal.vddp - 0.95f) < 0.001f && uv.vddp == 0.0f, "correct Raphael VDDP index 268; reject 269");
    EXPECT(normal.vid == 0.0f && fabsf(uv.vid - 1.2f) < 0.001f, "legacy VID explicitly unverified");
    pm_table_read_unverified(0x540104, t, 100, &uv);
    EXPECT(uv.vddp == 0.0f && uv.vid == 0.0f, "unverified bounds");
    t[177] = 1.1f; t[183] = 45.0f;
    pm_table_read_unverified(0x380904, t, 426, &uv);
    EXPECT(uv.core_voltages_count > 0 && fabsf(uv.core_voltages[0]-1.1f)<0.001f, "legacy raw voltage lane");
    EXPECT(uv.core_temps_count > 0 && fabsf(uv.core_temps_c[0]-45.0f)<0.001f, "legacy raw temperature lane");
    /* Preserve exactly the upstream lane ranges, including the second CCD.
     * Synthetic data checks indexing, not physical sensor identity. */
    const struct { uint32_t version; int volt, temp, lanes; } legacy[] = {
        {0x380804, 185, 201, 16}, {0x380805, 188, 204, 16},
        {0x380904, 177, 183, 6}
    };
    for (unsigned k = 0; k < sizeof(legacy)/sizeof(legacy[0]); k++) {
        memset(t, 0, sizeof(t));
        int v = legacy[k].volt, c = legacy[k].temp, n = legacy[k].lanes;
        t[1] = 45.0f; t[44] = 1.05f; t[11] = 40.0f;
        for (int j = 0; j < n; j++) {
            t[v+j] = 0.9f + j*0.01f;
            t[c+j] = 40.0f + j;
        }
        t[c+n] = 70.0f; /* plausible but outside the original block */
        pm_table_read_unverified(legacy[k].version, t, 426, &uv);
        EXPECT(uv.core_voltages_count == n, "legacy voltage count %x", legacy[k].version);
        EXPECT(uv.core_temps_count == n, "legacy temperature count %x", legacy[k].version);
        for (int j = 0; j < n; j++) {
            EXPECT(fabsf(uv.core_voltages[j]-t[v+j]) < 0.001f, "legacy voltage %x lane %d", legacy[k].version,j);
            EXPECT(fabsf(uv.core_temps_c[j]-t[c+j]) < 0.001f, "legacy temperature %x lane %d", legacy[k].version,j);
        }
        EXPECT(uv.ppt_w == 0.0f && uv.vsoc==0.0f && !uv.has_iod_hotspot, "legacy scalar %x", legacy[k].version);
        pm_table_read(legacy[k].version, t, 426, n, &normal);
        EXPECT(normal.core_voltages_count == 0 && normal.core_temps_count == 0, "legacy arrays isolated %x", legacy[k].version);
        pm_table_read_unverified(legacy[k].version, t, c+1, &uv);
        EXPECT(uv.core_temps_count == 1, "truncated legacy array %x", legacy[k].version);
    }
    memset(t, 0, sizeof(t));
    t[11]=40.0f; t[44]=1.05f; t[125]=0.95f;
    pm_table_read_unverified(0x240903, t, 426, &uv);
    EXPECT(!uv.has_iod_hotspot && uv.vsoc==0.0f && uv.vddp==0.0f, "Matisse conflicted scalars excluded");
    memset(t, 0, sizeof(t));
    t[11] = 45.0f;
    pm_table_read(0x540004, t, 426, 16, &normal);
    pm_table_read_unverified(0x540004, t, 426, &uv);
    EXPECT(!normal.has_iod_hotspot && !uv.has_iod_hotspot &&
           normal.has_tctl, "Raphael index 11 is package temperature, not IOD");
    pm_table_read_unverified(0x540005, t, 426, &uv);
    EXPECT(!uv.has_iod_hotspot, "Raphael IOD fallback is exact-version only");
    pm_table_read_unverified(0x540104, t, 426, &uv);
    EXPECT(!uv.has_iod_hotspot, "Raphael single-CCD Tctl is not IOD");
    pm_table_read_unverified(0x123456, t, 426, &uv);
    EXPECT(uv.vddp == 0.0f && uv.vid == 0.0f, "unverified unknown table");
}

/* Baseline: upstream ffd12bf Linux/src/pm_table.c, all 15 explicit versions.
 * Corrected indices and confidence paths are pinned here, independently of
 * runtime registry traversal. Synthetic inputs do not validate sensor identity.
 * Intentionally excluded: RAPHAEL_540104:SOCKET_POWER, RAPHAEL_540004:SOCKET_POWER (no defensible replacement). */
static void test_all_legacy_scalar_maps(void)
{
#define LEGACY_SCALAR(ver, idx, field, value, uv) \
    {ver, idx, offsetof(smu_metrics_t, field), value, uv, #field}
    static const struct {
        uint32_t version; int index; size_t offset; float value;
        int unverified; const char *name;
    } cases[] = {
        /* VERMEER_380804 */
        LEGACY_SCALAR(0x380804, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380804, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380804, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380804, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x380804, 137, vddp, 1.1f, false),
        LEGACY_SCALAR(0x380804, 138, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x380804, 139, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x380804, 40, vcore, 1.1f, true),
        LEGACY_SCALAR(0x380804, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x380804, 29, package_power_w, 45.0f, true),
        /* VERMEER_380805 */
        LEGACY_SCALAR(0x380805, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380805, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380805, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380805, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x380805, 137, vddp, 1.1f, false),
        LEGACY_SCALAR(0x380805, 138, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x380805, 139, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x380805, 39, vcore, 1.1f, true),
        LEGACY_SCALAR(0x380805, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x380805, 29, package_power_w, 45.0f, true),
        /* VERMEER_380904 */
        LEGACY_SCALAR(0x380904, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380904, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380904, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380904, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x380904, 137, vddp, 1.1f, false),
        LEGACY_SCALAR(0x380904, 138, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x380904, 139, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x380904, 40, vcore, 1.1f, true),
        LEGACY_SCALAR(0x380904, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x380904, 29, package_power_w, 45.0f, true),
        /* VERMEER_380905 */
        LEGACY_SCALAR(0x380905, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380905, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380905, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x380905, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x380905, 137, vddp, 1.1f, false),
        LEGACY_SCALAR(0x380905, 138, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x380905, 139, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x380905, 39, vcore, 1.1f, true),
        LEGACY_SCALAR(0x380905, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x380905, 1, package_power_w, 45.0f, false),
        /* CEZANNE_400005 */
        LEGACY_SCALAR(0x400005, 29, iod_hotspot_c, 45.0f, true),
        LEGACY_SCALAR(0x400005, 409, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x400005, 410, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x400005, 411, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x400005, 102, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x400005, 565, vddp, 1.1f, false),
        LEGACY_SCALAR(0x400005, 98, vcore, 1.1f, true),
        LEGACY_SCALAR(0x400005, 28, vid, 1.1f, true),
        LEGACY_SCALAR(0x400005, 5, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x400005, 38, package_power_w, 45.0f, true),
        /* RAPHAEL_540104 */
        LEGACY_SCALAR(0x540104, 11, tctl_c, 45.0f, false),
        LEGACY_SCALAR(0x540104, 70, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540104, 74, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540104, 78, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540104, 52, vsoc, 1.1f, false),
        LEGACY_SCALAR(0x540104, 259, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x540104, 261, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x540104, 268, vddp, 1.1f, false),
        LEGACY_SCALAR(0x540104, 271, vcore, 1.1f, true),
        LEGACY_SCALAR(0x540104, 275, vid, 1.1f, true),
        LEGACY_SCALAR(0x540104, 3, ppt_w, 45.0f, false),
        /* RAPHAEL_540004 */
        LEGACY_SCALAR(0x540004, 11, iod_hotspot_c, 45.0f, 2),
        LEGACY_SCALAR(0x540004, 56, vdd_misc, 1.1f, true),
        LEGACY_SCALAR(0x540004, 70, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540004, 74, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540004, 78, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x540004, 82, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x540004, 259, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x540004, 261, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x540004, 268, vddp, 1.1f, false),
        LEGACY_SCALAR(0x540004, 271, vcore, 1.1f, true),
        LEGACY_SCALAR(0x540004, 275, vid, 1.1f, true),
        LEGACY_SCALAR(0x540004, 3, ppt_w, 45.0f, false),
        /* MATISSE_240903 */
        LEGACY_SCALAR(0x240903, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240903, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240903, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240903, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x240903, 125, vddp, 1.1f, false),
        LEGACY_SCALAR(0x240903, 126, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x240903, 39, vcore, 1.1f, true),
        LEGACY_SCALAR(0x240903, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x240903, 1, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x240903, 29, package_power_w, 45.0f, true),
        /* MATISSE_240803 */
        LEGACY_SCALAR(0x240803, 48, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240803, 50, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240803, 51, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x240803, 44, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x240803, 125, vddp, 1.1f, false),
        LEGACY_SCALAR(0x240803, 126, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x240803, 40, vcore, 1.1f, true),
        LEGACY_SCALAR(0x240803, 10, vid, 1.1f, true),
        LEGACY_SCALAR(0x240803, 1, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x240803, 29, package_power_w, 45.0f, true),
        /* RENOIR_370003 */
        LEGACY_SCALAR(0x370003, 29, iod_hotspot_c, 45.0f, true),
        LEGACY_SCALAR(0x370003, 371, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370003, 372, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370003, 373, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370003, 101, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x370003, 527, vddp, 1.1f, 2),
        LEGACY_SCALAR(0x370003, 97, vcore, 1.1f, true),
        LEGACY_SCALAR(0x370003, 28, vid, 1.1f, true),
        LEGACY_SCALAR(0x370003, 5, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x370003, 38, package_power_w, 45.0f, true),
        /* RENOIR_370005 */
        LEGACY_SCALAR(0x370005, 29, iod_hotspot_c, 45.0f, true),
        LEGACY_SCALAR(0x370005, 378, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370005, 379, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370005, 380, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x370005, 101, vsoc, 1.1f, 2),
        LEGACY_SCALAR(0x370005, 534, vddp, 1.1f, 2),
        LEGACY_SCALAR(0x370005, 97, vcore, 1.1f, true),
        LEGACY_SCALAR(0x370005, 28, vid, 1.1f, true),
        LEGACY_SCALAR(0x370005, 5, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x370005, 38, package_power_w, 45.0f, true),
        /* GRANITE_620205 */
        LEGACY_SCALAR(0x620205, 11, tctl_c, 45.0f, false),
        LEGACY_SCALAR(0x620205, 58, vdd_misc, 1.1f, false),
        LEGACY_SCALAR(0x620205, 71, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620205, 75, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620205, 79, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620205, 83, vsoc, 1.1f, false),
        LEGACY_SCALAR(0x620205, 259, vddg_iod, 1.1f, false),
        LEGACY_SCALAR(0x620205, 261, vddg_ccd, 1.1f, false),
        LEGACY_SCALAR(0x620205, 269, vddp, 1.1f, false),
        LEGACY_SCALAR(0x620205, 271, vcore, 1.1f, false),
        LEGACY_SCALAR(0x620205, 19, vid, 1.1f, false),
        LEGACY_SCALAR(0x620205, 3, ppt_w, 45.0f, false),
        LEGACY_SCALAR(0x620205, 26, package_power_w, 45.0f, false),
        /* GRANITE_620105 */
        LEGACY_SCALAR(0x620105, 11, tctl_c, 45.0f, false),
        LEGACY_SCALAR(0x620105, 58, vdd_misc, 1.1f, false),
        LEGACY_SCALAR(0x620105, 71, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620105, 75, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620105, 79, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x620105, 83, vsoc, 1.1f, false),
        LEGACY_SCALAR(0x620105, 259, vddg_iod, 1.1f, true),
        LEGACY_SCALAR(0x620105, 261, vddg_ccd, 1.1f, true),
        LEGACY_SCALAR(0x620105, 18, vcore, 1.1f, false),
        LEGACY_SCALAR(0x620105, 275, vid, 1.1f, true),
        LEGACY_SCALAR(0x620105, 3, ppt_w, 45.0f, false),
        LEGACY_SCALAR(0x620105, 20, package_power_w, 45.0f, false),
        /* RAVEN_1E0004 */
        LEGACY_SCALAR(0x1E0004, 11, iod_hotspot_c, 45.0f, 2),
        LEGACY_SCALAR(0x1E0004, 166, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x1E0004, 167, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x1E0004, 168, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x1E0004, 65, vsoc, 1.1f, false),
        LEGACY_SCALAR(0x1E0004, 60, vddp, 1.1f, false),
        LEGACY_SCALAR(0x1E0004, 61, vcore, 1.1f, 2),
        LEGACY_SCALAR(0x1E0004, 57, vid, 1.1f, true),
        LEGACY_SCALAR(0x1E0004, 5, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x1E0004, 38, package_power_w, 45.0f, true),
        /* HAWK_POINT_4C0009 */
        LEGACY_SCALAR(0x4C0009, 89, fclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x4C0009, 93, uclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x4C0009, 97, mclk_mhz, 1600.0f, false),
        LEGACY_SCALAR(0x4C0009, 111, vsoc, 1.1f, false),
        LEGACY_SCALAR(0x4C0009, 477, vddp, 1.1f, false),
        LEGACY_SCALAR(0x4C0009, 28, vid, 1.1f, true),
        LEGACY_SCALAR(0x4C0009, 3, ppt_w, 45.0f, true),
        LEGACY_SCALAR(0x4C0009, 38, package_power_w, 45.0f, true),
    };
#undef LEGACY_SCALAR
    float table[1024];
    smu_metrics_t normal, uv;
    for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); i++) {
        memset(table, 0, sizeof(table));
        table[cases[i].index] = cases[i].value;
        pm_table_read(cases[i].version, table, 1024, 16, &normal);
        pm_table_read_unverified(cases[i].version, table, 1024, &uv);
        float actual, trusted;
        memcpy(&trusted, (const char *)&normal + cases[i].offset, sizeof(trusted));
        memcpy(&actual, (const char *)(cases[i].unverified ? &uv : &normal) + cases[i].offset, sizeof(actual));
        if (cases[i].unverified == 2) {
            EXPECT(actual == 0.0f && trusted == 0.0f, "excluded legacy %x %s index %d", cases[i].version,cases[i].name,cases[i].index);
            continue;
        }
        EXPECT(fabsf(actual-cases[i].value)<0.001f, "legacy %x %s index %d", cases[i].version,cases[i].name,cases[i].index);
        if (cases[i].unverified)
            EXPECT(trusted == 0.0f, "legacy %x %s isolated", cases[i].version,cases[i].name);
    }
    memset(table, 0, sizeof(table));
    for (int j=0; j<16; j++) { table[163+j]=1.0f+j*0.01f; table[179+j]=40.0f+j; }
    pm_table_read_unverified(0x240803, table, 1024, &uv);
    EXPECT(uv.core_voltages_count==16 && uv.core_temps_count==16, "Matisse dual CCD legacy counts");
    for (int j=0; j<16; j++) {
        EXPECT(fabsf(uv.core_voltages[j]-table[163+j])<0.001f, "Matisse voltage slot %d", j);
        EXPECT(fabsf(uv.core_temps_c[j]-table[179+j])<0.001f, "Matisse temp slot %d", j);
    }
}

/* Pin the trusted core geometry for every legacy version with validated
 * or documented voltage/temperature arrays. Other four versions are
 * covered by raw-slot tests. Hawk Point adds documented arrays. */
static void test_all_legacy_core_maps(void)
{
    static const struct { uint32_t version; int n, p, v, t, c; } cases[] = {
        {0x620205,16,301,317,333,349},
        {0x620105,8,333,309,317,325},
        {0x540004,16,293,309,325,341},
        {0x540104,8,293,301,309,317},
        {0x380905,8,172,180,188,212},
        {0x400005,8,200,208,216,240},
        {0x240903,8,147,155,163,187},
        {0x370003,8,192,200,208,232},
        {0x370005,8,199,207,215,239},
        {0x1E0004,4,96,104,108,-1},
        {0x4C0009,8,200,208,216,240}
    };
    float table[1024];
    smu_metrics_t m;
    for (size_t i=0; i<sizeof(cases)/sizeof(cases[0]); i++) {
        memset(table,0,sizeof(table));
        int n=cases[i].n, p=cases[i].p, v=cases[i].v, t=cases[i].t, c=cases[i].c;
        for (int j=0;j<n;j++) {
            table[p+j]=5.0f+j;
            table[v+j]=0.9f+j*0.01f;
            table[t+j]=40.0f+j;
            if(c>=0) table[c+j]=3.0f+j*0.05f;
        }
        int refused=-1;
        pm_table_decode(cases[i].version,table,1024,n,&m,&refused);
        EXPECT(refused==0 && m.core_voltages_count==n && m.core_temps_count==n, "legacy core counts %x",cases[i].version);
        for(int j=0;j<n;j++) {
            EXPECT(fabsf(m.core_voltages[j]-table[v+j])<0.001f, "legacy core voltage %x/%d",cases[i].version,j);
            EXPECT(fabsf(m.core_temps_c[j]-table[t+j])<0.001f, "legacy core temp %x/%d",cases[i].version,j);
            if(c>=0) EXPECT(fabsf(m.core_clocks_ghz[j]-table[c+j])<0.001f, "legacy core clock %x/%d",cases[i].version,j);
        }
        if(cases[i].version!=0x380905) {
            table[p]=0.0f;
            if(c>=0) table[c]=0.0f;
            pm_table_decode(cases[i].version,table,1024,n,&m,&refused);
            EXPECT(refused==0 && m.core_voltages_count==n && fabsf(m.core_voltages[0]-table[v])<0.001f, "idle core not fused %x",cases[i].version);
        }
    }
}

static void test_rejected_legacy_mappings(void)
{
    float t[1024] = {0};
    smu_metrics_t normal, uv;
    const uint32_t vermeer[] = {0x380804,0x380805,0x380904,0x380905};
    t[1]=45; t[11]=48; t[269]=1.05f;
    for (unsigned i=0;i<sizeof(vermeer)/sizeof(vermeer[0]);i++) {
        pm_table_read_unverified(vermeer[i],t,1024,&uv);
        EXPECT(uv.ppt_w==0 && !uv.has_iod_hotspot,"rejected Vermeer scalar %x",vermeer[i]);
    }
    pm_table_read_unverified(0x240803,t,1024,&uv);
    EXPECT(!uv.has_iod_hotspot,"rejected Matisse IOD dual");
    pm_table_read_unverified(0x240903,t,1024,&uv);
    EXPECT(!uv.has_iod_hotspot,"rejected Matisse IOD single");
    pm_table_read_unverified(0x620105,t,1024,&uv);
    EXPECT(uv.vddp==0,"rejected Granite single VDDP");
    t[3]=45; t[275]=1.1f; t[82]=1.2f;
    pm_table_read_unverified(0x540005,t,1024,&uv);
    EXPECT(uv.ppt_w==0 && uv.vid==0 && uv.vsoc==0,"no legacy fallback for new Raphael layout");
    memset(t,0,sizeof(t));
    t[74]=1500; t[78]=3000; t[268]=0.95f; t[269]=1.15f;
    pm_table_read(0x540104,t,1024,8,&normal);
    EXPECT(normal.uclk_mhz==1500 && normal.mclk_mhz==3000,"Raphael 2:1 clock ordering");
    EXPECT(fabsf(normal.vddp-0.95f)<0.001f,"Raphael corrected VDDP");
}

static void test_cross_audit_offsets(void)
{
    float table[2048] = {0};
    smu_metrics_t m;
    const struct { uint32_t version; int f,u,m; } clocks[] = {
        {0x5C0002,101,106,111},{0x5C0003,101,106,111},
        {0x5C0102,101,106,111},{0x5C0103,101,106,111},
        {0x5C0202,101,106,111},{0x5C0203,103,108,113},
        {0x5C0302,101,106,111},{0x5C0303,103,108,113},
        {0x5C0402,103,108,113},{0x5C0403,103,108,113},
        {0x240503,48,50,51},{0x240603,48,50,51},{0x240703,48,50,51}
    };
    for (unsigned i=0;i<sizeof(clocks)/sizeof(clocks[0]);i++) {
        memset(table,0,sizeof(table));
        table[clocks[i].f]=1800; table[clocks[i].u]=1500; table[clocks[i].m]=3000;
        pm_table_read(clocks[i].version,table,2048,8,&m);
        EXPECT(m.fclk_mhz==1800 && m.uclk_mhz==1500 && m.mclk_mhz==3000,
               "ZS exact clock offsets %x",clocks[i].version);
    }
    memset(table,0,sizeof(table));
    table[474]=0.95f; table[477]=1.05f; table[110]=1.1f; table[111]=1.2f;
    pm_table_read(0x4C0008,table,2048,8,&m);
    EXPECT(fabsf(m.vddp-0.95f)<0.001f && fabsf(m.vsoc-1.1f)<0.001f,"Phoenix 0008 exact rails");
    pm_table_read(0x4C0009,table,2048,8,&m);
    EXPECT(fabsf(m.vddp-1.05f)<0.001f && fabsf(m.vsoc-1.2f)<0.001f,"Phoenix 0009 exact rails");
}

static void test_audited_rail_offsets(void)
{
    const struct { uint32_t version; int soc, vddp; } cases[] = {
        {0x380804, 45, 137},
        {0x380805, 45, 137},
        {0x380904, 45, 137},
        {0x380905, 45, 137},
        {0x240803, 45, 125},
        {0x240903, 45, 125},
        {0x400005, 103, 565},
        {0x370003, 102, 529},
        {0x370004, 102, 529},
        {0x370005, 102, 539},
        {0x540004, 52, 268},
    };
    float table[1024];
    smu_metrics_t normal;
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        memset(table,0,sizeof(table));
        table[cases[i].soc]=1.15f;
        table[cases[i].vddp]=0.95f;
        pm_table_read(cases[i].version,table,1024,8,&normal);
        EXPECT(fabsf(normal.vsoc-1.15f)<0.001f,"audited VSOC %x",cases[i].version);
        EXPECT(fabsf(normal.vddp-0.95f)<0.001f,"audited VDDP %x",cases[i].version);
    }
}

static void test_raphael_profile_registry(void)
{
    const pm_layout_t *L = pm_layout_lookup(0x540104);
    const int metrics[] = {PM_M_CORE_VOLTAGE, PM_M_CORE_TEMP, PM_M_CORE_CLK,
        PM_M_CORE_EFF_CLK, PM_M_CORE_C0};
    const int bases[] = {301,309,317,325,333};
    for (unsigned j=0;j<sizeof(metrics)/sizeof(metrics[0]);j++) {
        bool found=false;
        for (size_t i=0;i<L->field_count;i++) {
            const pm_field_t *f=&L->fields[i];
            if (f->metric==metrics[j] && f->index==bases[j] &&
                f->count==8 && f->confidence==PM_CONFIRMED) found=true;
        }
        EXPECT(found,"profile validated block %d",bases[j]);
    }
    float table[426]={0};
    smu_metrics_t normal, uv;
    table[26]=88; table[61]=150;
    pm_table_read(0x540104,table,426,8,&normal);
    pm_table_read_unverified(0x540104,table,426,&uv);
    EXPECT(normal.has_socket_power && normal.package_power_w==88,"Raphael socket power 26");
    EXPECT(!normal.has_edc_limit && !uv.has_edc_limit,"EDC candidate not promoted");
}

static void test_registry_invariants(void)
{
    EXPECT(pm_layout_count() == 85, "expected registry coverage");
    for (int i=0;i<pm_layout_count();i++) {
        const pm_layout_t *L=pm_layout_at(i);
        EXPECT(L && pm_layout_lookup(L->version)==L,"unique version at %d",i);
        if (!L) continue;
        for (size_t j=0;j<L->field_count;j++) {
            const pm_field_t *f=&L->fields[j];
            EXPECT(f->count>0 && f->stride>0 &&
                   ((size_t)f->index+(f->count-1u)*f->stride+1u)*sizeof(float)<=L->size_bytes,
                   "field bounds %x metric %u",L->version,f->metric);
            EXPECT(f->confidence<=PM_REJECTED && f->metric<PM_M__COUNT &&
                   f->source && f->source[0],"field provenance %x metric %u",L->version,f->metric);
            if (f->confidence!=PM_CONFIRMED && f->confidence!=PM_SOURCE_DOCUMENTED) continue;
            for (size_t k=j+1;k<L->field_count;k++) {
                const pm_field_t *g=&L->fields[k];
                if (g->metric!=f->metric) continue;
                EXPECT(g->confidence!=PM_CONFIRMED && g->confidence!=PM_SOURCE_DOCUMENTED,
                       "duplicate trusted metric %x/%u",L->version,f->metric);
            }
        }
    }
}

static void test_remaining_conflicts(void)
{
    const pm_layout_t *L = pm_layout_lookup(0x380905);
    int rejected=0;
    for (size_t i=0;i<L->field_count;i++) {
        const pm_field_t *f=&L->fields[i];
        if ((f->metric==PM_M_PPT_CURRENT || f->metric==PM_M_IOD_HOTSPOT) &&
            f->confidence==PM_REJECTED) rejected++;
    }
    EXPECT(rejected==2,"exact Vermeer rejected identities");
    float table[1024]={0};
    smu_metrics_t normal, uv;
    table[61]=1.05f;
    pm_table_read(0x1E0004,table,1024,4,&normal);
    pm_table_read_unverified(0x1E0004,table,1024,&uv);
    EXPECT(normal.vcore==0 && uv.vcore==0,"Raven ambiguous VCORE excluded");
    memset(table,0,sizeof(table));
    for (int j=0;j<8;j++) {
        table[147+j]=2.0f;
        table[155+j]=1.0f;
        table[163+j]=40.0f;
        table[187+j]=3.5f;
    }
    int refused=0;
    pm_table_decode(0x240803,table,1024,16,&normal,&refused);
    EXPECT(refused && normal.core_voltages_count==0 && normal.core_clocks_count==0,
           "Matisse dual CCD refuses undocumented geometry");
}

static void test_alternative_table_sizes(void)
{
    static const struct { uint32_t version; int bytes; } cases[] = {
        {0x1e0001, 0x568},
        {0x1e0003, 0x578},
        {0x370000, 0x794},
        {0x370001, 0x884},
        {0x370002, 0x88c},
        {0x370003, 0x8ac},
        {0x370004, 0x8ac},
        {0x5d0009, 0xd54},
        {0x5d000b, 0xd54},
    };
    float table[1024] = {0};
    smu_metrics_t m;
    for (size_t i=0; i<sizeof(cases)/sizeof(cases[0]); i++) {
        const pm_layout_t *L = pm_layout_lookup(cases[i].version);
        EXPECT(L != NULL, "alternate table layout exists");
        if (!L) continue;
        int idx = -1;
        for (size_t j=0; j<L->field_count; j++)
            if (L->fields[j].metric == PM_M_FCLK &&
                L->fields[j].confidence == PM_SOURCE_DOCUMENTED) idx=L->fields[j].index;
        EXPECT(idx >= 0 && idx < cases[i].bytes/4, "FCLK in alternate table");
        if (idx < 0 || idx >= cases[i].bytes/4) continue;
        memset(table,0,sizeof(table));
        table[idx]=1600.0f;
        EXPECT(pm_table_decode(cases[i].version,table,cases[i].bytes/4,0,&m,NULL)==L,
               "alternate size accepted");
        EXPECT(m.fclk_mhz==1600.0f,"in-bounds FCLK survives size disagreement");
        pm_table_decode(cases[i].version,table,idx,0,&m,NULL);
        EXPECT(m.fclk_mhz==0.0f,"out-of-bounds FCLK absent");
    }
    const pm_layout_t *vg=pm_layout_lookup(0x3f0000);
    EXPECT(vg && vg->core_slots==4 && vg->max_cores==4,"Van Gogh physical topology");
}

int main(void)
{
    test_alternative_table_sizes();
    test_remaining_conflicts();
    test_registry_invariants();
    test_raphael_profile_registry();
    test_audited_rail_offsets();
    test_cross_audit_offsets();
    test_rejected_legacy_mappings();
    test_all_legacy_core_maps();
    test_all_legacy_scalar_maps();
    test_pm_unverified_legacy();
    test_ddr5_primary();
    test_absent_channel();
    test_partial_umc_config();
    test_bgs_sentinel();
    test_ddr4_path();
    test_electrical_decoders();
    test_aod_parse();
    test_pm_gnr620205_golden();
    test_pm_unsupported_bounds_nan();
    test_pm_gnr620105_single();
    test_pm_vermeer_fixture();
    test_pm_raphael_7700();
    test_pm_debug_emit();
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
