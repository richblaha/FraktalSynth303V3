#!/bin/bash
# Entfernt Fraktal612. Presets und Samples in Dokumente/Fraktal612 bleiben erhalten.
rm -rf "$HOME/.vst3/Fraktal612.vst3" "$HOME/.local/bin/Fraktal612" \
       "$HOME/.local/share/applications/fraktal612.desktop" \
       "$HOME/.local/share/icons/hicolor/512x512/apps/fraktal612.png"
echo "Fraktal612 entfernt. Presets/Samples in Dokumente/Fraktal612 wurden behalten."
