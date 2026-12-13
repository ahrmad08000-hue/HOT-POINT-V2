@echo off
title POINT CHAUD - Jouer
echo.
echo  ===== POINT CHAUD : JOUER =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME).
echo  La PREMIERE fois, il prepare les animations et les couleurs : 3 a 5 minutes d'attente, c'est normal.
echo.
echo  TU COMMENCES A PIED dans la ville, a la premiere personne, un couteau en main (touche 2 : le pistolet).
echo  (Le joueur du pack RPG_Engine remplacera ce personnage de base : etape 0 en cours.)
echo.
echo  A PIED
echo     ZQSD = marcher          souris = regarder        MAJ = courir
echo     clic gauche = tirer     clic droit = viser       R = recharger
echo     1 et 2 = changer d'arme                          ESPACE = sauter et grimper
echo     C = s'accroupir         X = ramper               H = se soigner
echo     E = agir : monter dans une voiture, ouvrir, prendre...
echo.
echo  EN VOITURE
echo     ZQSD = rouler           ESPACE = drift           MAJ = turbo         E = descendre
echo.
echo  ECHAP = menu (reprendre, reglages, quitter le jeu)
echo.
rem Un seul lanceur pour le createur (demande du 13/11) ; responsable : session Joueur (TASKS/TJ1-joueur-rpg-engine.md).
rem 14/11 : l'ancien joueur (pion du pack Narrative Pro, options PionDuPack et KitTir) est retire ; ce lanceur ouvre notre mode de jeu
rem (voitures, lieux, police) avec notre personnage de base, en attendant le joueur du pack RPG_Engine (ARCHITECTURE.md, paragraphe 5).
rem Ombres virtuelles coupees (23/10) ; maillages prepares tout de suite (collision au depart) ; reserve de textures a 3000 Mo ;
rem pas d'ecran de creation du personnage au depart.
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Game/RPG_Engine/World/Blueprints/Gamemode/BP_RPG_Gamemode.BP_RPG_Gamemode_C" -game -windowed -ResX=1600 -ResY=900 -nosplash -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000 "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/RPG_Engine/General/Blueprints/GameInstance/BP_GameInstance_RPG.BP_GameInstance_RPG_C" "-ExecCmds=HotPoint.Personnage.Ecran 0"
