@echo off
title POINT CHAUD - Jouer
rem Garde : pendant une mise a jour du joueur (le pack est remplace), le jeu ne doit pas etre lance : il chargerait un jeu incomplet.
if exist "%~dp0..\Saved\Claude\TJ1\GEL_PACK.txt" (
  echo.
  echo  ===== POINT CHAUD : LE JEU EST EN COURS DE MISE A JOUR =====
  echo  Ne le lance pas maintenant : il ne serait pas complet. Reessaie dans quelques minutes.
  echo.
  type "%~dp0..\Saved\Claude\TJ1\GEL_PACK.txt"
  echo.
  pause
  exit /b
)
echo.
echo  ===== POINT CHAUD : JOUER =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME).
echo  La PREMIERE fois, il prepare les animations et les couleurs : 3 a 5 minutes d'attente, c'est normal.
echo.
echo  LE JEU S'OUVRE SUR L'ECRAN TITRE : une touche, puis JOUER (fleches et ENTREE, ou la souris).
echo.
echo  TU COMMENCES A PIED dans la ville, vu de dos, un fusil et un pistolet sur toi (personnage bleu du pack RPG_Engine).
echo.
echo  A PIED
echo     ZQSD = marcher            souris = regarder          MAJ = courir (l'endurance baisse)    ESPACE = sauter
echo     MAJ lance aussi un ELAN (dash) dans la direction de ZQSD ; ESPACE en l'air = double saut ; CTRL = s'accroupir
echo     Tu peux tirer en marchant, en courant (le tir coupe la course) et pendant un saut simple ;
echo     pas pendant un elan, un double saut ni un franchissement. Endurance a zero : marche seulement, saut simple permis.
echo     1 = le fusil              2 = le pistolet            MOLETTE = arme suivante, puis ranger
echo     clic droit = VISER DANS LE VISEUR de l'arme (l'oeil derriere le point rouge)   clic gauche = tirer   R = recharger
echo     C = CHANGER DE VUE : 3e personne ou 1re personne (le choix est garde)        V = type de munition  ALT = esquive
echo     E = agir                  I = sac                    M = carte               B = autre epaule (3e personne)
echo.
echo  ECHAP = TON MENU (ton pack de menus) : Reprendre, Reglages, Quitter le jeu. ECHAP revient d'une page.
echo  REGLAGES : JEU (vue, champ de vision, sensibilite, inversion) - TOUCHES (un clic sur une touche, puis la nouvelle touche) -
echo  SON (volume general) - IMAGE (fenetre, resolution, limite d'images, qualites).
echo.
echo  A L'ECRAN : la vie en bas a gauche, l'endurance en bas au centre quand tu cours, les munitions et les armes en bas a droite,
echo  la boussole en haut, la mini-carte de la ville et le nom du quartier en haut a droite.
echo.
echo  PAS ENCORE BRANCHE sur ce personnage : le gilet (barre bleue), monter en voiture, l'arrestation, le sac de butin, l'equipe.
echo.
rem Un seul lanceur pour le createur (demande du 13/11) ; responsable : session Joueur (TASKS/TJ1-joueur-rpg-engine.md).
rem 14/11 soir (decision du createur : on continue RPG_Engine) : ce lanceur ouvre le joueur du pack RPG_Engine dans notre ville.
rem Le pack a besoin de son mode de jeu (dans l'adresse de la carte) et de son instance de jeu (option -ini).
rem L'ancien lanceur (notre personnage de base, voitures, police) est garde : Tools\joueur\Jouer_base.bat.
rem Ombres virtuelles coupees (23/10) ; maillages prepares tout de suite (collision au depart) ; reserve de textures a 3000 Mo ;
rem pas d'ecran de creation du personnage au depart ; messages techniques du moteur (en anglais) masques.
rem La fenetre : 1600 x 900 tant que rien n'est choisi dans ECHAP - Reglages - Image ; ensuite, le choix du joueur (15/11).
set "FENETRE=-windowed -ResX=1600 -ResY=900"
findstr /C:"FenetreChoisie=True" "%~dp0..\Saved\Config\WindowsEditor\GameUserSettings.ini" >nul 2>nul && set "FENETRE="
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Game/RPG_Engine/World/Blueprints/Gamemode/BP_RPG_Gamemode.BP_RPG_Gamemode_C" -game -Titre %FENETRE% -nosplash -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000 "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/RPG_Engine/General/Blueprints/GameInstance/BP_GameInstance_RPG.BP_GameInstance_RPG_C" "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
