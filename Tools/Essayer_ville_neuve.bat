@echo off
title POINT CHAUD - La ville au style dessin anime (13/11)
echo.
echo  ===== POINT CHAUD : LA VILLE AU STYLE QUE TU AS CHOISI (13/11, essai de 19 h) =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME). La premiere fois, il prepare les couleurs (1 a 2 min).
echo.
echo  CE QUI CHANGE (13/11) :
echo    - LE CENTRE EST AU STYLE A (couleurs vives) : 324 immeubles habilles avec le kit de facades (volets, stores rayes,
echo      vitrines) ; plus de balcons ; l'immeuble beige a gauche du depart aussi. Le reste de la ville suivra famille par famille.
echo    - ARBRES, ROUTES, TROTTOIRS, GRILLAGES pris dans tes packs : arbres de rue et cocotiers, asphalte et dalles des
echo      trottoirs, garde-corps noirs des quais, clotures en bois des maisons, grillage du port et des entrepots.
echo    - LES VOITURES GAREES ne sont plus des boites : de vraies carrosseries (citadines, berlines, breaks).
echo    - PLEIN JOUR : le jeu commence a 14 h.
echo.
echo  A ESSAYER :
echo    1. LE CENTRE A PIED puis en voiture : la rue du depart, les rues commercantes, le quai du centre (platanes, garde-corps).
echo    2. LA CEINTURE : un grand tour rapide autour de la ville (corniche, port, avenue de l'est, cite Nord). Aucune impasse.
echo    3. LES RUELLES (pour semer la police) et les RAMPES de la plage et du parc de l Est (MAJ = turbo).
echo    4. LA CASSE : fonce dans les lampadaires, potelets et poubelles : ils cassent et volent.
echo.
echo  TU COMMENCES A PIED sur le trottoir de l avenue du centre, a cote de 6 voitures garees.
echo     E = monter dans une voiture (ou en descendre) ; ZQSD = rouler ; MAJ = turbo ; ESPACE = frein a main.
echo     F8 = rendu dessin anime (0 normal, 1 leger, 2 moyen, 3 fort) ; MOYEN est allume au depart.
echo.
echo  APRES L'ESSAI, dis-moi : une NOTE SUR 20 et UNE PHRASE (style des immeubles, arbres et rues, voitures garees).
echo.
rem Fiche : TASKS/TM3-ville-neuve.md (section "Etape 1") ; plan : Data/VilleNeuve/ ; maquette : Tools/ville_neuve/blender/ ; carte : Tools/ville_neuve/construire.py
rem HotPoint.Personnage.Ecran 0 = on conduit tout de suite (sans l'ecran de creation du personnage).
rem Ombres virtuelles coupees (la carte graphique plantait avec elles, 23/10) ; maillages prepares tout de suite (collision au depart).
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode" -game -windowed -ResX=1600 -ResY=900 -nosplash -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0 "-ExecCmds=HotPoint.Personnage.Ecran 0"
