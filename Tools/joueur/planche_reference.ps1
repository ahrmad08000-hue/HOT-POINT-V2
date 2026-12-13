# Session Joueur (TJ1) : planche « nous a cote des vrais jeux de tir », sans bandes noires. Chaque case = une capture entiere du
# controle (Saved/Claude/TJ1/<dossier>/ecran_N.png), son titre, et en jaune le REPERE releve sur de vrais jeux (proportions notees
# en regardant des captures de Call of Duty Warzone / Modern Warfare, Battlefield et Fortnite a la 1re personne ; les images de ces
# jeux ne sont pas recopiees ici) :
#   visee   : croix au centre exact de l'ecran ; cadre du boitier du viseur (centre, 25 a 35 % de la hauteur) ; l'arme est vue de derriere
#   pistolet: croix au centre ; cadre de l'arriere de l'arme (10 a 15 % de la largeur) ; les mains occupent le bas (35 a 45 % de la hauteur)
#   hanche  : cadre du quart bas-droit ou se tient l'arme (50 a 88 % de la largeur, 52 a 100 % de la hauteur)
#   .\Tools\joueur\planche_reference.ps1 -Dossier mire -Cases "6:visee:Fusil, visee", "12:pistolet:Pistolet, visee"
param([string]$Dossier = "mire", [string[]]$Cases = @(), [string]$Sortie = "planche_reference.png", [int]$Large = 800)
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$haut = [int]($Large * 9 / 16)
$bande = 30
$colonnes = 2
$lignes = [Math]::Ceiling($Cases.Count / $colonnes)
$planche = New-Object System.Drawing.Bitmap ($colonnes * $Large), ($lignes * ($haut + $bande))
$g = [System.Drawing.Graphics]::FromImage($planche)
$g.Clear([System.Drawing.Color]::FromArgb(24, 24, 28))
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$jaune = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(230, 255, 214, 0)), 2
$jaune.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
$fin = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(230, 0, 255, 120)), 1
$police = New-Object System.Drawing.Font "Segoe UI", 11, ([System.Drawing.FontStyle]::Bold)
$petite = New-Object System.Drawing.Font "Segoe UI", 9
$blanc = [System.Drawing.Brushes]::White
$clair = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 255, 214, 0))
$i = 0
foreach ($c in $Cases) {
    $n, $genre, $titre = $c.Split(":", 3)
    $image = [System.Drawing.Image]::FromFile("$d\ecran_$n.png")
    $x = ($i % $colonnes) * $Large
    $y = [Math]::Floor($i / $colonnes) * ($haut + $bande)
    $g.DrawImage($image, (New-Object System.Drawing.Rectangle $x, $y, $Large, $haut), (New-Object System.Drawing.Rectangle 0, 0, $image.Width, $image.Height), [System.Drawing.GraphicsUnit]::Pixel)
    $image.Dispose()
    $cx = $x + $Large / 2; $cy = $y + $haut / 2
    $repere = ""
    if ($genre -eq "visee" -or $genre -eq "pistolet") {
        $g.DrawLine($fin, $cx - 14, $cy, $cx + 14, $cy); $g.DrawLine($fin, $cx, $cy - 14, $cx, $cy + 14)
    }
    if ($genre -eq "visee") {
        $h = $haut * 0.35; $l = $Large * 0.22
        $g.DrawRectangle($jaune, [single]($cx - $l / 2), [single]($cy - $h * 0.45), [single]$l, [single]$h)
        $repere = "repere : arme vue de derriere, boitier du viseur centre, 25 a 35 % de la hauteur"
    }
    if ($genre -eq "pistolet") {
        $l = $Large * 0.15
        $g.DrawRectangle($jaune, [single]($cx - $l / 2), [single]($cy - $haut * 0.03), [single]$l, [single]($haut * 0.2))
        $g.DrawLine($jaune, [single]$x, [single]($y + $haut * 0.6), [single]($x + $Large), [single]($y + $haut * 0.6))
        $repere = "repere : arriere de l'arme centre (10 a 15 % de la largeur), mains sous le trait"
    }
    if ($genre -eq "hanche") {
        $g.DrawRectangle($jaune, [single]($x + $Large * 0.5), [single]($y + $haut * 0.52), [single]($Large * 0.38), [single]($haut * 0.48 - 2))
        $repere = "repere : arme dans le quart bas-droit, canon vers l'avant, a peine tourne vers l'interieur"
    }
    $g.DrawString($titre, $police, $blanc, [single]($x + 8), [single]($y + $haut + 5))
    $taille = $g.MeasureString($titre, $police)
    $g.DrawString($repere, $petite, $clair, [single]($x + 16 + $taille.Width), [single]($y + $haut + 8))
    $i++
}
$g.Dispose()
$planche.Save("$d\$Sortie", [System.Drawing.Imaging.ImageFormat]::Png)
$planche.Dispose()
"planche : $d\$Sortie ($($Cases.Count) cases, sans bandes)"
