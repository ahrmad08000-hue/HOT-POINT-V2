param([Parameter(Mandatory = $true)][string]$Quand)   # avant | apres | simplifie
$racine = "D:\Hot Point\HotPoint"
$env:HOTPOINT_PLANCHE_EXTRA = ((1..14) | ForEach-Object { "car_039:police" }) -join ","
$env:HOTPOINT_PLANCHE_ANGLES = "1"
$planche = Join-Path $racine "Saved\Claude\TC1\planche_jeu"
if (Test-Path $planche) { Get-ChildItem $planche -File | Remove-Item -Force }
& (Join-Path $racine "Tools\lancer_tests.ps1") -Filtre "HotPoint.TC1.PlancheJeu" -Dossier "Saved\Claude\TC1\verdict_fidele\essai_$Quand" -Editeur
$dest = Join-Path $racine "Saved\Claude\TC1\verdict_fidele\$Quand"
New-Item -ItemType Directory -Force $dest | Out-Null
Get-ChildItem $planche -File | Move-Item -Destination $dest -Force
Get-ChildItem $dest | Select-Object Name, Length | Format-Table -AutoSize
if (Test-Path (Join-Path $dest "mesure.json")) { Get-Content (Join-Path $dest "mesure.json") }
Get-ChildItem (Join-Path $racine "Saved\Claude\TC1\verdict_fidele\essai_$Quand") -Filter *.log | ForEach-Object { Select-String -Path $_.FullName -Pattern "Test Completed|Mesure \(|Result=|Error:" | Select-Object -Last 8 | ForEach-Object { $_.Line } }
