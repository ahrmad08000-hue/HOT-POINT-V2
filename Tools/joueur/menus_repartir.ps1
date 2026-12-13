# Session Joueur (TJ1) : repart de l'ORIGINAL du createur pour des ecrans du pack de menus (copie de fichiers, hors Unreal), avant de
# rejouer les scripts menus_1x. A utiliser quand un script change d'avis sur un ecran deja modifie. L'original n'est jamais modifie.
#   .\Tools\joueur\menus_repartir.ps1 -Ecrans UserInterface\Examples\InGame\WB_PausedSettingsPanel
#   .\Tools\joueur\menus_repartir.ps1 -Tout        tout le pack (puis menus_10_socle, menus_11_ecrans)
param([string[]]$Ecrans = @(), [switch]$Tout,
      [string]$Original = "D:\Hot Point\Assette\Exemples\Ultimate Menu System 4.27\Ultimate Menu System 4.27\UltimateMenuSystem\Content\UltimateMenu")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if ((Get-Process UnrealEditor*, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -gt 0) { "un Unreal tourne : rien fait"; exit 3 }
if (-not (Test-Path $Original)) { "original introuvable : $Original"; exit 2 }
$cible = "$r\Content\UltimateMenu"
if ($Tout) {
    robocopy $Original $cible /MIR /R:1 /W:1 /NFL /NDL /NJH /NP /MT:8 | Select-Object -Last 8 | Where-Object { $_ -match "Fich|Files" }
    python -I -B "$r\Tools\nettoyage\nettoyer_pack.py" $cible | Select-Object -Last 1
    "pack de menus recopie en entier"
    exit 0
}
foreach ($e in $Ecrans) {
    $source = Join-Path $Original ($e + ".uasset")
    if (-not (Test-Path $source)) { "absent de l'original : $e"; continue }
    $copie = Join-Path $cible ($e + ".uasset")
    Copy-Item $source $copie -Force
    (Get-Item $copie).LastWriteTime = Get-Date
    "recopie de l'original : $e"
}
