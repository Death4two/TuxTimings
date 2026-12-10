#include "dram.h"
#include "util.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#define SMN_PATH "/sys/kernel/ryzen_smu_drv/smn"

/* Set when any SMN access fails during the current dram_read_timings() call;
 * results are then discarded rather than shown as real zeros. */
static bool smn_failed;

/* Read one SMN register. Returns 1 on success, 0 on failure (*val = 0). */
static int read_smn_ok(uint32_t address, uint32_t *val)
{
    *val = 0;
    FILE *f = fopen(SMN_PATH, "r+b");
    if (!f) return 0;
    /* Write address (little-endian) */
    uint8_t buf[4];
    buf[0] = (uint8_t)(address);
    buf[1] = (uint8_t)(address >> 8);
    buf[2] = (uint8_t)(address >> 16);
    buf[3] = (uint8_t)(address >> 24);
    if (fwrite(buf, 1, 4, f) != 4) { fclose(f); return 0; }
    if (fflush(f) != 0) { fclose(f); return 0; }
    /* Read back value */
    rewind(f);
    if (fread(buf, 1, 4, f) != 4) { fclose(f); return 0; }
    fclose(f);
    *val = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) |
           ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    return 1;
}

/* Convenience wrapper: records failure in smn_failed, returns 0 on error. */
static uint32_t read_smn(uint32_t address)
{
    uint32_t v;
    if (!read_smn_ok(address, &v))
        smn_failed = true;
    return v;
}

/*
 * Find the first populated UMC channel (ZenStates-Core style): channels are
 * spaced 1 << 20 apart in SMN space on Zen2/3 (DDR4) and Zen4/5 (DDR5).
 * A channel is used when bit 19 of 0x50DF0 is clear and a DIMM is present
 * (bit 0 of 0x50000 or 0x50008); 0xFFFFFFFF means the UMC is absent.
 * Returns 1 and sets *offset on success, 0 if SMN is unreadable.
 */
static int find_umc_offset(uint32_t *offset)
{
    int any_read = 0;
    for (uint32_t ch = 0; ch < 8; ch++) {
        uint32_t off = ch << 20;
        uint32_t cfg;
        if (!read_smn_ok(off | 0x50DF0, &cfg))
            continue;
        any_read = 1;
        if (cfg == 0xFFFFFFFFu)
            continue;               /* UMC instance absent */
        if (bit_slice(cfg, 19, 19))
            continue;               /* channel disabled */
        /* ZenStates-Core: only use a channel with a DIMM present
         * (bit 0 of 0x50000 / 0x50008 = chip-select base enabled) */
        uint32_t cs0 = 0, cs1 = 0;
        read_smn_ok(off | 0x50000, &cs0);
        read_smn_ok(off | 0x50008, &cs1);
        if (!bit_slice(cs0, 0, 0) && !bit_slice(cs1, 0, 0))
            continue;
        *offset = off;
        return 1;
    }
    if (!any_read)
        return 0;
    /* No channel identified via 0x50DF0: fall back to UMC0 if its timing
     * register looks populated (previous behaviour). */
    uint32_t t;
    if (read_smn_ok(0x50204, &t) && t != 0 && t != 0xFFFFFFFFu) {
        *offset = 0;
        return 1;
    }
    return 0;
}

static float to_nanoseconds(uint32_t cycles, float freq_mhz)
{
    if (freq_mhz <= 0) return 0;
    float ns = (float)cycles * 2000.0f / freq_mhz;
    if (ns > (float)cycles) ns /= 2.0f;
    return ns;
}

/* Common timing extraction from SMN registers — shared between DDR4 and DDR5 */
static void read_common_timings(uint32_t offset, dram_timings_t *d)
{
    uint32_t reg50204 = read_smn(offset | 0x50204);
    uint32_t reg50208 = read_smn(offset | 0x50208);
    uint32_t reg5020C = read_smn(offset | 0x5020C);
    uint32_t reg50210 = read_smn(offset | 0x50210);
    uint32_t reg50214 = read_smn(offset | 0x50214);
    uint32_t reg50218 = read_smn(offset | 0x50218);
    uint32_t reg5021C = read_smn(offset | 0x5021C);
    uint32_t reg50220 = read_smn(offset | 0x50220);
    uint32_t reg50224 = read_smn(offset | 0x50224);
    uint32_t reg50228 = read_smn(offset | 0x50228);
    uint32_t reg50230 = read_smn(offset | 0x50230);
    uint32_t reg50234 = read_smn(offset | 0x50234);
    uint32_t reg50250 = read_smn(offset | 0x50250);
    uint32_t reg50254 = read_smn(offset | 0x50254);
    uint32_t reg50258 = read_smn(offset | 0x50258);
    uint32_t reg502A4 = read_smn(offset | 0x502A4);

    d->tcl     = bit_slice(reg50204, 5, 0);
    d->trcd_rd = bit_slice(reg50204, 21, 16);
    d->trcd_wr = bit_slice(reg50204, 29, 24);
    d->tras    = bit_slice(reg50204, 14, 8);
    d->trp     = bit_slice(reg50208, 21, 16);
    d->trc     = bit_slice(reg50208, 7, 0);

    d->trrds   = bit_slice(reg5020C, 4, 0);
    d->trrdl   = bit_slice(reg5020C, 12, 8);
    d->tfaw    = bit_slice(reg50210, 7, 0);
    d->rtp     = bit_slice(reg5020C, 28, 24);
    d->wtrs    = bit_slice(reg50214, 12, 8);
    d->wtrl    = bit_slice(reg50214, 22, 16);
    d->tcwl    = bit_slice(reg50214, 5, 0);
    d->twr     = bit_slice(reg50218, 7, 0);

    d->trc_page = bit_slice(reg5021C, 31, 20);

    d->rdrd_scl = bit_slice(reg50220, 29, 24);
    d->rdrd_sc  = bit_slice(reg50220, 19, 16);
    d->rdrd_sd  = bit_slice(reg50220, 11, 8);
    d->rdrd_dd  = bit_slice(reg50220, 3, 0);

    d->wrwr_scl = bit_slice(reg50224, 29, 24);
    d->wrwr_sc  = bit_slice(reg50224, 19, 16);
    d->wrwr_sd  = bit_slice(reg50224, 11, 8);
    d->wrwr_dd  = bit_slice(reg50224, 3, 0);

    d->rdwr = bit_slice(reg50228, 13, 8);
    d->wrrd = bit_slice(reg50228, 3, 0);
    d->refi = bit_slice(reg50230, 15, 0);

    d->mod_pda = bit_slice(reg50234, 29, 24);
    d->mrd_pda = bit_slice(reg50234, 21, 16);
    d->mod     = bit_slice(reg50234, 13, 8);
    d->mrd     = bit_slice(reg50234, 5, 0);

    d->stag    = bit_slice(reg50250, 26, 16);
    d->stag_sb = bit_slice(reg50250, 8, 0);

    d->cke = bit_slice(reg50254, 28, 24);
    d->xp  = bit_slice(reg50254, 5, 0);

    d->phy_wrd = bit_slice(reg50258, 26, 24);
    d->phy_rdl = bit_slice(reg50258, 23, 16);
    d->phy_wrl = bit_slice(reg50258, 15, 8);

    d->wrpre = bit_slice(reg502A4, 10, 8);
    d->rdpre = bit_slice(reg502A4, 2, 0);
}

static void read_ddr5_timings(uint32_t offset, dram_timings_t *d)
{

    /* Ratio -> frequency */
    uint32_t ratio_reg = read_smn(offset | 0x50200);
    float ratio = bit_slice(ratio_reg, 15, 0) / 100.0f;
    float mem_freq = ratio * 200.0f;
    d->frequency_hint_mhz = mem_freq;

    /* GDM, Cmd2T, PowerDown */
    d->gdm_enabled = bit_slice(ratio_reg, 18, 18) == 1;
    uint32_t cmd2t_bit = bit_slice(ratio_reg, 17, 17);
    snprintf(d->cmd2t, sizeof(d->cmd2t), "%s", cmd2t_bit ? "2T" : "1T");
    uint32_t refresh_reg = read_smn(offset | 0x5012C);
    d->power_down_enabled = bit_slice(refresh_reg, 28, 28) == 1;

    read_common_timings(offset, d);

    /* RFC - DDR5: choose first non-default from 4 registers */
    uint32_t trfc_regs[4];
    trfc_regs[0] = read_smn(offset | 0x50260);
    trfc_regs[1] = read_smn(offset | 0x50264);
    trfc_regs[2] = read_smn(offset | 0x50268);
    trfc_regs[3] = read_smn(offset | 0x5026C);
    uint32_t trfc_reg = 0;
    for (int i = 0; i < 4; i++) {
        if (trfc_regs[i] != 0x00C00138) { trfc_reg = trfc_regs[i]; break; }
    }
    /* All four at the default value: it is the real setting (ZenStates-Core). */
    if (trfc_reg == 0) trfc_reg = trfc_regs[0];
    if (trfc_reg) {
        d->rfc  = bit_slice(trfc_reg, 15, 0);
        d->rfc2 = bit_slice(trfc_reg, 31, 16);
    }

    /* RFCsb */
    uint32_t rfcsb_regs[4];
    rfcsb_regs[0] = bit_slice(read_smn(offset | 0x502C0), 10, 0);
    rfcsb_regs[1] = bit_slice(read_smn(offset | 0x502C4), 10, 0);
    rfcsb_regs[2] = bit_slice(read_smn(offset | 0x502C8), 10, 0);
    rfcsb_regs[3] = bit_slice(read_smn(offset | 0x502CC), 10, 0);
    for (int i = 0; i < 4; i++) {
        if (rfcsb_regs[i] != 0) { d->rfcsb = rfcsb_regs[i]; break; }
    }

    /* Nanosecond conversions */
    d->trefi_ns  = to_nanoseconds(d->refi, mem_freq);
    d->trfc_ns   = to_nanoseconds(d->rfc, mem_freq);
    d->trfc2_ns  = to_nanoseconds(d->rfc2, mem_freq);
    d->trfcsb_ns = to_nanoseconds(d->rfcsb, mem_freq);
}

static void read_ddr4_timings(uint32_t offset, dram_timings_t *d)
{

    /*
     * DDR4 frequency ratio / flags (aligned with ZenStates-Core):
     *   - ratio: bits 0..7, scaled by /3.0, then *200 -> effective MT/s
     *   - Cmd2T: bit 10
     *   - GDM:   bit 11
     */
    uint32_t ratio_reg = read_smn(offset | 0x50200);
    float ratio = (float)bit_slice(ratio_reg, 7, 0) / 3.0f;
    float mem_freq = ratio * 200.0f;
    d->frequency_hint_mhz = mem_freq;

    uint32_t cmd2t_bit = bit_slice(ratio_reg, 10, 10);
    snprintf(d->cmd2t, sizeof(d->cmd2t), "%s", cmd2t_bit ? "2T" : "1T");
    d->gdm_enabled = bit_slice(ratio_reg, 11, 11) == 1;
    uint32_t refresh_reg = read_smn(offset | 0x5012C);
    d->power_down_enabled = bit_slice(refresh_reg, 28, 28) == 1;

    read_common_timings(offset, d);

    /* RFC - DDR4: first non-default from 2 registers */
    uint32_t trfc0 = read_smn(offset | 0x50260);
    uint32_t trfc1 = read_smn(offset | 0x50264);
    uint32_t trfc_reg = (trfc0 != trfc1) ? ((trfc0 != 0x21060138) ? trfc0 : trfc1) : trfc0;
    if (trfc_reg) {
        d->rfc  = bit_slice(trfc_reg, 10, 0);
        d->rfc2 = bit_slice(trfc_reg, 21, 11);
    }

    /* Nanosecond conversions (DDR4 path) */
    d->trefi_ns  = to_nanoseconds(d->refi, mem_freq);
    d->trfc_ns   = to_nanoseconds(d->rfc, mem_freq);
    d->trfc2_ns  = to_nanoseconds(d->rfc2, mem_freq);
}

void dram_read_timings(int codename_index, dram_timings_t *out)
{
    memset(out, 0, sizeof(*out));

    int ddr5;
    switch (codename_index) {
    case 20: case 21: /* Raphael (Ryzen 7000), Phoenix (Ryzen 7040/8040) — Zen4 DDR5 */
    case 22: case 24: /* Strix Point / Hawk Point — Zen5/Zen4c DDR5 */
    case 23:          /* Granite Ridge (Ryzen 9000) — Zen5 DDR5 */
        ddr5 = 1;
        break;
    case 2:  /* Renoir (APU, DDR4/LPDDR4) */
    case 3:  /* Picasso (APU, DDR4) */
    case 7:  /* Raven Ridge (APU, DDR4) */
    case 8:  /* Raven Ridge 2 (APU, DDR4) */
    case 14: /* Cezanne (APU, DDR4) */
    case 16: /* Dali (APU, DDR4) */
    case 17: /* Lucienne (APU, DDR4/LPDDR4) */
    case 4: case 9: case 10: case 12: case 18: case 19:
        /* Matisse, Summit, Pinnacle, Vermeer, Naples, Chagall (DDR4) */
        ddr5 = 0;
        break;
    default:
        return;
    }

    uint32_t offset;
    if (!find_umc_offset(&offset))
        return; /* SMN unavailable: leave everything zeroed, no fake flags */

    smn_failed = false;
    if (ddr5)
        read_ddr5_timings(offset, out);
    else
        read_ddr4_timings(offset, out);

    /* Any failed SMN read makes the snapshot untrustworthy: report nothing
     * (cmd2t stays "" so the UI shows a dash) instead of zeros as data. */
    if (smn_failed)
        memset(out, 0, sizeof(*out));
}
