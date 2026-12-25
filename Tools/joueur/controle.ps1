# Session Joueur (TJ1) : relit la ligne « start » d'un lanceur (memes options) et le lance SANS FENETRE (-RenderOffScreen) avec un script
# de controle de Tools\joueur (captures, sondes). Le jeu se ferme tout seul ; arrete d'office apres 14 minutes.
#   -Script controle_base   notre personnage de base (lanceur : -Lanceur Tools\joueur\Jouer_base.bat, l'ancien lanceur garde)
#   -Script controle_pack   le joueur du pack RPG_Engine (lanceur par defaut : Tools\Jouer.bat, le vrai lanceur du createur)
#   -Carte <chemin>         remplace la carte du lanceur (ex. /Game/RPG_Engine/Map/L_FeaturesOverview_WP), le mode de jeu est garde
#   -Role seul|serveur|client   serveur : la carte est ouverte en ecoute ; client : il rejoint 127.0.0.1 ; le role est donne au script (-TJ1Role=)
#   -Role dedie|client1|client2 serveur DEDIE (sans image ni script : son journal vient de notre code) et ses deux clients (essai_serveur_dedie.ps1)
#   -Dossier photos         sous-dossier de Saved\Claude\TJ1 pour le journal et les captures
#   -Images 30              plafond d'images par seconde pendant le controle
# Jamais pendant une compilation. Ecrire sa ligne dans la file d'Unreal avant.
param([string]$Script = "controle_base", [string]$Lanceur = "", [string]$Carte = "", [ValidatePattern("^(seul|serveur|client\d*|dedie)$")][string]$Role = "seul",
      [string]$Dossier = "photos", [int]$Images = 30, [switch]$SansAttendre, [string]$Ecran = "", [string]$Extra = "", [switch]$SansImage, [string]$LigneEnPlus = "", [int]$LimiteMin = 14)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not $Lanceur) { $Lanceur = "$r\Tools\Jouer.bat" }
$d = "$r\Saved\Claude\TJ1\$Dossier"
New-Item -ItemType Directory -Force $d | Out-Null
$vieux = "$d\avant_" + (Get-Date).ToString('HHmmss')
if ($Role -notlike "client*" -and @(Get-ChildItem $d -File).Count -gt 0) { New-Item -ItemType Directory -Force $vieux | Out-Null; Get-ChildItem $d -File | Move-Item -Destination $vieux -Force }
$ligne = Get-Content $Lanceur | Where-Object { $_ -match '^start ""' } | Select-Object -First 1
if (-not $ligne) { "ligne start introuvable dans $Lanceur"; exit 2 }
$m = [regex]::Match($ligne, '^start "" "([^"]+)" (.*)$')
$exe = $m.Groups[1].Value
$arguments = $m.Groups[2].Value.Replace('%~dp0..\..\', "$r\").Replace('%~dp0..\', "$r\")
# la fenetre du lanceur (variable %FENETRE% depuis le 15/11) : un controle prend toujours la fenetre d'essai
$arguments = $arguments.Replace('%FENETRE%', '-windowed -ResX=1600 -ResY=900')
# 07.29 (07/12) : l'ecran titre du lanceur (-Titre) n'est pas pour les controles ; -LigneEnPlus "-Titre" le remet (controle_lanceur)
$arguments = $arguments.Replace(' -Titre ', ' ')
# TL3 (19/12) : le lanceur garde le meme nom de joueur a chaque lancement ; les essais a plusieurs ont besoin de noms differents
if ($Role -ne "seul") { $arguments = $arguments.Replace(' -StableNullID ', ' ') }
$url = [regex]::Match($arguments, '"(/Game/[^"?]+)(\?[^"]*)?"')
if (-not $url.Success) { "carte introuvable dans la ligne du lanceur"; exit 2 }
$carteFinale = if ($Carte) { $Carte } else { $url.Groups[1].Value }
$options = $url.Groups[2].Value
if ($Role -eq "serveur") { $nouvelle = '"' + $carteFinale + $options + '?listen"' }
elseif ($Role -like "client*") { $nouvelle = '"127.0.0.1"' }
else { $nouvelle = '"' + $carteFinale + $options + '"' }
$arguments = $arguments.Replace($url.Value, $nouvelle)
# -Ecran 3440x1440 : remplace la taille de fenetre du lanceur (verifier les ancrages de l interface sur un ecran large)
if ($Ecran -match '^(\d+)x(\d+)$') { $arguments = $arguments -replace '-ResX=\d+', "-ResX=$($Matches[1])" -replace '-ResY=\d+', "-ResY=$($Matches[2])" }
$copie = Join-Path $env:TEMP "tj1_controle_${Role}_$Dossier.py"
Copy-Item (Join-Path $PSScriptRoot "$Script.py") $copie -Force
$py = "py " + $copie.Replace('\', '/')
if ($arguments -notmatch '"-ExecCmds=([^"]*)"') { "option -ExecCmds introuvable dans $Lanceur"; exit 2 }
$arguments = [regex]::Replace($arguments, '"-ExecCmds=([^"]*)"', { param($x) '"-ExecCmds=' + $x.Groups[1].Value + ', t.MaxFPS ' + $Images + ', ' + $py + '"' })
# un jeu sans fenetre n'est jamais au premier plan : sans ce reglage le moteur coupe son volume et l'enregistrement du son est vide
$arguments = $arguments + ' "-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0"'
# -SansImage (08.19, banc) : un client sans aucun dessin (moteur : -nullrhi), pour tenir plus de joueurs sur ce PC
if ($SansImage) { $arguments = $arguments + " -nullrhi" }
$arguments = $arguments + " -RenderOffScreen -TJ1Role=$Role -TJ1Dossier=$Dossier -abslog=`"$d\journal_$Role.log`""
if ($Role -eq "dedie") {
    # un serveur dedie : ni jeu local ni image ; aucun script (pas d'interface pour le faire tourner) : notre code ecrit son journal
    $arguments = $arguments.Replace(' -game ', ' -server -nullrhi -NoSound -unattended ').Replace(' -RenderOffScreen', '')
    $arguments = [regex]::Replace($arguments, '"-ExecCmds=([^"]*)"', '"-ExecCmds=HotPoint.JoueurPack.JournalReseau 1, net.RPC.Debug 1"')
}
# essai du serveur dedie : chaque machine ecrit les appels reseau qu'elle ENVOIE (lignes « Sent RPC » : qui annonce quoi a qui)
if ($Role -like "client*") { $arguments = $arguments.Replace(', ' + $py + '"', ', net.RPC.Debug 1, ' + $py + '"') }
# -Extra "commande 1, commande 2" : commandes de console ajoutees au lancement (ex. retard reseau simule : NetEmulation.PktLag 100)
if ($Extra) { $arguments = [regex]::Replace($arguments, '"-ExecCmds=([^"]*)"', { param($x) '"-ExecCmds=' + $x.Groups[1].Value + ', ' + $Extra + '"' }) }
# -LigneEnPlus "-Option" : options de ligne de commande en plus (fiche 08 (p) : -HotPointCanaux, octets par classe)
# T11 (19/12) : un essai ne touche jamais au personnage enregistre du createur
$arguments += " -ProfilPersonnage=essai_$Role"
# le port 18765 du MCP reste a l editeur ouvert (Tools\mcp_unreal.py) : un controle prend le sien
$arguments += " -ModelContextProtocolPort=$(19000 + $PID % 190)"
if ($LigneEnPlus) { $arguments += " " + $LigneEnPlus }
$debut = Get-Date
$p = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru
"lance $Role (processus $($p.Id)) a $((Get-Date).ToString('HH:mm:ss')), carte $carteFinale, $Images images/s au plus"
if ($SansAttendre) { return }
if (-not $p.WaitForExit($LimiteMin * 60000)) { Stop-Process -Id $p.Id -Force; "ARRETE apres $LimiteMin min (pas ferme tout seul)" } else { "ferme tout seul, code $($p.ExitCode), a $((Get-Date).ToString('HH:mm:ss'))" }
# les captures avec l'interface (« shot showui ») arrivent dans Saved\Screenshots : on prend celles de ce lancement, dans l'ordre
$n = 0
Get-ChildItem "$r\Saved\Screenshots" -Recurse -File -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -ge $debut } | Sort-Object LastWriteTime | ForEach-Object { $n++; Move-Item $_.FullName "$d\ecran_$n.png" -Force }
"$n captures dans $d"
