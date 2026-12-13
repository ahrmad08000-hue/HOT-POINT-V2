# Session Joueur (TJ1) : REMET LA COPIE CORRIGEE DU PACK mise de cote avant une recopie (tout_corriger.ps1 -Recopier) qui a mal tourne.
# Rien n'est supprime : la copie neuve (brute ou a moitie corrigee) part dans un dossier a cote, la copie corrigee revient dans Content.
#   .\Tools\joueur\recopie_restaurer.ps1 -Sauvegarde "D:\Hot Point\HorsProjet\TJ1_avant_recopie_1511" [-Attendre]
#   -Attendre : attend qu'AUCUN Unreal ne soit ouvert (un jeu ouvert tient les fichiers) ; aucun processus n'est JAMAIS ferme par ce script.
#   -Garde    : fichier de garde du lanceur (Tools\Jouer.bat refuse de demarrer tant qu'il existe) ; retire quand la remise est faite.
#   -File     : fichier de la file d'Unreal ou ecrire la ligne de fin, seulement si la remise a reussi.
# Code de sortie : 0 = remis ; 2 = sauvegarde incomplete ; 3 = un Unreal tourne (sans -Attendre) ; 4 = deplacement refuse.
param([Parameter(Mandatory = $true)][string]$Sauvegarde, [switch]$Attendre, [string]$Rebut = "", [string]$Garde = "", [string]$File = "")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$c = "$r\Content"
if (-not $Rebut) { $Rebut = (Split-Path -Parent $Sauvegarde) + "\TJ1_recopie_annulee_" + (Get-Date).ToString("ddMM_HHmm") }
$paires = @(@("RPG_Engine", "RPG_Engine"), @("UltimateMenu", "UltimateMenu"), @("ExternalActors_RPG_Engine", "__ExternalActors__\RPG_Engine"), @("ExternalObjects_RPG_Engine", "__ExternalObjects__\RPG_Engine"))
foreach ($x in $paires) { if (-not (Test-Path "$Sauvegarde\$($x[0])")) { "sauvegarde incomplete : $Sauvegarde\$($x[0]) manque : rien fait"; exit 2 } }
function Ouverts { @(Get-Process UnrealEditor*, UnrealEditor-Cmd -ErrorAction SilentlyContinue) }
if ($Attendre) {
    # on attend la fermeture de chaque Unreal ouvert, l'un apres l'autre, jusqu'a ce qu'il n'y en ait plus pendant 3 secondes
    while ($true) {
        $ouverts = Ouverts
        if ($ouverts.Count -eq 0) { Start-Sleep -Seconds 3; if ((Ouverts).Count -eq 0) { break } else { continue } }
        "attente de la fermeture de $($ouverts[0].Name) $($ouverts[0].Id) (ouvert a $($ouverts[0].StartTime.ToString('HH:mm:ss')))"
        $ouverts[0].WaitForExit()
    }
    "plus aucun Unreal ouvert a $((Get-Date).ToString('HH:mm:ss'))"
}
elseif ((Ouverts).Count -gt 0) { "un Unreal tourne : rien fait (relancer quand il est ferme, ou avec -Attendre)"; exit 3 }
New-Item -ItemType Directory -Force $Rebut | Out-Null
try {
    foreach ($x in $paires) {
        if (Test-Path "$c\$($x[1])") { Move-Item "$c\$($x[1])" "$Rebut\$($x[0])" -ErrorAction Stop }
        Move-Item "$Sauvegarde\$($x[0])" "$c\$($x[1])" -ErrorAction Stop
    }
}
catch { "DEPLACEMENT REFUSE : $($_.Exception.Message) ; etat a verifier a la main (Content, $Sauvegarde, $Rebut)"; exit 4 }
$heure = (Get-Date).ToString('HH:mm')
"copie corrigee remise dans Content a $heure ; la copie neuve annulee est dans $Rebut"
if (@(Get-ChildItem $Sauvegarde -Force).Count -eq 0) { Remove-Item $Sauvegarde }
if ($Garde -and (Test-Path $Garde)) { Remove-Item $Garde; "garde du lanceur retiree" }
if ($File) { Add-Content -Path $File -Encoding utf8 -Value "**$heure (Joueur)** : FIN DU GEL (vraie cette fois) : la copie corrigee du pack est remise dans Content, Tools\Jouer.bat demarre de nouveau le bon jeu (paliers d4f25efe2 et 911892598)." }
exit 0
