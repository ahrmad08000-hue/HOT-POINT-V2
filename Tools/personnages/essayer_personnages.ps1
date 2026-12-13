# TP1 : essayer la création de personnage à 2 joueurs SIMULÉS sur ce PC : un hôte (fenêtre de gauche) et un invité (fenêtre de droite),
# avec du retard et des paquets perdus chez l'invité, comme sur un vrai réseau. Chaque fenêtre garde son propre personnage enregistré
# (-ProfilPersonnage=Hote / Invite). Repris de Tools/reseau/jouer_a_2_simule.ps1.
# Usage : double-cliquer sur Tools\personnages\Essayer_personnages.bat
#   -Nouveau : efface les deux personnages enregistrés (l'écran de création s'ouvre dans les deux fenêtres)
# Unreal (l'éditeur) doit être FERMÉ. Les deux fenêtres se ferment avec Alt+F4.
param(
    [switch]$Nouveau,
    [int]$RetardParSensMs = 50,
    [int]$PertesPct = 1
)

$racine = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$exe = "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$projet = Join-Path $racine "HotPoint.uproject"

# un Unreal, ou une compilation : en UE 5.8 elle tourne sous dotnet.exe (UnrealBuildTool.dll), comme vu par Tools/ville_neuve/lancer_unreal.py
$occupe = Get-CimInstance Win32_Process | Where-Object { $_.Name -like "UnrealEditor*" -or $_.Name -eq "UnrealBuildTool.exe" -or ($_.Name -eq "dotnet.exe" -and $_.CommandLine -match "UnrealBuildTool") }
if ($occupe) {
    Write-Host "Unreal (ou une compilation) est déjà ouvert : attendez qu'il se ferme, puis relancez ce script."
    exit 1
}

if ($Nouveau) {
    foreach ($nom in @("ProfilPersonnage_Hote", "ProfilPersonnage_Invite")) {
        $fichier = Join-Path $racine "Saved\SaveGames\$nom.sav"
        if (Test-Path $fichier) { Remove-Item $fichier -Confirm:$false }
    }
    Write-Host "Personnages enregistrés effacés : l'écran de création va s'ouvrir."
}

# le mode de jeu du prototype : les joueurs arrivent à pied (personnage du jeu)
$carte = "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode"
$commun = @("-game", "-windowed", "-ResX=950", "-ResY=1000", "-nosplash", "-log", "-dpcvars=r.Shadow.Virtual.Enable=0")

Write-Host "1/2 Lancement de l'hôte (fenêtre de gauche)..."
Start-Process -FilePath $exe -ArgumentList (@("`"$projet`"", "${carte}?listen", "-WinX=0", "-WinY=0", "-ProfilPersonnage=Hote") + $commun)

Start-Sleep -Seconds 30

$retard = "PktLagMin=${RetardParSensMs}?PktLagMax=${RetardParSensMs}?PktIncomingLagMin=${RetardParSensMs}?PktIncomingLagMax=${RetardParSensMs}"
$pertes = "PktLoss=${PertesPct}?PktIncomingLoss=${PertesPct}"
Write-Host "2/2 Lancement de l'invité (fenêtre de droite), $RetardParSensMs ms par sens et $PertesPct % de paquets perdus..."
Start-Process -FilePath $exe -ArgumentList (@("`"$projet`"", "127.0.0.1?${retard}?${pertes}", "-WinX=960", "-WinY=0", "-ProfilPersonnage=Invite") + $commun)

Write-Host ""
Write-Host "Dans chaque fenêtre : choisissez la tenue (flèches), la peau (pastilles), la corpulence (curseur), puis CONFIRMER."
Write-Host "Ensuite, regardez l'autre joueur : il doit avoir la tenue, la peau et la corpulence choisies dans l'autre fenêtre."
Write-Host "Pour refaire un personnage : relancer avec -Nouveau (Essayer_personnages_nouveau.bat). Alt+F4 pour fermer."
