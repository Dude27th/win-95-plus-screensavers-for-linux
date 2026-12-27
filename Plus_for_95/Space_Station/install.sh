#!/bin/bash
# Installer for spacestation98.  Run as your normal user (it calls sudo itself):
#   ./install.sh [--sound] "/path/to/Space.dll"   (or the original .zip)
set -euo pipefail

die() { echo "install.sh: $*" >&2; exit 1; }

[ "$(id -u)" -ne 0 ] || die "run without sudo, so your own ~/.xscreensaver is edited"

flags="--root"
src=""
for a in "$@"; do
    case "$a" in
        --sound) flags="--root --sound" ;;
        -*) die "unknown option $a" ;;
        *) src="$a" ;;
    esac
done

here="$(cd "$(dirname "$0")" && pwd)"
[ -n "$src" ] || src="$here/Space.dll"
[ -f "$src" ] || die "give the path to Space.dll or to the original .zip"
src="$(cd "$(dirname "$src")" && pwd)/$(basename "$src")"

# Dependencies (Debian, Ubuntu, Mint)
if command -v apt-get >/dev/null && command -v dpkg >/dev/null; then
    missing=()
    for p in build-essential libx11-dev xscreensaver alsa-utils unzip; do
        dpkg -s "$p" >/dev/null 2>&1 || missing+=("$p")
    done
    if [ ${#missing[@]} -gt 0 ]; then
        echo "Installing: ${missing[*]}"
        sudo apt-get install -y "${missing[@]}"
    fi
fi

tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT

case "$src" in
    *.zip|*.ZIP)
        unzip -q -o -j -C "$src" '*Space.dll' -d "$tmp" || die "no Space.dll in that zip"
        src="$(find "$tmp" -iname 'space.dll' | head -n 1)" ;;
esac
[ "$(stat -c %s "$src")" -eq 684032 ] || die "not the expected 684,032-byte Space.dll"

make -C "$here"
sudo make -C "$here" install DLL="$src"

# Add to the program list in ~/.xscreensaver
cfg="$HOME/.xscreensaver"
entry="  \"Win98Plus_SpaceStation\"  spacestation98 $flags \\n"
defaults="${XSS_DEFAULTS:-/etc/X11/app-defaults/XScreenSaver}"

if [ -f "$cfg" ] && grep -Eq '(^|[[:space:]])spacestation98[[:space:]]' "$cfg"; then
    echo "Win98Plus_SpaceStation is already listed in $cfg; left unchanged."
else
    if [ -f "$cfg" ] && grep -q '^programs:' "$cfg"; then
        cp "$cfg" "$cfg.bak-spacestation98"
        echo "Backup saved as $cfg.bak-spacestation98"
        cp "$cfg" "$tmp/base"
    else
        # No list yet: copy the system's default list first, so that adding
        # our entry does not leave it as the only screensaver.
        [ -f "$defaults" ] && grep -q '^\*programs:' "$defaults" || die \
            "installed, but no program list found. Open xscreensaver-settings, change any option, close it, and run this again."
        [ ! -f "$cfg" ] || cp "$cfg" "$cfg.bak-spacestation98"
        { [ ! -f "$cfg" ] || cat "$cfg"; echo
          awk '/^\*programs:/ {on=1; sub(/^\*/, "")}
               on {print; if ($0 !~ /\\$/) exit}' "$defaults"
        } > "$tmp/base"
    fi

    # Append as the last entry, so the "selected:" number keeps its meaning.
    ENTRY="$entry" awk '
        /^programs:/ && !done { print; if ($0 ~ /\\$/) on = 1; next }
        on && /\\$/ { print; next }
        on {
            if ($0 ~ /^[[:space:]]*$/)  { print ENVIRON["ENTRY"]; print }
            else if ($0 ~ /\\n$/)       { print $0 "\\"; print ENVIRON["ENTRY"] }
            else                        { print $0 " \\n\\"; print ENVIRON["ENTRY"] }
            on = 0; done = 1; next
        }
        { print }
        END { if (on) print ENVIRON["ENTRY"] }
    ' "$tmp/base" > "$tmp/new"
    grep -q 'spacestation98' "$tmp/new" || die "could not edit the program list; $cfg unchanged"
    cat "$tmp/new" > "$cfg"
    echo "Added \"Win98Plus_SpaceStation\" to $cfg"
fi

if command -v xscreensaver-command >/dev/null && xscreensaver-command -time >/dev/null 2>&1; then
    xscreensaver-command -restart >/dev/null 2>&1 || true
fi
echo "Done. Choose \"Win98Plus_SpaceStation\" in xscreensaver-settings."
case "${XDG_CURRENT_DESKTOP:-}" in
    *Cinnamon*) echo "Note: turn off Cinnamon's screensaver and start XScreensaver for this to be used." ;;
esac
