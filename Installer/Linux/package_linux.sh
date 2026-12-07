#!/bin/bash
# Packt den Linux-Build zu  Installer/Output/Fraktal612-<Version>-Linux-x86_64.tar.gz
set -euo pipefail
VERSION="${1:-1.4.0}"
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
BUILD="$ROOT/build/Fraktal612_artefacts/Release"
[ -d "$BUILD" ] || BUILD="$ROOT/build/Fraktal612_artefacts"
NAME="Fraktal612-$VERSION-Linux-x86_64"
STAGE="$(mktemp -d)/$NAME"
mkdir -p "$STAGE/Presets" "$STAGE/Samples" "$ROOT/Installer/Output"

cp -r "$BUILD/VST3/Fraktal612.vst3" "$STAGE/"
cp "$BUILD/Standalone/Fraktal612" "$STAGE/"
cp "$ROOT/Resources/Fraktal612_Icon.png" "$STAGE/"
[ -d "$ROOT/Installer/Factory/Presets" ] && cp -r "$ROOT/Installer/Factory/Presets/." "$STAGE/Presets/"
[ -d "$ROOT/Installer/Factory/Samples" ] && cp -r "$ROOT/Installer/Factory/Samples/." "$STAGE/Samples/"
find "$STAGE" -name ".DS_Store" -delete
cp "$HERE/install.sh" "$HERE/uninstall.sh" "$STAGE/"
chmod +x "$STAGE/install.sh" "$STAGE/uninstall.sh" "$STAGE/Fraktal612"
sed "s/__VERSION__/$VERSION/g" "$ROOT/Installer/Docs/README.txt" > "$STAGE/README.txt"
cp "$ROOT/Installer/Docs/CHANGELOG.txt" "$ROOT/Installer/Docs/THIRD-PARTY-NOTICES.txt" "$STAGE/"
cp "$ROOT/LICENSE" "$STAGE/LICENSE.txt"

tar -czf "$ROOT/Installer/Output/$NAME.tar.gz" -C "$(dirname "$STAGE")" "$NAME"
echo "Fertig: Installer/Output/$NAME.tar.gz"
