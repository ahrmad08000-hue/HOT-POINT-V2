"""Planches de comparaison des façades stylisées (fiche TASKS/TF1-facades-stylisees.md), à partir des photos prises en jeu par
lancer.py photos :

  py -3.14 -I -B Tools/facades/planche.py

Écrit dans Saved/Claude/TF1/ : jeu_AB_temoin.png et jeu_AB_commerce.png (variante A « telle quelle » à gauche, variante B « plus
réaliste » à droite, même vue, même lumière). Demande Pillow (présent dans Python 3.14 sur ce PC).
"""
import os

from PIL import Image, ImageDraw, ImageFont

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TF1")
# (vue, bande gardée de chaque photo : x0, x1 sur 1920)
PLANCHES = {"temoin": ("2_temoin", 520, 1480), "commerce": ("3_commerce", 250, 1210)}


def police(taille):
    for nom in ("segoeuib.ttf", "arialbd.ttf"):
        try:
            return ImageFont.truetype(nom, taille)
        except OSError:
            continue
    return ImageFont.load_default()


def planche(nom, vue, x0, x1):
    a = Image.open(os.path.join(SORTIE, f"jeu_{vue}.png")).convert("RGB")
    b = Image.open(os.path.join(SORTIE, f"jeu_B_{vue}.png")).convert("RGB")
    l, h = x1 - x0, a.height
    image = Image.new("RGB", (2 * l + 8, h), "white")
    image.paste(a.crop((x0, 0, x1, h)), (0, 0))
    image.paste(b.crop((x0, 0, x1, h)), (l + 8, 0))
    d = ImageDraw.Draw(image)
    f = police(40)
    for x, texte in ((24, "A  telle quelle"), (l + 32, "B  plus réaliste")):
        boite = d.textbbox((x, 20), texte, font=f)
        d.rectangle((boite[0] - 12, boite[1] - 8, boite[2] + 12, boite[3] + 8), fill=(20, 24, 32))
        d.text((x, 20), texte, font=f, fill="white")
    chemin = os.path.join(SORTIE, f"jeu_AB_{nom}.png")
    image.save(chemin)
    return chemin


if __name__ == "__main__":
    for nom, (vue, x0, x1) in PLANCHES.items():
        print(planche(nom, vue, x0, x1))
