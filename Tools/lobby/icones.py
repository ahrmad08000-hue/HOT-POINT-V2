"""Icônes du lobby (TL3, 19/12) : les icônes du projet, sorties par exporter_icones.py (Saved/Claude/TL3/icones), détourées et éclaircies
en Data/Lobby/Icones/<nom>.png, plus une petite taille <nom>_p.png. La couche de transparence de T_Icon_* est à l'envers (plein = fond).

  python -I -B Tools/lobby/icones.py
"""
import os
import subprocess

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
E = os.path.join(R, "Saved", "Claude", "TL3", "icones")
S = os.path.join(R, "Data", "Lobby", "Icones")
for f in sorted(os.listdir(E)):
    if not f.startswith("T_Icon") or not f.endswith(".png"):
        continue
    nom = f[:-4].replace("T_IconEquipmentWeaponWheel_", "").replace("_01", "").replace("T_Icon_", "")
    inverse = f.startswith("T_Icon_")
    flou = ",boxblur=14:3" if nom == "Ammobox" else ""  # aucune inscription lisible sur la boîte
    for suite, largeur in (("", 384), ("_p", 128)):
        # dessin clair, ombres gardées : le gris de l'image relevé entre 150 et 255
        filtre = (f"[0:v]format=rgba,split[a][b];[a]alphaextract{',negate' if inverse else ''}[al];"
                  f"[b]format=rgb24,format=gray{flou},lutyuv=y='150+105*pow(val/255\\,0.45)',format=rgb24[c];"
                  f"[c][al]alphamerge,scale={largeur}:-2:flags=area[o]")
        sortie = os.path.join(S, nom + suite + ".png")
        r = subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", os.path.join(E, f), "-filter_complex", filtre, "-map", "[o]", "-frames:v", "1", sortie])
        print("ok" if r.returncode == 0 else "ECHEC", nom + suite)
