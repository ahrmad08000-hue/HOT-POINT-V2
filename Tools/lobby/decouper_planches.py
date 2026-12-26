"""UI1 (26/12) : decoupe les planches d'objets du marche (3 x 3, fond transparent) en Data/Lobby/Objets/<OBJET>.png (640 px au plus) et
<OBJET>_p.png (200 px, pour les listes). Demande ffmpeg dans le PATH et numpy (python de Blender).

  python -I -B Tools/lobby/decouper_planches.py <dossier des planches PLANCHE_1.png et PLANCHE_2.png>
"""
import os
import subprocess
import sys
import numpy as np

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(R, "Data", "Lobby", "Objets")
PLANCHES = {
    "PLANCHE_1.png": ["LEGER", "LOURD", "GILET_SERVICE", "GILET_CIVIL_1", "GILET_CIVIL_2", "GILET_CIVIL_3", "PLAQUE_RENFORCEE", "PLAQUE_RECHANGE", "PANSEMENT"],
    "PLANCHE_2.png": ["AUTOINJECTEUR", "DOSE_RELEVAGE", "TROUSSE_SOINS", "PIED_DE_BICHE", "CROCHETS_1", "CROCHETS_2", "CROCHETS_3", "DISQUEUSE", "SAC"],
}
COTE = 2048


def ecrire(a, nom, taille):
    h, l = a.shape[:2]
    k = min(1.0, taille / max(h, l))
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{l}x{h}", "-i", "-", "-vf",
                    f"premultiply=inplace=1,scale={round(l * k)}:{round(h * k)}:flags=area,unpremultiply=inplace=1", "-frames:v", "1", os.path.join(SORTIE, nom)], input=a.tobytes(), check=True)


os.makedirs(SORTIE, exist_ok=True)
for planche, noms in PLANCHES.items():
    brut = subprocess.run(["ffmpeg", "-v", "error", "-i", os.path.join(sys.argv[1], planche), "-f", "rawvideo", "-pix_fmt", "rgba", "-"], capture_output=True, check=True).stdout
    im = np.frombuffer(brut, np.uint8).reshape(COTE, COTE, 4).copy()
    im[im[..., 3] < 10] = 0
    # les vraies separations : le creux d'opacite le plus proche de chaque tiers
    pas = COTE // 3
    plein = im[..., 3] > 40
    def coupes(somme):
        c = [0]
        for i in (1, 2):
            z = somme[i * pas - 90:i * pas + 90]
            creux = np.flatnonzero(z == z.min())
            c.append(i * pas - 90 + int(creux[len(creux) // 2]))
        return c + [COTE]
    lignes = coupes(plein.sum(1))
    for r in range(3):
        bande = plein[lignes[r]:lignes[r + 1]]
        cols = coupes(bande.sum(0))
        for c in range(3):
            m = bande[:, cols[c]:cols[c + 1]]
            y, x = np.flatnonzero(m.any(1)), np.flatnonzero(m.any(0))
            a = im[lignes[r] + y[0]:lignes[r] + y[-1] + 1, cols[c] + x[0]:cols[c] + x[-1] + 1]
            nom = noms[r * 3 + c]
            ecrire(a, nom + ".png", 640)
            ecrire(a, nom + "_p.png", 200)
            print(nom, a.shape[1], "x", a.shape[0])
