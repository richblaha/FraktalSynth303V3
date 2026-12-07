#!/bin/bash
# ═══════════════════════════════════════════════════════════════════
#  Fraktal612 – macOS-Installer bauen
#
#  Aufruf (im Terminal):   bash ~/Downloads/Fraktal612/Installer/build_mac_installer.sh
#
#  Was das Skript macht:
#   1. baut AU, VST3 und Standalone als Release (alle Formate)
#   2. packt Plugins, App und die Factory-Presets/-Samples in einzelne Pakete
#   3. fügt alles zu EINEM Installer zusammen:  Installer/Output/Fraktal612-<Version>-macOS.pkg
#
#  Factory-Inhalte: Was mitinstalliert werden soll, legst du hier ab:
#     Installer/Factory/Presets/<Kategorie>/*.xml
#     Installer/Factory/Samples/...
#  Beim Installieren landen sie in ~/Dokumente/Fraktal612 (vorhandene Dateien
#  des Nutzers werden dabei NICHT überschrieben).
# ═══════════════════════════════════════════════════════════════════
set -euo pipefail

# ── Einstellungen ──────────────────────────────────────────────────
NAME="Fraktal612"
VERSION="1.4.0"                       # bei neuen Versionen hier anpassen
BASE_ID="com.richsplugins.fraktal612"

HERE="$(cd "$(dirname "$0")" && pwd)"
PROJ="$(cd "$HERE/.." && pwd)"
XCODE_DIR="$PROJ/Builds/MacOSX"
RELEASE="$XCODE_DIR/build/Release"
FACTORY="$HERE/Factory"
RES="$HERE/Resources"
OUT="$HERE/Output"
WORK="$(mktemp -d /tmp/fraktal612_pkg.XXXXXX)"
trap 'rm -rf "$WORK"' EXIT

say()  { printf "\n\033[1;32m▸ %s\033[0m\n" "$*"; }
fail() { printf "\n\033[1;31m✖ %s\033[0m\n" "$*"; exit 1; }

# ── 1. Release bauen ──────────────────────────────────────────────
say "Baue $NAME (Release, alle Formate) … das dauert ein paar Minuten"
[ -d "$XCODE_DIR/$NAME.xcodeproj" ] || fail "Xcode-Projekt nicht gefunden: $XCODE_DIR/$NAME.xcodeproj
   → Erst im Projucer 'Save and Open in IDE' klicken."
# Universal: für Intel (x86_64) UND Apple Silicon (arm64) bauen
xcodebuild -project "$XCODE_DIR/$NAME.xcodeproj" -scheme "$NAME - All" \
           -configuration Release -destination "generic/platform=macOS" \
           ARCHS="arm64 x86_64" ONLY_ACTIVE_ARCH=NO build -quiet \
  || fail "Build fehlgeschlagen – Fehler stehen oben."

for f in "$NAME.app" "$NAME.vst3" "$NAME.component"; do
  [ -f "$RELEASE/$f/Contents/MacOS/$NAME" ] || fail "Fehlt oder unvollständig: $RELEASE/$f"
done

ARCHS="$(lipo -archs "$RELEASE/$NAME.vst3/Contents/MacOS/$NAME")"
say "Architekturen im Build: $ARCHS"
if [[ "$ARCHS" == *arm64* && "$ARCHS" == *x86_64* ]]; then
  HOST_ARCHS="arm64,x86_64"
else
  HOST_ARCHS="${ARCHS// /,}"
  echo "   Hinweis: kein Universal-Build – der Installer läuft nur auf: $HOST_ARCHS"
fi

# ── 2. Factory-Inhalte prüfen ─────────────────────────────────────
NPRESETS=$(find "$FACTORY/Presets" -name "*.xml" 2>/dev/null | wc -l | tr -d ' ')
NSAMPLES=$(find "$FACTORY/Samples" -type f ! -name ".*" 2>/dev/null | wc -l | tr -d ' ')
say "Factory-Inhalte: $NPRESETS Presets, $NSAMPLES Samples"
[ "$NPRESETS" -gt 0 ] || fail "Keine Presets in $FACTORY/Presets – bitte erst Presets dort hineinkopieren."

# ── 3. Einzelne Pakete bauen ──────────────────────────────────────
mkdir -p "$WORK/pkgs" "$OUT"

# Hilfsfunktion: Paket bauen, Bundles NICHT "relocatable"
# (sonst installiert macOS z. B. die App dorthin, wo zufällig eine gleiche liegt)
make_pkg() {  # $1=kurzname  $2=root-ordner  [$3=scripts-ordner]
  local short="$1" root="$2" scripts="${3:-}" plist="$WORK/$1.plist"
  pkgbuild --analyze --root "$root" "$plist" >/dev/null
  local i=0
  while /usr/libexec/PlistBuddy -c "Print :$i" "$plist" >/dev/null 2>&1; do
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$plist" || true
    i=$((i+1))
  done
  local args=(--root "$root" --component-plist "$plist" --identifier "$BASE_ID.$short"
              --version "$VERSION" --install-location /)
  [ -n "$scripts" ] && args+=(--scripts "$scripts")
  pkgbuild "${args[@]}" "$WORK/pkgs/$short.pkg" >/dev/null
  echo "   ✓ $short.pkg"
}

say "Packe Komponenten …"
R="$WORK/root_vst3/Library/Audio/Plug-Ins/VST3";       mkdir -p "$R"; ditto "$RELEASE/$NAME.vst3"      "$R/$NAME.vst3"
R="$WORK/root_au/Library/Audio/Plug-Ins/Components";   mkdir -p "$R"; ditto "$RELEASE/$NAME.component" "$R/$NAME.component"
R="$WORK/root_app/Applications";                       mkdir -p "$R"; ditto "$RELEASE/$NAME.app"       "$R/$NAME.app"
make_pkg vst3 "$WORK/root_vst3"
make_pkg au   "$WORK/root_au"
make_pkg app  "$WORK/root_app"

# Inhalte: erst nach /Library/Application Support, postinstall kopiert ins Benutzer-Dokumente
C="$WORK/root_content/Library/Application Support/$NAME/Factory"
mkdir -p "$C/Presets" "$C/Samples"
ditto "$FACTORY/Presets" "$C/Presets"
[ "$NSAMPLES" -gt 0 ] && ditto "$FACTORY/Samples" "$C/Samples"
find "$WORK/root_content" -name ".DS_Store" -delete
mkdir -p "$WORK/scripts_content"
cp "$HERE/postinstall_content.sh" "$WORK/scripts_content/postinstall"
chmod 755 "$WORK/scripts_content/postinstall"
pkgbuild --root "$WORK/root_content" --identifier "$BASE_ID.content" --version "$VERSION" \
         --install-location / --scripts "$WORK/scripts_content" "$WORK/pkgs/content.pkg" >/dev/null
echo "   ✓ content.pkg"

# ── 4. Gesamt-Installer ───────────────────────────────────────────
say "Baue Gesamt-Installer …"
sed -e "s/__VERSION__/$VERSION/g" -e "s/__ID__/$BASE_ID/g" -e "s/__ARCHS__/$HOST_ARCHS/g" \
    "$HERE/distribution.xml" > "$WORK/distribution.xml"
mkdir -p "$WORK/res"
cp "$RES/"* "$WORK/res/"
cp "$PROJ/LICENSE" "$WORK/res/license.txt"

PKG="$OUT/$NAME-$VERSION-macOS.pkg"
productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/res" \
             --package-path "$WORK/pkgs" "$PKG" >/dev/null

# ── 5. Download-Paket (z. B. für Gumroad) ─────────────────────────
say "Baue Download-ZIP …"
DIST="$WORK/$NAME-$VERSION-macOS"
mkdir -p "$DIST"
cp "$PKG" "$DIST/"
sed "s/__VERSION__/$VERSION/g" "$HERE/Docs/README.txt" > "$DIST/README.txt"
cp "$HERE/Docs/CHANGELOG.txt" "$HERE/Docs/THIRD-PARTY-NOTICES.txt" "$DIST/"
cp "$PROJ/LICENSE" "$DIST/LICENSE.txt"
cp "$HERE/uninstall_Fraktal612.command" "$DIST/"
chmod +x "$DIST/uninstall_Fraktal612.command"
ZIP="$OUT/$NAME-$VERSION-macOS.zip"
rm -f "$ZIP"
ditto -c -k --keepParent "$DIST" "$ZIP"

say "Fertig!"
echo "   Installer:     $PKG"
echo "   Download-ZIP:  $ZIP   ← das kommt zu Gumroad"
du -h "$ZIP" | awk '{print "   Größe ZIP: "$1}'
open -R "$ZIP"   # im Finder zeigen
