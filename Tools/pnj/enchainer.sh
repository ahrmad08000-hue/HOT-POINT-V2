#!/bin/bash
# PNJ civils : enchaîne les étapes qui demandent la carte graphique, sans jamais tourner en même temps qu'un autre travail sur elle
# (session carrosseries : D:/Maestro/_outils/trellis2/scripts/lancer_lot.sh, qui attend lui-même qu'elle soit libre). Git Bash :
#
#   bash Tools/pnj/enchainer.sh [--generer civil_04_homme_affaires,civil_12_homme_qamis] [--graines "42 7 123"] [--habiller]
#                               [--photos Civil_01,...] [--entre-voitures]
#
# --generer : TRELLIS.2 en mode 1024 (une génération par processus, méthode §6), une graine par dossier essai_1024_<graine>, puis
#             choix de la graine (Tools/pnj/choisir_graine.py) et nettoyage (Tools/pnj/nettoyer.py) du meilleur essai ;
# --habiller : poids de peau dans Unreal (poids_unreal.py), sortie des données (sortir_poids.py) et contrôle chiffré (etirement.py) ;
# --photos : photos dans Unreal (Tools/pnj/photos_civils.py, éditeur à l'écran), en dernier.
# Avant chaque génération : attend qu'aucun TRELLIS (generer2.py, trellis2_objet.py) ne tourne et que le verrou des carrosseries
# (cache/GPU_TRELLIS2_EN_COURS.txt) soit absent ; pendant nos générations, le verrou porte notre nom. Avant les photos : pareil, et
# aucun Unreal. Par défaut on laisse ensuite 25 s au lot des carrosseries pour prendre son tour ; --entre-voitures (choix du créateur
# du 06/11 : « passer entre 2 voitures ») part dès que la carte est libre. Le lot des carrosseries attend tant qu'un processus python
# « trellis » tourne : les photos sont lancées avec l'argument --pause-trellis2 (ignoré par lancer_unreal.py) pour qu'il attende aussi.
cd "$(dirname "$0")/../.."
RACINE=$(pwd)
VERROU=/d/Maestro/_outils/trellis2/cache/GPU_TRELLIS2_EN_COURS.txt
BLENDER="/c/Program Files/Blender Foundation/Blender 5.2/blender.exe"
PHOTOS=""; GENERER=""; GRAINES="42 7 123"; HABILLER=""; CEDER=25
while [ $# -gt 0 ]; do
  case "$1" in
    --photos) PHOTOS="$2"; shift 2 ;;
    --generer) GENERER="$2"; shift 2 ;;
    --graines) GRAINES="$2"; shift 2 ;;
    --habiller) HABILLER=1; shift ;;
    --entre-voitures) CEDER=0; shift ;;
    --essai-compter) compter_seul=1; shift ;;
    *) echo "option inconnue : $1"; exit 2 ;;
  esac
done

compter() {
  # nombre de processus TRELLIS (et d'Unreal si $1 = unreal)
  local ps='$n = @(Get-CimInstance Win32_Process | Where-Object { $_.Name -eq "python.exe" -and $_.CommandLine -match "generer2|trellis2_objet" }).Count; if ($env:PNJ_AVEC_UNREAL -eq "1") { $n += @(Get-Process UnrealEditor* -ErrorAction SilentlyContinue).Count }; $n'
  if [ "$1" = "unreal" ]; then
    PNJ_AVEC_UNREAL=1 powershell -NoProfile -c "$ps" | tr -d '\r '
  else
    PNJ_AVEC_UNREAL=0 powershell -NoProfile -c "$ps" | tr -d '\r '
  fi
}

unreal_ou_compilation() {
  # la vérification de lancer_unreal.py elle-même (Unreal, Live Coding, compilation par dotnet / UnrealBuildTool : commit c1eafc3)
  ! python -I -B -c "import sys; sys.path.insert(0, 'Tools/ville_neuve'); import lancer_unreal as L; sys.exit(1 if L.unreal_tourne() else 0)"
}

occupe() {
  [ -f "$VERROU" ] && return 0
  [ "$1" = "unreal" ] && unreal_ou_compilation && return 0
  [ "$(compter "$1")" != "0" ]
}

lancer() {
  # lance un script Unreal par lancer_unreal.py ; s'il refuse (un autre Unreal ou une compilation vient de démarrer), attend et
  # recommence (10 fois au plus)
  local essai sortie
  for essai in 1 2 3 4 5 6 7 8 9 10; do
    sans_unreal
    sortie=$(python -I Tools/ville_neuve/lancer_unreal.py "$@" 2>&1 | tail -1)
    echo "$sortie"
    echo "$sortie" | grep -q "tourne d" || return 0
    sleep 20
  done
  return 1
}

attendre() {
  until ! occupe "$1"; do sleep 20; done
  if [ "$CEDER" -gt 0 ]; then
    sleep "$CEDER"               # le lot des carrosseries vérifie deux fois à 20 s d'écart : on lui laisse prendre son tour
    until ! occupe "$1"; do sleep 20; done
  fi
}

sans_unreal() {
  while unreal_ou_compilation; do sleep 20; done
}

[ -n "$compter_seul" ] && { compter; compter unreal; exit 0; }

if [ -n "$GENERER" ]; then
  source /d/Maestro/_outils/trellis2/scripts/env.sh
  cd "$RACINE"
  for civil in ${GENERER//,/ }; do
    for g in $GRAINES; do
      sortie="Saved/Claude/PNJ/civils/$civil/essai_1024_$g"
      [ -f "$sortie/objet.glb" ] && continue
      attendre
      echo "PNJ $civil graine $g depuis $(date '+%d/%m %H:%M') (session PNJ)" > "$VERROU"
      echo "[$(date +%H:%M)] TRELLIS.2 $civil graine $g"
      mkdir -p "$sortie"
      # 15 min au plus : une graine peut partir en dizaines de millions de faces (qamis, graine 7 : 40 min, carte graphique pleine)
      HF_HUB_OFFLINE=1 timeout 900 /d/Maestro/_outils/trellis2/venv/Scripts/python.exe Tools/ville_neuve/trellis2_objet.py \
        --image "Saved/Claude/PNJ/civils/$civil/rgba.png" --sortie "$sortie" --type 1024 --graine "$g" > "$sortie/generation.log" 2>&1
      code=$?
      if [ "$code" = "124" ]; then
        # le lanceur du venv est coupé, mais pas forcément le vrai Python qu'il a lancé (Windows) : on arrête aussi celui-ci
        PNJ_SORTIE="essai_1024_$g" PNJ_CIVIL="$civil" powershell -NoProfile -c 'Get-CimInstance Win32_Process -Filter "name=''python.exe''" | Where-Object { $_.CommandLine -match "trellis2_objet" -and $_.CommandLine -match $env:PNJ_CIVIL -and $_.CommandLine -match $env:PNJ_SORTIE } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }'
        rm -f "$sortie/objet.glb"
      fi
      echo "[$(date +%H:%M)] fin $civil graine $g code $code"
      grep -q "session PNJ" "$VERROU" 2>/dev/null && rm -f "$VERROU"
    done
    "$BLENDER" -b --factory-startup --disable-autoexec --python Tools/pnj/choisir_graine.py -- "Saved/Claude/PNJ/civils/$civil" 2>&1 | grep "PNJ"
    choix=$(python -c "import json;print(json.load(open('Saved/Claude/PNJ/civils/$civil/graines.json'))['choix'] or '')")
    if [ -z "$choix" ]; then echo "[$(date +%H:%M)] $civil : aucune graine valide"; continue; fi
    "$BLENDER" -b --factory-startup --disable-autoexec --python Tools/pnj/nettoyer.py -- \
      "Saved/Claude/PNJ/civils/$civil/$choix/objet.glb" "Saved/Claude/PNJ/civils/$civil/nettoye" > "Saved/Claude/PNJ/civils/$civil/nettoyage.log" 2>&1
    grep "PNJ NETTOYAGE" "Saved/Claude/PNJ/civils/$civil/nettoyage.log" | cut -c1-400
  done
fi

if [ -n "$HABILLER" ] && [ -n "$GENERER" ]; then
  echo "[$(date +%H:%M)] poids de peau $GENERER"
  PNJ_CIVILS="$GENERER" lancer ../pnj/poids_unreal
  grep "PNJ POIDS" Saved/Claude/pnj/poids_unreal.log | cut -c1-300
  PNJ_CIVILS="$GENERER" lancer ../pnj/sortir_poids
  for civil in ${GENERER//,/ }; do
    "$BLENDER" -b --factory-startup --disable-autoexec --python Tools/pnj/etirement.py -- "Saved/Claude/PNJ/civils/$civil" 2>&1 | grep "PNJ ETIREMENT" | cut -c1-600
  done
fi

if [ -n "$PHOTOS" ]; then
  attendre unreal
  echo "[$(date +%H:%M)] photos $PHOTOS"
  PNJ_CIVILS="$PHOTOS" lancer ../pnj/photos_civils --ecran --pause-trellis2
fi

echo "[$(date +%H:%M)] enchainement fini"
