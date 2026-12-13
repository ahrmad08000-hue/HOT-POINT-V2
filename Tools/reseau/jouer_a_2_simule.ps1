# Lance une partie à 2 joueurs SIMULÉS sur ce PC : un hôte (fenêtre de gauche) et un invité (fenêtre de droite)
# avec du retard et des paquets perdus, comme sur un vrai réseau. Pour le test de la voiture en réseau (T02).
# Usage : double-cliquer sur Tools\Jouer_a_2_simule.bat   (ou .\Tools\jouer_a_2_simule.ps1 -RetardParSensMs 50 -PertesPct 1)
# Unreal (l'éditeur) doit être FERMÉ. Les deux fenêtres se ferment avec Alt+F4.
param(
    [int]$RetardParSensMs = 50,   # 50 ms dans chaque sens = 100 ms aller-retour
    [int]$PertesPct = 1           # paquets perdus dans chaque sens
)

$racine = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$exe = "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$projet = Join-Path $racine "HotPoint.uproject"

if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    Write-Host "Unreal est déjà ouvert : fermez-le (Fichier > Quitter) puis relancez ce script."
    exit 1
}

$commun = @("-game", "-windowed", "-ResX=950", "-ResY=1000", "-nosplash", "-log")

Write-Host "1/2 Lancement de l'hôte (fenêtre de gauche)..."
Start-Process -FilePath $exe -ArgumentList (@("`"$projet`"", "/Game/VilleNeuve/L_VilleNeuve?listen", "-WinX=0", "-WinY=0") + $commun)

# l'invité attend que l'hôte soit prêt
Start-Sleep -Seconds 30

# attention : en PowerShell, "$a?b" lit une variable nommée « a?b » : les accolades ${...} sont indispensables
$retard = "PktLagMin=${RetardParSensMs}?PktLagMax=${RetardParSensMs}?PktIncomingLagMin=${RetardParSensMs}?PktIncomingLagMax=${RetardParSensMs}"
$pertes = "PktLoss=${PertesPct}?PktIncomingLoss=${PertesPct}"
Write-Host "2/2 Lancement de l'invité (fenêtre de droite), $RetardParSensMs ms par sens et $PertesPct % de paquets perdus..."
Start-Process -FilePath $exe -ArgumentList (@("`"$projet`"", "127.0.0.1?${retard}?${pertes}", "-WinX=960", "-WinY=0") + $commun)

Write-Host ""
Write-Host "Les deux fenêtres sont lancées. Cliquez sur une fenêtre pour conduire sa voiture :"
Write-Host "  - fenêtre de DROITE = l'invité (celui qui a du retard) : la conduite à tester"
Write-Host "  - fenêtre de GAUCHE = l'hôte : on y voit la voiture de l'invité"
Write-Host "Touches : ZQSD ou flèches, Espace = frein à main, Tab = caméra, Retour arrière = remettre la voiture. Alt+F4 pour fermer."
