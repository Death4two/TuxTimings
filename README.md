<h1 align="center">TuxTimings</h1>

### Screenshots

**Zen 5 / DDR5 memory timings**

<img src="screenshot.png" alt="DDR5 timings" width="720">

**DDR5 controller configuration and electrical settings**

<img src="screenshot-ddr5-config.png" alt="DDR5 electrical settings" width="720">

**DDR5 SPD contents with JEDEC / XMP 3.0 / EXPO profiles**

<img src="screenshot-spd.png" alt="SPD profiles" width="720">

**CPU monitoring, voltages, temperatures and fan labels**

<img src="screenshot-cpu.png" alt="CPU monitoring" width="720">

### Supported CPUs

Zen 5 Granite Ridge (Ryzen 9000-series AM5) is the primary tested target for PM-table based telemetry. Other AMD Zen families (Vermeer, Cezanne, Matisse, Renoir, Raven Ridge) have PM table mappings and may work with varying completeness.

If your CPU family is not listed or shows incomplete readings, you can help by running the **debug dump** from the app (PM table + AOD dump) and opening a GitHub issue with the dump attached so I can add proper PM table support.

### Documentation

- **PM table indices reference**: [`Linux/docs/PM_TABLE_INDICES.md`](Linux/docs/PM_TABLE_INDICES.md)

### Prerequisites

- **[ryzen_smu](https://github.com/amkillam/ryzen_smu/)** kernel module — required for all readings. Install it separately; TuxTimings will load/unload it automatically if present.
- **GTK4 runtime** — needed to run the application  
  - Arch: `gtk4`  
  - Debian/Ubuntu: `libgtk-4-1`

> If building manually: also install `gcc`, `make`, `pkg-config`, GTK4 development headers, and GMP headers (Pi benchmark).  
> - Arch: `gtk4` + `gmp`  
> - Debian/Ubuntu: `libgtk-4-dev` + `libgmp-dev`

> **Note:** TuxTimings automatically loads `ryzen_smu` and `aod_voltages` on startup and unloads them on exit. No manual `modprobe` is needed.

### Fan speeds & board sensors

TuxTimings reads fans from standard Linux hwmon (`/sys/class/hwmon`): any
distro-shipped board-sensor driver that binds (`nct6775`, `it87`, `w83627hf`,
`f71882fg`, …) shows up automatically, and the GPU cooler fan is read from
`amdgpu`. Fan connector names (`CPU_FAN`, `SYS_FAN1`, …) are taken from the
kernel's `fan<N>_label` when present, otherwise from the standard
`label fanN "…"` entries of `/etc/sensors3.conf` / `/etc/sensors.d/` — the
same configuration the `sensors` CLI uses.

On some recent motherboards (e.g. Gigabyte AM5) the BIOS restricts the
sensor chip's I/O ports to SMM-only access, so no in-kernel driver can
probe it and the Fans row correctly shows N/A. Owners of such boards can
optionally use the community-maintained out-of-tree
[`it87` driver](https://github.com/frankcrawford/it87) (GPL, built and
installed per that project's own README), whose sensor-config installer
also provides the fan names — TuxTimings picks both up with no extra
setup. Nothing in TuxTimings depends on that driver; it is mentioned
here only as a known workaround for BIOS-gated boards.

### Installing

#### Arch Linux / CachyOS (recommended)

Install `ryzen_smu` first, then build and install TuxTimings:

```bash
yay -S ryzen_smu-dkms-git
makepkg -si
```

This uses the included PKGBUILD to build and install via pacman. The `aod-voltages` kernel module (for memory voltage readings) is bundled and built automatically via DKMS. Uninstall with `sudo pacman -R tuxtimings`.

#### Ubuntu / Debian

```bash
sudo apt update

# Runtime deps (needed to run/install the .deb)
sudo apt install -y libgtk-4-1 libgmp10 policykit-1 dmidecode kmod

# Build deps (only needed if building from source / creating the .deb)
sudo apt install -y build-essential pkg-config libgtk-4-dev libgmp-dev

./install.sh --deb
sudo apt install ./tuxtimings_*.deb
```

#### Any Linux (direct install)

```bash
./install.sh
```

Builds from source and installs to `/opt/TuxTimings/` with a launcher at `/usr/bin/tuxtimings`, polkit policy, desktop file, and icon. Root privileges are requested automatically via sudo.

#### Uninstall (direct install)

```bash
./install.sh --uninstall
```

### Updating

#### From a git clone (recommended)

Update your local clone to the latest `main`, then rebuild/reinstall:

```bash
./update.sh
./install.sh          # or: ./install.sh --deb
```

Notes:
- `./update.sh` force-updates tracked repo files to match the latest `origin/main` (overwrites local edits).
- By default it also removes untracked files/dirs (build artifacts, local `.deb` output, etc).
- Add `--keep-untracked` to preserve untracked files/dirs.

#### Stable builds (tags / releases)

For a reproducible/stable build, download the source files from the latest stable release.

### Building without installing

```bash
make -C Linux
sudo ./Linux/tuxtimings
```

### License

This project is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE) for the full text.

The DDR5 SPD decoding (`Linux/src/spd_decode.c`) ports algorithms from third-party reference implementations; their copyright notices and license texts are retained — see [Linux/PROVENANCE.md](Linux/PROVENANCE.md) and [Linux/licenses/](Linux/licenses/).

### References and projects used

- **[ryzen_smu](https://github.com/amkillam/ryzen_smu/)** — Kernel module for reading AMD SMN and PM table; build and load separately at runtime.
- **[ZenStates-Core](https://github.com/irusanov/ZenStates-Core)** — PM table offsets and timing formulas (reimplemented in our Linux backend; used with permission).
- **[ZenTimings](https://github.com/nickspacewalker/ZenTimings)** — Windows version; TuxTimings is based on this concept.
- **[GTK4](https://gtk.org/)** — Native Linux UI toolkit.
- **[Linux kernel](https://github.com/torvalds/linux)** — SMN/sysfs interface and platform support.
- **[AMD's public documentation](https://www.amd.com/en/support/tech-docs)** — SMN/PM table and DRAM timing references.
- **Tux icon** — Tux the penguin originally by Larry Ewing, created with GIMP (`lewing@isc.tamu.edu`), used and/or modified under the terms of the original image permission.

Huge credit goes to ZenTimings and irusanov without his project this wouldn't be possible.

### Disclaimer

This project's code was made with the assistance of [Claude](https://claude.ai/) (Anthropic). While it has been reviewed and tested, use it at your own risk.

### Build identity

The root `VERSION` file defines the application version. `sh scripts/version.sh app` displays the version and Git revision (plus `.dirty` for tracked changes); source archives without Git metadata use the base version. The footer and debug dumps include this identity. `sh scripts/version.sh deb` and `sh scripts/version.sh arch` produce package-manager-compatible versions. The bundled PKGBUILD builds the current checkout rather than downloading upstream sources; run `makepkg -si` from this repository's root.
