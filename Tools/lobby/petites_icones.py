"""UI1 (26/12) : la petite taille (<objet>_p.png, 200 px) des photos d'armes et de voitures faites par le jeu (HotPoint.Presentoir.Photo).
  python -I -B Tools/lobby/petites_icones.py"""
import glob
import os
import subprocess

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
n = 0
for f in glob.glob(os.path.join(R, "Data", "Lobby", "Objets", "*.png")):
    p = f[:-4] + "_p.png"
    if f.endswith("_p.png") or (os.path.exists(p) and os.path.getmtime(p) >= os.path.getmtime(f)):
        continue
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", f, "-vf", "premultiply=inplace=1,scale=200:200:force_original_aspect_ratio=decrease:flags=area,unpremultiply=inplace=1", "-frames:v", "1", p], check=True)
    n += 1
print(n, "petites icones")
