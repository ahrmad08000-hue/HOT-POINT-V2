# S12 ambiances (fiche TASKS/TS-ambiances.md) : prépare les sons des deux packs du créateur pour Unreal.
#   py -3.14 -I -B Tools/ambiances/preparer_sons.py
# Entrée : Saved/Claude/S12/brut (extrait des deux .zip de D:\Hot Point\Telechargements_itch par extraire_packs.py).
# Sortie : Saved/Claude/S12/prets/<dossier>/<nom>.wav (16 bits) et Data/Ambiances_Sons.csv (mesures).
# Traitements (intégration seulement, règle du créateur du 11/11 : on n'écoute ni ne juge ses sons) :
#   - LIT (boucle) : boucle sans coupure (fondu à puissance constante de la fin dans le début) ;
#   - PONC (son ponctuel) : silence du début et de la fin retiré, fondus courts ; MORCEAUX : passages les plus forts découpés ;
#   - TELE : passe-bande 300-3 400 Hz (haut-parleur de télévision, recette classique du « son de poste ») ;
#   - sonie ramenée à -23 LUFS (référence EBU R 128, mesure UIT-R BS.1770-4), crête plafonnée à -1 dBFS ; le mélange se règle
#     ensuite par volume_db dans Data/Ambiances.csv.
import csv
import math
import os
import sys

import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import audio_outils as A  # noqa: E402

RACINE = os.path.normpath(os.path.join(ICI, "..", ".."))
BRUT = os.path.join(RACINE, "Saved", "Claude", "S12", "brut")
PRETS = os.path.join(RACINE, "Saved", "Claude", "S12", "prets")
MESURES = os.path.join(RACINE, "Data", "Ambiances_Sons.csv")

CIBLE_LUFS = -23.0
CRETE_MAX_DB = -1.0

GQ = "GQ"
# (nom, dossier, source, genre, réglage) ; genre : LIT (réglage = fondu en s), PONC, MORCEAUX (réglage = (nombre, durée s)),
# TELE_LIT, TELE_PONC
SONS = [
    ("A_Lit_Ville_Tram", "Lits", f"{GQ}/City Ambience - Traffic - Street - Cars and tram.wav", "LIT", 6.0),
    ("A_Lit_Ville_Pont", "Lits", f"{GQ}/City Ambience - Traffic - Bridge - Tram, train, cars, pedestrians.wav", "LIT", 6.0),
    ("A_Lit_Ville_Parc", "Lits", f"{GQ}/City Ambience - Park - Spring - With birds, cars, and planes.wav", "LIT", 6.0),
    ("A_Lit_Ville_Pluie", "Meteo", f"{GQ}/City Ambience - Traffic - Street - Cars drive by on a rainy street.wav", "LIT", 3.0),
    ("A_Lit_Vent", "Meteo", f"{GQ}/Wind - Autumn wind with leaves rustling.wav", "LIT", 4.0),
    ("A_Lit_Pluie_Proche", "Meteo", f"{GQ}/Rain - Dropping on various textures.wav", "LIT", 4.0),
    ("A_Lit_Pluie_Tonnerre", "Meteo", f"{GQ}/Rain - Distant thunder.wav", "LIT", 3.0),
    ("A_Lit_Orage", "Meteo", f"{GQ}/Thunder - Lightning - Ambience - Field recording.wav", "LIT", 6.0),
    ("A_Lit_Pluie_Toit_Metal", "Interieurs", f"{GQ}/Rain - Falling on a metal roof.wav", "LIT", 3.0),
    ("A_Lit_Pluie_Toit_Bois", "Interieurs", f"{GQ}/Rain - Falling on a wooden roof.wav", "LIT", 3.0),
    ("A_Lit_Galerie", "Interieurs", f"{GQ}/Crowd - Mall ambience.wav", "LIT", 4.0),
    ("A_Lit_Bar_Tele", "Interieurs", f"{GQ}/Crowd - Cheering - Ambience.wav", "TELE_LIT", 3.0),
    ("A_Lit_Enfants", "Points", f"{GQ}/Crowd - School excursion.wav", "LIT", 4.0),
    ("A_Lit_Supporters", "Points", f"{GQ}/Crowd - Cheering - Soft cheering and chatter.wav", "LIT", 3.0),
    ("A_Lit_Machines", "Interieurs", "SF/Dystopia/AMBIENCE_UNDERGROUND_POWER_STATION_LOOP.wav", "LIT", 1.5),
    ("A_Lit_Vent_Tunnel", "Points", "SF/Dystopia/AMBIENCE_TUNNEL_WIND_LOOP.wav", "LIT", 2.0),
    ("A_Lit_Relais", "Points", "SF/Dystopia/AMBIENCE_SIGNAL_LOOP.wav", "LIT", 1.0),
    ("A_Lit_Cale", "Points", "SF/Dystopia/AMBIENCE_SPACECRAFT_HOLD_LOOP.wav", "LIT", 1.0),
    ("A_Lit_Vent_Froid", "Meteo", "SF/Dystopia/AMBIENCE_TUNDRA_LOOP_01.wav", "LIT", 2.0),
] + [
    (f"A_Lit_Eau_{i + 1:02d}", "Points", f"{GQ}/Water Stream - {r}.wav", "LIT", 2.0)
    for i, r in enumerate(["I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"])
] + [
    ("A_Ponc_Tonnerre_01", "Ponctuels", f"{GQ}/Thunder - Lightning - I - Without rain, wind, background noise.wav", "PONC", None),
    ("A_Ponc_Tonnerre_02", "Ponctuels", f"{GQ}/Thunder - Lightning - II - Without rain, wind, background noise.wav", "PONC", None),
    ("A_Ponc_Tonnerre_03", "Ponctuels", f"{GQ}/Thunder - Lightning - III - Without rain, wind, background noise.wav", "PONC", None),
    ("A_Ponc_Moto", "Ponctuels", f"{GQ}/Motorcycle engine - Start and drive away.wav", "PONC", None),
    ("A_Ponc_Ascenseur", "Ponctuels", f"{GQ}/Elevator ride.wav", "PONC", None),
    ("A_Ponc_Fete_Loin", "Ponctuels", f"{GQ}/Crowd - Street parade with music.wav", "PONC", None),
    ("A_Ponc_Joie_01", "Ponctuels", f"{GQ}/Crowd - Cheering - Soft cheering - I.wav", "PONC", None),
    ("A_Ponc_Joie_02", "Ponctuels", f"{GQ}/Crowd - Cheering - Soft cheering - II.wav", "PONC", None),
    ("A_Ponc_Joie_03", "Ponctuels", f"{GQ}/Crowd - Cheering - Rhythmic cheering.wav", "PONC", None),
    ("A_Ponc_Joie_04", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering - I.wav", "PONC", None),
    ("A_Ponc_Joie_05", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering - II.wav", "PONC", None),
    ("A_Ponc_Joie_06", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering and soft rhythmic cheering.wav", "PONC", None),
    ("A_Ponc_Joie_07", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering and strong rhythmic cheering.wav", "PONC", None),
    ("A_Ponc_Joie_08", "Ponctuels", f"{GQ}/Crowd - Cheering - Ambience and cheering.wav", "PONC", None),
    ("A_Ponc_Tele_But_01", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering - I.wav", "TELE_PONC", None),
    ("A_Ponc_Tele_But_02", "Ponctuels", f"{GQ}/Crowd - Cheering - Strong cheering - II.wav", "TELE_PONC", None),
    ("A_Ponc_Tele_But_03", "Ponctuels", f"{GQ}/Crowd - Cheering - Ambience and cheering.wav", "TELE_PONC", None),
    ("A_Ponc_Applaudissements", "Ponctuels", f"{GQ}/Crowd - Applause - Clapping.wav", "MORCEAUX", (3, 12.0)),
    ("A_Ponc_Perruches", "Ponctuels", f"{GQ}/Nature - Birds - Singing and talking lovebirds.wav", "MORCEAUX", (4, 12.0)),
    ("A_Ponc_Petards", "Ponctuels", f"{GQ}/Fireworks - New Year's Eve.wav", "MORCEAUX", (6, 18.0)),
]

# Bruitages de shapeforms qui ne sont pas des ambiances : convertis tels quels (niveaux d'origine) pour les sessions qui les
# reprennent (notes partagées) ; le reste du pack (science-fiction, magie, ballons, disquettes) est écarté (fiche, « Écartés »).
BRUITAGES = {
    "Hit": "Coups",          # S5 / S11 : frapper un PNJ, coup reçu
    "The": "Argent",         # « The Mint – Coins and Money » : S6 (sac, argent), S13 (caisse)
    "Type": "Claviers",      # S10 / S13 : ordinateurs du commissariat, de la banque
    "Glitch": "Parasites",   # radio de la police (S10)
    "Hack": "Couteau",       # S8 : couteau (« Dagger Slash », « Blade Swing », « Whoosh »)
}


# dans ces dossiers, écartés aussi (magie, coups « électriques » de science-fiction : hors du style semi-réaliste de STYLE.md)
ECARTES = ("MAGIC", "ELECTRIC")


def morceaux(x, fe, nombre, duree_s):
    """Les `nombre` passages de `duree_s` secondes les plus forts (sans recouvrement), dans l'ordre du fichier."""
    L = int(duree_s * fe)
    if len(x) <= L:
        return [x]
    e = np.mean(x * x, axis=1)
    c = np.concatenate([[0.0], np.cumsum(e)])
    pas = int(0.5 * fe)
    debuts = np.arange(0, len(x) - L, pas)
    energie = c[debuts + L] - c[debuts]
    choisis = []
    for i in np.argsort(-energie):
        d = debuts[i]
        if all(abs(d - o) >= L for o in choisis):
            choisis.append(d)
        if len(choisis) == nombre:
            break
    return [x[d:d + L] for d in sorted(choisis)]


def normaliser(x, fe):
    l = A.sonie_lufs(x, fe)
    gain = CIBLE_LUFS - l if math.isfinite(l) else 0.0
    gain = min(gain, CRETE_MAX_DB - A.crete_db(x))
    return x * 10 ** (gain / 20), l, gain


def tele(x, fe):
    def g(f):
        hp = 1 / np.sqrt(1 + (300.0 / np.maximum(f, 1.0)) ** 4)
        lp = 1 / np.sqrt(1 + (f / 3400.0) ** 4)
        bosse = 1 + 0.6 * np.exp(-((np.log2(np.maximum(f, 1.0) / 1200.0)) ** 2) / 0.3)   # petite bosse du haut-parleur
        return hp * lp * bosse
    return A.filtre_spectral(x, fe, g)


def main():
    lignes = []
    for nom, dossier, source, genre, reglage in SONS:
        x, fe = A.lire_wav(os.path.join(BRUT, source))
        x = x.astype(np.float64)
        if genre.startswith("TELE"):
            x = tele(x, fe)
        if genre in ("LIT", "TELE_LIT"):
            pieces = [(nom, A.boucle_sans_coupure(x, fe, reglage), 1)]
        elif genre == "MORCEAUX":
            n, d = reglage
            pieces = [(f"{nom}_{i + 1:02d}", A.fondus(m, fe, 0.3, 1.2), 0) for i, m in enumerate(morceaux(x, fe, n, d))]
        else:
            pieces = [(nom, A.fondus(A.couper_silence(x, fe), fe, 0.01, 0.3), 0)]
        for nom_piece, y, boucle in pieces:
            y, l_avant, gain = normaliser(y, fe)
            os.makedirs(os.path.join(PRETS, dossier), exist_ok=True)
            A.ecrire_wav(os.path.join(PRETS, dossier, nom_piece + ".wav"), y, fe)
            lignes.append({"Name": nom_piece, "dossier": dossier, "source": source.replace("\\", "/"), "traitement": genre,
                           "boucle": boucle, "duree_s": f"{len(y) / fe:.2f}", "frequence": fe,
                           "sonie_source_lufs": f"{l_avant:.1f}", "gain_db": f"{gain:.1f}",
                           "sonie_lufs": f"{A.sonie_lufs(y, fe):.1f}", "crete_db": f"{A.crete_db(y):.1f}"})
            print(f"{nom_piece:28s} {len(y) / fe:7.1f} s  {l_avant:6.1f} -> {lignes[-1]['sonie_lufs']} LUFS (gain {gain:+.1f})")
    # bruitages pour les autres sessions : convertis seulement
    for racine, _, fichiers in os.walk(os.path.join(BRUT, "SF")):
        cat = os.path.basename(racine)
        if cat not in BRUITAGES:
            continue
        for f in sorted(fichiers):
            if any(m in f.upper() for m in ECARTES):
                continue
            x, fe = A.lire_wav(os.path.join(racine, f))
            propre = "".join(ch if ch.isalnum() else "_" for ch in os.path.splitext(f)[0]).strip("_")
            while "__" in propre:
                propre = propre.replace("__", "_")
            nom = f"B_{BRUITAGES[cat]}_{propre}"
            dossier = os.path.join("Bruitages", BRUITAGES[cat])
            os.makedirs(os.path.join(PRETS, dossier), exist_ok=True)
            A.ecrire_wav(os.path.join(PRETS, dossier, nom + ".wav"), x, fe)
            lignes.append({"Name": nom, "dossier": dossier.replace("\\", "/"), "source": f"SF/{cat}/{f}", "traitement": "COPIE",
                           "boucle": 0, "duree_s": f"{len(x) / fe:.2f}", "frequence": fe,
                           "sonie_source_lufs": f"{A.sonie_lufs(x, fe):.1f}", "gain_db": "0.0",
                           "sonie_lufs": f"{A.sonie_lufs(x, fe):.1f}", "crete_db": f"{A.crete_db(x):.1f}"})
    # les sons fabriqués (synthese.py) sont mesurés ici aussi s'ils existent
    for racine, _, fichiers in os.walk(os.path.join(PRETS, "Synthese")):
        for f in sorted(fichiers):
            x, fe = A.lire_wav(os.path.join(racine, f))
            lignes.append({"Name": os.path.splitext(f)[0], "dossier": "Synthese", "source": "Tools/ambiances/synthese.py",
                           "traitement": "SYNTHESE", "boucle": 1 if "_Lit_" in f else 0, "duree_s": f"{len(x) / fe:.2f}",
                           "frequence": fe, "sonie_source_lufs": "", "gain_db": "0.0",
                           "sonie_lufs": f"{A.sonie_lufs(x, fe):.1f}", "crete_db": f"{A.crete_db(x):.1f}"})
    with open(MESURES, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(lignes[0].keys()), lineterminator="\n")
        w.writeheader()
        w.writerows(lignes)
    print(len(lignes), "sons ;", MESURES)


if __name__ == "__main__":
    main()
