# Session Joueur (TJ1) : lance un script Python de Tools\joueur dans Unreal SANS ECRAN (UnrealEditor-Cmd, -nullrhi) et affiche ses lignes.
# Usage : .\Tools\joueur\lancer_script.ps1 -Nom corriger_pack_01_compilation_584 [-Motif "TJ1 "] [-Largeur 300]
# Journal complet : Saved\Claude\TJ1\<nom>.log. Unreal ferme avant de lancer (ecrire sa ligne dans la file d'Unreal).
param([Parameter(Mandatory = $true)][string]$Nom, [string]$Motif = "TJ1 ", [int]$Largeur = 300)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$s = Join-Path $PSScriptRoot "$Nom.py"
if (-not (Test-Path $s)) { "script absent : $s"; exit 2 }
$a = Join-Path $env:TEMP "tj1_amorce_$Nom.py"
Set-Content -Path $a -Encoding ascii -Value "exec(compile(open(r`"$s`", encoding=`"utf-8`").read(), r`"$s`", `"exec`"))"
New-Item -ItemType Directory -Force "$r\Saved\Claude\TJ1" | Out-Null
$log = "$r\Saved\Claude\TJ1\$Nom.log"
$p = Start-Process -FilePath "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList "`"$r\HotPoint.uproject`"", "-ExecutePythonScript=$a", "-nullrhi", "-unattended", "-nosplash", "-nopause", "-NoSound", "-abslog=`"$log`"" -PassThru -Wait -WindowStyle Hidden
"code $($p.ExitCode) ; journal $log"
Select-String -Path $log -Pattern "$Motif|LogPython: Error" | ForEach-Object { $l = $_.Line -replace '^\[[^\]]*\]\[[ 0-9]*\]LogPython: (Warning: )?', ''; $l.Substring(0, [Math]::Min($Largeur, $l.Length)) }
