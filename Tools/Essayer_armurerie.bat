@echo off
title POINT CHAUD - L'armurerie (13/11)
echo.
echo  ===== POINT CHAUD : L'ARMURERIE, DE BOUT EN BOUT (13/11) =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME). La premiere fois, il prepare les couleurs (1 a 2 min).
echo.
echo  CE QUE C'EST : ton pack Gun_Shop devient une vraie armurerie de la ville : le batiment pose sur la carte, et dedans
echo  toute la boutique de la scene du pack (mur d'armes vert, vitrines, comptoir, caisse, coffre, stand de tir, reserve).
echo.
echo  TU COMMENCES A PIED, dans la rue, devant l'armurerie des Commerces.
echo    ZQSD = marcher ; E = interagir (maintenir) ; MAJ + E = forcer (plus rapide, plus bruyant).
echo.
echo  A ESSAYER :
echo    1. ENTRER par la porte de devant (a droite de la vitrine).
echo    2. VOLER : va devant la VITRINE au pied du MUR D'ARMES VERT et maintiens E. Quand c'est fini, les armes du mur
echo       disparaissent (pour tout le monde). La vitrine est vide 4 fois sur 10 (regle de la fouille) : le butin va dans ton sac.
echo       Tu peux aussi fouiller la CAISSE (sur le comptoir), le COFFRE (au fond, derriere le comptoir) et la RESERVE (etagere du fond).
echo    3. RESSORTIR par la porte de devant.
echo    De jour, l'armurier est derriere son comptoir, ARME : il peut riposter si tu voles sous ses yeux.
echo.
echo  APRES L'ESSAI, dis-moi : une NOTE SUR 20 et UNE PHRASE (la boutique, la porte, le vol).
echo.
rem Fiche : TASKS/TBE-batiments-exploitables.md (TBE2 bis) ; kit : Data/Commerces_Kit.csv (Tools/commerces/kit_armurerie.py) ;
rem option de carte Lieu=ARMURERIE_1 : le joueur pose devant le lieu (Source/HotPoint/Ville/Commerces/HotPointCommerces.cpp).
rem Ombres virtuelles coupees (la carte graphique plantait avec elles, 23/10) ; maillages prepares tout de suite (collision au depart).
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode?Lieu=ARMURERIE_1" -game -windowed -ResX=1600 -ResY=900 -nosplash -asyncstaticmeshcompilation=0 -dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0 "-ExecCmds=HotPoint.Personnage.Ecran 0"
