"""Range les photos d'un dossier sur une planche (27/12) : py -3.14 -I -B Tools/joueur/planche.py <dossier> <sortie.jpg> [colonnes] [motif]"""
import fnmatch
import os
import sys

from PIL import Image, ImageDraw

dossier, sortie = sys.argv[1], sys.argv[2]
colonnes = int(sys.argv[3]) if len(sys.argv) > 3 else 3
motif = sys.argv[4] if len(sys.argv) > 4 else "*"
noms = sorted(n for n in os.listdir(dossier) if n.endswith(".png") and fnmatch.fnmatch(n, motif + ".png"))
L, H = 1920 // colonnes, 1080 // colonnes
planche = Image.new("RGB", (L * colonnes, H * -(-len(noms) // colonnes)))
for i, n in enumerate(noms):
    image = Image.open(os.path.join(dossier, n)).convert("RGB").resize((L, H))
    ImageDraw.Draw(image).text((8, 8), n[:-4], fill=(255, 255, 0))
    planche.paste(image, (i % colonnes * L, i // colonnes * H))
planche.save(sortie, quality=88)
print(len(noms), planche.size)
