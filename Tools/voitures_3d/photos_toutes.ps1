# Photos de près de chaque voiture jouable (fiche TC1, 04/12 : méthode de la Verdict appliquée à toutes)
# 16 photos par voiture (8 angles, 2 m et 10 m) + mesure, dans Saved\Claude\TC1\fideles\<Nom>\photos ; essai HotPoint.TC1.PlancheJeu en mode angles.
# Lire la file d'Unreal (D:\Hot Point\HorsProjet\FILE-UNREAL.md) AVANT de lancer.
param([string[]]$Noms = @())
$racine = "D:\Hot Point\HotPoint"
$lignes = Import-Csv (Join-Path $racine "Data\VoituresJouables.csv")
if ($Noms.Count -gt 0) { $lignes = $lignes | Where-Object { $Noms -contains $_.nom } }
$planche = Join-Path $racine "Saved\Claude\TC1\planche_jeu"
foreach ($l in $lignes) {
  if ($l.nom -eq "Kestrane_Verdict" -and $Noms.Count -eq 0) { continue }
  $env:HOTPOINT_PLANCHE_EXTRA = ((1..14) | ForEach-Object { "$($l.id):$($l.camp)" }) -join ","
  $env:HOTPOINT_PLANCHE_ANGLES = "1"
  if (Test-Path $planche) { Get-ChildItem $planche -File | Remove-Item -Force }
  $essai = "Saved\Claude\TC1\fideles\$($l.nom)\essai_photos"
  & (Join-Path $racine "Tools\lancer_tests.ps1") -Filtre "HotPoint.TC1.PlancheJeu" -Dossier $essai -Editeur | Out-Null
  $dest = Join-Path $racine "Saved\Claude\TC1\fideles\$($l.nom)\photos"
  New-Item -ItemType Directory -Force $dest | Out-Null
  Get-ChildItem $planche -File | Move-Item -Destination $dest -Force
  $ok = Select-String -Path (Join-Path $racine "$essai\tests.log") -Pattern "Result=\{Success\} Name=\{PlancheJeu\}" -Quiet
  "{0} {1} {2} photos" -f $l.nom, $(if ($ok) { "OK" } else { "ECHEC" }), (Get-ChildItem $dest -Filter "angle_*").Count
}
Remove-Item Env:HOTPOINT_PLANCHE_EXTRA, Env:HOTPOINT_PLANCHE_ANGLES -ErrorAction SilentlyContinue
