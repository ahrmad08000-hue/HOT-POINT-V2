#!/usr/bin/env bash
# Photographie chaque planche HTML en PNG 1920 x 1080 avec Chrome sans fenêtre.
# Usage : bash photographier.sh [nom_sans_extension ...]   (sans argument : toutes)
cd "$(dirname "$0")"
CHROME="C:/Program Files/Google/Chrome/Application/chrome.exe"
mkdir -p images
noms=("$@"); [ ${#noms[@]} -eq 0 ] && noms=($(ls *.html | sed 's/\.html$//'))
for n in "${noms[@]}"; do
  "$CHROME" --headless --disable-gpu --hide-scrollbars --force-device-scale-factor=1 \
    --virtual-time-budget=3000 --window-size=1920,1080 \
    --screenshot="$(cygpath -w "$PWD")\\images\\$n.png" "file:///$(cygpath -m "$PWD")/$n.html" >/dev/null 2>&1
  echo "$n -> images/$n.png"
done
