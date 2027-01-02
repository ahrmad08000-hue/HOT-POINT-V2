# Pose bob 2.0 (modeles 3D, https://github.com/bndrwe/bob, licence MIT) dans Tools\bob\bob.exe.
# Version figee : l'empreinte doit correspondre, sinon rien n'est installe. Aucun PATH ni reglage du PC modifie.
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
$empreinte = "758e32d360d9de291f5c39ba13a4cf2b9be6e1127efbc1bb3d647905fb4a1121"
$adresse = "https://github.com/bndrwe/bob/releases/download/v2.0/bob-windows-x86_64.exe"
$cible = Join-Path $PSScriptRoot "bob.exe"
if ((Test-Path $cible) -and (Get-FileHash $cible -Algorithm SHA256).Hash -eq $empreinte) { "bob est deja la."; exit 0 }
$neuf = "$cible.nouveau"
Invoke-WebRequest -UseBasicParsing -Uri $adresse -OutFile $neuf
if ((Get-FileHash $neuf -Algorithm SHA256).Hash -ne $empreinte) {
    Remove-Item $neuf
    throw "Fichier telecharge different de celui verifie : rien n'est installe."
}
Move-Item -Force $neuf $cible
& $cible version
