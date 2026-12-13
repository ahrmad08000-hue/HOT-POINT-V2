# La ville neuve, de bout en bout (fiche TASKS/TM3-ville-neuve.md, TM3d) : plan -> maquette Blender -> exports -> carte Unreal -> relevé.
#   powershell -ExecutionPolicy Bypass -File Tools\ville_neuve\tout_construire.ps1 [-SansUnreal]
# Refuse de lancer Unreal si un Unreal tourne déjà (lancer_unreal.py). Journal de chaque étape : Saved/Claude/TM3/.
param([switch]$SansUnreal)
$ErrorActionPreference = "Continue"   # Blender écrit sur stderr : seul le code de sortie compte
$racine = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$blender = "C:\Program Files\Blender Foundation\Blender 5.2\blender.exe"
$sortie = Join-Path $racine "Saved\Claude\TM3\blender"
Set-Location $racine
function Etape($nom, [scriptblock]$bloc) {
    $t = Get-Date
    & $bloc
    if ($LASTEXITCODE -ne 0) { throw "étape « $nom » : code $LASTEXITCODE" }
    "{0,-12} {1,6:N0} s" -f $nom, ((Get-Date) - $t).TotalSeconds
}
Etape "plan" { python -I -B Tools/ville_neuve/plan.py --lieux | Select-Object -Last 1 }
Etape "essais" { & $blender -b --factory-startup --python-exit-code 1 --python Tools/ville_neuve/blender/test_blender.py 2>&1 | Select-String "^Ran|^OK|FAILED" }
Etape "essais TM3g" { foreach ($e in "test_bruit", "test_decor") { & $blender -b --factory-startup --python-exit-code 1 --python "Tools/ville_neuve/blender/$e.py" 2>&1 | Select-String "^Ran|^OK|FAILED"; if ($LASTEXITCODE -ne 0) { break } } }
Etape "maquette" { & $blender -b --factory-startup --python-exit-code 1 --python Tools/ville_neuve/blender/maquette.py *> (Join-Path $sortie "maquette_log.txt") }
if (Select-String -Path (Join-Path $sortie "maquette_log.txt") -Pattern "Traceback" -Quiet) { throw "maquette : erreur Python (maquette_log.txt)" }
Remove-Item -Recurse -Force (Join-Path $sortie "fbx") -ErrorAction SilentlyContinue
Etape "exports" { & $blender -b (Join-Path $sortie "maquette.blend") --python-exit-code 1 --python Tools/ville_neuve/blender/exporter.py -- fbx glb 2>&1 | Select-String "FBX dans|instances|Error|Traceback" }
# TM3h (07/11) : les distributeurs de billets (T06d), posés d'après les lieux, le mobilier et les voitures de la maquette
Etape "distributeurs" { python -I -B Tools/ville_neuve/distributeurs.py | Select-Object -Last 1 }
if (-not $SansUnreal) {
    Etape "construire" { python -I -B Tools/ville_neuve/lancer_unreal.py construire }
    Etape "releve" { python -I -B Tools/ville_neuve/lancer_unreal.py verifier }
    $fin = Get-Content (Join-Path $racine "Saved\Claude\TM3\releve.txt") -Tail 1
    $fin
    if ($fin -notmatch "VERT") { throw "relevé ROUGE : Saved/Claude/TM3/releve.txt" }
}
