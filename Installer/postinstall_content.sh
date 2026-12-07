#!/bin/bash
# Kopiert die Factory-Presets und -Samples in ~/Documents/Fraktal612 des angemeldeten Nutzers.
# Vorhandene Dateien werden NICHT überschrieben (eigene Presets bleiben sicher).
SRC="/Library/Application Support/Fraktal612/Factory"
USER_NAME="$(stat -f%Su /dev/console)"
if [ -z "$USER_NAME" ] || [ "$USER_NAME" = "root" ] || [ "$USER_NAME" = "loginwindow" ]; then
  exit 0   # niemand angemeldet → Fraktal612 findet die Inhalte später nicht automatisch
fi
HOME_DIR="$(dscl . -read "/Users/$USER_NAME" NFSHomeDirectory | awk '{print $2}')"
DEST="$HOME_DIR/Documents/Fraktal612"
mkdir -p "$DEST/Presets" "$DEST/Samples"
rsync -a --ignore-existing "$SRC/Presets/" "$DEST/Presets/"
rsync -a --ignore-existing "$SRC/Samples/" "$DEST/Samples/"
chown -R "$USER_NAME":staff "$DEST"
exit 0
