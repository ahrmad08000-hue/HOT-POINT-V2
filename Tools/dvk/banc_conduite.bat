@echo off
rem BANC DE CONDUITE DU PAQUET (PluginPackage du 01/11 ; fiche TASKS/T02s-plugin-package.md) : une vraie session de jeu, sans fenetre ni son.
rem Pour chaque voiture : 0 a 100 km/h, vitesse maxi, freinage, virage, tour, derive (le banc est dans le code du plugin :
rem Plugins/DriftVehicleKit/Source/DriftVehicleKit/Private/Tests/DVKDrivingTestSubsystem.cpp, il n'existe qu'avec -DVKTest).
rem Adapte de PluginPackage\Outils\run_driving_test.bat (lignes 1 a 11) : notre projet, nos dossiers, la cadence et la physique en plus.
rem AVANT : Unreal FERME. Un jeu -game ouvert (celui-ci compris) bloque aussi la compilation.
rem Usage : Tools\dvk\banc_conduite.bat "voiture1,voiture2" cadence [jeu]
rem    voitures (entre guillemets) : Thunderbolt_T40,car_046,car_001,car_039 par defaut ; "all" pour tout le tableau du plugin
rem    cadence (images par seconde, pas fixe) : 60 par defaut ; regle du paquet : memes chiffres a 30, 60 et 120, a 2 pour cent pres
rem    physique : par defaut, celle du projet du paquet (un pas de physique par image : bTickPhysicsAsync coupe pour le banc seulement,
rem       par la ligne de commande ; Config/ n'est pas touche). Avec "jeu" : celle de notre projet (fil a part, 60 pas par seconde,
rem       quelle que soit la cadence) ; le banc fait alors un pas du plugin par image contre 2 pas de physique a 30 images/s.
rem Resultats : Saved\Claude\T02s\banc\rapport_CADENCE.txt (rapport du banc) et journal_CADENCE.log (journal d'Unreal) ;
rem    rapport_CADENCE_jeu.txt et journal_CADENCE_jeu.log avec "jeu".
rem /Engine/Maps/Entry : la carte vide du moteur (sans elle, notre carte et notre mode de jeu se chargent avec le banc).
setlocal
set "UE=%UE_ROOT%"
if "%UE%"=="" set "UE=C:\Users\Ahramd\Epic Games\UE_5.9"
for %%I in ("%~dp0..\..\HotPoint.uproject") do set "PROJ=%%~fI"
for %%I in ("%~dp0..\..\Saved\Claude\T02s\banc") do set "DOSSIER=%%~fI"
set "CARS=%~1"
if "%CARS%"=="" set "CARS=Thunderbolt_T40,car_046,car_001,car_039"
set "FPS=%~2"
if "%FPS%"=="" set "FPS=60"
set "PHYS=-ini:Engine:[/Script/Engine.PhysicsSettings]:bTickPhysicsAsync=False"
set "SUFFIXE="
if /i "%~3"=="jeu" (
  set "PHYS="
  set "SUFFIXE=_jeu"
)
if not exist "%DOSSIER%" mkdir "%DOSSIER%"
set "OUT=%DOSSIER%\rapport_%FPS%%SUFFIXE%.txt"
set "LOG=%DOSSIER%\journal_%FPS%%SUFFIXE%.log"
rem le rapport d'une course precedente identique est retire (sinon un banc qui ne finit pas laisserait croire a un rapport neuf)
if exist "%OUT%" del "%OUT%"
echo Banc de conduite du paquet : %CARS% a %FPS% images/s %SUFFIXE% (moins d'une minute, sans fenetre) ...
"%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%" /Engine/Maps/Entry -game -nullrhi -nosound -unattended -nosplash -DVKTest -DVKCars=%CARS% -DVKOut="%OUT%" -DVKFps=%FPS% %PHYS% -stdout -FullStdOutLogOutput > "%LOG%" 2>&1
set "CODE=%ERRORLEVEL%"
rem Le code de sortie d'Unreal ne compte pas les avertissements du banc (vu le 02/11 : 0 avec 5 avertissements) : on lit le rapport.
if not exist "%OUT%" (
  echo Pas de rapport : le banc n'a pas fini, code d'Unreal %CODE%. Journal : %LOG%
  endlocal & exit /b 1
)
echo Fini, code d'Unreal %CODE%. Resume du rapport :
findstr /b /c:"=== finished" "%OUT%"
echo.
echo Rapport : %OUT%
echo Journal : %LOG%
endlocal & exit /b 0
