# Session Joueur (TJ1, banc d'essai du saut) : resume les sauts mesures par le jeu, par reglage et par machine.
#   .\Tools\joueur\bilan_corps.ps1 -Dossier corps_A            (jeu seul : controle_corps.py)
#   .\Tools\joueur\bilan_corps.ps1 -Dossier dedie_corps        (serveur dedie + 2 clients : essai_serveur_dedie.ps1 -Deroule corps)
# Pour chaque journal et chaque reglage : nombre de sauts simples sur place, hauteur, temps de montee, temps en l'air (moyennes) ;
# le saut en courant (distance) ; et, en reseau, le nombre de corrections du serveur vues pendant chaque reglage.
param([string]$Dossier = "corps_A")
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$inv = [System.Globalization.CultureInfo]::InvariantCulture
foreach ($f in (Get-ChildItem "$d\journal_*.log" | Sort-Object Name)) {
    "--- $($f.Name)"
    $reglage = "?"; $corrections = @{}; $pire = @{}; $sauts = @()
    foreach ($l in (Select-String -Path $f.FullName -Pattern "TJ1 CORPS \(([^)]+)\) : (SAUT|CHUTE) de \S+ \| reglage \d+ \W+ ([^|]+?) \W+ \| depart (-?[0-9.]+) cm/s \| hauteur (-?[0-9.]+) cm \| montee ([0-9.]+) s \| en l.air ([0-9.]+) s \| distance ([0-9.]+) cm|TJ1 CORPS \([^)]+\) : \S+ : reglage \d+ \W+ ([^:]+?) \W+ : saut|LogNetPlayerMovement: Warning: \*\*\* (Client|Server): Error for \S+ at Time=\S+ is ([0-9.]+)")) {
        $m = $l.Matches[0]
        if ($m.Groups[9].Success) { $reglage = $m.Groups[9].Value; continue }
        if ($m.Groups[10].Success) {
            # une correction : l'ecart entre la place du joueur et celle du serveur [cm] ; au-dessus de 5 m c'est une pose par le serveur (pas compte)
            $e = [double]::Parse($m.Groups[11].Value, $inv)
            if ($e -gt 0.05 -and $e -lt 500) { $corrections[$reglage] = 1 + [int]$corrections[$reglage]; if ($e -gt [double]$pire[$reglage]) { $pire[$reglage] = $e } }
            continue
        }
        if ($m.Groups[2].Value -ne "SAUT") { continue }
        $sauts += [pscustomobject]@{ Qui = $m.Groups[1].Value; Reglage = $m.Groups[3].Value; H = [double]::Parse($m.Groups[5].Value, $inv); M = [double]::Parse($m.Groups[6].Value, $inv)
            A = [double]::Parse($m.Groups[7].Value, $inv); D = [double]::Parse($m.Groups[8].Value, $inv) }
    }
    foreach ($g in ($sauts | Group-Object Qui, Reglage)) {
        # sur place : moins de 60 cm de deplacement et un seul saut (un double saut monte plus haut : ecarte par sa duree)
        $base = ($g.Group | Sort-Object A)[0].A
        $place = @($g.Group | Where-Object { $_.D -lt 60 -and $_.A -lt $base * 1.2 })
        $course = @($g.Group | Where-Object { $_.D -ge 150 -and $_.A -lt $base * 1.2 })
        $ligne = "   {0,-16} {1,-11} :" -f $g.Group[0].Qui, $g.Group[0].Reglage
        if ($place.Count) { $ligne += " {0} saut(s) sur place : hauteur {1:N0} cm, montee {2:N2} s, en l'air {3:N2} s (ecart {4:N2} s) ;" -f $place.Count, ($place | Measure-Object H -Average).Average, ($place | Measure-Object M -Average).Average, ($place | Measure-Object A -Average).Average, (($place | Measure-Object A -Maximum).Maximum - ($place | Measure-Object A -Minimum).Minimum) }
        if ($course.Count) { $ligne += " en courant : {0}" -f (($course | ForEach-Object { "{0:N0} cm" -f $_.D }) -join ", ") }
        $autres = $g.Group.Count - $place.Count - $course.Count
        if ($autres -gt 0) { $ligne += " ; {0} autre(s) (double saut, controle en l'air)" -f $autres }
        $ligne
    }
    if ($corrections.Count) { "   corrections du serveur (ecarts de 0,05 cm a 5 m), par reglage : " + (($corrections.GetEnumerator() | Sort-Object Name | ForEach-Object { "{0} : {1} (ecart le plus grand {2:N1} cm)" -f $_.Name, $_.Value, $pire[$_.Name] }) -join " ; ") }
    elseif ($f.Name -notmatch "seul") { "   corrections du serveur vues : 0" }
}
