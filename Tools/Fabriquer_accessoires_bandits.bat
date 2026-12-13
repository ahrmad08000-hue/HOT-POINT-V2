@echo off
setlocal
rem POINT CHAUD - TP1 : fabrique les petits objets des bandits avec Blender 5.2, sans ouvrir Blender.
rem Lunettes, chaine en or, agal, casquette, sacoche : fichiers .fbx et .blend dans Saved\Blender\TP1,
rem images d'apercu et rapport de verification dans Saved\Claude\TP1 (fiche TASKS\TP1-personnages-bandits.md).
rem Options passees au script : --sans-rendu (plus rapide, sans images), --echantillons N (qualite des images).
chcp 65001 >nul
set "BLENDER=C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
if not exist "%BLENDER%" (
  echo.
  echo  Blender 5.2 introuvable ici : %BLENDER%
  echo  Installe Blender 5.2 a cet endroit, ou corrige la ligne BLENDER de ce fichier.
  pause
  exit /b 1
)
cd /d "%~dp0.."
echo.
echo  ===== POINT CHAUD : petits objets des bandits (Blender 5.2) =====
echo  Fabrication, verification, puis images d'apercu (2 a 5 minutes).
echo.
"%BLENDER%" --background --factory-startup --python-exit-code 1 --python "%~dp0blender\accessoires_bandits.py" -- %*
if errorlevel 1 (
  echo.
  echo  La fabrication a signale une erreur : lis le message ci-dessus, ou montre-le a Claude Code.
  pause
  exit /b 1
)
echo.
echo  Termine. Les images s'ouvrent dans l'explorateur.
start "" "%~dp0..\Saved\Claude\TP1"
exit /b 0
