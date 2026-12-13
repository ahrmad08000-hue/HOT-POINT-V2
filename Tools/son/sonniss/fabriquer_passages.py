"""Fabrique les PASSAGES (voitures, tram, camion, train, moto, cloches) : un extrait par evenement, du debut de la
montee a la fin de la queue, mono 48 kHz 16 bits, crete a -3 dBFS (verifiee par volumedetect).
Usage : python -I fabriquer_passages.py"""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

CRETE_CIBLE = 10 ** (-3.0 / 20.0)

# (NOM, cle, bibliotheque, mot, fenetre) ; fenetre = "auto" ou (debut, fin, fondu d'entree, fondu de sortie)
LOTS = [
    ("VILLE_CLOCHES_PROCHE", "B40", "Church Bells", "Near Distance", (1.611, 15.20, 0.002, 0.5)),
    ("VILLE_CLOCHES_PROCHE", "B40", "Church Bells", "Near Distance", (15.255, 23.265, 0.002, 0.5)),
    ("VILLE_CLOCHES_PROCHE", "B40", "Church Bells", "Near Distance", (23.255, 43.255, 0.005, 2.0)),
    ("VILLE_CLOCHES_LOINTAIN", "B40", "Church Bells", "Far Distance", (60.0, 80.0, 1.0, 3.0)),
    ("VILLE_CLOCHES_LOINTAIN", "B40", "Church Bells", "Far Distance", (0.2, 16.2, 0.5, 3.0)),
    ("VILLE_VOITURES_PASSAGE", "ponctuel de circulation (flot de voitures)", "Pass-By", "Multiple Cars", "auto"),
    ("VILLE_TRAM_PASSAGE", "ponctuel : tram", "Pass-By", "Tram", "auto"),
    ("VILLE_CAMION_PASSAGE", "ponctuel : camion", "Pass-By", "Freight Truck", "auto"),
    ("VILLE_TRAIN_PASSAGE", "ponctuel : train (hors liste)", "Pass-By", "Pass By Train", "auto"),
    ("VILLE_MOTO_PASSAGE", "B41 (variante de PONC_MOTO : grosse moto, pas un scooter)", "Motorcycles - Kawasaki", "Pass By Fast", "auto"),
    ("VILLE_MOTO_ARRIVEE", "B41 (moto qui arrive et coupe le moteur)", "Motorcycles - Honda", "Approach Fast", "auto"),
    ("VILLE_MOTO_DEPART", "B41 (moto qui demarre et s'en va)", "Motorcycles - Kawasaki", "Engine Start Leave", "auto"),
]


def fenetre_auto(x):
    pas = 0.05
    e = enveloppe(x, pas)
    d = np.array([db(v) for v in e])
    lisse = np.convolve(d, np.ones(5) / 5.0, mode="same")
    ipk = int(np.argmax(lisse))
    fond = float(np.percentile(d, 5))
    thr = max(fond + 3.0, lisse[ipk] - 35.0)
    i0 = ipk
    while i0 > 0 and lisse[i0 - 1] > thr:
        i0 -= 1
    i1 = ipk
    while i1 < len(lisse) - 1 and lisse[i1 + 1] > thr:
        i1 += 1
    debut = max(0.0, i0 * pas - 0.25)
    fin = min(len(x) / SR, (i1 + 1) * pas + 0.25)
    return debut, fin, fond, thr, float(lisse[ipk])


def nom_duree(d):
    return "%ds" % int(round(d)) if d >= 9.95 else "%.1fs" % d


lignes, compteurs = [], {}
for nom, cle, bibli, mot, fen in LOTS:
    ch = trouver(bibli, mot)
    x = decoder(ch, 1)
    total = len(x) / SR
    if fen == "auto":
        debut, fin, fond, thr, crete_env = fenetre_auto(x)
        # fondu d'entree court si le fichier d'origine commence deja dans le son
        niveau_debut = db(np.sqrt(np.mean(x[int(debut * SR): int((debut + 0.1) * SR)] ** 2)))
        fi = 0.02 if (debut < 0.01 and niveau_debut > thr) else 0.2
        niveau_fin = db(np.sqrt(np.mean(x[int((fin - 0.1) * SR): int(fin * SR)] ** 2)))
        fo = 0.4
        methode = "montee et queue trouvees a l'enveloppe (seuil %.0f dB ; fond %.0f dB)" % (thr, fond)
    else:
        debut, fin, fi, fo = fen
        niveau_debut = niveau_fin = None
        methode = "fenetre posee a la main sur les coups (enveloppe)"
    y = x[int(debut * SR): int(fin * SR)].copy()
    nfi, nfo = max(1, int(fi * SR)), max(1, int(fo * SR))
    y[:nfi] *= 0.5 - 0.5 * np.cos(np.pi * np.arange(nfi) / nfi)
    y[-nfo:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(nfo) / nfo)
    gain = CRETE_CIBLE / np.max(np.abs(y))
    y *= gain
    compteurs[nom] = compteurs.get(nom, 0) + 1
    fichier = "%s_%02d_%s.wav" % (nom, compteurs[nom], nom_duree(len(y) / SR))
    sortie = os.path.join(SONS, "passages", fichier)
    ecrire_wav(sortie, y)
    moy, cre = volumedetect(sortie)
    fin_db = db(np.sqrt(np.mean(x[int(max(0, fin - 0.6) * SR): int((fin - 0.4) * SR)] ** 2))) + db(gain) if fin > 0.7 else 0
    lignes.append(dict(dossier="passages", fichier=fichier, cle=cle, bibli=os.path.basename(os.path.dirname(ch)),
                       origine=os.path.basename(ch), debut=debut, fin=fin, duree=len(y) / SR, canaux="mono", niveau=moy,
                       crete=cre, gain_db=db(gain), methode=methode, fondu_entree=fi, fondu_sortie=fo, duree_origine=total))
    print("%-34s %7.2f-%7.2f / %.1f s  %.1f s  moy %.1f  crete %.1f  gain %+.1f dB  fondus %.2f/%.1f s | %s"
          % (fichier, debut, fin, total, len(y) / SR, moy, cre, db(gain), fi, fo, methode))
with open(os.path.join(TRAVAIL, "mesures", "passages.json"), "w", encoding="utf-8") as fo_:
    json.dump(lignes, fo_, ensure_ascii=False, indent=1)
print(len(lignes), "fichiers")
