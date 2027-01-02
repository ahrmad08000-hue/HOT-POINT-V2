# Le jeu unique de POINT CHAUD : le fabrique dans le dossier Jeu\ et (re)cree le raccourci du Bureau.
# Apres tout changement du jeu (Claude ou Codex), relancer ce script, sinon le createur joue une version ancienne.
# Usage (Unreal et jeu fermes) :  powershell -ExecutionPolicy Bypass -File Tools\fabriquer_jeu.ps1
# Les sauvegardes du joueur (Jeu\HotPoint\Saved) sont gardees d'une fabrication a l'autre.
param([switch]$RaccourciSeulement)

$ErrorActionPreference = "Stop"
$racine = Split-Path -Parent $PSScriptRoot
$jeu = Join-Path $racine "Jeu"
$atelier = "Saved\Claude\Jeu_fabrication"
$neuf = Join-Path $racine "$atelier\Windows"
$arguments = '"/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS" -Titre -StableNullID -nosplash ' +
    '-dpcvars=r.Shadow.Virtual.Enable=0 "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"'

if (-not $RaccourciSeulement) {
    if (Get-Process HotPoint -ErrorAction SilentlyContinue) { throw "Le jeu est ouvert : le fermer puis relancer." }

    $debut = Get-Date
    & (Join-Path $PSScriptRoot "reseau\fabriquer_version_jouable.ps1") -Sortie $atelier -Nom "Windows" -SansZip
    $exe = Join-Path $neuf "HotPoint.exe"
    $paquet = Get-ChildItem (Join-Path $neuf "HotPoint\Content\Paks") -File -ErrorAction SilentlyContinue |
        Where-Object { $_.LastWriteTime -ge $debut }
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exe) -or -not $paquet) { throw "Fabrication ratee : l'ancien jeu est garde." }

    # Les donnees du joueur passent dans le jeu neuf AVANT que l'ancien soit retire.
    $sauve = Join-Path $jeu "HotPoint\Saved"
    if (Test-Path $sauve) {
        $cible = Join-Path $neuf "HotPoint\Saved"
        if (Test-Path $cible) { Remove-Item -Recurse -Force $cible }
        Move-Item $sauve $cible
    }
    if (Test-Path $jeu) { Remove-Item -Recurse -Force $jeu }
    Move-Item $neuf $jeu
    # les copies de travail de la fabrication (8 Go) ne servent plus
    Remove-Item -Recurse -Force (Join-Path $racine "$atelier\archive_uat") -ErrorAction SilentlyContinue

    $commit = & git -C $racine rev-parse --short HEAD
    $reste = & git -C $racine status --porcelain
    $suite = ""
    if ($reste) { $suite = " (plus des changements non enregistres)" }
    Set-Content (Join-Path $jeu "version.txt") -Encoding utf8 `
        -Value ("Jeu fabrique le {0}, depuis le commit {1}{2}" -f (Get-Date -Format "dd/MM/yyyy HH:mm"), $commit, $suite)
}

$exe = Join-Path $jeu "HotPoint.exe"
if (-not (Test-Path $exe)) { throw "Pas de jeu dans $jeu : lancer ce script sans -RaccourciSeulement." }
$bureau = [Environment]::GetFolderPath("Desktop")
$raccourci = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $bureau "POINT CHAUD.lnk"))
$raccourci.TargetPath = $exe
$raccourci.Arguments = $arguments
$raccourci.WorkingDirectory = $jeu
$raccourci.IconLocation = "$exe,0"
$raccourci.Description = "POINT CHAUD"
$raccourci.Save()
"Jeu : $jeu ; raccourci : $(Join-Path $bureau 'POINT CHAUD.lnk')"
