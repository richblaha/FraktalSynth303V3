#!/bin/bash
# Fraktal612 – Installation für Linux (für den aktuellen Benutzer, kein sudo nötig)
set -e
cd "$(dirname "$0")"
DOCS="$(xdg-user-dir DOCUMENTS 2>/dev/null || echo "$HOME/Documents")"

echo "Installiere Fraktal612 …"
mkdir -p "$HOME/.vst3" "$HOME/.local/bin" "$HOME/.local/share/applications" \
         "$HOME/.local/share/icons/hicolor/512x512/apps" "$DOCS/Fraktal612/Presets" "$DOCS/Fraktal612/Samples"

rm -rf "$HOME/.vst3/Fraktal612.vst3"
cp -r Fraktal612.vst3 "$HOME/.vst3/"
install -m 755 Fraktal612 "$HOME/.local/bin/Fraktal612"
cp Fraktal612_Icon.png "$HOME/.local/share/icons/hicolor/512x512/apps/fraktal612.png"

cat > "$HOME/.local/share/applications/fraktal612.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=Fraktal612
Comment=Chaos & fractal synthesizer
Exec=$HOME/.local/bin/Fraktal612
Icon=fraktal612
Categories=AudioVideo;Audio;Music;
DESK

# Presets/Samples: vorhandene Dateien NICHT überschreiben
cp -rn Presets/. "$DOCS/Fraktal612/Presets/" 2>/dev/null || true
cp -rn Samples/. "$DOCS/Fraktal612/Samples/" 2>/dev/null || true

echo "Fertig."
echo "  VST3:        ~/.vst3/Fraktal612.vst3"
echo "  App:         ~/.local/bin/Fraktal612 (auch im Anwendungsmenü)"
echo "  Presets:     $DOCS/Fraktal612"
echo "Bitte in der DAW (Reaper, Bitwig, Ardour …) die Plugins neu scannen."
