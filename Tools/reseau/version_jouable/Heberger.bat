@echo off
title POINT CHAUD - Heberger la partie
echo.
echo  ===== POINT CHAUD : tu heberges la partie =====
echo.
echo  Ton ami va se connecter avec TON adresse IP. La voici (ligne "Adresse IPv4") :
echo.
ipconfig | findstr /i "IPv4"
echo.
echo  Si Windows demande d'autoriser le jeu sur le reseau : clique sur "Autoriser l'acces".
echo  Sur le meme reseau local, ouvre le salon et attends ton ami avant de te declarer pret.
echo.
echo  Le jeu demarre... (laisse cette fenetre ouverte, tu peux la reduire)
start "" "%~dp0HotPoint.exe" "/Game/VilleNeuve/L_VilleNeuve?listen?game=/Script/HotPoint.HotPointModeFPS" -SansTitre -StableNullID -nosplash -dpcvars=r.Shadow.Virtual.Enable=0 "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
