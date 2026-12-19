# TL3 (19/12) : essai du LOBBY a 2 joueurs, sans fenetre : un serveur dedie (-Lobby) et deux clients, 100 ms de retard a l aller et 100 au
# retour (comme essai_serveur_dedie.ps1) et 1 % de pertes chez chacun. Deroule : Tools\joueur\controle_dedie_lobby.py ; fiche : TASKS\TL3-lobby.md.
# Journaux et captures : Saved\Claude\TJ1\<Dossier>. A la fin, seuls les trois processus lances ici sont fermes.
param([string]$Dossier = "lobby", [int]$Retard = 100, [int]$Pertes = 1, [int]$Port = 17790, [int]$Images = 30, [int]$AttenteMaxMin = 14, [switch]$Police)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$debut = Get-Date
$miens = @()
function Lancer([string]$Role) {
    $extra = if ($Role -eq "dedie") { "HotPoint.JoueurPack.JournalReseau 0, HotPoint.Lobby.Essai 1" }
    else { "NetEmulation.PktLag $Retard, NetEmulation.PktIncomingLagMin $Retard, NetEmulation.PktIncomingLagMax $Retard, NetEmulation.PktLoss $Pertes, NetEmulation.PktIncomingLoss $Pertes" }
    $ligne = if ($Role -eq "dedie") { "-Port=$Port -Lobby" } else { "-Port=$Port" + $(if ($Police) { " -TL3Police" } else { "" }) }
    $sortie = & "$PSScriptRoot\controle.ps1" -Script "controle_dedie_lobby" -Role $Role -Dossier $Dossier -Images $Images -SansAttendre -Extra $extra -LigneEnPlus $ligne
    $m = [regex]::Match(($sortie -join " "), 'processus (\d+)')
    if ($m.Success) { return [int]$m.Groups[1].Value }
    return 0
}
function Vu([string]$Fichier, [string]$Motif) { return (Test-Path $Fichier) -and (Select-String -Path $Fichier -Pattern $Motif -Quiet) }
$js = "$d\journal_dedie.log"
$serveur = Lancer "dedie"; $miens += $serveur
$fin = (Get-Date).AddMinutes($AttenteMaxMin)
while ((Get-Date) -lt $fin -and -not (Vu $js "LOBBY : ouvert") -and (Get-Process -Id $serveur -ErrorAction SilentlyContinue)) { Start-Sleep -Seconds 3 }
if (Vu $js "LOBBY : ouvert") {
    "serveur pret apres $([int]((Get-Date) - $debut).TotalSeconds) s"
    foreach ($role in "client1", "client2") { $miens += (Lancer $role); Start-Sleep -Seconds 2 }
    while ((Get-Date) -lt $fin) {
        if ((Vu "$d\journal_client1.log" "TL3 client1 : (FINI|ABANDON)") -and (Vu "$d\journal_client2.log" "TL3 client2 : (FINI|ABANDON)")) { break }
        if (@($miens | Where-Object { Get-Process -Id $_ -ErrorAction SilentlyContinue }).Count -lt 3) { Start-Sleep -Seconds 20; break }
        Start-Sleep -Seconds 4
    }
} else { "ECHEC : le lobby du serveur ne s'est pas ouvert (voir $js)" }
Start-Sleep -Seconds 3
if (-not (Get-Process -Id $serveur -ErrorAction SilentlyContinue)) { "ATTENTION : le serveur s'est arrete tout seul" }
foreach ($p in $miens) { if ($p -and (Get-Process -Id $p -ErrorAction SilentlyContinue)) { Stop-Process -Id $p -Force } }
$n = 0
Get-ChildItem "$r\Saved\Screenshots" -Recurse -File -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -ge $debut } | Sort-Object LastWriteTime | ForEach-Object { $n++; Move-Item $_.FullName ("$d\ecran_{0:D2}.png" -f $n) -Force }
"essai fini apres $([int]((Get-Date) - $debut).TotalSeconds) s, $n captures dans $d"
Select-String -Path $js -Pattern "LOBBY" | ForEach-Object { "S " + ($_.Line -replace '^\[[^\]]*\]\[[^\]]*\]LogHotPoint: ', '') }
foreach ($c in 1, 2) { Select-String -Path "$d\journal_client$c.log" -Pattern "TL3 client$c|ECRAN LOBBY" -ErrorAction SilentlyContinue | ForEach-Object { "$c " + ($_.Line -replace '^\[[^\]]*\]\[[^\]]*\]', '') } }
