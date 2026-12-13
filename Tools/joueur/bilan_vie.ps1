# Session Joueur (TJ1) : sur un passage de essai_serveur_dedie.ps1, la vie de chaque joueur telle que chaque machine la voit :
# NOTRE sante (UHotPointSante, lignes « VIE de ») et la vie de la base (« VIE DE LA BASE de »), qui doit la suivre.
# Une seule vie : la notre. Une hausse = la vie est remontee (regeneration, reapparition). « GILET de » : les points du gilet, qui encaisse d'abord.
#   .\Tools\joueur\bilan_vie.ps1 [-Dossier dedie]
param([string]$Dossier = "dedie")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
foreach ($f in "dedie", "client1", "client2") {
    foreach ($quoi in "GILET de", "VIE de", "VIE DE LA BASE de") {
        $lignes = Select-String -CaseSensitive -Path "$d\journal_$f.log" -Pattern "$quoi (.+?) : (-?[0-9.]+) -> (-?[0-9.]+)"
        foreach ($g in ($lignes | Group-Object { $_.Matches[0].Groups[1].Value })) {
            $suite = @($g.Group[0].Matches[0].Groups[2].Value) + @($g.Group | ForEach-Object { $_.Matches[0].Groups[3].Value })
            $hausses = @($g.Group | Where-Object { [double]$_.Matches[0].Groups[3].Value -gt [double]$_.Matches[0].Groups[2].Value }).Count
            "{0,-8} {1,-18} {2,-22} : {3} ; {4} hausse(s)" -f $f, $quoi, $g.Name, ($suite -join " > "), $hausses
        }
    }
}
