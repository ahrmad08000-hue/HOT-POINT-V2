@echo off
title POINT CHAUD - La rue vivante : les passants (13/11)
echo.
echo  ===== POINT CHAUD : LES PASSANTS DE LA VILLE (13/11) =====
echo  Le jeu demarre dans quelques secondes (il faut qu'Unreal soit FERME). La premiere fois : 3 a 5 minutes de preparation.
echo.
echo  CE QUE C'EST : la ville neuve avec ses passants. Ils marchent sur les trottoirs, telephonent, discutent, s'assoient sur les bancs,
echo  retirent de l'argent aux distributeurs. Ils reagissent a ce que tu fais. Tu as un pistolet des le depart (comme l'essai de tir).
echo.
echo  A ESSAYER (dans cet ordre) :
echo    1. MARCHE dans la rue : regarde-les vivre (marche, telephone, discussion, banc).
echo    2. TIRE en l'air (clic gauche) : les passants fuient, se cachent ou se couchent, puis appellent la police.
echo    3. BRAQUE un passant : vise-le (clic droit) a moins de 8 metres. Il leve les mains. Au bout de 6 secondes il te donne son portefeuille.
echo       Si tu baisses l'arme 3 secondes, il s'enfuit et appelle.
echo    4. COURS sur quelqu'un : il est bouscule. Prends une voiture (E) et fonce : a basse vitesse il est pousse, a 40 km/h il est tue.
echo    5. VOLE-LE : certains se defendent (coup de poing, ou ils sortent un pistolet).
echo.
echo  APRES L'ESSAI, dis-moi : une NOTE SUR 20 et UNE PHRASE (la rue a-t-elle l'air vivante ? les reactions sont-elles justes ?).
echo.
rem Fiche : TASKS/TM2-circulation-pietons.md (partie S11) ; code : Source/HotPoint/PNJ. Meme jeu que Essayer_tir_narrative.bat (pistolet des le depart).
start "" "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\HotPoint.uproject" "/Game/VilleNeuve/L_VilleNeuve?game=/NarrativePro/Pro/Core/BP/Framework/BP_NarrativeGameMode.BP_NarrativeGameMode_C?KitTir" -game -windowed -ResX=1600 -ResY=900 -nosplash -dpcvars=r.Shadow.Virtual.Enable=0,r.Streaming.PoolSize=3000
