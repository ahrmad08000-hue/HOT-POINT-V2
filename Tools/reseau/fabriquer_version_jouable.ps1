# Fabrique la version jouable Windows de POINT CHAUD (compilation, cuisson, empaquetage) à copier sur un autre PC.
# Usage (PowerShell, Unreal FERMÉ) :  .\Tools\reseau\fabriquer_version_jouable.ps1
# Résultat : Saved\Claude\T02\PointChaud_T02\  (dossier à copier) et Saved\Claude\T02\PointChaud_T02.zip
# Rien de tout cela n'est enregistré dans Git (le dossier Saved\ est ignoré).
param(
    [string]$Sortie = "Saved\Claude\T02",
    [string]$Carte = "/Game/VilleNeuve/L_VilleNeuve",
    [string]$Nom = "PointChaud_T02",
    [switch]$SansZip
)

$ErrorActionPreference = "Stop"
$racine = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$moteur = "C:\Users\Ahramd\Epic Games\UE_5.9\Engine"
$uat = Join-Path $moteur "Build\BatchFiles\RunUAT.bat"
$projet = Join-Path $racine "HotPoint.uproject"
$dossierSortie = Join-Path $racine $Sortie
$archive = Join-Path $dossierSortie "archive_uat"
$livraison = Join-Path $dossierSortie $Nom
$journal = Join-Path $dossierSortie "empaquetage.log"

if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    throw "Unreal est ouvert : le fermer (Fichier > Quitter) puis relancer ce script."
}

New-Item -ItemType Directory -Force $dossierSortie | Out-Null
if (Test-Path $archive) { Remove-Item -Recurse -Force $archive }

$chrono = [Diagnostics.Stopwatch]::StartNew()
Write-Host "Cuisson et empaquetage (10 à 40 minutes la première fois)... journal : $journal"

# -noxgecontroller : IncrediBuild est installe sur ce PC mais ne repond pas ; sans cette option la
# preparation reussit puis reste bloquee a la fermeture (XGEControllerModule.cpp, ShutdownModule, 02/01).
& $uat BuildCookRun `
    "-project=$projet" -noP4 -utf8output `
    -platform=Win64 -clientconfig=Development `
    -build -cook -stage -pak -package -compressed `
    "-AdditionalCookerOptions=-noxgecontroller" `
    "-map=$Carte" `
    -archive "-archivedirectory=$archive" `
    *> $journal

if ($LASTEXITCODE -ne 0) {
    Write-Host "L'empaquetage a échoué (code $LASTEXITCODE). Dernières erreurs :"
    Select-String -Path $journal -Pattern "Error:|error C|ERROR" | Select-Object -Last 15 | ForEach-Object { $_.Line }
    exit $LASTEXITCODE
}

# Le dossier du jeu : <archive>\Windows (ou WindowsClient selon la version du moteur)
$jeu = Get-ChildItem $archive -Directory | Where-Object { $_.Name -like "Windows*" } | Select-Object -First 1
if (-not $jeu) { throw "Dossier du jeu introuvable dans $archive" }

# Ne pas remplacer une livraison existante si la nouvelle est privée de ses données.
if ($Carte -eq "/Game/VilleNeuve/L_VilleNeuve") {
    & python -I -B "$PSScriptRoot/verifier_version_pc30.py" $jeu.FullName
    if ($LASTEXITCODE -ne 0) { throw "Version incomplète. Contrôler le manifeste dans $($jeu.FullName)." }
}

if (Test-Path $livraison) { Remove-Item -Recurse -Force $livraison }
Copy-Item -Recurse $jeu.FullName $livraison
Copy-Item (Join-Path $PSScriptRoot "version_jouable\*") $livraison -Force

$zip = Join-Path $dossierSortie "$Nom.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
if ($SansZip) { $zip = "aucune" } else { & tar.exe -a -c -f $zip -C $dossierSortie $Nom }

$tailleGo = [Math]::Round(((Get-ChildItem $livraison -Recurse -File | Measure-Object Length -Sum).Sum) / 1GB, 2)
"Terminé en $([int]$chrono.Elapsed.TotalMinutes) min : $livraison ($tailleGo Go) ; archive : $zip"
