#!/bin/bash
# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
# The packager fills in the platform and a fixed list of paths and hashes.
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-}
fail() { echo "D-Cine: $*" >&2; exit 1; }
[[ $mode == install || $mode == uninstall ]] || fail "Use the Install or Uninstall script."
if [[ -z ${DESTDIR:-} ]]; then
    [[ $(uname -s)-$(uname -m) == '@HOST@' ]] || fail "Wrong platform. Download the matching release."
    if [[ $EUID != 0 ]]; then
        echo "Close Resolve first. Administrator access is needed for system plugin and LUT folders."
        exec sudo /bin/bash ./deploy.sh "$mode"
    fi
else
    [[ $DESTDIR == /* && $DESTDIR != / ]] || fail "Use an absolute staging directory."
fi
umask 022
DESTDIR=${DESTDIR:-}
if [[ '@HOST@' == Darwin-* ]]; then
    vst="$DESTDIR/Library/Audio/Plug-Ins/VST3"
    ofx="$DESTDIR/Library/OFX/Plugins"
    lut="$DESTDIR/Library/Application Support/Blackmagic Design/DaVinci Resolve/LUT/D-Cine"
    state="$DESTDIR/Library/Application Support/D-Cine/Install"
    hash() { shasum -a 256 < "$1" | cut -d ' ' -f1; }
else
    vst="$DESTDIR/usr/lib/vst3"
    ofx="$DESTDIR/usr/OFX/Plugins"
    lut="$DESTDIR/opt/resolve/LUT/D-Cine"
    state="$DESTDIR/var/lib/d-cine/install"
    hash() { sha256sum < "$1" | cut -d ' ' -f1; }
fi
check_path() {
    local p="$1"
    while [[ -n $p ]]; do
        [[ ! -L $p ]] || fail "Refusing symbolic link $p"
        p=${p%/*}
    done
}
check_path "$state"
process() {
    local actual prior=""
    local parent="$1" name="$2" src="$3" expected="$4" perm="$5" dest marker p
    dest="$parent/$name"
    marker="$state/${name//\//_}-$expected"
    check_path "$dest"
    [[ ! -L $marker ]] || fail "Unsafe marker $marker"
    if [[ $mode == install ]]; then
        [[ -f $src && ! -L $src && $(hash "$src") == "$expected" ]] || fail "Missing or damaged $src"
        if [[ -e $dest ]]; then
            [[ -f $dest ]] || fail "Unexpected directory at $dest"
            actual=$(hash "$dest")
            prior="$state/${name//\//_}-$actual"
            # A matching receipt proves the previous installer owned these bytes.
            # Leave identical manual copies unclaimed. Refuse changed files.
            if [[ ! -f $prior || -L $prior ]]; then
                [[ $actual == "$expected" ]] || fail "Back up and move existing file first: $dest"
                return 0
            fi
            if [[ '@HOST@' != Darwin-* ]]; then
                [[ $actual == "$expected" ]] || fail "Uninstall the previous release first."
                return 0
            fi
        fi
        [[ $phase == apply ]] || return 0
        mkdir -p "$state" "${dest%/*}"
        # Prepare the replacement beside the target. A failed copy leaves the
        # original file intact, and the final rename is on the same filesystem.
        local staged
        staged=$(mktemp "${dest%/*}/.dcine.XXXXXXXX")
        install -m "$perm" "$src" "$staged" || { rm -f "$staged"; fail "Cannot stage $dest"; }
        mv -f "$staged" "$dest"
        touch "$marker"
        if [[ -n $prior && $prior != "$marker" ]]; then rm -f "$prior"; fi
        echo "Installed $dest"
    elif [[ -f $marker && $phase == apply ]]; then
        if [[ -e $dest ]]; then
            if [[ ! -f $dest || $(hash "$dest") != "$expected" ]]; then
                echo "Keeping changed file $dest"
                return 0
            fi
            rm "$dest"
            echo "Removed $dest"
            p=${dest%/*}
            while [[ $p != "$parent" ]]; do
                rmdir "$p" 2>/dev/null || break
                p=${p%/*}
            done
        fi
        rm "$marker"
    fi
}
# Check the entire package for collisions before copying anything.

for phase in check apply; do
@FILES@
done
if [[ $mode == uninstall ]]; then
    rmdir "$lut" "$state" 2>/dev/null || true
fi
echo "D-Cine $mode complete. Restart Resolve and refresh the LUT list."
