// SPDX-License-Identifier: GPL-2.0
/*
 * aod_voltages.c — AMD AOD (Overclocking Data) memory voltage reader
 *
 * Locates the AMD AOD SystemMemory OperationRegion by parsing ACPI SSDT tables,
 * maps it with memremap, then exposes voltage candidates via sysfs at:
 *   /sys/kernel/aod_voltages/scan       — all float-range values in DSPD
 *   /sys/kernel/aod_voltages/mem_vddio  — MemVddio (VDD)
 *   /sys/kernel/aod_voltages/mem_vddq   — MemVddq
 *   /sys/kernel/aod_voltages/mem_vpp    — MemVpp
 *   /sys/kernel/aod_voltages/full_raw   — entire AOD region (binary; read in chunks)
 *
 * Offsets for the named voltages are set via module parameters after
 * identifying them from the scan output:
 *   modprobe aod_voltages off_vddio=N off_vddq=N off_vpp=N
 * On Family 19h APUs (e.g. Ryzen 8700G Hawk Point) also use:
 *   modprobe aod_voltages family_variant=hawk_point
 *
 * Scan lists u32 values that look like millivolts. Tune the mV window with:
 *   modprobe aod_voltages scan_mv_min=400 scan_mv_max=3500
 * (defaults: 500–3000; widen max for boards with high DRAM voltage mode.)
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/sysfs.h>
#include <linux/kobject.h>
#include <linux/acpi.h>
#include <linux/io.h>
#include <linux/memremap.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/ioport.h>
#include <linux/mm.h>       /* region_intersects */
#include <asm/processor.h>  /* boot_cpu_data */

MODULE_LICENSE("GPL");
MODULE_AUTHOR("TuxTimings");
MODULE_DESCRIPTION("AMD AOD memory voltage reader");
MODULE_VERSION("0.6");

/*
 * Some vendors/AGESA revisions ship the AOD SSDT under different OEM Table IDs.
 * ZenStates-Core recognizes at least:
 *   - "AOD     "
 *   - "AMD AOD"
 *   - "CB-01   " (Lenovo)
 *
 * We do not hard-filter by OEM Table ID anymore; we scan SSDTs for the AOD
 * OperationRegion signatures directly (AODE/AODT).
 */

/*
 * Layout of the AODE OperationRegion (from SSDT9 Field definition):
 *   OUTB  1568 bits = 196 bytes  (offset    0)  — SMI output buffer
 *   AQVS    32 bits =   4 bytes  (offset  196)
 *   SCMI    32 bits =   4 bytes  (offset  200)
 *   SCMD    32 bits =   4 bytes  (offset  204)
 *   DSPD 68128 bits = 8516 bytes (offset  208)  — XMP/timing profiles
 *   RESV    96 bits =  12 bytes  (offset 8724)
 *   RMPD  1120 bits = 140 bytes  (offset 8736)
 *   WCNS  4096 bits = 512 bytes  (offset 8876)  — OC settings/voltages
 *   ...
 *
 * ZenStates-Core Granite Ridge AOD offsets are absolute from AODE start:
 *   MemVddio = 9084  (WCNS + 208)
 *   MemVddq  = 9088  (WCNS + 212)
 *   MemVpp   = 9092  (WCNS + 216)
 */
#define AOD_REGION_SIZE  0x24BB /* upper bound on how much we map */
#define WCNS_OFFSET      8876
#define WCNS_SIZE        512
/* Scan the full mapped region to catch data in any field */
#define SCAN_START       4      /* skip first 4 bytes (status/version) */

/*
 * Voltages are stored as unsigned 32-bit integers in millivolts.
 * e.g. 1550 mV = 0x0000060E, 1800 mV = 0x00000708
 * Default filter range for scan; override at runtime with scan_mv_min / scan_mv_max.
 */
#define MV_SCAN_DEFAULT_MIN  500U
#define MV_SCAN_DEFAULT_MAX  3000U

/*
 * AML byte patterns for:
 *   OpRegion (AODE, SystemMemory, ...)
 *   OpRegion (AODT, SystemMemory, ...)
 *
 *   5B 80        — DefOpRegion opcode
 *   41 4F 44 45  — NameSeg 'AODE' (or 'AODT')
 *   00           — RegionSpace = SystemMemory
 */
static const u8 aode_pattern[] = { 0x5B, 0x80, 0x41, 0x4F, 0x44, 0x45, 0x00 };
static const u8 aodt_pattern[] = { 0x5B, 0x80, 0x41, 0x4F, 0x44, 0x54, 0x00 };

static void *aod_base;          /* remapped AOD region          */
static size_t aod_len;          /* bytes mapped at aod_base     */
static struct kobject *aod_kobj;

/* Scan window (millivolts): which u32 values count as voltage candidates in `scan`. */
static uint scan_mv_min = MV_SCAN_DEFAULT_MIN;
static uint scan_mv_max = MV_SCAN_DEFAULT_MAX;

module_param(scan_mv_min, uint, 0644);
MODULE_PARM_DESC(scan_mv_min,
    "Minimum mV for sysfs scan (default 500; lower e.g. 300 to experiment)");
module_param(scan_mv_max, uint, 0644);
MODULE_PARM_DESC(scan_mv_max,
    "Maximum mV for sysfs scan (default 3000; raise for exotic OC / BIOS ranges)");

/* Module parameters: byte offsets of each voltage in the AODE region.
 * -1 = unset. Unset offsets get family/codename-specific defaults at load;
 * each one is handled independently, so overriding one keeps the others'
 * defaults. Override if scan shows different offsets on your board. */
static int off_vddio = -1;
static int off_vddq = -1;
static int off_vpp = -1;
static int off_cpu_vddio = -1;

module_param(off_vddio, int, 0644);
MODULE_PARM_DESC(off_vddio,     "Byte offset of MemVddio (VDD) in AOD region");
module_param(off_vddq, int, 0644);
MODULE_PARM_DESC(off_vddq,      "Byte offset of MemVddq in AOD region");
module_param(off_vpp, int, 0644);
MODULE_PARM_DESC(off_vpp,       "Byte offset of MemVpp in AOD region");
module_param(off_cpu_vddio, int, 0644);
MODULE_PARM_DESC(off_cpu_vddio, "Byte offset of CPU VDDIO in AOD region (ApuVddio)");

/* True if a 4-byte read at offset lies entirely inside the mapped region. */
static bool offset_valid(int offset)
{
    return offset >= 0 && aod_len >= 4 && (size_t)offset <= aod_len - 4;
}

/* Read a u32 millivolt value from the AOD region at byte offset. */
static u32 read_mv(int offset)
{
    u32 v;

    if (!aod_base || !offset_valid(offset))
        return 0;
    memcpy(&v, (u8 *)aod_base + offset, 4);
    return v;
}

/* sysfs: scan — list all millivolt-range integers in the AOD region with their offsets */
static ssize_t scan_show(struct kobject *kobj,
                         struct kobj_attribute *attr, char *buf)
{
    ssize_t len = 0;
    int     i, found = 0;

    if (!aod_base)
        return scnprintf(buf, PAGE_SIZE, "error: AOD region not mapped\n");

    len += scnprintf(buf + len, PAGE_SIZE - len,
                     "offset  hex     field  value\n"
                     "------  ------  -----  -------\n");

    for (i = SCAN_START; offset_valid(i); i += 4) {
        u32 mv = read_mv(i);

        if (mv < scan_mv_min || mv > scan_mv_max)
            continue;

        const char *field =
            (i <  196) ? "OUTB" :
            (i <  208) ? "CTRL" :
            (i < 8724) ? "DSPD" :
            (i < 8736) ? "RESV" :
            (i < 8876) ? "RMPD" :
            (i < 9388) ? "WCNS" : "TAIL";
        len += scnprintf(buf + len, PAGE_SIZE - len,
                         "%6d  0x%04X  %-4s  %u mV (%u.%03u V)\n",
                         i, i, field, mv, mv / 1000, mv % 1000);
        found++;

        if (len >= PAGE_SIZE - 64)
            break;
    }

    if (!found)
        len += scnprintf(buf + len, PAGE_SIZE - len,
                         "(no voltage-range values found)\n");
    return len;
}

static ssize_t show_named(struct kobject *kobj,
                           struct kobj_attribute *attr,
                           char *buf, int offset)
{
    u32 mv;

    if (!aod_base)
        return scnprintf(buf, PAGE_SIZE, "error: not mapped\n");
    if (!offset_valid(offset))
        return scnprintf(buf, PAGE_SIZE,
                         "unset — reload with: modprobe aod_voltages off_vddio=N ...\n");

    mv = read_mv(offset);
    return scnprintf(buf, PAGE_SIZE, "%u mV (%u.%03u V)\n",
                     mv, mv / 1000, mv % 1000);
}

static ssize_t mem_vddio_show(struct kobject *k, struct kobj_attribute *a, char *b)
{ return show_named(k, a, b, off_vddio); }

static ssize_t mem_vddq_show(struct kobject *k, struct kobj_attribute *a, char *b)
{ return show_named(k, a, b, off_vddq); }

static ssize_t mem_vpp_show(struct kobject *k, struct kobj_attribute *a, char *b)
{ return show_named(k, a, b, off_vpp); }

static ssize_t cpu_vddio_show(struct kobject *k, struct kobj_attribute *a, char *b)
{ return show_named(k, a, b, off_cpu_vddio); }

/*
 * full_raw — binary read of entire mapped AOD region (supports partial reads / seek).
 * Example:  hexdump -C /sys/kernel/aod_voltages/full_raw
 */
static ssize_t full_raw_read(struct file *filp, struct kobject *kobj,
                             const struct bin_attribute *attr, char *buf,
                             loff_t off, size_t count)
{
    if (!aod_base)
        return -ENODEV;
    if (off < 0 || off >= aod_len)
        return 0;
    if (count > aod_len - off)
        count = aod_len - off;
    memcpy(buf, (u8 *)aod_base + off, count);
    return count;
}

static struct bin_attribute bin_attr_full_raw = {
    .attr = { .name = "full_raw", .mode = 0400 },
    .size = 0,  /* set to aod_len before the file is created */
    .read = full_raw_read,
};

static struct kobj_attribute scan_attr      = __ATTR_RO(scan);
static struct kobj_attribute vddio_attr     = __ATTR_RO(mem_vddio);
static struct kobj_attribute vddq_attr      = __ATTR_RO(mem_vddq);
static struct kobj_attribute vpp_attr       = __ATTR_RO(mem_vpp);
static struct kobj_attribute cpu_vddio_attr = __ATTR_RO(cpu_vddio);

static struct attribute *aod_attrs[] = {
    &scan_attr.attr,
    &vddio_attr.attr,
    &vddq_attr.attr,
    &vpp_attr.attr,
    &cpu_vddio_attr.attr,
    NULL,
};
static struct attribute_group aod_attr_group = { .attrs = aod_attrs };

/*
 * Parse an AML integer constant at aml[*pos] (bounded by len).
 * Handles ZeroOp, OneOp, ByteConst, WordConst, DWordConst, QWordConst.
 * On success stores the value, advances *pos and returns true.
 */
static bool aml_parse_int(const u8 *aml, u32 len, u32 *pos, u64 *val)
{
    u32 p = *pos, n;
    u8  op;

    if (p >= len)
        return false;
    op = aml[p++];

    switch (op) {
    case 0x00: *val = 0; *pos = p; return true;  /* ZeroOp */
    case 0x01: *val = 1; *pos = p; return true;  /* OneOp  */
    case 0x0A: n = 1; break;                     /* ByteConst  */
    case 0x0B: n = 2; break;                     /* WordConst  */
    case 0x0C: n = 4; break;                     /* DWordConst */
    case 0x0E: n = 8; break;                     /* QWordConst */
    default:   return false;
    }

    if (n > len - p)
        return false;

    *val = 0;
    for (u32 b = 0; b < n; b++)
        *val |= (u64)aml[p + b] << (8 * b);
    *pos = p + n;
    return true;
}

/*
 * Scan SSDT tables for an AOD OperationRegion:
 *   - AODE (common)
 *   - AODT (seen on some platforms, matching ZenStates-Core behavior)
 *
 *   DefOpRegion := 5B 80 NameSeg RegionSpace RegionOffset RegionLen
 *
 * We look specifically for SystemMemory OperationRegions with a constant
 * address (DWordConst/QWordConst) and parse the constant length after it.
 * Returns the physical address (0 if not found) and stores the region
 * length in *len_out.
 */
static phys_addr_t find_aod_phys(u64 *len_out)
{
    struct acpi_table_header *hdr;
    acpi_status status;
    u32 idx;

    for (idx = 1; ; idx++) {
        u8  *aml;
        u32  aml_len, i;

        status = acpi_get_table("SSDT", idx, &hdr);
        if (ACPI_FAILURE(status))
            break;

        if (hdr->length <= sizeof(*hdr)) {
            acpi_put_table(hdr);
            continue;
        }

        aml     = (u8 *)hdr + sizeof(*hdr);
        aml_len = hdr->length - (u32)sizeof(*hdr);

        for (i = 0; i + sizeof(aode_pattern) < aml_len; i++) {
            u32 pos = i + sizeof(aode_pattern);
            u64 addr, rlen;

            if (memcmp(aml + i, aode_pattern, sizeof(aode_pattern)) != 0 &&
                memcmp(aml + i, aodt_pattern, sizeof(aodt_pattern)) != 0)
                continue;

            /* Address must be a DWordConst or QWordConst */
            if (aml[pos] != 0x0C && aml[pos] != 0x0E)
                continue;
            if (!aml_parse_int(aml, aml_len, &pos, &addr))
                continue;

            if (!aml_parse_int(aml, aml_len, &pos, &rlen)) {
                pr_warn("aod_voltages: OpRegion length is not a constant; assuming 0x%x\n",
                        AOD_REGION_SIZE);
                rlen = AOD_REGION_SIZE;
            }

            pr_info("aod_voltages: AOD region phys=0x%llx len=0x%llx\n",
                    (unsigned long long)addr, (unsigned long long)rlen);
            acpi_put_table(hdr);
            *len_out = rlen;
            return (phys_addr_t)addr;
        }

        acpi_put_table(hdr);
    }

    return 0;
}

/* CPU family of the boot CPU (all cores match on the same socket). */
static int get_cpu_family(void)
{
    return boot_cpu_data.x86;
}

/*
 * AOD offset table indexed by family + variant.
 * family=0 = any family (wildcard), variant=NULL = any (wildcard).
 * First match wins — put specific entries before generic ones.
 */
/*
 * AOD offset table keyed by SMU codename (from /sys/kernel/ryzen_smu_drv/codename).
 * Codename values: 23 = Granite Ridge, 24 = Hawk Point, etc.
 * Family fallback for older SMU drivers that don't export codename.
 */
static const struct {
    int codename;      /* SMU codename index, or 0 for family-based fallback */
    int family;        /* CPU family fallback, or 0 for codename-only */
    int vddio, vddq, vpp, cpu_vddio;
} aod_offset_table[] = {
    { 24, 0, 9116, 9120, 9124, 8956 },  /* Hawk Point */
    { 23, 0, 9084, 9088, 9092, 9096 },  /* Granite Ridge */
    { 20, 0, 9096, 9100, 9104, 9108 },  /* Raphael */
    {  0, 0x1A, 9084, 9088, 9092, 9096 }, /* Zen 5 (fallback) */
    {  0, 0x19, 9084, 9088, 9092, 9096 }, /* Zen 3/4 (fallback) */
};

/* Read SMU codename index from sysfs (ryzen_smu driver exposes this).
 * Returns -1 if unreadable. */
static int read_smu_codename(void)
{
    struct file *f;
    char buf[16] = {0};
    loff_t pos = 0;

    f = filp_open("/sys/kernel/ryzen_smu_drv/codename", O_RDONLY, 0);
    if (IS_ERR(f))
        return -1;
    kernel_read(f, buf, sizeof(buf) - 1, &pos);
    filp_close(f, NULL);
    return simple_strtol(buf, NULL, 10);
}

static void apply_default_offsets(int family)
{
    int codename = read_smu_codename();

    for (size_t i = 0; i < ARRAY_SIZE(aod_offset_table); i++) {
        const typeof(aod_offset_table[0]) *e = &aod_offset_table[i];
        int match = (e->codename > 0 && e->codename == codename) ||
                    (e->codename == 0 && e->family > 0 && e->family == family);
        if (match) {
            /* Only fill offsets the user did not set via module params */
            if (off_vddio < 0)
                off_vddio = e->vddio;
            if (off_vddq < 0)
                off_vddq = e->vddq;
            if (off_vpp < 0)
                off_vpp = e->vpp;
            if (off_cpu_vddio < 0)
                off_cpu_vddio = e->cpu_vddio;
            return;
        }
    }
}

static int __init aod_voltages_init(void)
{
    int family = get_cpu_family();
    u64 region_len = 0;
    phys_addr_t phys;
    size_t map_len;

    apply_default_offsets(family);

    phys = find_aod_phys(&region_len);
    if (!phys) {
        pr_err("aod_voltages: AOD ACPI region (AODE/AODT) not found\n");
        return -ENODEV;
    }
    if (region_len < 4) {
        pr_err("aod_voltages: AOD region length 0x%llx too small\n",
               (unsigned long long)region_len);
        return -ENODEV;
    }

    map_len = (size_t)min_t(u64, region_len, AOD_REGION_SIZE);

    if (region_intersects(phys, map_len, IORESOURCE_SYSTEM_RAM,
                          IORES_DESC_NONE) != REGION_DISJOINT) {
        pr_err("aod_voltages: AOD region 0x%llx+0x%zx overlaps System RAM, refusing to map\n",
               (unsigned long long)phys, map_len);
        return -EINVAL;
    }

    aod_base = memremap(phys, map_len, MEMREMAP_WB);
    if (!aod_base) {
        pr_err("aod_voltages: memremap(0x%llx) failed\n",
               (unsigned long long)phys);
        return -ENOMEM;
    }
    aod_len = map_len;
    bin_attr_full_raw.size = aod_len;

    aod_kobj = kobject_create_and_add("aod_voltages", kernel_kobj);
    if (!aod_kobj) {
        memunmap(aod_base);
        return -ENOMEM;
    }

    if (sysfs_create_group(aod_kobj, &aod_attr_group) != 0) {
        kobject_put(aod_kobj);
        memunmap(aod_base);
        return -ENOMEM;
    }

    if (sysfs_create_bin_file(aod_kobj, &bin_attr_full_raw) != 0) {
        sysfs_remove_group(aod_kobj, &aod_attr_group);
        kobject_put(aod_kobj);
        memunmap(aod_base);
        return -ENOMEM;
    }

    pr_info("aod_voltages: ready — family=0x%x mapped=0x%zx offsets vddio=%d vddq=%d vpp=%d cpu_vddio=%d scan_mv=%u-%u\n",
            family, aod_len, off_vddio, off_vddq, off_vpp, off_cpu_vddio, scan_mv_min, scan_mv_max);

    return 0;
}

static void __exit aod_voltages_exit(void)
{
    if (aod_kobj) {
        sysfs_remove_bin_file(aod_kobj, &bin_attr_full_raw);
        sysfs_remove_group(aod_kobj, &aod_attr_group);
        kobject_put(aod_kobj);
    }
    if (aod_base)
        memunmap(aod_base);

    pr_info("aod_voltages: unloaded\n");
}

module_init(aod_voltages_init);
module_exit(aod_voltages_exit);
