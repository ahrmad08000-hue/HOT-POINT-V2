# 08.19 et 08.21 (06/12, session Developpement) : BANC « serveur dedie + 14 joueurs + 7 policiers IA » sur ce PC (fiche 08 (n)).
#   .\Tools\joueur\banc_14.ps1 [-Joueurs 14] [-Retard 100] [-Pertes 1] [-Dossier banc_14] [-Tenue 150]
# Lance le serveur dedie (deroule 14 « banc »), puis les clients un par un toutes les 15 s, TANT QU'IL RESTE 3 Go de memoire libre ;
# client 1 : fenetre 1600 x 900, images non bridees (ses images/s) ; les autres : sans aucun dessin (-nullrhi ; -AvecImages : 480 x 270), 30 images/s. Chaque client : retard et
# pertes a l'aller et au retour. Une fois le dernier client arrive, le banc tient -Tenue secondes, puis pose « fin_banc » (les sondes
# quittent), ferme tout et ecrit banc_machine.log (memoire de chaque programme toutes les 15 s). Bilan : bilan_banc.py.
# -Jeu <dossier du jeu empaquete> (fiche 08 (o)) : les clients 2 et suivants sont le JEU EMPAQUETE sans image, pilote par le joueur
# d'essai en C++ (-TJ1Banc=N) ; le serveur et le client 1 restent ceux de l'editeur.
# -ServeurCmds "cmd valeur, ..." : commandes de plus pour le serveur (fiche 08 (p) : leviers du budget reseau, avant/apres).
# -ToutEmpaquete (avec -Jeu) : le client 1 aussi est le jeu empaquete sans image (l'editeur avec image prend 8,8 Go, 4 clients empaquetes).
param([int]$Joueurs = 14, [int]$Retard = 100, [int]$Pertes = 1, [string]$Dossier = "banc_14", [int]$Tenue = 150, [int]$LibreMinMo = 3072, [switch]$AvecImages, [string]$Jeu = "", [switch]$ToutEmpaquete, [string]$ServeurCmds = "", [switch]$MesureCanaux)
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
New-Item -ItemType Directory -Force $d | Out-Null
Remove-Item "$d\fin_banc" -ErrorAction SilentlyContinue
$debut = Get-Date
$miens = @{}
$machine = "$d\banc_machine.log"
"banc du $debut : $Joueurs clients voulus, retard $Retard ms, pertes $Pertes %, $LibreMinMo Mo libres au moins" | Set-Content -Encoding utf8 $machine
function Libre() { [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024) }
function Noter() {
    $l = "{0:HH:mm:ss} libre {1} Mo |" -f (Get-Date), (Libre)
    foreach ($k in $miens.Keys | Sort-Object) {
        $p = Get-Process -Id $miens[$k] -ErrorAction SilentlyContinue
        $l += if ($p) { " $k {0:N0} Mo, {1:N0} s proc |" -f ($p.WorkingSet64 / 1MB), $p.TotalProcessorTime.TotalSeconds } else { " $k ARRETE |" }
    }
    $l | Add-Content -Encoding utf8 $machine
    $l
}
function Lancer([string]$Role, [string]$Extra, [string]$Ecran, [int]$Images, [switch]$SansImage, [string]$LigneEnPlus = "") {
    $a = @{ Script = "controle_dedie_banc"; Role = $Role; Dossier = $Dossier; Images = $Images; SansAttendre = $true; Extra = $Extra; SansImage = $SansImage; LigneEnPlus = $LigneEnPlus }
    if ($Ecran) { $a.Ecran = $Ecran }
    $sortie = & "$PSScriptRoot\controle.ps1" @a
    $m = [regex]::Match(($sortie -join " "), 'processus (\d+)')
    if ($m.Success) { $miens[$Role] = [int]$m.Groups[1].Value }
    ($sortie | Select-Object -Last 1)
}
$exeJeu = if ($Jeu) { Get-ChildItem $Jeu -Recurse -Filter "HotPoint*.exe" | Where-Object { $_.DirectoryName -like "*Binaries\Win64" } | Select-Object -First 1 } else { $null }
if ($Jeu -and -not $exeJeu) { "jeu empaquete introuvable dans $Jeu"; exit 2 }
function LancerJeu([int]$N, [string]$Cmds) {
    $a = "127.0.0.1 -TJ1Banc=$N -TJ1Fin=`"$d\fin_banc`" -abslog=`"$d\journal_client$N.log`" -nullrhi -nosound -unattended -windowed -ResX=480 -ResY=270 `"-ExecCmds=t.MaxFPS 30, $Cmds`""
    $p = Start-Process -FilePath $exeJeu.FullName -ArgumentList $a -PassThru
    $miens["client$N"] = $p.Id
    "client$N (jeu empaquete, sans image) : processus $($p.Id)"
}
$reseau = @()
if ($Retard -gt 0) { $reseau += "NetEmulation.PktLag $Retard", "NetEmulation.PktIncomingLagMin $Retard", "NetEmulation.PktIncomingLagMax $Retard" }
if ($Pertes -gt 0) { $reseau += "NetEmulation.PktLoss $Pertes", "NetEmulation.PktIncomingLoss $Pertes" }
$extraClient = (@("net.RPC.Debug 0") + $reseau) -join ", "

Lancer "dedie" ((@("HotPoint.JoueurPack.JournalReseau 14", "net.RPC.Debug 0") + @($ServeurCmds -split "," | Where-Object { $_.Trim() })) -join ", ") "" 30 -LigneEnPlus $(if ($MesureCanaux) { "-HotPointCanaux" } else { "" })
$js = "$d\journal_dedie.log"
$fin = (Get-Date).AddMinutes(4)
while ((Get-Date) -lt $fin -and -not ((Test-Path $js) -and (Select-String -Path $js -Pattern "TJ1 RESEAU serveur : attente" -Quiet))) { Start-Sleep -Seconds 5 }
"serveur dedie pret apres $([int]((Get-Date) - $debut).TotalSeconds) s"
$lances = 0
for ($n = 1; $n -le $Joueurs; $n++) {
    $libre = Libre
    if ($libre -lt $LibreMinMo) { "ARRET des lancements : $libre Mo libres (< $LibreMinMo) avant le client $n" | Tee-Object -Append -FilePath $machine; break }
    if ($n -eq 1 -and -not ($exeJeu -and $ToutEmpaquete)) { Lancer "client1" $extraClient "" 200 }
    elseif ($exeJeu) { LancerJeu $n $extraClient }
    else { Lancer "client$n" $extraClient "480x270" 30 -SansImage:(-not $AvecImages) }
    $lances = $n
    Start-Sleep -Seconds 15
    Noter | Out-Null
}
"$lances clients lances ; attente de leur arrivee (DEPART) puis $Tenue s de banc"
$fin = (Get-Date).AddMinutes(5)
while ((Get-Date) -lt $fin) {
    $arrives = @(1..$lances | Where-Object { (Test-Path "$d\journal_client$_.log") -and (Select-String -Path "$d\journal_client$_.log" -Pattern "TJ1 RESEAU client$_ : DEPART" -Quiet) }).Count
    if ($arrives -ge $lances) { break }
    Start-Sleep -Seconds 5
}
"$arrives clients arrives sur $lances ; banc tenu $Tenue s" | Tee-Object -Append -FilePath $machine
$fin = (Get-Date).AddSeconds($Tenue)
while ((Get-Date) -lt $fin) { Start-Sleep -Seconds 15; Noter | Out-Null }
"fin" | Set-Content "$d\fin_banc"
Start-Sleep -Seconds 30
Noter | Out-Null
foreach ($k in $miens.Keys) { if (Get-Process -Id $miens[$k] -ErrorAction SilentlyContinue) { Stop-Process -Id $miens[$k] -Force } }
"banc fini apres $([int]((Get-Date) - $debut).TotalSeconds) s ; programmes fermes : $(($miens.Values) -join ', ')"
