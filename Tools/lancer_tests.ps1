# Lance des tests automatiques d'Unreal sans écran (éditeur en ligne de commande) et résume le résultat.
# Usage (PowerShell, Unreal fermé) :
#   .\Tools\lancer_tests.ps1 -Filtre "HotPoint.T01b" -Dossier "Saved\Claude\T01b" [-Editeur]
# -Editeur : l'éditeur complet, avec fenêtre et rendu (pour les captures d'écran) ;
# sans : éditeur en ligne de commande, sans écran (plus rapide).
# -Journaux "LogNetTraffic Log, LogRep Verbose" : catégories du journal d'Unreal à rendre plus bavardes (diagnostic).
# -Motif "T02e |T02f " : lignes du journal à afficher en plus des résultats.
param(
    [Parameter(Mandatory = $true)][string]$Filtre,
    [Parameter(Mandatory = $true)][string]$Dossier,
    [switch]$Editeur,
    [string]$Journaux = "",
    [string]$Motif = "",
    [string]$Plus = ""   # arguments Unreal en plus (ex. -dpcvars=r.Nanite=0)
)

$racine = Split-Path -Parent $PSScriptRoot
$moteur = "C:\Users\Ahramd\Epic Games\UE_5.9\Engine\Binaries\Win64"
$exe = if ($Editeur) { Join-Path $moteur "UnrealEditor.exe" } else { Join-Path $moteur "UnrealEditor-Cmd.exe" }
$projet = Join-Path $racine "HotPoint.uproject"
$dossier = Join-Path $racine $Dossier
New-Item -ItemType Directory -Force $dossier | Out-Null
$journal = Join-Path $dossier "tests.log"

$arguments = @(
    "`"$projet`"",
    "-ExecCmds=`"Automation RunTests $Filtre`"",
    "-TestExit=`"Automation Test Queue Empty`"",
    "-unattended", "-nopause", "-nosplash", "-log",
    "-ReportExportPath=`"$(Join-Path $dossier 'rapport_tests')`"",
    "-stdout", "-FullStdOutLogOutput"
)
# 25/12 : un port MCP à part (sinon l'essai prend le 18765 de l'éditeur ouvert et reçoit ses ordres)
$arguments += "-ModelContextProtocolPort=$(18800 + $PID % 190)"
if (-not $Editeur) { $arguments += "-NullRHI" }
if ($Plus) { $arguments += $Plus }
if ($Journaux) { $arguments += "-LogCmds=`"$Journaux`"" }

$chrono = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $exe -ArgumentList $arguments -RedirectStandardOutput $journal -RedirectStandardError (Join-Path $dossier "tests_erreurs.log") -PassThru -Wait -NoNewWindow
"Code de sortie : $($p.ExitCode) ; durée $([int]$chrono.Elapsed.TotalSeconds) s ; journal : $journal"

$motifs = "Test Completed|T01b |T02 |T02d |T02e |T02f |Error:|Fatal|ensure|Assertion"
if ($Motif) { $motifs = "$motifs|$Motif" }
Select-String -Path $journal -Pattern $motifs |
    Where-Object { $_.Line -notmatch "LogAutomationController: BeginEvents|EndEvents|Condition failed|GameFeatureData" } |
    ForEach-Object { $_.Line.Substring(0, [Math]::Min(260, $_.Line.Length)) }
