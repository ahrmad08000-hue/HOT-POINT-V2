"""Fabrique les BOUCLES (ambiances, moteur, souffle, bourdons).
Methode : passage le plus stable (niveau par tranche de 1 s le plus regulier, sans evenement isole fort), boucle sans
couture par fondu enchaine de la fin vers le debut (la queue est posee sous la tete : DIRECTION-SONORE 4c point 3),
48 kHz 16 bits, volume ramene a -23 LUFS (filtre ebur128 de ffmpeg), crete vraie sous -1 dBTP, controle de la couture
(ecart de niveau entre la derniere et la premiere demi-seconde < 1,5 dB).
Usage : python -I fabriquer_boucles.py [filtre]"""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

CIBLE_LUFS = -23.0
CRETE_VRAIE_MAX = -1.0
ECART_MAX = 1.5

# (dossier, NOM, cle, bibliotheque, mot, canaux, options)
LOTS = [
    ("boucles", "VILLE_PLUIE", "pluie en ville (temps de pluie ; va avec B45)", "City Rain", "RAINConc", 2, {}),
    ("boucles", "INTERIEUR_PLUIE_VITRE", "pluie entendue de l'interieur (hors liste)", "Interior Wind Rain", "Heavy Rain on Window", 2, {}),
    ("boucles", "VILLE_COUR", "lit de ville calme, jour", "Urban Life Exteriors", "City Courtyard", 2, {}),
    ("boucles", "VILLE_NUIT", "lit de ville, nuit", "Urban Life Exteriors", "City Nightlife", 2, {}),
    ("boucles", "VILLE_JOUR", "lit de ville, jour", "Sonik Sound Library - Urban Life", "Valdemoro", 2, {}),
    ("boucles", "VILLE_CIRCULATION", "lit de circulation du centre", "Basic Transportation", "AMBTraf_Downtown", 2, {}),
    ("boucles", "VILLE_PARC", "parc : vent dans les arbres (hors liste)", "Storms Lakes", "AMBPark_Berlin", 2, {}),
    ("boucles", "PORT_VAGUES", "port, cote : vagues", "Rocky Coast", "Pebble Beach", 2, {}),
    ("boucles", "PORT_VAGUES", "port, cote : vagues", "Rocky Coast", "Soft Waves", 2, {}),
    ("boucles", "PORT_CLAPOTIS", "port, yacht : clapotis au ponton", "Storms Lakes", "WATRLap", 2, {}),
    ("boucles", "PORT_GRUE", "port : grue", "Ship Repair", "Crane", 2, {}),
    ("boucles", "PORT_ATELIER", "port : atelier naval", "Ship Repair", "Factory Hall", 2, {}),
    ("boucles", "VILLE_TERRASSE", "B59", "Bars & Restaurants", "Bar E", 2, {}),
    ("boucles", "VILLE_GALERIE", "galerie marchande ; autre choix pour B59", "Bars & Restaurants", "Food Court", 2, {}),
    ("boucles", "COMMERCE_FRIGO", "frigo de superette (hors liste)", "Fridge Hums", "Rhythmic", 1,
     {"longueurs": [20], "periodique": True}),
    ("boucles", "PORT_BATEAU_MOTEUR", "port, yacht : moteur diesel au ralenti (brut)", "Basic Transportation", "BOATMotr", 1,
     {"longueurs": [20], "periodique": True}),
    ("boucles", "PORT_BATEAU_MOTEUR", "port, yacht : moteur diesel au ralenti (graves sous 45 Hz retires)", "Basic Transportation",
     "BOATMotr", 1, {"longueurs": [20], "periodique": True, "filtre": "highpass=f=45,highpass=f=45", "note": "passe-haut 45 Hz"}),
    ("boucles", "CORPS_ESSOUFFLE", "B05", "Vox Hominis", "Panting", 1, {"coupe_silence": (1.120, 5.355)}),
    ("candidats", "CONVOI_MOTEUR", "B38 / B55 (remplacement : diesel de bateau, graves sous 45 Hz retires)", "Basic Transportation",
     "BOATMotr", 1, {"longueurs": [6], "periodique": True, "filtre": "highpass=f=45,highpass=f=45", "note": "passe-haut 45 Hz"}),
    ("candidats", "PIEGE_LASER", "B31 (remplacement : bourdon electrique capte par bobine)", "East Coast America", "Electricity Hum", 1,
     {"longueurs": [3], "periodique": True, "fondu": 0.5}),
    ("candidats", "PIEGE_LASER", "B31 (remplacement : gresillement d'arc electrique)", "InMotionAudio - Arc", "Buzz27", 1,
     {"longueurs": [3], "periodique": True, "fondu": 0.5}),
]

BLOC = 0.1


def lire(ch, canaux, filtre=None):
    cmd = ["ffmpeg", "-v", "error", "-threads", "1", "-i", ch]
    f = [filtre] if filtre else []
    f.append("aresample=%d:resampler=soxr:precision=28" % SR)
    cmd += ["-af", ",".join(f), "-ac", str(canaux), "-f", "f32le", "-"]
    import subprocess
    r = subprocess.run(cmd, capture_output=True)
    if r.returncode != 0:
        raise SystemExit(r.stderr.decode("utf-8", "replace")[-300:])
    x = np.frombuffer(r.stdout, dtype=np.float32)
    return x.reshape(-1, canaux) if canaux > 1 else x


def energies(x):
    m = x if x.ndim == 1 else x.mean(axis=1)
    nb = int(BLOC * SR)
    n = len(m) // nb
    e = (m[: n * nb].astype(np.float64).reshape(n, nb) ** 2).mean(axis=1)
    return e


def niveau_db(e):
    return 10.0 * np.log10(np.maximum(e, 1e-20))


def note_fenetre(e, i0, nblocs):
    """Note d'un passage : ecart-type des niveaux par seconde + 0,2 x (pointe 0,1 s - mediane)."""
    seg = e[i0:i0 + nblocs]
    ns = len(seg) // 10
    l1 = niveau_db(seg[: ns * 10].reshape(ns, 10).mean(axis=1))
    l01 = niveau_db(seg)
    return float(np.std(l1)) + 0.2 * float(l01.max() - np.median(l01)), float(np.std(l1)), float(l01.max() - np.median(l01))


def couture(y):
    m = y if y.ndim == 1 else y.mean(axis=1)
    n = int(0.5 * SR)
    a = np.sqrt(np.mean(m[:n] ** 2))
    b = np.sqrt(np.mean(m[-n:] ** 2))
    return db(b) - db(a)


def faire_boucle(seg, L, F, periodique):
    """seg : au moins L + F echantillons (+ marge si periodique). Renvoie (boucle, L reel, correlation, type de fondu)."""
    m = seg if seg.ndim == 1 else seg.mean(axis=1)
    if periodique:
        # cherche L (a +/- 60 ms) pour que la queue soit en phase avec la tete
        D = int(0.06 * SR)
        tete = m[:F]
        meilleur, Lr = -2.0, L
        nt = np.sqrt(np.sum(tete ** 2)) + 1e-20
        for d in range(-D, D + 1, 1):
            q = m[L + d: L + d + F]
            if len(q) < F:
                break
            r = float(np.dot(tete, q) / (nt * (np.sqrt(np.sum(q ** 2)) + 1e-20)))
            if r > meilleur:
                meilleur, Lr = r, L + d
        L = Lr
    tete, queue = seg[:F], seg[L:L + F]
    mt = tete if tete.ndim == 1 else tete.mean(axis=1)
    mq = queue if queue.ndim == 1 else queue.mean(axis=1)
    r = float(np.dot(mt, mq) / (np.sqrt(np.sum(mt ** 2) * np.sum(mq ** 2)) + 1e-20))
    k = np.arange(F) / float(F)
    # fondu a puissance constante : les poids tiennent compte de la ressemblance r mesuree entre tete et queue
    # (r = 1 : fondu lineaire ; r = 0 : fondu a puissance egale)
    rc = min(max(r, 0.0), 1.0)
    norme = 1.0 / np.sqrt(k ** 2 + (1.0 - k) ** 2 + 2.0 * rc * k * (1.0 - k))
    w_in, w_out = k * norme, (1.0 - k) * norme
    genre = "a puissance constante (ressemblance tete-queue %.2f)" % r
    if seg.ndim > 1:
        w_in, w_out = w_in[:, None], w_out[:, None]
    out = seg[:L].copy()
    out[:F] = tete * w_in + queue * w_out
    return out, L, r, genre


def nom_duree(d):
    return "%ds" % int(round(d))


def fabriquer(filtre=""):
    lignes, compteurs = [], {}
    for dossier, nom, cle, bibli, mot, canaux, opt in LOTS:
        compteurs[(dossier, nom)] = compteurs.get((dossier, nom), 0) + 1
        num = compteurs[(dossier, nom)]
        if filtre and filtre.lower() not in (nom + " " + mot).lower():
            continue
        ch = trouver(bibli, mot)
        x = lire(ch, canaux, opt.get("filtre"))
        total = len(x) / SR
        info = {}
        if "coupe_silence" in opt:
            a, b = opt["coupe_silence"]
            y = x[int(a * SR): int(b * SR)].astype(np.float64)
            nf = int(0.005 * SR)
            y[:nf] *= np.arange(nf) / nf
            y[-nf:] *= np.arange(nf)[::-1] / nf
            m = y
            bord = max(np.max(np.abs(m[: int(0.03 * SR)])), np.max(np.abs(m[-int(0.03 * SR):])))
            info = dict(debut=a, longueur=len(y) / SR, fondu="aucun : les deux coupes tombent dans un silence (%.0f dB)" % db(bord),
                        correlation=None, ecart_type_1s=None, pointe=None, essais=1)
        else:
            F = int(opt.get("fondu", 1.0) * SR)
            e = energies(x)
            choisi = None
            resultats = []
            for Ls in opt.get("longueurs", [30, 28, 26, 24, 22, 20]):
                W = Ls + F / SR + (0.07 if opt.get("periodique") else 0.0)
                nbl = int(np.ceil(W / BLOC))
                i_min, i_max = int(0.5 / BLOC), len(e) - nbl - int(0.5 / BLOC)
                if i_max <= i_min:
                    continue
                notes = [(note_fenetre(e, i, nbl), i) for i in range(i_min, i_max, 5)]
                notes.sort(key=lambda t: t[0][0])
                resultats.append((Ls, notes))
            if not resultats:
                raise SystemExit("fichier trop court : " + mot)
            meilleure = min(r[1][0][0][0] for r in resultats)
            y = None
            essais = 0
            limites = 0
            secours = None  # meilleure boucle dont le volume reste limite par la crete vraie
            tmp = os.path.join(TRAVAIL, "mesures", "_essai.wav")
            fini = False
            for Ls, notes in resultats:  # du plus long au plus court
                if notes[0][0][0] > meilleure + 0.3 and secours is None:
                    continue
                pris = []
                for (note, std1, pointe), i in notes[:400]:
                    if any(abs(i - j) < 20 for j in pris):
                        continue
                    pris.append(i)
                    essais += 1
                    s = int(i * BLOC * SR)
                    L = int(Ls * SR)
                    seg = x[s: s + L + F + int(0.08 * SR)].astype(np.float64)
                    out, Lr, r, genre = faire_boucle(seg, L, F, bool(opt.get("periodique")))
                    ec = couture(out)
                    if abs(ec) < 1.0 or (essais > 60 and abs(ec) < ECART_MAX):
                        inf = dict(debut=s / SR, longueur=Lr / SR, fondu="%.1f s, %s" % (F / SR, genre), correlation=r,
                                   ecart_type_1s=std1, pointe=pointe, essais=essais)
                        pk = np.max(np.abs(out))
                        ecrire_wav(tmp, out * (0.98 / pk) if pk > 0.98 else out)
                        I, _, tp = ebur128(tmp)
                        atteint = min(CIBLE_LUFS, I + (CRETE_VRAIE_MAX - 0.05 - tp))
                        if atteint >= CIBLE_LUFS - 0.01:
                            y, info, fini = out, inf, True
                            break
                        limites += 1
                        if secours is None or atteint > secours[0] + 0.3:
                            secours = (atteint, out, inf)
                        if limites >= 40:
                            break
                    if essais > 160:
                        break
                if fini or limites >= 40:
                    break
            if y is None and secours is not None:
                y, info = secours[1], secours[2]
                info["essais"] = essais
            if os.path.exists(tmp):
                os.remove(tmp)
            if y is None:
                raise SystemExit("aucune boucle correcte pour " + mot)
        # volume : -23 LUFS, crete vraie sous -1 dBTP
        fichier = "%s_%02d_%s_boucle.wav" % (nom, num, nom_duree(len(y) / SR))
        sortie = os.path.join(SONS, dossier, fichier)
        pk = np.max(np.abs(y))
        if pk > 0.98:
            y = y * (0.98 / pk)
        ecrire_wav(sortie, y)
        I, lra, tp = ebur128(sortie)
        g = CIBLE_LUFS - I
        limite = False
        if tp + g > CRETE_VRAIE_MAX - 0.05:
            g = CRETE_VRAIE_MAX - 0.05 - tp
            limite = True
        y = y * 10 ** (g / 20.0)
        ecrire_wav(sortie, y)
        I2, lra2, tp2 = ebur128(sortie)
        moy, cre = volumedetect(sortie)
        ec = couture(y)
        lignes.append(dict(dossier=dossier, fichier=fichier, cle=cle, bibli=os.path.basename(os.path.dirname(ch)),
                           origine=os.path.basename(ch), duree=len(y) / SR, canaux="stereo" if canaux == 2 else "mono",
                           lufs=I2, lra=lra2, crete_vraie=tp2, niveau=moy, crete=cre, couture_db=ec, limite_crete=limite,
                           note=opt.get("note", ""), duree_origine=total, **info))
        print("%-9s %-38s debut %7.2f s  %.3f s  %s | LUFS %.1f  TP %.1f  moy %.1f  crete %.1f | couture %+.2f dB | "
              "ecart-type 1 s %s  pointe %s  r %s  essais %s  %s%s"
              % (dossier, fichier, info["debut"], len(y) / SR, "stereo" if canaux == 2 else "mono", I2, tp2, moy, cre, ec,
                 "%.2f" % info["ecart_type_1s"] if info["ecart_type_1s"] is not None else "-",
                 "%.1f" % info["pointe"] if info["pointe"] is not None else "-",
                 "%.2f" % info["correlation"] if info["correlation"] is not None else "-", info["essais"], info["fondu"],
                 "  [volume limite par la crete vraie]" if limite else ""))
    return lignes


if __name__ == "__main__":
    filtre = sys.argv[1] if len(sys.argv) > 1 else ""
    lignes = fabriquer(filtre)
    if not filtre:
        with open(os.path.join(TRAVAIL, "mesures", "boucles.json"), "w", encoding="utf-8") as fo:
            json.dump(lignes, fo, ensure_ascii=False, indent=1)
    print(len(lignes), "fichiers")
