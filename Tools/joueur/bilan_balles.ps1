# Session Joueur (TJ1) : le compteur de balles du joueur (client 2) compare au chargeur compte par le serveur, sur un passage de
# essai_serveur_dedie.ps1 (lignes « BALLES » de la sonde et « chargeur du serveur » du journal du serveur).
#   .\Tools\joueur\bilan_balles.ps1 [-Dossier dedie_retard]
param([string]$Dossier = "dedie")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$b = Select-String -Path "$d\journal_client2.log" -Pattern "TJ1 RESEAU client2 : BALLES : (\d+) -> (\d+) \(t\+([0-9.]+)\)(.*)$"
$joueur = @($b | ForEach-Object { [int]$_.Matches[0].Groups[2].Value })
$serveur = @(Select-String -Path "$d\journal_dedie.log" -Pattern "TIR de BP_RPG_Character_C_1 \(FUSIL_ASSAUT\) ACCEPTE.*chargeur du serveur (\d+)" | ForEach-Object { [int]$_.Matches[0].Groups[1].Value })
$refus = @(Select-String -Path "$d\journal_dedie.log" -Pattern "TIR de BP_RPG_Character_C_1 REFUSE").Count
$retard = Select-String -Path "$d\journal_dedie.log" -Pattern "TIR de BP_RPG_Character_C_1 \(FUSIL_ASSAUT\) ACCEPTE.*retard (\d+) ms" | ForEach-Object { [int]$_.Matches[0].Groups[1].Value } | Measure-Object -Average
"retard mesure par le serveur : {0:N0} ms ; annonces du joueur : {1} ; tirs acceptes : {2} ; refuses : {3}" -f $retard.Average, @(Select-String -Path "$d\journal_client2.log" -Pattern "Sent RPC:.*ServeurAnnoncerTir").Count, $serveur.Count, $refus
"compteur du joueur : {0} changements, dont {1} REMONTEES hors recharge et {2} recharge(s)" -f $b.Count, @($b | Where-Object { $_.Line -match 'REMONTE' }).Count, @($b | Where-Object { $_.Line -match 'RECHARGE' }).Count
"   joueur  : " + ($joueur -join ' ')
"   serveur : " + ($serveur -join ' ')
# les deux suites, recharges du joueur retirees (30 = chargeur plein apres recharge), doivent etre les memes
$j2 = @($joueur | Where-Object { $_ -ne 30 })
$memes = ($j2.Count -eq $serveur.Count) -and (@(0..([Math]::Max(0, $serveur.Count - 1)) | Where-Object { $j2[$_] -ne $serveur[$_] }).Count -eq 0)
"compteur du joueur = chargeur du serveur a chaque balle : " + $(if ($memes) { "OUI ($($serveur.Count) balles)" } else { "NON" })
