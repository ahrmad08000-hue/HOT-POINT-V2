"""Photos du garage du lobby (TL3, 19/12) : recadre les vues de nos voitures produites (essai HotPoint.TC1.PlancheJeu, mode angles,
Tools/voitures_3d/photos_toutes.ps1) en Data/Lobby/Voitures/<id>.jpg, 1120 x 700 (et <id>_p.jpg, 280), bords assombris pour se fondre dans l'écran noir et or.

  python -I -B Tools/lobby/photos_voitures.py
"""
import csv
import os
import subprocess

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TC1 = os.path.join(R, "Saved", "Claude", "TC1")
noms = {r["id"]: r["nom"] for r in csv.DictReader(open(os.path.join(R, "Data", "VoituresJouables.csv"), encoding="utf-8-sig"))}
ids = [l.split(",")[0][8:] for l in open(os.path.join(R, "Data", "Boutique.csv"), encoding="utf-8-sig") if l.startswith("VOITURE_")]
for i in ids:
    vues = [os.path.join(TC1, "fideles", noms[i], "photos", "angle_315_10m.png")]
    if i == "car_039":
        vues.append(os.path.join(TC1, "verdict_fidele", "simplifie", "angle_315_10m.png"))
        vues.append(os.path.join(TC1, "verdict_fidele", "apres", "angle_315_10m.png"))
    vue = next((v for v in vues if os.path.exists(v)), None)
    if not vue:
        print("ABSENTE", i, noms[i])
        continue
    filtre = "crop=1024:640:1180:425,scale=1120:700:flags=lanczos,eq=contrast=1.08:brightness=0.02:saturation=1.08,vignette=angle=0.85"
    for suite, reste in (("", ""), ("_p", ",scale=280:-2:flags=area")):  # _p : la petite taille des listes
        sortie = os.path.join(R, "Data", "Lobby", "Voitures", i + suite + ".jpg")
        r = subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", vue, "-vf", filtre + reste, "-frames:v", "1", "-q:v", "3", sortie])
        print("ok" if r.returncode == 0 else "ECHEC", i + suite, noms[i])
