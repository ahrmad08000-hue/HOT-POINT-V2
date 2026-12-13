#!/bin/bash
# Objets 3D (TM2 §8) : image détourée -> GLB par trellis.cpp, mode 1024, atlas 2048. Prendre la file Unreal avant (carte graphique).
# Usage : generer.sh <dossier Saved/Claude/Objets3D> <graine> <objet...>   (lit <dossier>/images/<objet>_detoure.png)
D="$1"; G="$2"; shift 2
S=D:/Maestro/_outils/comparaison_3d/scripts
PY=/c/Users/Ahramd/AppData/Local/Programs/Python/Python312/python.exe
for o in "$@"; do
  s="$D/$o/graine_$G"; mkdir -p "$s"
  $PY -I -B $S/mesurer_gpu.py "$s/mesure.json" "$s/generation.log" -- D:/Maestro/_outils/trellis_cpp/bin/trellis-cli.exe \
    "$D/images/${o}_detoure.png" "$s/objet.glb" --models D:/Maestro/_outils/trellis_cpp/poids --res 1024 --seed "$G" --atlas 2048 --webp off --require-gpu --verbose
done
