# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

TuxTimings is a Linux port of the ZenTimings concept: a C/GTK4 app that shows AMD Ryzen DRAM timings, memory/CPU voltages, clocks, temperatures and fans, and includes RAM latency/bandwidth and Pi (Chudnovsky/GMP) benchmarks. Primary tested target: Zen 5 Granite Ridge (Ryzen 9000). Other Zen families have partial PM table mappings.

## Build / run

All app code lives in `Linux/`; the repo root only holds packaging scripts.

```bash
make -C Linux                 # builds Linux/tuxtimings (gcc, gtk4, gmp, pthread)
sudo ./Linux/tuxtimings       # must run as root; if not root it re-execs itself via pkexec
make -C Linux clean
make -C Linux kmod            # build tuxbench kernel module (optional)
make -C Linux/src/aod-voltages   # build aod_voltages kernel module
```

- There are no tests or linters. The only check is a clean build under `-Wall -Wextra`.
- `ARCHFLAGS` defaults to `-march=native -mclflushopt` (local builds, not portable). Packages (PKGBUILD, `install.sh --deb`) pass `ARCHFLAGS='-march=x86-64-v3 -mclflushopt'`.
- `Linux/Makefile` tracks header dependencies (`-MMD -MP`), and `make clean` works without kernel headers.
- Kernel module Makefiles detect a Clang-built kernel (`CONFIG_CC_IS_CLANG`, e.g. CachyOS) and pass `LLVM=1`.
- Packaging: `makepkg -si` (Arch) builds the `tuxtimings` and `tuxtimings-dkms` packages **from the local checkout** (`prepare()` copies `$startdir`; run it from the repo root). `./install.sh` builds from the local tree and installs to `/opt/TuxTimings`. `./install.sh --deb` builds a .deb, and `./install.sh --uninstall` removes the direct install.
- `./update.sh` runs `git reset --hard origin/main` and, by default, deletes untracked files. Never run it in a working tree that has uncommitted work.

## Runtime dependencies (hardware/kernel)

Every reading depends on the external **ryzen_smu** kernel module (`/sys/kernel/ryzen_smu_drv/`: `pm_table`, `pm_table_version`, `codename`, `smn`). On first read the backend modprobes `msr`, `ryzen_smu`, `aod_voltages` and `tuxbench`, then removes any modules it loaded in `backend_cleanup()`, which runs on exit and from the signal handler in `main.c`. Modules that were already loaded before the app started are left alone. Development and verification need real AMD hardware with these modules available. Without them, you can confirm the build compiles but not that readings are correct.

## Architecture

Data flows one way: **backend → `system_summary_t` → UI**.

- `types.h`: all shared structs (`system_summary_t` aggregates CPU/board/module info, `smu_metrics_t` and `dram_timings_t`). Adding a displayed value usually means changing `types.h`, the producer (`pm_table.c`, `dram.c` or `backend.c`) and `ui.c`/`ui.h` (one `GtkWidget *lbl_*` per value).
- `backend.c`: the orchestrator. `backend_read_summary()` is called every 1s by `g_timeout_add` in `ui.c`. It caches static data (dmidecode, AGESA string scanned from `/dev/mem` / ACPI / DMI tables) after the first call. Each call it reads the PM table and SMN timings, then overlays hwmon (k10temp Tctl/Tccd, SPD temps, fans), cpufreq and `/proc/stat` usage. It also produces the debug dump users attach to issues.
- `pm_table.c`: maps a PM table **version** (e.g. `0x620205`) to a `pm_family_map_t` of float-array indices. Unknown versions fall back to the Granite Ridge map. Per-core reads are clamped by the physical core count, because 6/12-core parts share tables with 16-core parts. **Keep `Linux/docs/PM_TABLE_INDICES.md` in sync when changing indices.**
- `dram.c`: decodes DRAM timings from UMC registers via SMN (writes the address to `ryzen_smu_drv/smn`, then reads back the value), keyed by the codename index from `ryzen_smu` (23 = Granite Ridge DDR5; 4/9/10/12/18/19 = DDR4 families). `backend.c` has the full codename index → name table. Offsets and formulas are reimplemented from ZenStates-Core.
- `bench.c`: RAM latency/bandwidth. It prefers the `tuxbench` kernel module (`/dev/tuxbench`, ioctl ABI in `src/tuxbench/tuxbench.h`, which is shared by kernel and userspace and must stay in sync). The module is `tb_main.c` + `tb_avx2.c`; **only `tb_avx2.c` is built with `-mavx2`**, and its functions may only be called between `kernel_fpu_begin()`/`kernel_fpu_end()`. Clang/LTO kernels make module `.o` files bitcode, so inspect codegen with `objdump -d tuxbench.ko`. If the module is missing it falls back to a userspace implementation. `pi_bench.c` is a multithreaded GMP Chudnovsky benchmark. Both run on `g_thread`s and post results back with `g_idle_add`.
- `src/aod-voltages/`: a kernel module that parses ACPI SSDTs for the AMD AOD OperationRegion and exposes memory VDD/VDDQ/VPP under `/sys/kernel/aod_voltages/`. Offsets can be overridden with module parameters.
- Kernel modules are versioned via `PACKAGE_VERSION` in each `dkms.conf`. PKGBUILD, `install.sh` and `tuxtimings-dkms.install` all read the version from there.
- Privilege: `main.c` elevates through pkexec and forwards display/session environment variables as `--env-VAR=VALUE` arguments, which `restore_env()` strips back out and applies only when root and only for an allowlist. Never forward `HOME`/`XDG_CONFIG_HOME` or loader/GTK module variables: the root process would write root-owned caches into the user's home or load user code. The installed launcher script (generated in PKGBUILD/install.sh) does the same, and the polkit policy matches the installed path `/opt/TuxTimings/bin/tuxtimings`.
