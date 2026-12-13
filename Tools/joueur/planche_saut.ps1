# Session Joueur (TJ1, banc d'essai du saut) : une PLANCHE par sequence filmee par controle_corps_images.py.
# Chaque case : le milieu de l'image (le joueur, de profil), avec le temps de jeu depuis l'appui et la hauteur des pieds.
#   .\Tools\joueur\planche_saut.ps1 -Dossier corps_images [-Pas 2] [-Colonnes 8]
# Sortie : Saved\Claude\TJ1\<Dossier>\planche_<n>_<sequence>.png
param([string]$Dossier = "corps_images", [int]$Pas = 2, [int]$Colonnes = 8, [int]$Large = 300, [int]$Haut = 440, [string]$Journal = "journal_seul.log")
Add-Type -AssemblyName System.Drawing
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
$lignes = Select-String -Path "$d\$Journal" -Pattern "TJ1 IMAGES : image (\d+) \| ([^|]+?) \| ([0-9.]+) s \| hauteur (-?[0-9.]+) cm \| vitesse verticale (-?[0-9.]+)"
$series = $lignes | Group-Object { $_.Matches[0].Groups[2].Value }
$caseL = 220; $caseH = [int]($caseL * $Haut / $Large); $bande = 26
$police = New-Object System.Drawing.Font "Segoe UI", 11, ([System.Drawing.FontStyle]::Bold)
$n = 0
foreach ($s in $series) {
    $n++
    $images = @($s.Group | Where-Object { (([int]$_.Matches[0].Groups[1].Value - [int]$s.Group[0].Matches[0].Groups[1].Value) % $Pas) -eq 0 })
    $rangs = [Math]::Ceiling($images.Count / $Colonnes)
    $planche = New-Object System.Drawing.Bitmap ($Colonnes * ($caseL + 4) + 4), ($rangs * ($caseH + $bande + 4) + 34)
    $g = [System.Drawing.Graphics]::FromImage($planche)
    $g.Clear([System.Drawing.Color]::FromArgb(24, 24, 24))
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.DrawString($s.Name, $police, [System.Drawing.Brushes]::Gold, 6, 6)
    $i = 0
    foreach ($l in $images) {
        $m = $l.Matches[0]
        $f = "$d\ecran_$($m.Groups[1].Value).png"
        $x = 4 + ($i % $Colonnes) * ($caseL + 4); $y = 34 + [Math]::Floor($i / $Colonnes) * ($caseH + $bande + 4)
        if (Test-Path $f) {
            $img = [System.Drawing.Image]::FromFile($f)
            $src = New-Object System.Drawing.Rectangle ([int](($img.Width - $Large) / 2)), ([int](($img.Height - $Haut) / 2)), $Large, $Haut
            $g.DrawImage($img, (New-Object System.Drawing.Rectangle $x, $y, $caseL, $caseH), $src, [System.Drawing.GraphicsUnit]::Pixel)
            $img.Dispose()
        }
        $g.DrawString(("{0} s  {1} cm" -f $m.Groups[3].Value, $m.Groups[4].Value), $police, [System.Drawing.Brushes]::White, $x + 2, $y + $caseH + 2)
        $i++
    }
    $nom = ($s.Name -replace '[^A-Za-z0-9]+', '_').Trim('_')
    $sortie = "$d\planche_${n}_$nom.png"
    $planche.Save($sortie, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $planche.Dispose()
    "{0} : {1} images sur {2} -> {3}" -f $s.Name, $images.Count, $s.Group.Count, $sortie
}
