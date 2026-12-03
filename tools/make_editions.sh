#!/bin/bash
# Build both editions of BIG SCREEN CLASSICAL, and an installer page for each.
#
#   BASIC  a small download: every sound in the firmware (fewer, shorter notes), no resource region
#   RICH   the full sounds: more and longer notes, six instruments in the resource region (NAME-res.bin)
#
# Both have the same identity (fm1.toml id_prefix), so either one installs over the other as an update and keeps
# the saved settings. Out: dist/<edition>/ (the .fwsc, Rich's -res.bin) and dist/site/<edition>/ (make_site.py's site;
# its install/ page writes the firmware, and Rich's instruments, from Chrome or Edge over USB, no M-Flasher).
#
#   tools/make_editions.sh 1.1.0          (needs samples/src for Rich, see the README; PY = a Python with scipy)
set -euo pipefail
VER=${1:?version, e.g. 1.1.0}
HERE=$(cd "$(dirname "$0")/.." && pwd)
cd "$HERE"
PY=${PY:-python3}
. ~/claude-apps/fm1-big-screen-factory/env.sh 2>/dev/null || true
BUILD_PY=${PYTHON:-python3}
rm -rf dist && mkdir -p dist/basic dist/rich dist/site
cp app/fm1.toml dist/fm1.toml.rich
trap 'cp dist/fm1.toml.rich app/fm1.toml' EXIT

edition() {   # $1 basic|rich
    if [ "$1" = basic ]; then
        $PY tools/build_samples.py --basic
        grep -v '^resources' dist/fm1.toml.rich > app/fm1.toml        # no resource region
    else
        $PY tools/build_samples.py
        cp dist/fm1.toml.rich app/fm1.toml
    fi
    rm -f app/build/*.fwsc app/build/*-res.bin
    $BUILD_PY base/tools/build.py app --release "$VER" | tail -2
    local pkg; pkg=$(ls app/build/*.fwsc | head -1)
    cp "$pkg" "dist/$1/big-screen-classical-$1-$VER.fwsc"
    [ "$1" = rich ] && cp app/build/*-res.bin "dist/rich/big-screen-classical-rich-$VER-res.bin"
    mkdir -p app/build/emu && [ -s app/build/emu/app.wasm ] || : > app/build/emu/app.wasm   # (no browser emulator: only
    $BUILD_PY base/tools/make_site.py app "$pkg" "$VER" "dist/site/$1" | tail -1        #  install/ and firmware/ are used)
}
edition basic
edition rich
for e in basic rich; do      # each install page says which edition it writes, and leads back to the classical page
    E=$(echo $e | tr a-z A-Z)
    sed -i '' -e "s/BIG-SCREEN-CLASSICAL/BIG SCREEN CLASSICAL $E/g" -e 's#<a href="\.\./" data-t="manual">#<a href="../../" data-t="manual">#' \
        dist/site/$e/install/index.html
done
ls -la dist/basic dist/rich
