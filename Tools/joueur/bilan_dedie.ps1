# Session Joueur (TJ1) : bilan chiffre d'un passage de essai_serveur_dedie.ps1 (ce que le SERVEUR a decide, par arme).
#   .\Tools\joueur\bilan_dedie.ps1 [-Dossier dedie]
param([string]$Dossier = "dedie")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$js = "$d\journal_dedie.log"
$tirs = Select-String -Path $js -Pattern "TJ1 RESEAU serveur : TIR de (\S+) (?:\((\S+)\) )?(ACCEPTE|REFUSE) : (.*)$"
foreach ($groupe in ($tirs | Group-Object { $_.Matches[0].Groups[1].Value + " " + $_.Matches[0].Groups[2].Value })) {
    $acceptes = @($groupe.Group | Where-Object { $_.Matches[0].Groups[3].Value -eq "ACCEPTE" })
    $touches = @($acceptes | Where-Object { $_.Matches[0].Groups[4].Value -match '^touche' })
    $decor = @($acceptes | Where-Object { $_.Matches[0].Groups[4].Value -match '^le decor' })
    $rien = @($acceptes | Where-Object { $_.Matches[0].Groups[4].Value -match '^rien touche' })
    $refus = @($groupe.Group | Where-Object { $_.Matches[0].Groups[3].Value -eq "REFUSE" })
    # les tirs partis AVANT la mort de la cible (le dernier coup au but) : c'est la que se lit la justesse
    $dernier = if ($touches.Count) { [array]::IndexOf($acceptes, $touches[-1]) + 1 } else { $acceptes.Count }
    $retards = $acceptes | ForEach-Object { if ($_.Line -match 'retard (\d+) ms, cibles remontees de (\d+) ms') { [pscustomobject]@{ R = [int]$Matches[1]; C = [int]$Matches[2] } } }
    $ligne = "{0} : {1} tirs acceptes, {2} refuses ; {3} sur un joueur, {4} arretes par le decor, {5} dans le vide" -f $groupe.Name.Trim(), $acceptes.Count, $refus.Count, $touches.Count, $decor.Count, $rien.Count
    if ($touches.Count) { $ligne += " ; {0} coups au but en {1} tirs ({2:N0} %)" -f $touches.Count, $dernier, (100.0 * $touches.Count / [Math]::Max(1, $dernier)) }
    if ($retards) { $ligne += " ; retard moyen {0:N0} ms, cibles remontees de {1:N0} ms en moyenne" -f ($retards | Measure-Object R -Average).Average, ($retards | Measure-Object C -Average).Average }
    $ligne
    $refus | ForEach-Object { ($_.Matches[0].Groups[4].Value -replace '\d+\.\d+ s', 'X s') } | Group-Object | ForEach-Object { "      refus x{0} : {1}" -f $_.Count, $_.Name.Substring(0, [Math]::Min(110, $_.Name.Length)) }
}
Select-String -Path $js -Pattern "TJ1 RESEAU serveur : (RECHARGE .*)$" | ForEach-Object { "   " + $_.Matches[0].Groups[1].Value.Substring(0, [Math]::Min(150, $_.Matches[0].Groups[1].Value.Length)) }
foreach ($f in "dedie", "client1", "client2") {
    $v = Select-String -Path "$d\journal_$f.log" -Pattern "VIE de .* : ([0-9.]+) -> ([0-9.]+)" | Select-Object -Last 1
    if ($v) { "   {0} : derniere vie vue : {1}" -f $f, $v.Matches[0].Value }
}
