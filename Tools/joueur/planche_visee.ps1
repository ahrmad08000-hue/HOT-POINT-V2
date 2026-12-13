# Session Joueur (TJ1) : planche de controle de la visee : le centre de chaque capture (ou toute la capture avec -Entier), agrandi,
# avec une croix fine au centre exact de l'ecran (la ou partent les balles).
#   .\Tools\joueur\planche_visee.ps1 -Dossier visee -Captures 2,4,5,7
param([string]$Dossier = "visee", [int[]]$Captures = @(2, 4, 5, 7), [int]$Zone = 150, [int]$Fois = 3, [switch]$Entier)
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$cote = $Zone * $Fois
$n = $Captures.Count
$colonnes = [Math]::Min($n, 2)
$lignes = [Math]::Ceiling($n / 2)
$planche = New-Object System.Drawing.Bitmap ($colonnes * $cote), ($lignes * $cote)
$g = [System.Drawing.Graphics]::FromImage($planche)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$stylo = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(200, 0, 255, 0)), 1
$i = 0
foreach ($c in $Captures) {
    $image = [System.Drawing.Image]::FromFile("$d\ecran_$c.png")
    $x = ($i % 2) * $cote
    $y = [Math]::Floor($i / 2) * $cote
    # -Entier : toute la capture, reduite dans sa case (sans croix)
    if ($Entier) {
        $h = [int]($cote * $image.Height / $image.Width)
        $source = New-Object System.Drawing.Rectangle 0, 0, $image.Width, $image.Height
        $cible = New-Object System.Drawing.Rectangle $x, $y, $cote, $h
        $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $g.DrawImage($image, $cible, $source, [System.Drawing.GraphicsUnit]::Pixel)
        $image.Dispose(); $i++; continue
    }
    $source = New-Object System.Drawing.Rectangle ([int](($image.Width - $Zone) / 2)), ([int](($image.Height - $Zone) / 2)), $Zone, $Zone
    $cible = New-Object System.Drawing.Rectangle $x, $y, $cote, $cote
    $g.DrawImage($image, $cible, $source, [System.Drawing.GraphicsUnit]::Pixel)
    $mx = $x + $cote / 2
    $my = $y + $cote / 2
    $g.DrawLine($stylo, $mx - 40, $my, $mx - 12, $my)
    $g.DrawLine($stylo, $mx + 12, $my, $mx + 40, $my)
    $g.DrawLine($stylo, $mx, $my - 40, $mx, $my - 12)
    $g.DrawLine($stylo, $mx, $my + 12, $mx, $my + 40)
    $image.Dispose()
    $i++
}
$sortie = "$d\planche_visee.png"
$planche.Save($sortie, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose()
$planche.Dispose()
"planche : $sortie ($n captures, zone de $Zone px agrandie $Fois fois)"
