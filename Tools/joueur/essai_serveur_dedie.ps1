# Session Joueur (TJ1) : ESSAI « SERVEUR DEDIE + 2 CLIENTS » sur ce PC, sans fenetre (revue du chef, point 3 ; tete du point reseau).
# Lance un serveur dedie (sans image, journal ecrit par notre code : HotPoint.JoueurPack.JournalReseau), puis deux clients qui le
# rejoignent (127.0.0.1), chacun avec la sonde Tools\joueur\controle_dedie.py. Journaux : Saved\Claude\TJ1\dedie\journal_dedie.log,
# journal_client1.log, journal_client2.log (lignes « TJ1 RESEAU »).
# A la fin, SEULS les trois processus lances ici sont fermes (par leur numero) : jamais un autre Unreal, jamais la fenetre du createur.
#   -Carte   par defaut la carte du lanceur (notre ville)
#   -Retard 100          retard reseau simule chez le client 2 (le tireur) : 100 ms a l'aller et 100 ms au retour (moteur : NetEmulation)
#   -SansRembobinage     le serveur ne remonte pas les cibles a l'instant vu par le tireur (pour comparer)
param([string]$Carte = "", [int]$AttenteMaxMin = 16, [string]$Dossier = "dedie", [int]$Retard = 0, [switch]$SansRembobinage, [string]$Deroule = "tir", [string]$ExtraClient = "", [int]$Images = 30, [switch]$TirModele, [switch]$TirAncien, [int]$Pertes = 0, [string]$ExtraServeur = "", [int]$Port = 7777, [int]$Joueurs = 2)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$debut = Get-Date
$miens = @()
function Lancer([string]$Role) {
    $extra = ""
    $retarde = if ($Deroule -eq "corps" -or $Deroule -eq "dispersion" -or $Deroule -eq "chargeur" -or $Deroule -eq "rafales" -or $Deroule -eq "tricheur" -or $Deroule -eq "unevie" -or $Deroule -eq "soins" -or $Deroule -eq "tete") { "client1" } else { "client2" }      # le retard va au joueur qui agit : le tireur, ou le sauteur
    if ($Deroule -eq "gilet" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "aterre" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "menottes" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "plaquage" -and $Role -ne "dedie") { $retarde = $Role }
    if (($Deroule -eq "vol" -or $Deroule -eq "perte" -or $Deroule -eq "reanimation") -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "sac" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "reapparition" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "reapparition_police" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "retour" -and $Role -ne "dedie") { $retarde = $Role }      # 05.7 bis (09/12) : les deux clients a 100 ms
    if ($Deroule -eq "entree" -and $Role -ne "dedie") { $retarde = $Role }      # 07.24 (07/12) : les deux clients a 100 ms
    if ($Deroule -eq "partie" -and $Role -ne "dedie") { $retarde = $Role }
    if ($Deroule -eq "flash" -and $Role -ne "dedie") { $retarde = $Role }      # 07.7 (10/12) : les deux clients a 100 ms      # 01.1 (06/12) : les deux clients a 100 ms
    if ($Deroule -eq "degats" -and $Role -ne "dedie") { $retarde = $Role }      # 08.5 a 08.8 : le conducteur et le tireur : les deux clients a 100 ms      # 02.12 a 02.14 : le policier et le voleur agissent : les deux clients a 100 ms      # 02.6 a 02.9 : la victime et le sauveteur agissent tous les deux : les deux clients a 100 ms      # 02.5 : le voleur et le policier sont tires au sort a l arrivee : les deux clients a 100 ms
    if ($Role -eq $retarde -and $Retard -gt 0) { $extra = "NetEmulation.PktLag $Retard, NetEmulation.PktIncomingLagMin $Retard, NetEmulation.PktIncomingLagMax $Retard" }
    if ($Role -eq "dedie" -and $SansRembobinage) { $extra = "HotPoint.JoueurPack.TirRembobinage 0" }
    # -Deroule voiture : le serveur pose le 1er joueur a cote d'une voiture garee (JournalReseau 2) ; sonde controle_dedie_voiture.py
    $sonde = "controle_dedie"
    if ($Deroule -in @("fps", "reception")) {
        $sonde = "controle_dedie_fps"
        # Journal seul. Le déroulé tir replace les joueurs à t+17.
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 50") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "armes") {
        # T11 (19/12) : les cinq armes neuves donnees par le serveur toutes les 10 s ; sonde controle_armes_mains.py
        $sonde = "controle_armes_mains"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 50", "HotPoint.ArmesMains.Tourner 10") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "corps") {
        # banc d'essai du saut : le serveur pose le 1er joueur sur une chaussee libre (JournalReseau 3) ; les corrections du serveur sont ecrites
        $sonde = "controle_dedie_corps"
        $extra = (@($extra, "p.NetShowCorrections 1") | Where-Object { $_ }) -join ", "
        if ($Role -eq "dedie") { $extra = "$extra, HotPoint.JoueurPack.JournalReseau 3" }
    }
    # -Pertes 1 : 1 % de paquets perdus, a l aller et au retour, chez le joueur qui agit (moteur : NetEmulation)
    if ($Role -eq $retarde -and $Pertes -gt 0) { $extra = (@($extra, "NetEmulation.PktLoss $Pertes", "NetEmulation.PktIncomingLoss $Pertes") | Where-Object { $_ }) -join ", " }
    if ($Role -eq "dedie" -and $ExtraServeur) { $extra = (@($extra, $ExtraServeur) | Where-Object { $_ }) -join ", " }
    if ($Deroule -eq "rafales") {
        # les rafales tenues et la cadence jugee par le serveur ; sonde controle_dedie_rafales.py
        $sonde = "controle_dedie_rafales"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 3") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "chargeur") {
        # le chargeur vide et la recharge vue par le serveur ; sonde controle_dedie_chargeur.py
        $sonde = "controle_dedie_chargeur"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 3") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "tricheur") {
        # 02.2 bis (30/11) : le client tricheur appelle lui-meme les portes « - Server » du pack ; sonde controle_dedie_tricheur.py
        $sonde = "controle_dedie_tricheur"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 3") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "unevie") {
        # 02.2 (30/11) : une seule vie : le client 1 tire sur le client 2 jusqu a terre ; sonde controle_dedie_unevie.py
        $sonde = "controle_dedie_unevie"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 3") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "gilet") {
        # 02.5 (30/11) : prise du gilet de police (voleur, E 4 s sur un policier a terre) ; sonde controle_dedie_gilet.py
        $sonde = "controle_dedie_gilet"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 4") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "soins") {
        # 02.16 (30/11) : soins du joueur du pack (H, reserve, coupe par une balle) ; sonde controle_dedie_soins.py
        $sonde = "controle_dedie_soins"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 5") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "aterre") {
        # 02.6 a 02.9 (30/11 soir) : a terre, ramper, relever, abandonner, mort ; sonde controle_dedie_aterre.py
        $sonde = "controle_dedie_aterre"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 7") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "degats") {
        # 08.5 a 08.8 (03/12) : chocs, balles, moteur casse des voitures ; sonde controle_dedie_degats.py
        $sonde = "controle_dedie_degats"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 9") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "reapparition_police") {
        # 01.4 (07/12) : le 1er joueur devient policier a t+5, abattu a t+49 (deroule 51), agonie 6 s : retour au commissariat apres 10 s ; sonde controle_dedie_partie.py
        $sonde = "controle_dedie_partie"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 51", "HotPoint.Sante.AgonieS 6") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "retour") {
        # 05.7 bis, 07.20 bis, 01.4 bis (09/12) : reserve remplie a t+5, 1er joueur abattu a t+49 (deroule 52), agonie 6 s ; sonde controle_dedie_retour.py
        $sonde = "controle_dedie_retour"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 52", "HotPoint.Sante.AgonieS 6") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "reapparition") {
        # 08.2 (07/12) : le serveur abat le 1er joueur a t+49 (deroule 1), agonie de 6 s : vie perdue, reapparition sur un point de PointsApparition.csv ; sonde controle_dedie_partie.py (3 min)
        $sonde = "controle_dedie_partie"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 1", "HotPoint.Sante.AgonieS 6") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "entree") {
        # 07.24 (07/12) : l ecran d entree en partie, mesure par le jeu ; le 2e joueur devient policier a t+5 (deroule 4) ; sonde controle_dedie_entree.py
        $sonde = "controle_dedie_entree"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 4") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "fin") {
        # 01.9 / 01.10 (18/12) : bouclage 44:00 et fin 45:00 vus par chaque client ; deroule 55 (partie mise a 43:55 a t+10) ; sonde controle_dedie_fin.py
        $sonde = "controle_dedie_fin"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 55") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "extraction") {
        # T01 (18/12) : depart d extraction de 10:00 dans le vrai jeu (points ouverts, barre, pause par le policier, depot) ; deroule 56 ; sonde controle_dedie_extraction.py
        $sonde = "controle_dedie_extraction"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 56") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "ecrans") {
        # 03.4 / 03.5 (17/12) : ecrans du policier (recherches en ville, alarme en grand) et du voleur (posture, oubli, arc de reperage) ; deroule 54 ; sonde controle_dedie_ecrans.py
        $sonde = "controle_dedie_ecrans"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 54") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "flash") {
        # 07.6 / 07.7 (10/12) : balance et flash info vus par chaque client ; le serveur (deroule 53) compte 1200 $ extraits et met la partie a 19:54 a t+20
        $sonde = "controle_dedie_flash"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 53") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "partie") {
        # 01.1 (06/12) : l'horloge de la partie vue par chaque client (la partie demarre seule sur la ville) ; sonde controle_dedie_partie.py
        $sonde = "controle_dedie_partie"
        # 06/12 : serveur en journal seul (JournalReseau 50, aucun deroule) ; avant, le deroule « tir » par defaut (1) mettait le 1er joueur a terre a t+49
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 50") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "sac") {
        # 05.3 et 05.5 (04/12) : notre sac sur le joueur du pack, poids, pose, tricheur ; sonde controle_dedie_sac.py
        $sonde = "controle_dedie_sac"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 10") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "reanimation") {
        # 02.30 (10/12) : GD 9 bis, deux voleurs ; le 2e meurt (t+15), le 1er tient E chez un medecin pose sous lui, coupe par 10 de degats (t+27), puis reanime ; sonde controle_dedie_reanimation.py
        $sonde = "controle_dedie_reanimation"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 54") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "perte") {
        # 02.22 (04/12) : perte de tout ce qu'on porte (mort, arrestation), poche sure gardee, kit de base au retour ; sonde controle_dedie_perte.py
        $sonde = "controle_dedie_perte"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 12") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "vol") {
        # 08.10 et 08.35 (04/12) : vol tenu d'une voiture garee compte par le serveur, la police ne vole pas ; sonde controle_dedie_vol.py
        $sonde = "controle_dedie_vol"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 13") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "plaquage") {
        # 02.11 (04/12) : plaquage du joueur du pack, protection, menottes sur un plaque, tricheur ; sonde controle_dedie_plaquage.py
        $sonde = "controle_dedie_plaquage"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 11") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "menottes") {
        # 02.12 a 02.14 (03/12) : menottes, delivrance, se rendre, arrestation confirmee ; sonde controle_dedie_menottes.py
        $sonde = "controle_dedie_menottes"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 8") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "tete") {
        # 02.17 (30/11) : tirs a la tete juges par le serveur ; sonde controle_dedie_tete.py
        $sonde = "controle_dedie_tete"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 6") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "dispersion") {
        # le modele d arme : le serveur pose le 1er joueur sur une chaussee libre (JournalReseau 3) ; sonde controle_dedie_dispersion.py
        $sonde = "controle_dedie_dispersion"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 3") | Where-Object { $_ }) -join ", " }
    }
    if ($Deroule -eq "voiture") {
        $sonde = "controle_dedie_voiture"
        if ($Role -eq "dedie") { $extra = (@($extra, "HotPoint.JoueurPack.JournalReseau 2") | Where-Object { $_ }) -join ", " }
    }
    # -TirModele : l interrupteur du modele d arme a 1 sur chaque machine (HotPoint.JoueurPack.TirModele ; il se lit chez le joueur qui tire)
    # -ExtraClient "commande" (T10, 19/12) : une commande de console en plus chez les deux clients (comparer un reglage d'image)
    if ($ExtraClient -and $Role -ne "dedie") { $extra = (@($extra, $ExtraClient) | Where-Object { $_ }) -join ", " }
    if ($TirModele) { $extra = (@($extra, "HotPoint.JoueurPack.TirModele 1") | Where-Object { $_ }) -join ", " }
    # -TirAncien : l interrupteur a 0 (l ancien chemin de tir), depuis que le modele est le reglage par defaut
    if ($TirAncien) { $extra = (@($extra, "HotPoint.JoueurPack.TirModele 0") | Where-Object { $_ }) -join ", " }
    # -Port 17777 (09/12) : un port a soi, pour qu aucun client d une autre session ne rejoigne ce serveur (moteur : « Port= » de la ligne de commande, Core/Private/Misc/CoreMisc.cpp l. 323, lu par le serveur et par les clients)
    $ligneEnPlus = if ($Port -ne 7777) { "-Port=$Port" } else { "" }
    $sortie = & "$PSScriptRoot\controle.ps1" -Script $sonde -Carte $Carte -Role $Role -Dossier $Dossier -Images $Images -SansAttendre -Extra $extra -LigneEnPlus $ligneEnPlus
    $sortie | ForEach-Object { $_ }
    $m = [regex]::Match(($sortie -join " "), 'processus (\d+)')
    if ($m.Success) { return [int]$m.Groups[1].Value }
    return 0
}
function Vu([string]$Fichier, [string]$Motif) { return (Test-Path $Fichier) -and (Select-String -Path $Fichier -Pattern $Motif -Quiet) }
$js = "$d\journal_dedie.log"; $j1 = "$d\journal_client1.log"; $j2 = "$d\journal_client2.log"
$sortie = Lancer "dedie"; $pidServeur = ($sortie | Where-Object { $_ -is [int] } | Select-Object -Last 1); $sortie | Where-Object { $_ -isnot [int] }
if ($pidServeur) { $miens += $pidServeur }
$fin = (Get-Date).AddMinutes($AttenteMaxMin)
while ((Get-Date) -lt $fin -and -not (Vu $js "TJ1 RESEAU serveur : attente")) {
    if ($pidServeur -and -not (Get-Process -Id $pidServeur -ErrorAction SilentlyContinue)) { "le serveur dedie s'est ARRETE tout seul pendant son demarrage"; break }
    Start-Sleep -Seconds 5
}
if (-not (Vu $js "TJ1 RESEAU serveur : attente")) { "le serveur dedie n'est jamais arrive dans sa carte (voir $js)" }
else {
    "serveur dedie pret apres $([int]((Get-Date) - $debut).TotalSeconds) s ; lancement des deux clients"
    foreach ($role in "client1", "client2") {
        $sortie = Lancer $role; $p = ($sortie | Where-Object { $_ -is [int] } | Select-Object -Last 1); $sortie | Where-Object { $_ -isnot [int] }
        if ($p) { $miens += $p }
        Start-Sleep -Seconds 3
    }
    while ((Get-Date) -lt $fin) {
        if ((Vu $j1 "TJ1 RESEAU client1 : (FINI|ABANDON)") -and (Vu $j2 "TJ1 RESEAU client2 : (FINI|ABANDON)")) { break }
        if (@($miens | Where-Object { Get-Process -Id $_ -ErrorAction SilentlyContinue }).Count -le 1) { break }
        Start-Sleep -Seconds 5
    }
}
Start-Sleep -Seconds 2
# l'etat du serveur avant de le fermer : parti tout seul (plantage), bloque (processeur a 0 ou a fond sans rien ecrire), ou en marche
if ($pidServeur) {
    $s1 = Get-Process -Id $pidServeur -ErrorAction SilentlyContinue
    if (-not $s1) { "ETAT DU SERVEUR avant fermeture : DEJA ARRETE tout seul (plantage ?)" }
    else {
        $c1 = $s1.TotalProcessorTime.TotalSeconds; Start-Sleep -Seconds 2
        $s2 = Get-Process -Id $pidServeur -ErrorAction SilentlyContinue
        $age = [int]((Get-Date) - (Get-Item $js).LastWriteTime).TotalSeconds
        "ETAT DU SERVEUR avant fermeture : en vie, {0:N1} s de processeur en 2 s, journal ecrit il y a {1} s" -f ($(if ($s2) { $s2.TotalProcessorTime.TotalSeconds - $c1 } else { 0 })), $age
    }
}
foreach ($p in $miens) { if (Get-Process -Id $p -ErrorAction SilentlyContinue) { Stop-Process -Id $p -Force } }
"essai fini apres $([int]((Get-Date) - $debut).TotalSeconds) s ; processus lances et fermes : $($miens -join ', ')"
# 09/12 : le serveur doit avoir recu exactement nos joueurs ; sinon un client etranger s est melange a l essai : ECHEC
# T01 (18/12) : apres une nouvelle partie (carte rechargee, 01.16), les memes clients se reconnectent : on compte les noms differents
$arrives = if (Test-Path $js) { @(Select-String -Path $js -Pattern "Join succeeded: (.+)$" | ForEach-Object { $_.Matches[0].Groups[1].Value.Trim() } | Sort-Object -Unique).Count } else { 0 }
if ($arrives -ne $Joueurs) { "ECHEC : le serveur a recu $arrives joueur(s) au lieu de $Joueurs (port $Port) : essai inutilisable"; $global:LASTEXITCODE = 1 }
else { "joueurs recus par le serveur : $arrives sur $Joueurs prevus (port $Port)" }
$n = 0
Get-ChildItem "$r\Saved\Screenshots" -Recurse -File -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -ge $debut } | Sort-Object LastWriteTime | ForEach-Object { $n++; Move-Item $_.FullName "$d\ecran_$n.png" -Force }
