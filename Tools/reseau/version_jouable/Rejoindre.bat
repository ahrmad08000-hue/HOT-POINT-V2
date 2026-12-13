@echo off
title POINT CHAUD - Rejoindre une partie
echo.
echo  ===== POINT CHAUD : tu rejoins la partie de ton ami =====
echo.
echo  Demande a ton ami son adresse IP (il la voit en lancant Heberger.bat), par exemple 192.168.1.20
echo.
set /p ADRESSE=  Adresse IP de l'hote :
echo.
echo  Connexion a %ADRESSE% ... (si Windows demande d'autoriser le reseau : "Autoriser l'acces")
start "" "%~dp0HotPoint.exe" %ADRESSE% -windowed -ResX=1280 -ResY=720 -log
