#!/bin/bash
# Installer for mystery95.  Run as your normal user (it calls sudo itself):
#   ./install.sh [--sound] /path/to/MYSTERY.DLL   (or the original .zip)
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
[ -n "$src" ] || src="$here/MYSTERY.DLL"
[ -f "$src" ] || die "give the path to MYSTERY.DLL or to the original .zip"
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
        unzip -q -o -j -C "$src" '*MYSTERY.DLL' -d "$tmp" || die "no MYSTERY.DLL in that zip"
        src="$(find "$tmp" -iname mystery.dll | head -n 1)" ;;
esac
[ "$(stat -c %s "$src")" -eq 473088 ] || die "not the expected 473,088-byte MYSTERY.DLL"

make -C "$here"
sudo make -C "$here" install DLL="$src"

# Add to the program list in ~/.xscreensaver
cfg="$HOME/.xscreensaver"
entry="  \"Win95Plus_Mystery\"  mystery95 $flags \\n"
defaults="${XSS_DEFAULTS:-/etc/X11/app-defaults/XScreenSaver}"

if [ -f "$cfg" ] && grep -Eq '(^|[[:space:]])mystery95[[:space:]]' "$cfg"; then
    # Rename an entry added by an earlier version, keeping its options.
    sed -E 's/"(Mystery 95|Win95Plus_Mistery)"/"Win95Plus_Mystery"/g' "$cfg" > "$tmp/new"
    grep -q 'Win95Plus_Mystery' "$tmp/new" ||
        sed -i -E 's/(^|[[:space:]])mystery95([[:space:]]|$)/\1"Win95Plus_Mystery"  mystery95\2/' "$tmp/new"
    if cmp -s "$cfg" "$tmp/new"; then
        echo "Win95Plus_Mystery is already listed in $cfg; left unchanged."
    else
        cp "$cfg" "$cfg.bak-mystery95"
        cat "$tmp/new" > "$cfg"
        echo "Renamed the entry to Win95Plus_Mystery in $cfg"
    fi
else
    if [ -f "$cfg" ] && grep -q '^programs:' "$cfg"; then
        cp "$cfg" "$cfg.bak-mystery95"
        echo "Backup saved as $cfg.bak-mystery95"
        cp "$cfg" "$tmp/base"
    else
        # No list yet: copy the system's default list first, so that adding
        # our entry does not leave it as the only screensaver.
        [ -f "$defaults" ] && grep -q '^\*programs:' "$defaults" || die \
            "installed, but no program list found. Open xscreensaver-settings, change any option, close it, and run this again."
        [ ! -f "$cfg" ] || cp "$cfg" "$cfg.bak-mystery95"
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
    grep -q 'mystery95' "$tmp/new" || die "could not edit the program list; $cfg unchanged"
    cat "$tmp/new" > "$cfg"
    echo "Added \"Win95Plus_Mystery\" to $cfg"
fi

# Restart the XScreensaver daemon (or start it) so it picks up the new entry
if ! command -v xscreensaver >/dev/null || ! command -v xscreensaver-command >/dev/null; then
    echo "XScreensaver was not found, so no daemon was restarted."
elif [ -z "${DISPLAY:-}" ]; then
    echo "No graphical display here: restart XScreensaver from your desktop session."
else
    xscreensaver-command -exit >/dev/null 2>&1 || true
    for _ in 1 2 3 4 5 6 7 8 9 10; do
        xscreensaver-command -time >/dev/null 2>&1 || break
        sleep 0.3
    done
    setsid xscreensaver -no-splash </dev/null >/dev/null 2>&1 &
    running=""
    for _ in 1 2 3 4 5 6 7 8 9 10; do
        sleep 0.5
        if xscreensaver-command -time >/dev/null 2>&1; then running=1; break; fi
    done
    if [ -n "$running" ]; then
        echo "XScreensaver daemon restarted."
    else
        echo "Could not restart the XScreensaver daemon. Start it with: xscreensaver -no-splash &"
    fi
fi
echo "Done. Choose \"Win95Plus_Mystery\" in xscreensaver-settings."
case "${XDG_CURRENT_DESKTOP:-}" in
    *Cinnamon*) echo "Note: turn off Cinnamon's screensaver and start XScreensaver for this to be used." ;;
esac
