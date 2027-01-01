@echo off
setlocal DisableDelayedExpansion
title POINT CHAUD - Rejoindre une partie
echo.
echo  ===== POINT CHAUD : tu rejoins la partie de ton ami =====
echo.
echo  Demande a ton ami son adresse IP (il la voit en lancant Heberger.bat), par exemple 192.168.1.20
echo.
:saisie
set "ADRESSE="
set /p "ADRESSE=  Adresse IPv4 de l'hote (entree pour annuler) : "
if not defined ADRESSE exit /b 0
powershell.exe -NoProfile -NonInteractive -Command "if ($env:ADRESSE -cnotmatch '\A[0-9]{1,3}(\.[0-9]{1,3}){3}\z') { exit 1 }; $ip = $null; if (-not [Net.IPAddress]::TryParse($env:ADRESSE, [ref]$ip) -or $ip.ToString() -cne $env:ADRESSE) { exit 1 }; exit 0"
if errorlevel 1 (
    echo Adresse incorrecte. Exemple : 192.168.1.20
    goto saisie
)
echo.
echo  Connexion a %ADRESSE% ... (si Windows demande d'autoriser le reseau : "Autoriser l'acces")
start "" "%~dp0HotPoint.exe" "%ADRESSE%" -SansTitre -StableNullID -nosplash -dpcvars=r.Shadow.Virtual.Enable=0 "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
