# Session Joueur (TJ1, banc d'essai du saut) : planche AGRANDIE d'un morceau d'une sequence filmee par controle_corps_images.py
# (toutes les images entre deux instants, sans en sauter), pour juger la reception d'un saut.
#   .\Tools\joueur\planche_zoom.ps1 -Dossier corps_cadence -Serie "saut sur place, cible" -De 0.5 -A 0.97 -Sortie cible_apres
# Sortie : Saved\Claude\TJ1\<Dossier>\zoom\<Sortie>.png
param([string]$Dossier = "corps_cadence", [string]$Serie = "saut sur place, cible", [double]$De = 0.5, [double]$A = 1.0, [string]$Sortie = "zoom",
      [string]$Journal = "journal_seul.log", [int]$Large = 250, [int]$Haut = 330, [int]$Bas = 30, [int]$Colonnes = 8, [string]$Vers = "")
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$ou = if ($Vers) { "$r\Saved\Claude\TJ1\$Vers" } else { "$d\zoom" }
New-Item -ItemType Directory -Force $ou | Out-Null
$inv = [System.Globalization.CultureInfo]::InvariantCulture
$motif = "TJ1 IMAGES : image (\d+) \| " + [regex]::Escape($Serie) + " \| ([0-9.]+) s \| hauteur (-?[0-9.]+) cm \| vitesse verticale (-?[0-9.]+)"
$sel = @(Select-String -Path "$d\$Journal" -Pattern $motif | Where-Object { $t = [double]::Parse($_.Matches[0].Groups[2].Value, $inv); $t -ge $De -and $t -le $A })
if (-not $sel.Count) { "aucune image pour « $Serie » entre $De et $A s dans $d\$Journal"; exit 1 }
$cw = 250; $ch = [int]($cw * $Haut / $Large); $bande = 24
$rangs = [Math]::Ceiling($sel.Count / $Colonnes)
$b = New-Object System.Drawing.Bitmap ($Colonnes * ($cw + 4)), ($rangs * ($ch + $bande + 4))
$g = [System.Drawing.Graphics]::FromImage($b)
$g.Clear([System.Drawing.Color]::FromArgb(24, 24, 24))
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$police = New-Object System.Drawing.Font "Segoe UI", 11, ([System.Drawing.FontStyle]::Bold)
$i = 0
foreach ($x in $sel) {
    $m = $x.Matches[0]
    $f = "$d\ecran_$($m.Groups[1].Value).png"
    $px = ($i % $Colonnes) * ($cw + 4); $py = [Math]::Floor($i / $Colonnes) * ($ch + $bande + 4)
    if (Test-Path $f) {
        $img = [System.Drawing.Image]::FromFile($f)
        $src = New-Object System.Drawing.Rectangle ([int](($img.Width - $Large) / 2)), ([int](($img.Height - $Haut) / 2) + $Bas), $Large, $Haut
        $g.DrawImage($img, (New-Object System.Drawing.Rectangle $px, $py, $cw, $ch), $src, [System.Drawing.GraphicsUnit]::Pixel)
        $img.Dispose()
    }
    $g.DrawString(("{0} s  {1} cm  {2}" -f $m.Groups[2].Value, $m.Groups[3].Value, $m.Groups[4].Value), $police, [System.Drawing.Brushes]::White, $px + 2, $py + $ch + 2)
    $i++
}
$b.Save("$ou\$Sortie.png", [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $b.Dispose()
"$Serie : $($sel.Count) images -> $ou\$Sortie.png"
