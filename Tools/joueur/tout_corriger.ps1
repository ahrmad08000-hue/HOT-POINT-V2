# Session Joueur (TJ1) : remet le pack RPG_Engine du projet dans son etat corrige.
#   .\Tools\joueur\tout_corriger.ps1             rejoue toutes les corrections sur la copie du projet (sans danger si deja faites)
#   .\Tools\joueur\tout_corriger.ps1 -Recopier   repart d'une copie NEUVE des originaux du createur (joueur ET menus, jamais modifies), puis corrige
# La copie neuve REMPLACE Content\RPG_Engine, ses acteurs externes et Content\UltimateMenu : tout changement fait a la main dans la copie est perdu.
param([switch]$Recopier,
      [string]$Original = "D:\Hot Point\Assette\nouve\RPG_Engine_Ultimate_Multiplayer_Framework_5.5\RPG Engine Ultimate Multiplayer Framework 5.5\RPGEngineUltimateMultipla\Content")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if ((Get-Process UnrealEditor*, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -gt 0) { "un Unreal tourne : rien fait"; exit 3 }
if ($Recopier) {
    if (-not (Test-Path "$Original\RPG_Engine")) { "original introuvable : $Original"; exit 2 }
    foreach ($d in "RPG_Engine", "__ExternalActors__\RPG_Engine", "__ExternalObjects__\RPG_Engine") {
        robocopy "$Original\$d" "$r\Content\$d" /MIR /R:1 /W:1 /NFL /NDL /NJH /NP /MT:8 | Select-Object -Last 8 | Where-Object { $_ -match "Fich|Files" }
    }
    python -I -B "$r\Tools\nettoyage\nettoyer_pack.py" "$r\Content\RPG_Engine" "$r\Content\__ExternalActors__\RPG_Engine" "$r\Content\__ExternalObjects__\RPG_Engine" | Select-Object -Last 1
    # le pack de menus du createur (Content\UltimateMenu) repart aussi de son original
    & "$PSScriptRoot\menus_repartir.ps1" -Tout
}
& "$PSScriptRoot\lancer_script.ps1" -Nom tout_corriger -Motif "TJ1 TOUT|FINI |ARRET|ROUGE|enregistre"
