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

    if (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue) { throw "Fermer Unreal avant la compilation." }
    $debut = Get-Date
    $travail = Join-Path $racine $atelier
    New-Item -ItemType Directory -Force -Path $travail | Out-Null
    $journal = Join-Path $travail "empaquetage.log"
    $uat = Join-Path $HOME "Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat"
    # Un seul espace temporaire de cuisson Unreal, sans archive UAT, sans zip et sans seconde installation.
    $options = @('BuildCookRun', "-project=$racine\HotPoint.uproject", '-noP4','-utf8output','-platform=Win64',
        '-clientconfig=Development','-build','-cook','-stage','-pak','-package','-compressed',
        '-AdditionalCookerOptions=-noxgecontroller','-map=/Game/VilleNeuve/L_VilleNeuve',"-stagingdirectory=$travail")
    & $uat @options *> $journal
    if ($LASTEXITCODE -ne 0) { throw "Preparation interrompue, voir $journal. Jeu conserve." }
    & python -I -B "$PSScriptRoot\reseau\verifier_version_pc30.py" $neuf
    if ($LASTEXITCODE -ne 0) { throw "Manifeste incomplet. Jeu conserve." }
    $paquet = Get-Item -LiteralPath (Join-Path $neuf "HotPoint\Content\Paks\HotPoint-Windows.utoc")
    if ($paquet.LastWriteTime -lt $debut) { throw "Paquet ancien. Jeu conserve." }
    if (Get-Process HotPoint -ErrorAction SilentlyContinue) { throw "Jeu rouvert pendant la fabrication. Fermer le jeu." }

    # Aucun retrait du dossier Jeu ni des sauvegardes. Deplacer uniquement les fichiers du lot valide.
    $source = [IO.Path]::GetFullPath($neuf) + '\'
    $destination = [IO.Path]::GetFullPath($jeu) + '\'
    $controle = [StringComparison]::OrdinalIgnoreCase
    if ($source -ne ([IO.Path]::GetFullPath($racine) + '\Saved\Claude\Jeu_fabrication\Windows\') -or
        $destination -ne ([IO.Path]::GetFullPath($racine) + '\Jeu\')) { throw "Chemin de livraison inattendu." }
    $fichiers = @(Get-ChildItem -LiteralPath $neuf -Recurse -File -Force)
    $dossiers = @{}
    foreach ($item in $fichiers) {
        if (-not $item.FullName.StartsWith($source, $controle)) { throw "Source hors atelier." }
        $relatif = $item.FullName.Substring($source.Length)
        $cible = [IO.Path]::GetFullPath((Join-Path $jeu $relatif))
        if (-not $cible.StartsWith($destination, $controle) -or $relatif.StartsWith('HotPoint\Saved\', $controle)) {
            throw "Destination interdite : $relatif"
        }
        $parent = Split-Path -Parent $cible
        if (-not $dossiers.ContainsKey($parent)) {
            for ($dir = $parent; $dir.Length -ge $jeu.Length; $dir = Split-Path -Parent $dir) {
                if ((Test-Path -LiteralPath $dir) -and ((Get-Item -LiteralPath $dir -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                    throw "Jonction dans le dossier du jeu : $dir"
                }
            }
            New-Item -Path $parent -ItemType Directory -Force | Out-Null
            $dossiers[$parent] = $true
        }
    }
    foreach ($item in $fichiers) {
        $cible = Join-Path $jeu $item.FullName.Substring($source.Length)
        Move-Item -LiteralPath $item.FullName -Destination $cible -Force
    }
    Copy-Item (Join-Path $PSScriptRoot "reseau\version_jouable\*") $jeu -Force
    & python -I -B "$PSScriptRoot\reseau\verifier_version_pc30.py" $jeu
    if ($LASTEXITCODE -ne 0) { throw "Controle de Jeu a reprendre." }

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
