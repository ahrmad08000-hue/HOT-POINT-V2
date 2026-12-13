# Session Joueur (TJ1) : met en planche (3 x 3) les captures d'un geste photographie par controle_armes.py.
#   .\Tools\joueur\planche_armes.ps1 -Dossier armes -De 2 -Sortie planche_geste1.png
param([string]$Dossier = "armes", [int]$De = 2, [string]$Sortie = "planche.png", [int]$Colonnes = 3, [int]$Lignes = 3)
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$l = 300; $h = 330
$b = New-Object System.Drawing.Bitmap ($l * $Colonnes), ($h * $Lignes)
$g = [System.Drawing.Graphics]::FromImage($b)
$g.InterpolationMode = 'HighQualityBicubic'
for ($i = 0; $i -lt $Colonnes * $Lignes; $i++) {
    $f = "$d\ecran_$($De + $i).png"
    if (-not (Test-Path $f)) { continue }
    $im = [System.Drawing.Image]::FromFile($f)
    $ch = [int]($im.Height * 0.9); $cl = [int]($ch * $l / $h); $x0 = [int](($im.Width - $cl) / 2); $y0 = [int]($im.Height * 0.05)
    $xd = [int](($i % $Colonnes) * $l); $yd = [int]([math]::Floor($i / $Colonnes) * $h)
    $cible = New-Object System.Drawing.Rectangle $xd, $yd, $l, $h
    $source = New-Object System.Drawing.Rectangle $x0, $y0, $cl, $ch
    $g.DrawImage($im, $cible, $source, [System.Drawing.GraphicsUnit]::Pixel)
    $im.Dispose()
}
$b.Save("$d\$Sortie"); $g.Dispose(); $b.Dispose(); "$d\$Sortie"
