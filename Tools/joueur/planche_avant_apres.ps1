# Session Joueur (TJ1) : planche AVANT / APRES de deux dossiers de captures du meme controle (memes numeros d'images).
# Chaque case montre l'image entiere et, en medaillon, le centre de l'ecran agrandi 4 fois (la ou la balle arrive).
#   .\Tools\joueur\planche_avant_apres.ps1 -Avant trait_avant -Apres regression -Images '3:mur','4:voiture' -Sortie Saved\Claude\TJ1\trait_planche.png
param([string]$Avant, [string]$Apres, [string[]]$Images, [string]$Sortie)
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$l = 800; $h = 450; $marge = 34
$planche = New-Object System.Drawing.Bitmap (2 * $l + 3 * 10), ($Images.Count * ($h + $marge) + 10)
$g = [System.Drawing.Graphics]::FromImage($planche)
$g.Clear([System.Drawing.Color]::FromArgb(24, 24, 24))
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$police = New-Object System.Drawing.Font "Segoe UI", 13, ([System.Drawing.FontStyle]::Bold)
$stylo = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255, 200, 40)), 2
$ligne = 0
foreach ($image in $Images) {
    $n, $titre = $image -split ':', 2
    $col = 0
    foreach ($cas in @(@($Avant, "AVANT"), @($Apres, "APRES"))) {
        $x = 10 + $col * ($l + 10); $y = 10 + $ligne * ($h + $marge)
        $f = "$r\Saved\Claude\TJ1\$($cas[0])\ecran_$n.png"
        $g.DrawString("$($cas[1]) : $titre", $police, [System.Drawing.Brushes]::White, $x, $y)
        if (Test-Path $f) {
            $src = [System.Drawing.Image]::FromFile($f)
            $g.DrawImage($src, $x, $y + 26, $l, $h - 26 + $marge - 34)
            # le medaillon : 120 x 80 pixels autour du centre, agrandis 4 fois, en bas a gauche de la case
            $zone = New-Object System.Drawing.Rectangle ([int]($src.Width / 2 - 60)), ([int]($src.Height / 2 - 40)), 120, 80
            $dest = New-Object System.Drawing.Rectangle ($x + 8), ($y + $h - 190), 270, 180
            $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
            $g.DrawImage($src, $dest, $zone, [System.Drawing.GraphicsUnit]::Pixel)
            $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $g.DrawRectangle($stylo, $dest)
            $src.Dispose()
        } else { $g.DrawString("image absente", $police, [System.Drawing.Brushes]::OrangeRed, $x + 20, $y + 60) }
        $col++
    }
    $ligne++
}
$g.Dispose()
$cible = if ([System.IO.Path]::IsPathRooted($Sortie)) { $Sortie } else { Join-Path $r $Sortie }
$planche.Save($cible, [System.Drawing.Imaging.ImageFormat]::Png)
$planche.Dispose()
"planche : $cible"
