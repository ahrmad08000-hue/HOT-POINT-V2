@echo off
setlocal
rem POINT CHAUD - tableau de bord du projet (T00d) : lit GitHub, ouvre la page, puis la tient a jour.
rem Mode d'emploi : Tools\tableau\LISEZMOI.md
chcp 65001 >nul
call :trouver_bash
if not defined BASH_GIT goto sans_bash
set "SCRIPT=%~dp0tableau\collecter.sh"
set "SCRIPT=%SCRIPT:\=/%"
if /i "%~1"=="boucle" goto boucle

title POINT CHAUD - Tableau de bord
echo.
echo  ===== POINT CHAUD : tableau de bord du projet =====
echo  Lecture de GitHub (quelques secondes), puis la page s'ouvre dans ton navigateur.
echo  Elle se met a jour toute seule chaque minute, tant que la fenetre
echo  "Tableau de bord - mise a jour" reste ouverte (reduite dans la barre des taches).
echo.
"%BASH_GIT%" "%SCRIPT%" --une-fois
if errorlevel 1 (
  echo.
  echo  La lecture a echoue : lis le message ci-dessus, ou montre-le a Claude Code.
  pause
)
start "" "%~dp0tableau\tableau.html"
rem Une seule fenetre de mise a jour : si elle tourne deja, on n'en ouvre pas une autre.
"%BASH_GIT%" "%SCRIPT%" --boucle-active
if errorlevel 1 start "Tableau de bord - mise a jour" /min "%~f0" boucle
exit /b 0

:boucle
rem Fenetre reduite : relit GitHub chaque minute ; la fermer arrete la mise a jour.
title Tableau de bord - mise a jour
"%BASH_GIT%" "%SCRIPT%" --boucle 60
exit

:sans_bash
echo.
echo  Git Bash est introuvable sur ce PC : installe "Git pour Windows", ou demande a Claude Code.
echo.
pause
exit /b 1

:trouver_bash
set "BASH_GIT="
call :essayer "%CLAUDE_CODE_GIT_BASH_PATH%"
call :essayer "%ProgramFiles%\Git\bin\bash.exe"
call :essayer "%ProgramW6432%\Git\bin\bash.exe"
call :essayer "%ProgramFiles(x86)%\Git\bin\bash.exe"
call :essayer "%LocalAppData%\Programs\Git\bin\bash.exe"
call :essayer "%UserProfile%\scoop\apps\git\current\bin\bash.exe"
exit /b 0

:essayer
if defined BASH_GIT exit /b 0
set "CANDIDAT=%~1"
if not defined CANDIDAT exit /b 0
rem Jamais le bash.exe de System32 : c'est celui de WSL, pas Git Bash.
if /i not "%CANDIDAT:\System32\=%"=="%CANDIDAT%" exit /b 0
if exist "%CANDIDAT%" set "BASH_GIT=%CANDIDAT%"
exit /b 0
