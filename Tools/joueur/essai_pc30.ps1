# Un lancement isolé par dossier. Le lanceur source et la sauvegarde du créateur restent intacts.
param([switch]$Court, [ValidatePattern('^[a-zA-Z0-9_]+$')][string]$Dossier = ("pc30_" + (Get-Date -Format 'yyyyMMdd_HHmmss')))
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dest = Join-Path $root "Saved/Claude/TJ1/$Dossier"
if (Test-Path -LiteralPath $dest) { throw 'Choisir un nouveau dossier de mesure.' }
$ligne = Get-Content -LiteralPath "$root/Tools/Jouer.bat" | Where-Object { $_ -match '^start ""' } | Select-Object -First 1
if (!$ligne -or $ligne -notmatch ' -StableNullID ') { throw 'Vérifier le lanceur et le profil avant la partie.' }
$lot = New-Item -ItemType Directory -Path "$root/Saved/Claude/PC30/$Dossier"
$essai = Join-Path $lot.FullName 'Jouer_essai.bat'
$ligne.Replace(' -StableNullID ', ' ') | Set-Content -LiteralPath $essai -Encoding utf8
$plus = "-Titre -unattended -NoSound `"-GameUserSettingsINI=$($lot.FullName)/Essai.ini`""
if ($Court) { $plus += ' -PC30Court' }
$PSDefaultParameterValues['Start-Process:WindowStyle']='Hidden'
& "$PSScriptRoot/controle.ps1" -Lanceur $essai -Script controle_pc30 -Dossier $Dossier -Ecran 1600x900 -Images 30 -LimiteMin $(if ($Court) { 8 } else { 38 }) -LigneEnPlus $plus
$journal = "$dest/journal_seul.log"
Get-Content -LiteralPath $journal | Where-Object { $_ -match 'PC30 [0-9.]+ |Partie : .+vitesse ' } | Set-Content -LiteralPath "$dest/parcours.txt" -Encoding utf8
if (!(Select-String -Path "$dest/parcours.txt" -SimpleMatch 'FIN PARCOURS' -Quiet)) { throw "Parcours interrompu, consulter $journal" }
if ($Court) {
    & python -I -B "$PSScriptRoot/verifier_pc30.py" $journal
    if ($LASTEXITCODE -ne 0) { throw "Echec du parcours court, voir $journal" }
}
