"""Inventaire de la banque Sonniss (lecture seule) : duree, canaux, frequence, bits de chaque .wav.
Usage : python -I inventaire.py <dossier_banque> <sortie.csv>
N'ouvre que les .wav. Un seul ffprobe a la fois."""
import os
import subprocess
import sys
import json

banque, sortie = sys.argv[1], sys.argv[2]
lignes = []
for racine, _, fichiers in os.walk(banque):
    for f in sorted(fichiers):
        if not f.lower().endswith(".wav"):
            continue
        chemin = os.path.join(racine, f)
        r = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "a:0", "-show_entries",
                            "stream=codec_name,sample_rate,channels,channel_layout,bits_per_sample,duration",
                            "-of", "json", chemin], capture_output=True, text=True, encoding="utf-8", errors="replace")
        try:
            s = json.loads(r.stdout)["streams"][0]
        except Exception:
            s = {}
        lignes.append((os.path.basename(racine), f, s.get("duration", "?"), s.get("channels", "?"),
                       s.get("channel_layout", ""), s.get("sample_rate", "?"), s.get("codec_name", "?")))
lignes.sort()
with open(sortie, "w", encoding="utf-8-sig", newline="") as fo:
    fo.write("bibliotheque;fichier;duree_s;canaux;disposition;frequence;codec\n")
    for l in lignes:
        d = l[2]
        try:
            d = "%.2f" % float(d)
        except Exception:
            pass
        fo.write("%s;%s;%s;%s;%s;%s;%s\n" % (l[0], l[1], d, l[3], l[4], l[5], l[6]))
print(len(lignes), "fichiers")
