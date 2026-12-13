"""Prépare les banques de sons des voitures (S1 sons-voitures, fiche TASKS/TS-sons-voitures.md).

Lit les WAV du pack du créateur (D:\\ingenering\\PACK_CONDUITE\\SONS, 16 bits) et écrit une banque par voiture
(Content/Sons/Voitures/Banques/<Name>.hpbank), une banque commune (Commun.hpbank : pneus, vent, chocs, klaxons, nitro,
retours de flamme, sirène...) et une banque par voiture de circulation (CIRC_<banque>.hpbank), lues par le jeu
(Source/HotPoint/Vehicles/Voiture/HotPointSonVoitureBanque.*).

Usage (Python avec numpy, par exemple `py -3.14 -I`) :
  py -3.14 -I Tools/sons_voitures/construire_banques.py [--pack D:\\ingenering\\PACK_CONDUITE\\SONS] [--seulement car_046,Commun]
  py -3.14 -I Tools/sons_voitures/construire_banques.py --verifier      relit les banques écrites et contrôle les raccords

Traitement de chaque son (méthode : fiche, « Méthode ») :
  - mono (moyenne des deux canaux : la voiture est une source ponctuelle, placée dans le monde par le jeu), continu retiré ;
  - boucles : rendues sans raccord audible (point de fin choisi où la forme d'onde ressemble le plus au début, puis fondu
    de 40 ms au plus) ; les boucles déjà propres (saut au raccord sous les variations normales du son) restent telles quelles ;
  - boucles de moteur et d'échappement : même niveau efficace (-16 dBFS) chacune, corrigé de 30 dB au plus (certains ralentis sont enregistrés très bas) : le jeu applique
    sa propre courbe de niveau selon le régime et la charge (les courbes des événements FMOD d'origine ne sont pas lisibles) ;
  - autres boucles : -16 dBFS efficaces ; sons ponctuels : crête à -1 dBFS ; les réglages de Data/SonsVoitures_Reglages.csv
    donnent ensuite leur niveau dans le jeu ;
  - 44 100 Hz, 16 bits (le jeu change la hauteur et la fréquence en lisant).

Les banques sont faites à partir des assets du créateur : elles restent sur ce PC (hors Git, comme les packs : .gitignore du
dossier Banques) ; on les refait sur un autre PC avec cette commande.
"""

import argparse
import csv
import json
import math
import os
import re
import struct
import sys
import wave

import numpy as np

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PACK_DEFAUT = r"D:\ingenering\PACK_CONDUITE\SONS"
SORTIE = os.path.join(RACINE, "Content", "Sons", "Voitures", "Banques")
CSV_VOITURES = os.path.join(RACINE, "Data", "SonsVoitures.csv")
TAUX = 44100
VERSION = 1
MAGIE = b"HPSB"
NIVEAU_BOUCLE_DB = -16.0
CRETE_PONCTUEL = 10 ** (-1.0 / 20.0)
CORRECTION_MAX_DB = 30.0
# durée gardée au plus pour les longues boucles (pluie de 60 s, surfaces de 18 s) [s]
DUREE_MAX_BOUCLE_S = 12.0

# charge : 0 pied levé (off), 1 pied au plancher (on), 2 les deux (boucle sans état de charge)
OFF, ON, LES_DEUX = 0, 1, 2
RALENTI = -1.0  # régime d'une boucle de ralenti : le jeu la place au ralenti de la voiture


# ---------------------------------------------------------------------------------------------------------------------
# Lecture du pack
# ---------------------------------------------------------------------------------------------------------------------

def lire_wav(chemin):
    with wave.open(chemin, "rb") as w:
        n, ch, taux, largeur = w.getnframes(), w.getnchannels(), w.getframerate(), w.getsampwidth()
        brut = w.readframes(n)
    if largeur != 2:
        raise ValueError("%s : %d octets par échantillon (16 bits attendus)" % (chemin, largeur))
    x = np.frombuffer(brut, dtype="<i2").astype(np.float64) / 32768.0
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    if taux != TAUX:
        # rééchantillonnage linéaire (aucun son du pack n'est concerné aujourd'hui : contrôle)
        t = np.arange(int(len(x) * TAUX / taux)) * (taux / TAUX)
        x = np.interp(t, np.arange(len(x)), x)
    return x


class Banque:
    """Un dossier du pack : ses sons par nom (sans le numéro d'ordre)."""

    def __init__(self, pack, dossier):
        self.dossier = dossier
        self.chemin = os.path.join(pack, dossier)
        index = os.path.join(self.chemin, "_index.json")
        self.sons = {}
        if os.path.isfile(index):
            with open(index, encoding="utf-8") as f:
                for e in json.load(f):
                    self.sons[e["name"]] = os.path.join(self.chemin, e["file"])

    def existe(self):
        return bool(self.sons)

    def lire(self, nom):
        return lire_wav(self.sons[nom])


MOTIFS_REGIME = [
    (re.compile(r"^_(on|off)_0*(\d+)(?:_rpm)?$"), "charge_regime"),
    (re.compile(r"^_0*(\d+)(?:_rpm)?$"), "regime"),
    (re.compile(r"^_(on|off)_(\d+)k$"), "charge_k"),
    (re.compile(r"^_(\d+)k$"), "k"),
    (re.compile(r"^(?:_(on|off))?_idle$"), "ralenti"),
]


def boucles_famille(banque, jetons):
    """Les boucles d'une famille (moteur, échappement) : [(nom, charge, régime)] ; jetons séparés par ';' : préfixes de
    famille, ou noms exacts (un nom exact qui finit par « idle » est un ralenti)."""
    trouvees = []
    for jeton in [j.strip() for j in jetons.split(";") if j.strip()]:
        b, nom_jeton = banque, jeton
        if jeton in b.sons:
            charge = ON if "_on_" in jeton else (OFF if "_off_" in jeton else LES_DEUX)
            if jeton.endswith("idle"):
                trouvees.append((jeton, charge, RALENTI))
            continue
        for nom in b.sons:
            if not nom.startswith(nom_jeton):
                continue
            reste = nom[len(nom_jeton):]
            for motif, sorte in MOTIFS_REGIME:
                m = motif.match(reste)
                if not m:
                    continue
                if sorte == "charge_regime":
                    trouvees.append((nom, ON if m.group(1) == "on" else OFF, float(m.group(2))))
                elif sorte == "regime":
                    trouvees.append((nom, LES_DEUX, float(m.group(1))))
                elif sorte == "charge_k":
                    trouvees.append((nom, ON if m.group(1) == "on" else OFF, float(m.group(2)) * 1000.0))
                elif sorte == "k":
                    trouvees.append((nom, LES_DEUX, float(m.group(1)) * 1000.0))
                else:
                    c = m.group(1)
                    trouvees.append((nom, ON if c == "on" else (OFF if c == "off" else LES_DEUX), RALENTI))
                break
    # un même nom une seule fois
    vus, uniques = set(), []
    for t in trouvees:
        if t[0] not in vus:
            vus.add(t[0])
            uniques.append(t)
    return uniques


# ---------------------------------------------------------------------------------------------------------------------
# Traitement
# ---------------------------------------------------------------------------------------------------------------------

def saut_raccord(x):
    """Le saut au raccord fin → début, rapporté aux variations normales du son (99e centile des pas d'un échantillon)."""
    if len(x) < 8:
        return 0.0
    pas = np.percentile(np.abs(np.diff(x)), 99) + 1e-9
    return float(abs(x[0] - x[-1]) / pas)


def boucler(x):
    """Rend une boucle sans raccord audible. Les boucles déjà propres (saut < 1) restent telles quelles."""
    n = len(x)
    if n < int(0.05 * TAUX) or saut_raccord(x) < 1.0:
        return x
    fenetre = min(int(0.03 * TAUX), n // 8)
    fondu = min(int(0.04 * TAUX), n // 6)
    marge = max(fenetre, fondu)
    debut = n // 2
    fin = n - marge
    if fin <= debut + 1:
        return x
    modele = x[:fenetre] - x[:fenetre].mean()
    norme_m = np.sqrt((modele ** 2).sum()) + 1e-12
    # corrélation du début avec chaque fin possible (par transformée de Fourier)
    zone = x[debut:fin + fenetre]
    taille = 1 << int(math.ceil(math.log2(len(zone) + fenetre)))
    corr = np.fft.irfft(np.fft.rfft(zone, taille) * np.conj(np.fft.rfft(modele, taille)), taille)[:fin - debut]
    carres = np.concatenate(([0.0], np.cumsum(zone ** 2)))
    sommes = np.concatenate(([0.0], np.cumsum(zone)))
    energie = carres[fenetre:fenetre + fin - debut] - carres[:fin - debut]
    moyenne = (sommes[fenetre:fenetre + fin - debut] - sommes[:fin - debut]) / fenetre
    norme_z = np.sqrt(np.maximum(energie - fenetre * moyenne ** 2, 1e-18))
    score = corr / (norme_z * norme_m)
    e = debut + int(np.argmax(score))
    y = x[:e].copy()
    t = 0.5 - 0.5 * np.cos(np.linspace(0.0, math.pi, fondu))
    y[:fondu] = x[e:e + fondu] * (1.0 - t) + x[:fondu] * t
    return y


def niveau_db(x):
    return 20.0 * math.log10(math.sqrt(float(np.mean(x ** 2))) + 1e-12)


def preparer(x, boucle, correction_max=CORRECTION_MAX_DB):
    x = x - float(np.mean(x))
    if boucle:
        if len(x) > int(DUREE_MAX_BOUCLE_S * TAUX) + int(0.1 * TAUX):
            x = x[:int(DUREE_MAX_BOUCLE_S * TAUX) + int(0.1 * TAUX)]
        x = boucler(x)
        ecart = NIVEAU_BOUCLE_DB - niveau_db(x)
        x = x * 10 ** (max(-correction_max, min(correction_max, ecart)) / 20.0)
    else:
        crete = float(np.max(np.abs(x))) + 1e-12
        x = x * (CRETE_PONCTUEL / crete)
    crete = float(np.max(np.abs(x)))
    if crete > 0.999:
        x = x * (0.999 / crete)
    return np.round(x * 32767.0).astype("<i2")


# ---------------------------------------------------------------------------------------------------------------------
# Écriture
# ---------------------------------------------------------------------------------------------------------------------

class Ecriture:
    def __init__(self, nom):
        self.nom = nom
        self.segments = []  # (genre, charge, regime, nom, echantillons int16)

    def ajouter(self, genre, charge, regime, nom, echantillons):
        self.segments.append((genre, charge, regime, nom, echantillons))

    def octets(self):
        morceaux = [MAGIE, struct.pack("<III", VERSION, TAUX, len(self.segments))]
        for genre, charge, regime, nom, e in self.segments:
            g, n = genre.encode("utf-8"), nom.encode("utf-8")
            morceaux.append(struct.pack("<H", len(g)) + g + struct.pack("<Bf", charge, regime))
            morceaux.append(struct.pack("<H", len(n)) + n + struct.pack("<I", len(e)))
            morceaux.append(e.tobytes())
        return b"".join(morceaux)

    def ecrire(self, dossier):
        os.makedirs(dossier, exist_ok=True)
        chemin = os.path.join(dossier, self.nom + ".hpbank")
        temporaire = chemin + ".tmp"
        with open(temporaire, "wb") as f:
            f.write(self.octets())
        os.replace(temporaire, chemin)
        return chemin


def lire_banque(chemin):
    """Relit une banque écrite : [(genre, charge, régime, nom, échantillons)] (pour les contrôles)."""
    with open(chemin, "rb") as f:
        d = f.read()
    if d[:4] != MAGIE:
        raise ValueError("%s : pas une banque" % chemin)
    version, taux, n = struct.unpack_from("<III", d, 4)
    p, sortie = 16, []
    for _ in range(n):
        (lg,) = struct.unpack_from("<H", d, p); p += 2
        genre = d[p:p + lg].decode("utf-8"); p += lg
        charge, regime = struct.unpack_from("<Bf", d, p); p += 5
        (ln,) = struct.unpack_from("<H", d, p); p += 2
        nom = d[p:p + ln].decode("utf-8"); p += ln
        (ne,) = struct.unpack_from("<I", d, p); p += 4
        e = np.frombuffer(d[p:p + 2 * ne], dtype="<i2"); p += 2 * ne
        sortie.append((genre, charge, regime, nom, e))
    if p != len(d):
        raise ValueError("%s : %d octets en trop" % (chemin, len(d) - p))
    return version, taux, sortie


# ---------------------------------------------------------------------------------------------------------------------
# Une voiture
# ---------------------------------------------------------------------------------------------------------------------

def noms_liste(banque_defaut, pack, valeur):
    """'a;b;dossier/c' → [(Banque, nom)] (un nom peut venir d'un autre dossier du pack : « dossier/nom »)."""
    sortie = []
    for jeton in [j.strip() for j in (valeur or "").split(";") if j.strip()]:
        if "/" in jeton:
            dossier, nom = jeton.split("/", 1)
            sortie.append((Banque(pack, dossier), nom))
        else:
            sortie.append((banque_defaut, jeton))
    return sortie


def sons_prefixe(banque, prefixes):
    """Tous les sons dont le nom commence par l'un des préfixes (séparés par ';')."""
    sortie = []
    for p in [j.strip() for j in (prefixes or "").split(";") if j.strip()]:
        sortie += sorted(n for n in banque.sons if n.startswith(p))
    return sortie


def construire_voiture(pack, ligne, journal):
    nom = ligne["Name"]
    banque = Banque(pack, ligne["banque"])
    if not banque.existe():
        raise ValueError("%s : banque %s absente du pack" % (nom, ligne["banque"]))
    sortie = Ecriture(nom)
    comptes = {}

    def ajouter(genre, charge, regime, son, x, boucle):
        sortie.ajouter(genre, charge, regime, son, preparer(x, boucle))
        comptes[genre] = comptes.get(genre, 0) + 1

    for genre, colonne in (("MOTEUR", "moteur"), ("ECHAPPEMENT", "echappement")):
        boucles = boucles_famille(banque, ligne[colonne])
        if not [b for b in boucles if b[2] > 0]:
            raise ValueError("%s : aucune boucle par régime pour %s (%s)" % (nom, genre, ligne[colonne]))
        for son, charge, regime in boucles:
            ajouter(genre, charge, regime, son, banque.lire(son), True)

    # voitures lointaines : la banque _LOD du pack (enregistrée pour le loin), sinon le jeu prend la banque proche
    for suffixe in ("_LOD", "_LOD_Multi"):
        loin = Banque(pack, ligne["banque"] + suffixe)
        if not loin.existe():
            continue
        familles = {}
        for son in loin.sons:
            m = re.match(r"^(.*?)_(on|off)_0*(\d+)(?:_rpm)?$", son) or re.match(r"^(.*?)_()0*(\d+)(?:_rpm)?$", son)
            if m:
                familles.setdefault(m.group(1), []).append((son, ON if m.group(2) == "on" else (OFF if m.group(2) == "off" else LES_DEUX), float(m.group(3))))
        for famille, boucles in familles.items():
            genre = "MOTEUR_LOIN" if ("eng" in famille.lower()) else ("ECHAPPEMENT_LOIN" if "exh" in famille.lower() else None)
            if genre is None or comptes.get(genre):
                continue
            for son, charge, regime in boucles:
                ajouter(genre, charge, regime, son, loin.lire(son), True)
        break

    for b, son in noms_liste(banque, pack, ligne["turbo"]):
        ajouter("TURBO", LES_DEUX, 0.0, son, b.lire(son), True)
    for b, son in noms_liste(banque, pack, ligne["soupape"]):
        ajouter("SOUPAPE", LES_DEUX, 0.0, son, b.lire(son), False)
    for son in sons_prefixe(banque, ligne["pets"]):
        ajouter("PET", LES_DEUX, 0.0, son, banque.lire(son), False)
    for son in sons_prefixe(banque, ligne["crepitements"]):
        ajouter("CREPITEMENT", LES_DEUX, 0.0, son, banque.lire(son), False)
    for b, son in noms_liste(banque, pack, ligne["limiteur"]):
        ajouter("LIMITEUR", LES_DEUX, 0.0, son, b.lire(son), True)
    if ligne["compresseur"].strip():
        for charge, suffixe in ((ON, "_on"), (OFF, "_off")):
            son = ligne["compresseur"].strip() + suffixe
            if son in banque.sons:
                ajouter("COMPRESSEUR", charge, 0.0, son, banque.lire(son), True)
    journal.append("%-16s %-28s %s" % (nom, ligne["banque"], ", ".join("%s %d" % kv for kv in sorted(comptes.items()))))
    return sortie


# ---------------------------------------------------------------------------------------------------------------------
# La banque commune et la circulation
# ---------------------------------------------------------------------------------------------------------------------

# (genre, dossier, préfixe du nom, boucle)
COMMUN = [
    ("RAPPORT_MONTE_EXT", "vehicle_extras", "common_vehicle_ext_gearup", False),
    ("RAPPORT_DESCEND_EXT", "vehicle_extras", "common_vehicle_ext_geardn", False),
    ("RAPPORT_MONTE_INT", "vehicle_extras", "common_vehicle_int_gearup", False),
    ("RAPPORT_DESCEND_INT", "vehicle_extras", "common_vehicle_int_geardn", False),
    ("FREIN", "vehicle_extras", "common_vehicle_brake", True),
    ("ADMISSION", "vehicle_subaru_BRZ", "common_vehicle_eng_intakechuff", False),
    ("ADMISSION", "vehicle_subaru_BRZ", "common_vehicle_exh_intakechuff", False),
    ("PORTE_OUVRE", "vehicle_subaru_BRZ", "common_door_open", False),
    ("PORTE_FERME", "vehicle_subaru_BRZ", "common_door_close", False),
    ("MECANIQUE", "vehicle_subaru_BRZ", "common_vehicle_eng_static", True),
    ("JET", "vehicle_subaru_BRZ", "common_vehicle_exh_spray", True),
    ("PET_COMMUN", "vehicle_backfire", "veh_exhaust_backfire_pop", False),
    ("PET_COMMUN", "vehicle_badger", "vehicle_exhaust_pops", False),
    ("FLAMME", "vehicle_backfire", "veh_exhaust_backfire_flames_loop", True),
    ("FLAMME_FIN", "vehicle_backfire", "veh_exhaust_backfire_flames_loop_end", False),
    ("FLAMME_COURTE", "vehicle_backfire", "veh_exhaust_backfire_flames_short", False),
    ("NITRO_DEBUT", "vehicle_nos", "vehicle_nos_start", False),
    ("NITRO_BOUCLE", "vehicle_nos", "vehicle_nos_loop", True),
    ("NITRO_FIN", "vehicle_nos", "vehicle_nos_end", False),
    ("ROULEMENT_SEC", "common_vehicle", "tyre_friction_surface_asphalt_20kmph_loop", True),
    ("ROULEMENT_MOUILLE", "common_vehicle", "common_vehicle_tyreroll_asphalt_wet", True),
    ("ROULEMENT_MOUILLE_FORT", "common_vehicle", "veh_surface_asphalt_wet", True),
    ("ROULEMENT_GRAVILLONS", "common_vehicle", "common_vehicle_tyreroll_asphalt_heavy_stones", True),
    ("ROULEMENT_GRAVILLONS", "common_vehicle", "common_vehicle_tyreroll_asphalt_superheavy_stones", True),
    ("ROULEMENT_TERRE", "common_vehicle", "common_vehicle_tyreroll_dirt_medium", True),
    ("ROULEMENT_TERRE_VITE", "common_vehicle", "common_vehicle_tyreroll_dirt_very_high", True),
    ("ROULEMENT_TERRE_LENT", "common_vehicle", "common_vehicle_tyreroll_dirt_verylow", True),
    ("ROULEMENT_HERBE", "common_vehicle", "common_vehicle_tyreroll_grass_very_low", True),
    ("ROULEMENT_HERBE_VITE", "common_vehicle", "common_vehicle_tyreroll_grass_very_high", True),
    ("ROULEMENT_GRAVIER", "common_vehicle", "veh_surface_gravel_faster", True),
    ("ROULEMENT_GRAVIER_LENT", "common_vehicle", "veh_surface_gravel_slow", True),
    ("ROULEMENT_GRAVIER_VITE", "common_vehicle", "veh_surface_gravel_fastest", True),
    ("GRAVIER_CAILLOUX", "common_vehicle", "veh_surface_gravel_rocks_layer", True),
    ("FREIN_GRAVIER", "common_vehicle", "veh_surface_gravel_brake", True),
    ("ROULEMENT_ROCHE", "common_vehicle", "veh_surface_rock_faster", True),
    ("ROULEMENT_ROCHE_LENT", "common_vehicle", "veh_surface_rock_slow", True),
    ("ROULEMENT_ROCHE_VITE", "common_vehicle", "veh_surface_rock_fastest", True),
    ("FREIN_ROCHE", "common_vehicle", "veh_surface_rock_brake", True),
    ("TERRE_SECHE", "common_vehicle", "veh_surface_dirt_dry", True),
    ("TERRE_MOUILLEE", "common_vehicle", "veh_surface_dirt_wet", True),
    ("GLISSE_LAT", "common_vehicle", "veh_surface_asphalt_skids_lateral_long_comp", True),
    ("GLISSE_LONG", "common_vehicle", "veh_surface_asphalt_skids_longitudal_loop", True),
    ("GLISSE_DERIVE", "common_vehicle", "tyre_friction_surface_asphalt_drift_skid_loop", True),
    ("GLISSE_MOUILLE", "common_vehicle", "common_vehicle_asphalt_lateral_skid_wet", True),
    ("VIRAGE_MOUILLE", "common_vehicle", "veh_surface_asphalt_wet_turns", False),
    ("GLISSE_HERBE_LAT", "common_vehicle", "common_vehicle_grass_lateral_skid", True),
    ("GLISSE_HERBE_LONG", "common_vehicle", "common_vehicle_grass_longitudinal_skid", True),
    ("VIBREUR", "common_vehicle", "common_racetrack_kerb", True),
    ("VENT", "common_vehicle", "Car_Wind", True),
    ("PLUIE_FORTE", "common_vehicle", "common_vehicle_cockpit_rain_high", True),
    ("PLUIE_FAIBLE", "common_vehicle", "common_vehicle_cockpit_rain_low", True),
    ("ESSUIE_MONTE", "common_vehicle", "common_vehicle_wiper_up", False),
    ("ESSUIE_DESCEND", "common_vehicle", "common_vehicle_wiper_down", False),
    ("CLIGNOTANT_ON", "common_vehicle", "common_vehicle_indicator_up", False),
    ("CLIGNOTANT_OFF", "common_vehicle", "common_vehicle_indicator_down", False),
    ("KLAXON_DEBUT_A", "common_vehicle", "common_vehicle_horn_start_A", False),
    ("KLAXON_BOUCLE_A", "common_vehicle", "common_vehicle_horn_loop_A", True),
    ("KLAXON_DEBUT_B", "common_vehicle", "common_vehicle_horn_start_B", False),
    ("KLAXON_BOUCLE_B", "common_vehicle", "common_vehicle_horn_loop_B", True),
    ("KLAXON_DEBUT_C", "common_vehicle", "common_vehicle_horn_start_C", False),
    ("KLAXON_BOUCLE_C", "common_vehicle", "common_vehicle_horn_loop_C", True),
    ("KLAXON_POIDS_LOURD", "common_vehicle", "veh_horn_dekatora_long_low", False),
    ("SIRENE_DEBUT", "vehicle_police", "world_object_police_siren_start_mono", False),
    ("SIRENE_BOUCLE", "vehicle_police", "world_object_police_siren_loop_mono", True),
    ("HERBE_CHOC", "common_vehicle", "common_vehicle_grass_impact", False),
]


def construire_commun(pack, journal):
    sortie = Ecriture("Commun")
    comptes = {}
    banques = {}
    for genre, dossier, prefixe, boucle in COMMUN:
        b = banques.setdefault(dossier, Banque(pack, dossier))
        noms = sorted(n for n in b.sons if n == prefixe or re.match(re.escape(prefixe) + r"(_\d+)*$", n))
        if not noms:
            raise ValueError("Commun : %s/%s absent" % (dossier, prefixe))
        for son in noms:
            # la boucle de la sirène et du klaxon ne doit pas changer de niveau : même traitement que les autres boucles
            sortie.ajouter(genre, LES_DEUX, 0.0, son, preparer(b.lire(son), boucle))
            comptes[genre] = comptes.get(genre, 0) + 1
    # les chocs : CHOC_<matière> (veh_impact_<matière>_<force>_<variante>), la force dans « régime » (1 léger à 3 fort)
    b = banques.setdefault("common_vehicle", Banque(pack, "common_vehicle"))
    for son in sorted(b.sons):
        m = re.match(r"^veh_impact_([a-z_]+?)(?:_(\d))?_(\d+)$", son)
        if not m:
            continue
        genre = "CHOC_" + m.group(1).upper()
        force = float(m.group(2) or 1)
        sortie.ajouter(genre, LES_DEUX, force, son, preparer(b.lire(son), False))
        comptes[genre] = comptes.get(genre, 0) + 1
    journal.append("%-16s %s" % ("Commun", ", ".join("%s %d" % kv for kv in sorted(comptes.items()))))
    return sortie


def construire_circulation(pack, journal, deja):
    """Une banque par voiture du pack qui n'est pas une des 20 jouables (et la banque de trafic lointain) : pour la
    circulation (session S3). Moteur et échappement « d'usine » (stock), ou la famille la plus fournie."""
    sorties = []
    for dossier in sorted(os.listdir(pack)):
        if not dossier.startswith("vehicle_") or dossier.endswith("_LOD") or dossier.endswith("_LOD_Multi") or "_lod" in dossier.lower():
            continue
        if dossier in deja or dossier in ("vehicle_backfire", "vehicle_extras", "vehicle_nos", "vehicle_police", "vehicle_dekatora"):
            continue
        b = Banque(pack, dossier)
        if not b.existe():
            continue
        familles = {}
        for son in b.sons:
            m = re.match(r"^(.*?)(?:_(on|off))?_0*(\d+)(?:_rpm)?$", son)
            if m and int(m.group(3)) >= 300 and ("eng" in m.group(1).lower() or "exh" in m.group(1).lower()):
                familles.setdefault(m.group(1), 0)
                familles[m.group(1)] += 1
        def choisir(motcle):
            candidates = [f for f in familles if motcle in f.lower()]
            if not candidates:
                return None
            stock = [f for f in candidates if "stock" in f.lower()]
            return max(stock or candidates, key=lambda f: familles[f])
        moteur, echappement = choisir("eng"), choisir("exh")
        if not moteur and not echappement:
            continue
        ligne = {"Name": "CIRC_" + dossier[len("vehicle_"):], "banque": dossier, "moteur": moteur or echappement,
                 "echappement": echappement or moteur, "turbo": "", "soupape": "", "pets": "", "crepitements": "",
                 "limiteur": "", "compresseur": ""}
        try:
            sorties.append(construire_voiture(pack, ligne, journal))
        except ValueError as erreur:
            journal.append("CIRC %s ignorée : %s" % (dossier, erreur))
    # la banque de trafic lointain : un moteur par famille (régimes en milliers de tours)
    b = Banque(pack, "vehicle_LOD_traffic")
    if b.existe():
        familles = {}
        for son in b.sons:
            m = re.match(r"^(.*?)_(?:(\d+)k|(\d+)rpm|idle)$", son)
            if m:
                regime = float(m.group(2)) * 1000 if m.group(2) else (float(m.group(3)) if m.group(3) else RALENTI)
                familles.setdefault(m.group(1), []).append((son, regime))
        for famille, sons in sorted(familles.items()):
            sortie = Ecriture("CIRC_TRAFIC_" + famille)
            for son, regime in sons:
                x = preparer(b.lire(son), True)
                sortie.ajouter("MOTEUR", LES_DEUX, regime, son, x)
                sortie.ajouter("ECHAPPEMENT", LES_DEUX, regime, son, x)
            sorties.append(sortie)
            journal.append("%-16s vehicle_LOD_traffic %d boucles" % (sortie.nom, len(sons)))
    return sorties


# ---------------------------------------------------------------------------------------------------------------------
# Contrôle
# ---------------------------------------------------------------------------------------------------------------------

BOUCLES_SANS_REGIME = {"TURBO", "LIMITEUR", "COMPRESSEUR", "FREIN", "MECANIQUE", "JET", "FLAMME", "NITRO_BOUCLE", "VENT",
                       "PLUIE_FORTE", "PLUIE_FAIBLE", "SIRENE_BOUCLE", "VIBREUR", "FREIN_GRAVIER", "FREIN_ROCHE",
                       "GRAVIER_CAILLOUX", "TERRE_SECHE", "TERRE_MOUILLEE"}


def est_boucle(genre):
    return (genre in ("MOTEUR", "ECHAPPEMENT", "MOTEUR_LOIN", "ECHAPPEMENT_LOIN") or genre in BOUCLES_SANS_REGIME
            or genre.startswith("ROULEMENT_") or genre.startswith("GLISSE_") or genre.startswith("KLAXON_BOUCLE"))


def verifier(dossier):
    """Relit chaque banque : format, voix moteur et échappement par régime, raccords des boucles, niveaux."""
    erreurs, lignes, total = [], [], 0
    for fichier in sorted(f for f in os.listdir(dossier) if f.endswith(".hpbank")):
        chemin = os.path.join(dossier, fichier)
        total += os.path.getsize(chemin)
        version, taux, segments = lire_banque(chemin)
        if version != VERSION or taux != TAUX:
            erreurs.append("%s : version %d, %d Hz" % (fichier, version, taux))
        genres = {}
        pires = 0.0
        for genre, charge, regime, nom, e in segments:
            genres[genre] = genres.get(genre, 0) + 1
            if len(e) == 0:
                erreurs.append("%s : %s vide" % (fichier, nom))
                continue
            x = e.astype(np.float64) / 32768.0
            if est_boucle(genre):
                # le saut au raccord comparé aux pas voisins (32 échantillons de part et d'autre) : un raccord fait par
                # fondu est la suite naturelle du son (x[e-1] puis x[e]) ; un vrai clic est plusieurs fois plus grand
                voisins = max(float(np.max(np.abs(np.diff(x[-32:])))), float(np.max(np.abs(np.diff(x[:32]))))) + 1e-9
                s = min(saut_raccord(x), float(abs(x[0] - x[-1])) / voisins)
                pires = max(pires, s)
                if s > 2.0:
                    erreurs.append("%s : raccord audible dans %s (saut %.1f)" % (fichier, nom, s))
        if fichier != "Commun.hpbank":
            for g in ("MOTEUR", "ECHAPPEMENT"):
                if not any(s[0] == g and s[2] > 0 for s in segments):
                    erreurs.append("%s : aucune boucle %s par régime" % (fichier, g))
        lignes.append("%-34s %6.1f Mo  %4d sons  pire raccord %.2f  %s" % (fichier, os.path.getsize(chemin) / 1e6, len(segments), pires,
                                                                         " ".join("%s:%d" % kv for kv in sorted(genres.items()) if not kv[0].startswith("CHOC_"))))
    return erreurs, lignes, total


def main():
    analyse = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    analyse.add_argument("--pack", default=PACK_DEFAUT)
    analyse.add_argument("--sortie", default=SORTIE)
    analyse.add_argument("--seulement", default="", help="noms séparés par des virgules (Name du CSV, Commun, Circulation)")
    analyse.add_argument("--verifier", action="store_true")
    args = analyse.parse_args()

    if args.verifier:
        erreurs, lignes, total = verifier(args.sortie)
        print("\n".join(lignes))
        print("Total : %.1f Mo dans %s" % (total / 1e6, args.sortie))
        if erreurs:
            print("\n".join("ERREUR : " + e for e in erreurs))
            return 1
        print("VERT : banques lisibles, voix moteur et échappement, raccords des boucles sous le seuil")
        return 0

    if not os.path.isdir(args.pack):
        print("Pack introuvable : %s" % args.pack)
        return 1
    seulement = set(s.strip() for s in args.seulement.split(",") if s.strip())
    with open(CSV_VOITURES, encoding="utf-8-sig", newline="") as f:
        lignes = [l for l in csv.DictReader(f) if l["Name"] and l["banque"].strip()]
    journal = []
    for ligne in lignes:
        if seulement and ligne["Name"] not in seulement:
            continue
        construire_voiture(args.pack, ligne, journal).ecrire(args.sortie)
        print(journal[-1])
    if not seulement or "Commun" in seulement:
        construire_commun(args.pack, journal).ecrire(args.sortie)
        print(journal[-1])
    if not seulement or "Circulation" in seulement:
        deja = set(l["banque"] for l in lignes)
        n = len(journal)
        for sortie in construire_circulation(args.pack, journal, deja):
            sortie.ecrire(args.sortie)
        print("\n".join(journal[n:]))
    with open(os.path.join(args.sortie, "_journal.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(journal) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
