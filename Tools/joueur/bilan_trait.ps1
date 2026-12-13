# Session Joueur (TJ1) : sur un passage de essai_serveur_dedie.ps1, ce que le trace de balle du pack MONTRE au tireur (client 2,
# commande HotPoint.JoueurPack.TraceDuPack) a cote de ce que le SERVEUR decide, sur un joueur puis sur un civil.
#   .\Tools\joueur\bilan_trait.ps1 [-Dossier dedie]
param([string]$Dossier = "dedie")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
"--- ce que le trace du pack montre au tireur (client 2)"
Select-String -Path "$d\journal_client2.log" -Pattern "TJ1 TRACE DU PACK : (.*)$" | ForEach-Object { ($_.Matches[0].Groups[1].Value -replace 'UAID_\w+', '') } | ForEach-Object { "   " + $_.Substring(0, [Math]::Min(250, $_.Length)) }
"--- ce que le serveur decide"
$js = "$d\journal_dedie.log"
Select-String -Path $js -Pattern "TJ1 RESEAU serveur : (le serveur a pose \S+ a 4 m du civil.*|aucun civil.*)$" | ForEach-Object { "   " + $_.Matches[0].Groups[1].Value }
$apres = $false
$joueur = 0; $civil = 0; $decor = 0; $rien = 0; $avantJoueur = 0
foreach ($l in (Select-String -Path $js -Pattern "TJ1 RESEAU serveur : (le serveur a pose \S+ a 4 m du civil|TIR de BP_RPG_Character_C_1 \(FUSIL_ASSAUT\) ACCEPTE : (touche (\S+)|le decor|rien touche))")) {
    if ($l.Line -match 'a 4 m du civil') { $apres = $true; continue }
    if (-not $apres) { if ($l.Line -match 'touche BP_RPG') { $avantJoueur++ }; continue }
    if ($l.Line -match 'touche HotPointCivil') { $civil++ } elseif ($l.Line -match 'touche ') { $joueur++ } elseif ($l.Line -match 'le decor') { $decor++ } else { $rien++ }
}
"   sur le joueur (avant d'etre pose pres du civil) : $avantJoueur coups au but"
"   pres du civil : $civil balles sur le civil, $decor arretees par le decor, $rien dans le vide, $joueur sur un autre personnage"
