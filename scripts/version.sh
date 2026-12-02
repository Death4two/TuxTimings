#!/bin/sh
# One version source for the application and native packages.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
base=$(cat "$root/VERSION")
case "$base" in ''|*[!0-9A-Za-z.-]*) echo "Invalid VERSION: $base" >&2; exit 1;; esac
printf '%s\n' "$base" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z]+(\.[0-9A-Za-z]+)*)?$' || exit 1
sha=
count=
dirty=
if command -v git >/dev/null 2>&1 &&
   [ "$(git -C "$root" rev-parse --show-toplevel 2>/dev/null || true)" = "$root" ]; then
    sha=$(git -C "$root" rev-parse --short=12 HEAD)
    count=$(git -C "$root" rev-list --count HEAD)
    if [ -n "$(git -C "$root" status --porcelain --untracked-files=no)" ]; then dirty=.dirty; fi
fi
case "${1:-app}" in
    base) printf '%s\n' "$base";;
    app)
        if [ -n "$sha" ]; then printf 'v%s (%s%s)\n' "$base" "$sha" "$dirty"
        else printf 'v%s (source archive)\n' "$base"; fi;;
    header)
        if [ -n "$sha" ]; then
            printf '#define APP_VERSION "v%s (%s%s)"\n' "$base" "$sha" "$dirty"
        else
            printf '#define APP_VERSION "v%s (source archive)"\n' "$base"
        fi
        printf '#define APP_VERSION_SHORT "v%s"\n' "$base";;
    deb)
        case "$base" in
            *-dev*) v="${base%%-*}~${base#*-}";;
            *-pr.*) v="${base%%-*}+${base#*-}";;
            *-*) v="${base%%-*}~${base#*-}";;
            *) v="$base";;
        esac
        if [ -n "$sha" ]; then v="$v+git$count.g$sha$dirty"; fi
        printf '%s\n' "$v";;
    arch)
        v=$(printf '%s' "$base" | tr '-' '.')
        if [ -n "$sha" ]; then v="$v.r$count.g$sha$dirty"; fi
        printf '%s\n' "$v";;
    *) echo "Usage: $0 [base|app|header|deb|arch]" >&2; exit 2;;
esac
