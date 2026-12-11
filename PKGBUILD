# Maintainer: Death4two <https://github.com/Death4two>
pkgbase=tuxtimings
pkgname=('tuxtimings' 'tuxtimings-dkms')
pkgver=1.0.6
pkgrel=1
pkgdesc="AMD Ryzen DRAM timings and CPU telemetry viewer (GTK4)"
arch=('x86_64')
url="https://github.com/Death4two/TuxTimings"
license=('GPL3')
makedepends=('gcc' 'pkgconf' 'gtk4' 'gmp')
# Build from the local checkout this PKGBUILD lives in ($startdir = repo root)
# rather than downloading the moving `main` tarball: with sha256sums=SKIP and a
# fixed "$pkgbase-$pkgver.tar.gz" filename, makepkg silently reused a stale
# cached tarball. prepare() copies the tree into "$srcdir/TuxTimings-main" so
# the paths used below are unchanged.
source=()
sha256sums=()

# Portable baseline for distributed binaries (every Ryzen supports AVX2 and
# clflushopt; AVX-512 paths are selected at runtime).
_archflags='-march=x86-64-v3 -mclflushopt'

prepare() {
    local dest="$srcdir/TuxTimings-main" f
    rm -rf "$dest"
    mkdir -p "$dest"
    for f in "$startdir"/*; do
        [ "$f" = "$srcdir" ] && continue
        case "${f##*/}" in
            .git|pkg|src|deb-build|*.pkg.tar*|*.deb) continue ;;
        esac
        cp -a "$f" "$dest/"
    done
}

build() {
    if [ ! -d "$srcdir/TuxTimings-main/Linux" ]; then
        echo "ERROR: Linux/ not found. This PKGBUILD builds the local checkout:" >&2
        echo "       run makepkg from the TuxTimings repository root (prepare() must run)." >&2
        return 1
    fi
    cd "$srcdir/TuxTimings-main/Linux"
    # Run clean and build in separate make invocations to avoid
    # parallel builds (`MAKEFLAGS=-j…`) deleting objects while linking.
    make clean
    make ARCHFLAGS="$_archflags" all
}

package_tuxtimings() {
    pkgdesc="AMD Ryzen DRAM timings and CPU telemetry viewer (GTK4)"
    depends=('gtk4' 'gmp' 'polkit')
    optdepends=(
        'tuxtimings-dkms: kernel modules for accurate benchmarking and memory voltages'
        'ryzen_smu-dkms-git: kernel module for reading AMD SMN/PM tables'
        'nct6775-dkms-git: fan readings on boards with Nuvoton Super I/O (NCT6775F through NCT6799D)'
    )

    cd "$srcdir/TuxTimings-main/Linux"

    # Binary
    install -Dm755 tuxtimings "$pkgdir/opt/TuxTimings/bin/tuxtimings"

    # Icon
    install -Dm644 tuxtimings.png "$pkgdir/usr/share/icons/hicolor/256x256/apps/tuxtimings.png"

    # Polkit policy
    install -Dm644 /dev/stdin "$pkgdir/usr/share/polkit-1/actions/com.tuxtimings.policy" << 'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE policyconfig PUBLIC
 "-//freedesktop//DTD PolicyKit Policy Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/PolicyKit/1/policyconfig.dtd">
<policyconfig>
  <action id="com.tuxtimings.run">
    <description>Run TuxTimings</description>
    <message>Authentication is required to run TuxTimings</message>
    <defaults>
      <allow_any>auth_admin</allow_any>
      <allow_inactive>auth_admin</allow_inactive>
      <allow_active>auth_admin_keep</allow_active>
    </defaults>
    <annotate key="org.freedesktop.policykit.exec.path">/opt/TuxTimings/bin/tuxtimings</annotate>
    <annotate key="org.freedesktop.policykit.exec.allow_gui">true</annotate>
  </action>
</policyconfig>
EOF

    # Desktop file
    install -Dm644 /dev/stdin "$pkgdir/usr/share/applications/tuxtimings.desktop" << 'DESKTOP'
[Desktop Entry]
Name=TuxTimings
Comment=AMD Ryzen DRAM timings viewer
Exec=tuxtimings
Icon=tuxtimings
Terminal=false
Type=Application
Categories=Utility;
StartupWMClass=com.tuxtimings.app
DESKTOP

    # Launcher script (handles env forwarding through pkexec)
    install -Dm755 /dev/stdin "$pkgdir/usr/bin/tuxtimings" << 'LAUNCHER'
#!/bin/bash
if [ "$(id -u)" -eq 0 ]; then
    exec /opt/TuxTimings/bin/tuxtimings "$@"
fi

# HOME / XDG_CONFIG_HOME are deliberately not forwarded: the root process
# would otherwise write root-owned cache files into the user's home.
ARGS=()
for VAR in DISPLAY WAYLAND_DISPLAY XDG_RUNTIME_DIR XAUTHORITY \
           DBUS_SESSION_BUS_ADDRESS TUXTIMINGS_AOD_RMP TUXTIMINGS_NCT_FORCE_ID; do
    [ -n "${!VAR}" ] && ARGS+=("--env-$VAR=${!VAR}")
done
[ -n "$WAYLAND_DISPLAY" ] && ARGS+=("--env-GDK_BACKEND=wayland")

exec pkexec /opt/TuxTimings/bin/tuxtimings "${ARGS[@]}" "$@"
LAUNCHER
}

package_tuxtimings-dkms() {
    pkgdesc="DKMS kernel modules for TuxTimings (aod-voltages, tuxbench)"
    depends=('dkms')
    optdepends=(
        'linux-headers: headers for your kernel (or linux-lts-headers, linux-zen-headers, etc)'
        'clang: required if your kernel was built with Clang (CachyOS, etc)'
    )
    install=tuxtimings-dkms.install

    cd "$srcdir/TuxTimings-main/Linux"

    # aod-voltages DKMS module source
    local aod_ver
    aod_ver=$(grep '^PACKAGE_VERSION=' src/aod-voltages/dkms.conf | cut -d= -f2 | tr -d '"')
    install -dm755 "$pkgdir/usr/src/aod-voltages-$aod_ver"
    install -Dm644 src/aod-voltages/aod_voltages.c  "$pkgdir/usr/src/aod-voltages-$aod_ver/aod_voltages.c"
    install -Dm644 src/aod-voltages/Makefile         "$pkgdir/usr/src/aod-voltages-$aod_ver/Makefile"
    install -Dm644 src/aod-voltages/dkms.conf        "$pkgdir/usr/src/aod-voltages-$aod_ver/dkms.conf"

    # tuxbench DKMS module source
    local tb_ver
    tb_ver=$(grep '^PACKAGE_VERSION=' src/tuxbench/dkms.conf | cut -d= -f2 | tr -d '"')
    install -dm755 "$pkgdir/usr/src/tuxbench-$tb_ver"
    local f
    for f in tb_main.c tb_avx2.c tb_avx2.h tuxbench.h Makefile dkms.conf; do
        install -Dm644 "src/tuxbench/$f" "$pkgdir/usr/src/tuxbench-$tb_ver/$f"
    done
}
