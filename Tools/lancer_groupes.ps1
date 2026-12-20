# Plusieurs groupes d'essais en même temps : un Unreal par groupe (Tools\lancer_tests.ps1), résumé à la fin.
# Usage (PowerShell, Unreal fermé), 3 groupes au plus, groupes séparés par « ; » :
#   .\Tools\lancer_groupes.ps1 -Base "Saved\Claude\T14" -Groupes "HotPoint.T14+HotPoint.TL1.Donnees;HotPoint.T11" [-Motif "T14 : "]
# Jamais dans un Start-Job : le Python d'Unreal s'y bloque au démarrage (20/12).
param([Parameter(Mandatory = $true)][string]$Base, [Parameter(Mandatory = $true)][string]$Groupes, [string]$Motif = "")
Set-Location (Split-Path -Parent $PSScriptRoot)
$processus = @(); $n = 0
foreach ($g in $Groupes.Split(";")) {
    $n++; $d = "$Base\g$n"
    New-Item -ItemType Directory -Force $d | Out-Null
    $a = "-NoProfile -ExecutionPolicy Bypass -File Tools\lancer_tests.ps1 -Filtre `"$g`" -Dossier `"$d`""
    if ($Motif) { $a += " -Motif `"$Motif`"" }
    $processus += Start-Process powershell -PassThru -WindowStyle Hidden -RedirectStandardOutput "$d\resume.txt" -ArgumentList $a
}
$processus | Wait-Process -Timeout 500
for ($i = 1; $i -le $n; $i++) { "=== groupe $i"; Get-Content "$Base\g$i\resume.txt" | Where-Object { $_ -notmatch "LogPython|HttpListener|ModelContextProtocol" } }
