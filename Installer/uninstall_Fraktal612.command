#!/bin/bash
# Entfernt Fraktal612 (Plugins + App). Presets/Samples in Dokumente/Fraktal612 bleiben erhalten.
echo "Fraktal612 wird entfernt (Passwort nötig) …"
sudo rm -rf "/Library/Audio/Plug-Ins/VST3/Fraktal612.vst3" \
            "/Library/Audio/Plug-Ins/Components/Fraktal612.component" \
            "/Applications/Fraktal612.app" \
            "/Library/Application Support/Fraktal612"
for p in vst3 au app content; do sudo pkgutil --forget "com.richsplugins.fraktal612.$p" >/dev/null 2>&1; done
echo "Fertig. Deine Presets und Samples in ~/Documents/Fraktal612 wurden nicht gelöscht."
