"""Fabrique les sons COURTS : un fichier par evenement.
Methode : evenements reperes par les silences (silencedetect de ffmpeg sur le fichier d'origine), debut cale 5 ms avant
l'attaque, fin en fondu de 30 ms, mono 48 kHz 16 bits, crete ramenee a -3 dBFS, crete verifiee par volumedetect.
Usage : python -I fabriquer_courts.py [filtre]"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

CRETE_CIBLE = 10 ** (-3.0 / 20.0)

# (dossier, FAMILLE_NOM, cle du jeu, bibliotheque, mot du fichier, seuil ou None, [fenetres])
# fenetre (a, b) : on prend les evenements de silencedetect qui touchent [a, b] (du debut du premier a la fin du dernier)
# fenetre ("direct", a, b) : coupe faite a la main sur des creux de niveau (dite dans le document)
LOTS = [
    ("courts", "CORPS_IMPACT", "B04 ; couche de B07", "Cinematic Fight", "4 x Punch", None,
     [(0.16, 0.46), (1.13, 1.55), (2.17, 2.53), (3.18, 3.62)]),
    ("courts", "CORPS_TAPE", "couche medium de B04 / B07", "Foley T-Shirt", "SinglePats04", None, [(0.07, 0.31)]),
    ("courts", "CORPS_TISSU", "couche de B01 / B07", "Foley T-Shirt", "ClothMovement24", None, [(0.0, 1.16), (1.40, 2.05)]),
    ("courts", "CORPS_TISSU", "couche de B01 / B07", "Foley T-Shirt", "ClothMovement29", None, [(0.0, 1.33)]),
    ("courts", "CORPS_CHOC_SOURD", "couche de B01 / B07", "Instrument Case", "CaseDown_Concrete12", None, [(0.0, 0.52)]),
    ("courts", "CORPS_CHOC_SOURD", "couche de B01 / B07", "Antique Books", "Falling Over", None, [(0.81, 1.12)]),
    ("courts", "EQUIP_MOUSQUETON", "couche de B01 / B07 (equipement) ; B24", "Climbing Gear", "Screwing Lock", None,
     [(0.445, 0.492), (1.863, 2.026), (2.133, 2.349), (2.462, 2.655), (2.726, 2.940)]),
    ("courts", "UI_EQUIPER_VELCRO", "B24", "InMotionAudio - Velcro", "VelcroRip29", None, [(0.10, 0.29)]),
    ("courts", "SAC_FERMOIR", "sac (B11 a defaut de zip) ; B24", "Instrument Case", "Case_Closed06", None, [(0.0, 0.277)]),
    ("courts", "SAC_POIGNEE", "sac saisi", "Instrument Case", "Handle_Movement15", None, [(0.0, 0.146), (0.615, 0.714)]),
    ("courts", "SAC_FOUILLE", "couche de B12 / B13 (main dans le sac)", "Antique Luggage", "Rumaging", None,
     [(0.175, 0.938), (3.999, 4.720), (5.080, 6.026), (6.377, 7.317), (7.826, 8.082)]),
    ("courts", "SAC_VERROU", "sac ou mallette verrouillee", "Antique Luggage", "Being Locked", None,
     [(2.006, 2.969), (0.799, 1.556), (7.663, 8.549), (0.308, 0.691), (6.616, 6.998)]),
    ("courts", "SAC_VALISE_OUVRE", "mallette ouverte", "Antique Luggage", "Opening and Closing", None, [(0.537, 2.859)]),
    ("courts", "SAC_VALISE_FERME", "mallette fermee", "Antique Luggage", "Opening and Closing", None, [(5.404, 6.969)]),
    ("courts", "SAC_TOILE", "sac de toile (B11 a defaut de zip)", "Fantasy Game 2", "Canvas Bag", None, [(0.0, 0.543)]),
    ("courts", "SERRURE_CROCHET", "serrure ; couche de B10", "Antique Small Metals", "Tinkering Antique Lock", None,
     [(3.285, 3.550), (0.168, 0.281), (1.291, 1.492), (2.321, 2.487)]),
    ("courts", "SERRURE_SEQUENCE", "serrure trifouillee (suite entiere)", "Antique Small Metals", "Tinkering Antique Lock", None,
     [(0.0, 3.71)]),
    ("courts", "VERROU_CLIC", "couche de B09 / B33 / B49", "HD Lock And Mechanism", "Click Deep Mechanism Latch", None, [(0.0, 0.141)]),
    ("courts", "BILLETS_COMPTEUSE", "compteuse de billets (hors liste)", "HD Lock And Mechanism", "Counting Machine", None, [(0.0, 0.27)]),
    ("courts", "BILLETS_LIASSE_PAPIER", "couche de B12", "Paper Foley", "A4 Printing", None, [(0.0, 1.169)]),
    ("courts", "BILLETS_LIASSE_PAPIER", "couche de B12", "Paper Foley", "Encyclopedia", None, [(0.0, 0.409)]),
    ("courts", "BILLETS_LIASSE_PAPIER", "couche de B12", "Paper Foley", "Newspaper", None,
     [("direct", 0.09, 1.47), ("direct", 1.55, 2.45)]),
    ("courts", "BILLETS_LIASSE_PAPIER", "couche de B12", "Casino Cards", "Pick Up Multiple", None, [(0.0, 0.38)]),
    ("courts", "METAL_CHOC", "couche de B02 / B18", "HD Game Materials", "Metal Old File", None, [(0.125, 0.47)]),
    ("courts", "UI_CRAN", "B23 (candidat)", "Vintage Radio", "Mode Select", None, [(0.0, 0.111), (0.541, 0.657), (0.854, 0.963)]),
    ("courts", "UI_DECLIC", "B22 / B33 (candidat)", "USA Hotel", "LightSwitch", None, [(0.0, 0.135)]),
    ("courts", "UI_DECLIC", "B22 (candidat)", "Board Game", "UIClick", None, [(0.0, 0.17)]),
    ("courts", "PORTE_METAL_OUVRE", "porte de service en metal (hors liste)", "USA Hotel", "StairWellDoor", None, [(0.07, 1.427)]),
    ("courts", "PORTE_METAL_FERME", "porte de service en metal (hors liste)", "USA Hotel", "StairWellDoor", None, [(4.225, 5.579)]),
    ("courts", "VOITURE_PORTIERE_OUVRE", "portiere (voiture volee) ; approche B39", "Mad Mustang", "Car Door Open and Close", None, [(0.0, 0.862)]),
    ("courts", "VOITURE_PORTIERE_FERME", "portiere (voiture volee) ; approche B39", "Mad Mustang", "Car Door Open and Close", None, [(1.848, 2.362)]),
    ("courts", "VOITURE_CLE", "cle de contact ; couche de B10", "Motorcycles - Kawasaki", "Keys In Out", None, [(0.0, 0.536), (1.203, 1.373)]),
    ("courts", "VILLE_KLAXONS", "B63", "Motorcycles - Kawasaki", "Horn Single", None, [(0.0, 0.178)]),
    ("courts", "VILLE_KLAXONS", "B63", "Motorcycles - Honda", "Horn Long", None, [(0.0, 1.142)]),
    ("courts", "COFFRE_MINUTERIE", "B50 ; autre choix pour B57", "Medical Thermometer", "Thermometer_Beep11", None, [(0.0, 0.24)]),
    ("courts", "COFFRE_MINUTERIE", "B50 ; autre choix pour B57", "Medical Thermometer", "ButtonPress_Beep03", None, [(0.723, 1.173)]),
    # remplacements incertains : dossier a part
    ("candidats", "MENOTTES_CLIQUET", "B08 (remplacement : chariot de machine a ecrire)", "Antique Typewriter", "Carriage Movement", None,
     [(0.252, 1.310), ("direct", 1.79, 2.50)]),
    ("candidats", "MENOTTES_CLIQUET", "B08 (remplacement : retour de cadran de telephone)", "Antique Telephone", "Rotary Dial", None,
     [(0.823, 2.255)]),
    ("candidats", "SWAT_GRENADE", "B54 (remplacement : feu d'artifice proche)", "Fireworks FX", "powerful explosions", -40.0,
     [(2.649, 3.669), (6.610, 7.520), (8.044, 8.948), (12.427, 13.568)]),
    ("candidats", "ARME_TIR_LOINTAIN", "B20 (remplacement : feu d'artifice lointain)", "Fireworks Ambience", "Distant Fireworks", -36.0,
     [("isoles", 4, 1.8)]),
    ("candidats", "VITRINE_BLINDEE", "B48 (remplacement : glace qui se fissure, son travaille)", "Designed Ice", "surface cracking", None,
     [(0.32, 2.56)]),
    ("candidats", "VERRE_ECLATS", "couche de B14 / B29 (eclats, son travaille)", "Elemental Mutation", "GLASMvmt", None, [(0.084, 2.449)]),
]


def nom_duree(d):
    if d >= 9.95:
        return "%ds" % int(round(d))
    return "%.1fs" % max(0.1, round(d, 1))


def fabriquer(filtre=""):
    lignes = []
    compteurs = {}
    cache = {}
    for dossier, nom, cle, bibli, mot, seuil_impose, fenetres in LOTS:
        ch = trouver(bibli, mot)
        if ch not in cache:
            x = decoder(ch, 1)   # reperage des evenements : meme signal qu'au profil (somme des canaux)
            xs = decoder(ch, 2)  # les deux canaux, pour controler qu'ils ne s'annulent pas
            env = enveloppe(x, 0.005)
            crete = db(np.max(np.abs(x)))
            fond = db(np.percentile(env, 10))
            cache[ch] = (x, crete, fond, {}, xs)
        x, crete_src, fond_src, evts_cache, xs = cache[ch]
        seuil = seuil_impose if seuil_impose is not None else max(fond_src + 12.0, crete_src - 45.0)
        if seuil not in evts_cache:
            evts_cache[seuil] = silencedetect(ch, seuil, 0.06)[0]
        evts = evts_cache[seuil]
        seuil_lin = 10 ** (seuil / 20.0)
        liste = []
        for fen in fenetres:
            if fen[0] == "direct":
                liste.append((fen[1], fen[2], "coupe a la main sur un creux de niveau"))
            elif fen[0] == "isoles":
                n, queue = fen[1], fen[2]
                cand = []
                for (d, f) in evts:
                    seg = x[int(d * SR): int(f * SR)]
                    if len(seg) < 100 or f - d < 0.15:
                        continue
                    pk = db(np.max(np.abs(seg)))
                    # rien d'autre de fort dans la queue
                    apres = x[int(f * SR): int((d + queue) * SR)]
                    autre = db(np.max(np.abs(apres))) if len(apres) else -200
                    avant = x[int(max(0, d - 0.5) * SR): int(d * SR)]
                    pre = db(np.max(np.abs(avant))) if len(avant) else -200
                    if autre < pk - 14 and pre < pk - 20:
                        cand.append((pk, d, d + queue))
                cand.sort(reverse=True)
                for pk, d, f in sorted(cand[:n], key=lambda c: c[1]):
                    liste.append((d, f, "evenement isole, queue de %.1f s gardee" % queue))
            else:
                a, b = fen
                touche = [(d, f) for (d, f) in evts if f > a - 0.02 and d < b + 0.02 and f - d > 0.0]
                if not touche:
                    raise SystemExit("aucun evenement pour %s %s" % (mot, fen))
                liste.append((min(t[0] for t in touche), max(t[1] for t in touche), "silencedetect a %.0f dB" % seuil))
        for (d, f, methode) in liste:
            i_d, i_f = int(max(0.0, d - 0.03) * SR), min(len(x), int(f * SR))
            seg = np.abs(x[i_d:i_f])
            pk = seg.max()
            thr = max(pk * 10 ** (-40.0 / 20.0), min(seuil_lin, pk * 0.5))
            k = int(np.argmax(seg >= thr))
            attaque = i_d + k
            debut = max(0, attaque - int(0.005 * SR))
            fin = min(len(x), i_f + int(0.02 * SR))
            y = x[debut:fin].copy()
            # si les deux canaux s'annulent en partie quand on les additionne, on garde le canal le plus fort
            st = xs[debut:fin]
            p_lr = np.mean(st[:, 0] ** 2 + st[:, 1] ** 2) / 2.0
            perte = 10 * np.log10(p_lr / (np.mean(st.mean(axis=1) ** 2) + 1e-30))
            if perte > 4.0:
                c = 0 if np.mean(st[:, 0] ** 2) >= np.mean(st[:, 1] ** 2) else 1
                y = st[:, c].copy()
                pk = np.max(np.abs(y))
                methode += " ; canal %s seul (addition des deux canaux : %.1f dB perdus)" % ("gauche" if c == 0 else "droit", perte)
            # fondu d'entree tres court avant l'attaque (ou 0,5 ms si le fichier d'origine commence sur le son)
            marge = attaque - debut
            if marge >= int(0.002 * SR):
                nfi = int(0.002 * SR)
            else:
                nfi = int(0.0005 * SR) if abs(y[0]) > 0.01 * pk else 0
            if nfi:
                y[:nfi] *= 0.5 - 0.5 * np.cos(np.pi * np.arange(nfi) / nfi)
            nfo = min(int(0.030 * SR), len(y) // 2)
            y[-nfo:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(nfo) / nfo)
            gain = CRETE_CIBLE / np.max(np.abs(y))
            y *= gain
            cle_nom = (dossier, nom)
            compteurs[cle_nom] = compteurs.get(cle_nom, 0) + 1
            duree = len(y) / SR
            fichier = "%s_%02d_%s.wav" % (nom, compteurs[cle_nom], nom_duree(duree))
            if filtre and filtre.lower() not in fichier.lower():
                continue
            sortie = os.path.join(SONS, dossier, fichier)
            ecrire_wav(sortie, y)
            moy, cre = volumedetect(sortie)
            lignes.append(dict(dossier=dossier, fichier=fichier, cle=cle, bibli=os.path.basename(os.path.dirname(ch)),
                               origine=os.path.basename(ch), debut=debut / SR, fin=fin / SR, duree=duree, canaux="mono",
                               niveau=moy, crete=cre, gain_db=db(gain), methode=methode,
                               marge_ms=1000.0 * marge / SR, bruit_db=fond_src + db(gain)))
            print("%-9s %-40s %6.3f-%6.3f  %.2f s  moy %.1f  crete %.1f  gain %+.1f dB  marge %.1f ms  fond %.0f dB | %s"
                  % (dossier, fichier, debut / SR, fin / SR, duree, moy, cre, db(gain), 1000.0 * marge / SR,
                     fond_src + db(gain), methode))
    return lignes


if __name__ == "__main__":
    import json
    lignes = fabriquer(sys.argv[1] if len(sys.argv) > 1 else "")
    if len(sys.argv) <= 1:
        with open(os.path.join(TRAVAIL, "mesures", "courts.json"), "w", encoding="utf-8") as fo:
            json.dump(lignes, fo, ensure_ascii=False, indent=1)
    print(len(lignes), "fichiers")
