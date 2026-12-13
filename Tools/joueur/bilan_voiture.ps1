# Session Joueur (TJ1, point e2) : sur un passage de « essai_serveur_dedie.ps1 -Deroule voiture », ce que le SERVEUR decide
# (montee, vol, descente, saut, delit), ce que le conducteur (client 1) releve, et ce que l'autre joueur (client 2) VOIT.
#   .\Tools\joueur\bilan_voiture.ps1 [-Dossier dedie_voiture]
param([string]$Dossier = "dedie_voiture")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
function Court([string]$t, [int]$n = 210) { $t = $t -replace 'HotPointVoiture_UAID_\w+', 'LA_VOITURE'; return $t.Substring(0, [Math]::Min($n, $t.Length)) }
"--- le serveur decide"
Select-String -Path "$d\journal_dedie.log" -Pattern "(TJ1 VOITURE : .*|TJ1 DELIT .*|TJ1 RESEAU serveur : le serveur a pose .*|TJ1 RESEAU serveur : aucune voiture.*|TJ1 RESEAU serveur : VIE de .*)$" | ForEach-Object { "   " + (Court $_.Matches[0].Groups[1].Value) }
"--- le serveur, une ligne par seconde quand le joueur est au volant (premiere, plus rapide, derniere)"
$volant = Select-String -Path "$d\journal_dedie.log" -Pattern "TJ1 RESEAU serveur : (t\+\d+ \| \S+ : AU VOLANT de \S+ (\d+) km/h.*)$"
if ($volant) {
    "   " + (Court $volant[0].Matches[0].Groups[1].Value)
    "   " + (Court ($volant | Sort-Object { [int]$_.Matches[0].Groups[2].Value } | Select-Object -Last 1).Matches[0].Groups[1].Value)
    "   " + (Court $volant[-1].Matches[0].Groups[1].Value)
    "   ($($volant.Count) seconde(s) au volant)"
} else { "   AUCUNE" }
"--- le conducteur (client 1)"
Select-String -Path "$d\journal_client1.log" -Pattern "TJ1 RESEAU client1 : (.* \| pion de mon controleur .*|je regarde .*|AUCUNE.*)$" | ForEach-Object { "   " + (Court $_.Matches[0].Groups[1].Value 250) }
Select-String -Path "$d\journal_client1.log" -Pattern "(TJ1 CHALEUR : .*)$" | ForEach-Object { "   " + (Court $_.Matches[0].Groups[1].Value) }
"--- celui qui regarde (client 2) : changements d'etat, et la plus grande vitesse vue"
$vus = Select-String -Path "$d\journal_client2.log" -Pattern "TJ1 RESEAU client2 : VU : (\S+) (CONDUIT|a pied, voiture la plus proche), personnage (cache|visible) .* (\d+) km/h$"
$avant = ""
foreach ($l in $vus) {
    $cle = $l.Matches[0].Groups[2].Value + " / personnage " + $l.Matches[0].Groups[3].Value
    if ($cle -ne $avant) { "   " + (Court ($l.Line -replace '^.*VU : ', '')); $avant = $cle }
}
if ($vus) { "   plus grande vitesse de la voiture vue par le client 2 : {0} km/h ; {1} releves" -f (($vus | ForEach-Object { [int]$_.Matches[0].Groups[4].Value } | Measure-Object -Maximum).Maximum), $vus.Count } else { "   AUCUN releve" }
