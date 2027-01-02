@echo off
title POINT CHAUD - essai du projet (pour les ateliers)
rem Le createur joue avec Tools\Jouer.bat ou le raccourci du Bureau ; ce fichier lance le projet, sans fabrication.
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
echo  ===== POINT CHAUD - FPSMULTI =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME).
echo  La PREMIERE fois, il prepare les animations et les couleurs : 3 a 5 minutes d'attente, c'est normal.
echo.
echo  LE JEU S'OUVRE SUR L'ECRAN TITRE : une touche, puis JOUER (fleches et ENTREE, ou la souris).
echo  JOUER ouvre LE LOBBY : camp, taille de l'equipe, equipement, marche, garage, puis LANCER LA PARTIE (souris, ou A et E + fleches).
echo  A DEUX (meme box) : l'un choisit HEBERGER, son adresse s'affiche au lobby ; l'autre choisit REJOINDRE et la tape.
echo     La premiere fois, Windows peut demander d'autoriser UnrealEditor sur le reseau prive : cliquez Autoriser.
echo.
echo  A PIED - nouveau joueur FPS sur la Ville Neuve
echo     ZQSD = marcher    souris = regarder    MAJ = courir    ESPACE = sauter    CTRL = s'accroupir
echo     1 et 2 = sortir ou changer d'arme    molette = changer ou ranger    C = changer de vue    X maintenu = tes cles
echo     UN VOLEUR COMMENCE LES MAINS VIDES : dehors, une arme en main te rend recherche. Range-la 30 s, hors de vue, et ca passe.
echo     clic droit = viser    clic gauche = tirer    R = recharger    E = agir
echo     B = simple ou automatique au fusil    CTRL en pleine course = glisser
echo.
echo  ECHAP = TON MENU (ton pack de menus) : Reprendre, Reglages, Quitter le jeu. ECHAP revient d'une page.
echo  REGLAGES : JEU (vue, champ de vision, sensibilite, inversion) - TOUCHES (un clic sur une touche, puis la nouvelle touche) -
echo  SON (volume general) - IMAGE (fenetre, resolution, limite d'images, qualites).
echo.
echo  A L'ECRAN : la vie en bas a gauche, l'endurance en bas au centre quand tu cours, les munitions et les armes en bas a droite,
echo  la boussole en haut, la mini-carte de la ville et le nom du quartier en haut a droite.
echo.
rem Mode FPS natif et personnage du pack adapte. La conduite reste celle de POINT CHAUD.
rem Ombres virtuelles coupees (23/10) ; maillages prepares tout de suite (collision au depart) ; reserve de textures a 3000 Mo ;
rem pas d'ecran de creation du personnage au depart ; messages techniques du moteur (en anglais) masques.
rem Meme nom de joueur a chaque lancement, meme si un autre Unreal tourne (-StableNullID) : sinon argent et reserve perdus (19/12).
rem T102 (27/12) : les armes ne sont plus pretees au lobby : elles s'achetent, comme tout le reste.
rem La fenetre : 1600 x 900 tant que rien n'est choisi dans ECHAP - Reglages - Image ; ensuite, le choix du joueur (15/11).
set "FENETRE=-windowed -ResX=1600 -ResY=900"
findstr /C:"FenetreChoisie=True" "%~dp0..\Saved\Config\WindowsEditor\GameUserSettings.ini" >nul 2>nul && set "FENETRE="
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS" -game -StableNullID -Titre %FENETRE% -nosplash -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0 "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C" "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
