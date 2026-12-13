# Session Joueur (TJ1) : essai de REPLICATION du pack RPG_Engine a deux joueurs sur ce PC, sans fenetre : un serveur en ecoute puis un client
# qui le rejoint (127.0.0.1), chacun avec la sonde Tools\joueur\controle_reseau.py. Journaux : Saved\Claude\TJ1\reseau\journal_serveur.log
# et journal_client.log (lignes « TJ1 RESEAU »). Les deux jeux sont fermes a la fin, meme s'ils ne se ferment pas seuls.
#   -Carte   par defaut notre ville (/Game/VilleNeuve/L_VilleNeuve, seule carte du jeu depuis le 06/12) ; demonstration du pack : /Game/RPG_Engine/Map/L_FeaturesOverview_WP
param([string]$Carte = "/Game/VilleNeuve/L_VilleNeuve", [int]$AttenteMaxMin = 14)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\reseau"
if ((Get-Process UnrealEditor*, UnrealEditor-Cmd -ErrorAction SilentlyContinue).Count -gt 0) { "un Unreal tourne deja : rien lance"; exit 3 }
$lanceur = "$PSScriptRoot\Jouer_pack_brouillon.bat"
$debut = Get-Date
& "$PSScriptRoot\controle.ps1" -Script controle_reseau -Lanceur $lanceur -Carte $Carte -Role serveur -Dossier reseau -SansAttendre
$js = "$d\journal_serveur.log"; $jc = "$d\journal_client.log"
$fin = (Get-Date).AddMinutes($AttenteMaxMin)
while ((Get-Date) -lt $fin -and -not ((Test-Path $js) -and (Select-String -Path $js -Pattern "TJ1 RESEAU serveur : attente" -Quiet))) { Start-Sleep -Seconds 5 }
if (-not ((Test-Path $js) -and (Select-String -Path $js -Pattern "TJ1 RESEAU serveur : attente" -Quiet))) { "le serveur n'est jamais arrive dans sa carte" }
else {
    "serveur pret apres $([int]((Get-Date) - $debut).TotalSeconds) s ; lancement du client"
    & "$PSScriptRoot\controle.ps1" -Script controle_reseau -Lanceur $lanceur -Carte $Carte -Role client -Dossier reseau -SansAttendre
    while ((Get-Date) -lt $fin) {
        $s = (Test-Path $js) -and (Select-String -Path $js -Pattern "TJ1 RESEAU serveur : (FINI|ABANDON)" -Quiet)
        $c = (Test-Path $jc) -and (Select-String -Path $jc -Pattern "TJ1 RESEAU client : (FINI|ABANDON)" -Quiet)
        if ($s -and $c) { break }
        if ((Get-Process UnrealEditor -ErrorAction SilentlyContinue).Count -eq 0) { break }
        Start-Sleep -Seconds 5
    }
}
Start-Sleep -Seconds 4
Get-Process UnrealEditor -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force }
"essai fini apres $([int]((Get-Date) - $debut).TotalSeconds) s"
$n = 0
Get-ChildItem "$r\Saved\Screenshots" -Recurse -File -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -ge $debut } | Sort-Object LastWriteTime | ForEach-Object { $n++; Move-Item $_.FullName "$d\ecran_$n.png" -Force }
foreach ($j in $js, $jc) {
    if (Test-Path $j) { Select-String -Path $j -Pattern "TJ1 RESEAU" | ForEach-Object { ($_.Line -replace '^\[[^\]]*\]\[[ 0-9]*\]LogPython: (Warning: |Error: )?TJ1 RESEAU ', '') } | Where-Object { $_ -notmatch ": attente : " } }
}
