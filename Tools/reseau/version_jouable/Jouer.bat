@echo off
setlocal
cd /d "%~dp0"
start "" "%~dp0HotPoint.exe" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS" -Titre -StableNullID -nosplash -dpcvars=r.Shadow.Virtual.Enable=0 "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
