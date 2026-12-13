"""Mesure finale de tous les fichiers produits et controle du format. Ecrit mesures/tableau.json, mesures/tableau.csv
et mesures/tableau1.txt (tableaux prets a coller dans le document).
Usage : python -I mesurer_tout.py"""
import sys, os, json, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, r"D:\Hot Point\HotPoint\Tools\son")
import numpy as np
from outils import *
import analyse_son  # outil du projet : parts grave / bas / medium / aigu (mesure a 11 kHz)

lignes = []
for nom in ("courts", "boucles", "passages"):
    with open(os.path.join(TRAVAIL, "mesures", nom + ".json"), encoding="utf-8") as f:
        for l in json.load(f):
            l["genre"] = nom
            lignes.append(l)

ECOUTE_VOIX = {
    "VILLE_COUR": "oui : enfants qui jouent d'apres le nom",
    "VILLE_NUIT": "oui : voix allemandes d'apres le nom",
    "VILLE_JOUR": "oui : voix espagnoles d'apres le nom",
    "VILLE_CIRCULATION": "oui : brouhaha et bip lointain d'apres le nom",
    "VILLE_TERRASSE": "oui : bar, voix probables",
    "VILLE_GALERIE": "oui : galerie marchande, voix probables",
    "PORT_ATELIER": "oui : voix et alarme d'apres le nom",
    "CORPS_ESSOUFFLE": "oui : souffle d'homme, verifier qu'aucun son de voix ne passe",
    "VILLE_VOITURES_PASSAGE": "non",
}

problemes = []
for l in lignes:
    ch = os.path.join(SONS, l["dossier"], l["fichier"])
    r = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "a:0", "-show_entries",
                        "stream=codec_name,sample_rate,channels,bits_per_sample,duration", "-of", "json", ch],
                       capture_output=True, text=True)
    s = json.loads(r.stdout)["streams"][0]
    l["format"] = "%s Hz, %s bits, %s canal(aux), %s" % (s["sample_rate"], s["bits_per_sample"], s["channels"], s["codec_name"])
    attendu = 2 if l["canaux"] == "stereo" else 1
    if s["sample_rate"] != "48000" or s["codec_name"] != "pcm_s16le" or int(s["channels"]) != attendu:
        problemes.append("format : " + l["fichier"])
    l["duree"] = float(s["duration"])
    moy, cre = volumedetect(ch)
    l["niveau"], l["crete"] = moy, cre
    m = analyse_son.mesurer(ch)
    l["grave"], l["bas"], l["medium"], l["aigu"] = m["grave"], m["bas"], m["medium"], m["aigu"]
    x = decoder(ch, 1)
    p = parts_spectre(x)
    l["tres_aigu_48k"] = p[4]
    if l["genre"] == "boucles":
        I, lra, tp = ebur128(ch)
        l["lufs"], l["crete_vraie"] = I, tp
        n = int(0.5 * SR)
        l["couture_db"] = db(np.sqrt(np.mean(x[-n:] ** 2))) - db(np.sqrt(np.mean(x[:n] ** 2)))
        l["saut_echantillon"] = float(abs(x[0] - x[-1]))
        if tp > -1.0 + 0.05:
            problemes.append("crete vraie : " + l["fichier"])
        if abs(l["couture_db"]) >= 1.5 and "ESSOUFFLE" not in l["fichier"]:
            problemes.append("couture : " + l["fichier"])
    else:
        if abs(cre - (-3.0)) > 0.15:
            problemes.append("crete : %s (%.1f)" % (l["fichier"], cre))
    base = l["fichier"].rsplit("_", 3 if l["genre"] == "boucles" else 2)[0]
    if l["dossier"] == "candidats":
        l["ecouter"] = "oui : remplacement a juger"
    else:
        l["ecouter"] = ECOUTE_VOIX.get(base, "non")
    print("%-42s %-22s moy %6.1f crete %5.1f | g %3.0f b %3.0f m %3.0f a %3.0f | %s" % (
        l["fichier"], l["format"][:22], moy, cre, l["grave"], l["bas"], l["medium"], l["aigu"],
        ("LUFS %.1f TP %.1f couture %+.2f saut %.4f" % (l["lufs"], l["crete_vraie"], l["couture_db"], l["saut_echantillon"]))
        if l["genre"] == "boucles" else ""))

with open(os.path.join(TRAVAIL, "mesures", "tableau.json"), "w", encoding="utf-8") as f:
    json.dump(lignes, f, ensure_ascii=False, indent=1)
cols = ["dossier", "fichier", "cle", "bibli", "origine", "debut", "duree", "canaux", "format", "niveau", "crete", "lufs",
        "crete_vraie", "couture_db", "grave", "bas", "medium", "aigu", "tres_aigu_48k", "gain_db", "methode", "fondu", "ecouter"]
with open(os.path.join(TRAVAIL, "mesures", "tableau.csv"), "w", encoding="utf-8-sig", newline="") as f:
    f.write(";".join(cols) + "\n")
    for l in lignes:
        f.write(";".join(("%.2f" % l[c] if isinstance(l.get(c), float) else str(l.get(c, ""))).replace(";", ",") for c in cols) + "\n")
print()
print("PROBLEMES :", problemes if problemes else "aucun")
print(len(lignes), "fichiers mesures")
