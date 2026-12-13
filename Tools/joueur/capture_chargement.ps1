# 07.24 (07/12, session Developpement) : CAPTURES de l'ecran PENDANT le chargement (logos, titre « CHARGEMENT ») du vrai lanceur.
#   .\Tools\joueur\capture_chargement.ps1 [-Dossier chargement] [-Instants 3,6,9,12,16,22,30,40]
# Lance la ligne de Tools\Jouer.bat (avec -Titre) dans une vraie fenetre 1600 x 900 : le script Python d'un controle ne tourne pas
# avant la fin du chargement, donc l'ecran de chargement ne se photographie que depuis le bureau. Photo de la fenetre du jeu aux
# instants donnes (secondes depuis le lancement), puis ferme CE jeu (le sien, par son numero de processus) et ecrit le journal.
param([string]$Dossier = "chargement", [int[]]$Instants = @(3, 6, 9, 12, 16, 22, 30, 40))
$r = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$d = "$r\Saved\Claude\TJ1\$Dossier"
New-Item -ItemType Directory -Force $d | Out-Null
Get-ChildItem $d -File | Remove-Item -Force
$ligne = Get-Content "$r\Tools\Jouer.bat" | Where-Object { $_ -match '^start ""' } | Select-Object -First 1
$m = [regex]::Match($ligne, '^start "" "([^"]+)" (.*)$')
$arguments = $m.Groups[2].Value.Replace('%~dp0..\', "$r\").Replace('%FENETRE%', '-windowed -ResX=1600 -ResY=900 -WinX=0 -WinY=0')
$arguments += " -abslog=`"$d\journal.log`""
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Fenetre {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
}
"@
$debut = Get-Date
$p = Start-Process -FilePath $m.Groups[1].Value -ArgumentList $arguments -PassThru
"lance (processus $($p.Id)) a $($debut.ToString('HH:mm:ss'))"
$n = 0
foreach ($t in $Instants) {
    while (((Get-Date) - $debut).TotalSeconds -lt $t) { Start-Sleep -Milliseconds 200 }
    $p.Refresh()
    $h = $p.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { "$t s : pas encore de fenetre"; continue }
    [Fenetre]::SetForegroundWindow($h) | Out-Null
    Start-Sleep -Milliseconds 150
    $rc = New-Object Fenetre+RECT
    [Fenetre]::GetWindowRect($h, [ref]$rc) | Out-Null
    $l = $rc.R - $rc.L; $hh = $rc.B - $rc.T
    if ($l -le 0 -or $hh -le 0) { "$t s : fenetre sans taille"; continue }
    $bmp = New-Object System.Drawing.Bitmap $l, $hh
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($rc.L, $rc.T, 0, 0, $bmp.Size)
    $n++
    $bmp.Save("$d\chargement_$($n)_$($t)s.png", [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
    "$t s : capture $n"
}
Stop-Process -Id $p.Id -Force
"ferme (processus $($p.Id)) ; journal : $d\journal.log"
