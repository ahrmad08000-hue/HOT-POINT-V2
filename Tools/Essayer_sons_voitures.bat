@echo off
title POINT CHAUD - Les sons des voitures (S1, 11/11)
echo.
echo  ===== POINT CHAUD : LES SONS DES VOITURES (S1 sons-voitures, 11/11) =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME). La ville neuve met un peu de temps a charger.
echo.
echo  NOUVEAU : les voitures ont les VRAIS SONS de ton dossier PACK_CONDUITE\SONS, chacune avec SA voix :
echo     moteur et echappement enregistres regime par regime (pied au plancher et pied leve), turbo et soupape,
echo     pets et craquements au lever de pied, limiteur, bruit de boite aux rapports, demarrage, portieres,
echo     pneus selon le sol (sec, mouille sous la pluie, terre, herbe, gravier), crissement en derive, vent,
echo     nitro et flammes (MAJ), chocs selon ce qu'on touche, effet de passage d'une voiture qui croise.
echo     Police = voix d'usine (plus sage) ; bandits = moteurs prepares (plus de pets) : on les reconnait a l'oreille.
echo.
echo  TU COMMENCES A PIED a cote de voitures garees : E = monter (ou descendre).
echo     ZQSD = rouler ; MAJ = nitro ; ESPACE = frein a main ; F (maintenu) = KLAXON.
echo     TOUCHE N = la VOIX SUIVANTE (les 20 voitures du jeu, le nom s'affiche en haut a gauche).
echo     TOUCHE P = devenir POLICIER dans une voiture de police, puis G = SIRENE :
echo        1er appui le deux-tons francais (pin-pon), 2e appui la sirene du pack, 3e appui eteinte ;
echo        F pendant la sirene = le "yelp" (comme dans GTA V).
echo.
echo  A ECOUTER : 3 voix au moins (une de police, deux de bandits) au ralenti, pied au plancher jusqu'au limiteur,
echo     au lever de pied (pets, soupape) ; une derive ; un choc contre un mur et contre une voiture ;
echo     la sirene et le klaxon ; et sous la pluie si elle tombe (sinon tant pis).
echo     Fichiers a ecouter sans le jeu : Saved\Claude\SonsVoitures\ecoute (les 20 voitures, les sirenes, les klaxons).
echo.
echo  APRES L'ESSAI, dis-moi une NOTE SUR 20 et UNE PHRASE pour : le moteur, les pneus et les chocs, la sirene et le klaxon.
echo.
rem Fiche : TASKS/TS-sons-voitures.md ; reglages : Data/SonsVoitures*.csv ; banques : Tools/sons_voitures/construire_banques.py
rem -HotPointEssaiSons : touches N et P (outil d'essai, jamais dans la version livree). Ombres virtuelles coupees (plantage GPU, 23/10).
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode" -game -windowed -ResX=1600 -ResY=900 -nosplash -HotPointEssaiSons -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0 "-ExecCmds=HotPoint.Personnage.Ecran 0"
