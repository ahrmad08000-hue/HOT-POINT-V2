@echo off
title POINT CHAUD
rem Le jeu unique : le meme que le raccourci du Bureau. Refait par Tools\fabriquer_jeu.ps1.
set "JEU=%~dp0..\Jeu\HotPoint.exe"
if not exist "%JEU%" (
  echo Le jeu n'est pas encore fabrique : demandez-le a Claude ou a Codex.
  pause
  exit /b
)
start "" "%JEU%" "/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS" -Titre -StableNullID -nosplash -dpcvars=r.Shadow.Virtual.Enable=0 "-ExecCmds=HotPoint.Personnage.Ecran 0,DisableAllScreenMessages"
