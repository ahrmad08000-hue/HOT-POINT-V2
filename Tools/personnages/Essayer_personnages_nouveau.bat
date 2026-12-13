@echo off
title POINT CHAUD - Nouveaux personnages a 2 joueurs
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0essayer_personnages.ps1" -Nouveau
echo.
pause
