#!/bin/bash
# PNJ civils : garde-fou pour un créneau d'essai du créateur (rien ne doit tourner sur la machine). Git Bash :
#
#   bash Tools/pnj/arreter_avant.sh 18:40
#
# Attend l'heure donnée, puis arrête tout ce que la chaîne des civils a lancé : enchainer.sh, TRELLIS.2 (trellis2_objet.py sur
# Saved/Claude/PNJ), Blender (scripts de Tools/pnj), Unreal lancé par lancer_unreal.py pour un script de Tools/pnj (son journal est
# dans un dossier « pnj »), et retire le verrou de la carte graphique s'il est au nom de la session PNJ. Ne touche à rien d'autre.
HEURE=${1:-18:40}
VERROU=/d/Maestro/_outils/trellis2/cache/GPU_TRELLIS2_EN_COURS.txt
until [ "$(date +%H%M)" -ge "${HEURE/:/}" ]; do sleep 30; done
echo "[$(date +%H:%M)] arrêt de la chaîne des civils (créneau d'essai du créateur)"
powershell -NoProfile -c '
$cibles = Get-CimInstance Win32_Process | Where-Object {
  ($_.Name -eq "bash.exe" -and $_.CommandLine -match "Tools/pnj/enchainer.sh") -or
  ($_.Name -eq "python.exe" -and $_.CommandLine -match "trellis2_objet" -and $_.CommandLine -match "PNJ") -or
  ($_.Name -eq "python.exe" -and $_.CommandLine -match "lancer_unreal.py \.\./pnj/") -or
  ($_.Name -eq "blender.exe" -and $_.CommandLine -match "Tools/pnj/") -or
  ($_.Name -like "UnrealEditor*" -and $_.CommandLine -match "[\\/]pnj[\\/]")
}
foreach ($p in $cibles) { "arret {0} {1}" -f $p.ProcessId, $p.Name; Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue }
'
grep -q "session PNJ" "$VERROU" 2>/dev/null && rm -f "$VERROU" && echo "verrou PNJ retiré"
echo "[$(date +%H:%M)] fait"
