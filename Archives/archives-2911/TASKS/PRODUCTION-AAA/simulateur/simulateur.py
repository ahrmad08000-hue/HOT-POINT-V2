#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Simulateur de l'économie de POINT CHAUD (voleur).

Fiche : TASKS/PRODUCTION-AAA/05_voleur-economie.md, chose n° 1 de la section (j),
et section (b) B11 « gains d'une partie » ; socle L26, L27, L29, M1, M11.

Lancement, depuis ce dossier :
    python -I -B simulateur.py

Ce que fait le programme :
  1. il lit les tables proposées de ../tables/ (lots 04, 05 et 06 ; lot 02 pour le
     calibre des armes) ; si une table manque, il la cherche dans Data/ et le dit ;
  2. il cale le joueur « moyen » sur les hypothèses du lot 05 (EconomieCibles.csv :
     vies perdues, part du butin extraite, fins sans convoi) ;
  3. il simule des voleurs seuls (équipe moyenne de 2,5, L29), partie après partie,
     pour trois profils (prudent, moyen, bon), avec un tirage au hasard à graine fixe
     (le même résultat à chaque lancement) ;
  4. il applique M1 à chaque vie perdue (tout ce qu'on porte est perdu, sauf la poche
     sûre) et vérifie M11 (un joueur moyen n'est jamais à court plus de 2 parties de suite) ;
  5. il relance la simulation pour les options des deux conseils du premier passage
     (XP de l'extraction, argent sale), avec le même calage et la même graine ;
  6. il écrit RESULTAT.md à côté de lui (une page et demie). Il ne modifie AUCUNE table.

Python 3 standard, rien à installer, aucun accès au réseau.
"""

import csv
import math
import os
import random
import statistics
import sys
from collections import Counter, defaultdict

# =============================================================================
# 0. Réglages du programme (pas des règles du jeu)
# =============================================================================
GRAINE = 1511                 # graine fixe : même tirage, même résultat
NB_JOUEURS = 200              # voleurs simulés par profil (comme l'essai ECO.Simulation)
PARTIES_APRES_30 = 40         # parties jouées après le niveau 30 (pour voir l'argent qui dort)
PARTIES_MAX = 400             # arrêt de sécurité
PARTIES_CALAGE = 800          # parties par mesure pendant le calage
TOURS_CALAGE = 2
PAS_DICHOTOMIE = 9

ICI = os.path.dirname(os.path.abspath(__file__))
TABLES = os.path.normpath(os.path.join(ICI, "..", "tables"))
DATA = os.path.normpath(os.path.join(ICI, "..", "..", "..", "Data"))
SORTIE = os.path.join(ICI, "RESULTAT.md")

# =============================================================================
# 1. Hypothèses du simulateur (rien de cela n'est mesuré : non vérifié)
# =============================================================================
VOLEURS_PAR_PARTIE = 7            # socle : 7 voleurs au plus
VIES_SOCLE = 4                    # socle B ; Partie.csv (lot 01) si elle existe
DUREE_MIN = 45                    # 40 + 5 minutes (socle A)
FIN_PERIODES = (10, 20, 30, 45)   # dépôts possibles à 10:00, 20:00, 30:00, puis de 35:00 à 45:00
SUCCES = {1: 0.95, 2: 0.85, 3: 0.75, "G": 0.65}        # chance de prendre le butin d'un coup tenté
DISPO_LIEU_UNIQUE = {1: 0.90, 2: 0.75, 3: 0.60}        # lieu unique libre (pas pris par une autre équipe, pas en recharge)
DISPO_LIEU_MULTIPLE = 0.95
RISQUE_BASE = 0.04                # risque de perdre une vie par période, sans rien faire de spécial
RISQUE_COUP = {1: 0.10, 2: 0.18, 3: 0.28, "G": 0.35}   # en plus, selon le coup tenté dans la période
RISQUE_PORTE = 0.12               # en plus, si l'on porte encore du butin d'une période d'avant
FACTEUR_DERNIERE_PERIODE = 1.5    # la dernière période dure 15 min (30:00 à 45:00)
RISQUE_KIT_BASE = 0.20            # au seul kit de base : risque +20 %
FLAMMES_BASE = {1: 0, 2: 1, 3: 2, "G": 2}              # flammes du butin selon le lieu (+1 si alarme)
ATTENTE_PAR_VIE_MIN = 2.5         # minutes perdues par vie perdue (agonie, écran de retour)
DEPOT_SANS_CONVOI = 0.5           # resté en ville : chance d'avoir quand même déposé son dernier butin
PART_TEMPS_BONUS = 0.5            # dernier dépôt fait après 40:00 (temps bonus)
CONSOMMES = 0.5                   # soins et munitions rapportés par le convoi : la moitié a servi

# Partage « billets / objets » des lieux que Butin.csv (lot 04) ne détaille pas.
PARTAGE_DEFAUT = {
    "VILLA": (0.8, "ART"), "MUSEE": (1.0, "ART"), "ENTREPOT": (0.8, "ELECTRONIQUE"),
    "YACHT": (0.9, "OR"), "BANQUE_INTERNATIONALE": (0.3, "OR"), "FOURGON": (0.0, "ARGENT"),
    "TOUR_BUREAUX": (0.5, "ELECTRONIQUE"), "MARCHE": (0.1, "DIVERS"), "GARE": (0.2, "DIVERS"),
    "STATION": (0.1, "DIVERS"), "DISTRIBUTEUR": (0.0, "ARGENT"), "RESTAURANT_RAPIDE": (0.0, "ARGENT"),
    "BOUTIQUE": (0.5, "DIVERS"),
}
# Nombre de lieux sur la carte quand Lieux.csv n'en a pas (tableau maître du lot 04).
INSTANCES_DEFAUT = {"STATION": 2, "RESTAURANT_RAPIDE": 1, "APPARTEMENT": 99, "BOUTIQUE_RDC": 99}
# L28 : deux passages du fourgon (06:00 et 34:00), chacun braquable une fois. Le fourgon est un
# grand coup même si TypesLieux.csv met une_fois_par_partie à 0 (les passages sont au lot 08).
PASSAGES_GRAND_COUP = {"FOURGON": 2}

ORDRE_KIT = ("ARME", "GILET", "SOIN", "MUNITIONS", "PLAQUE", "SOIN")
OUTILS_EXCLUS = ("RADAR_POLICE", "COMPTEUR_BILLETS")

# Les trois profils. Le « moyen » est calé sur EconomieCibles.csv (lot 05) ;
# les deux autres en sont des variantes (hypothèses).
PROFILS = [
    ("prudent", dict(
        titre="Prudent",
        phrase="vise les lieux les plus sûrs, emporte peu (60 % du kit du lot 05), dépose son butin dès qu'il peut",
        coups=(3, 3), poids_choix=(2, 3, 3, 2), poids_n3=0.4, tente_grand_coup=0.3,
        bonus_succes=0.0, risque=0.75, depot_en_plus=0.15, convoi_en_plus=0.10,
        sans_alerte=0.35, budget_kit=0.6, budget_retour=0.6,
        retour=("SOIN", "MUNITIONS"), retours_en_stock=1, outil_max=150, marge=2.0,
        contrats=0.75, victoire=0.45, radar=0.5, releves=0.4, delivres=0.10,
        poids_contrats=(0.6, 0.3, 0.1))),
    ("moyen", dict(
        titre="Moyen",
        phrase="suit les hypothèses du lot 05 (EconomieCibles.csv) : kit et kit de retour de la bande, "
               "vies perdues, part extraite et fins sans convoi calées",
        coups=(3, 4), poids_choix=(4, 3, 2, 1), poids_n3=1.0, tente_grand_coup=0.5,
        bonus_succes=0.0, risque=1.0, depot_en_plus=0.0, convoi_en_plus=0.0,
        sans_alerte=0.25, budget_kit=1.0, budget_retour=1.0,
        retour=("GILET", "SOIN", "MUNITIONS"), retours_en_stock=2, outil_max=400, marge=1.0,
        contrats=1.0, victoire=0.5, radar=1.0, releves=0.6, delivres=0.15,
        poids_contrats=(0.4, 0.4, 0.2))),
    ("bon", dict(
        titre="Bon",
        phrase="vise les plus gros lieux, emporte beaucoup (2 fois le kit du lot 05), se fait peu prendre",
        coups=(4, 4), poids_choix=(6, 3, 1, 1), poids_n3=1.2, tente_grand_coup=0.8,
        bonus_succes=0.07, risque=0.6, depot_en_plus=0.10, convoi_en_plus=0.05,
        sans_alerte=0.35, budget_kit=2.0, budget_retour=2.0,
        retour=("ARME", "GILET", "SOIN", "MUNITIONS", "PLAQUE"), retours_en_stock=2, outil_max=600,
        marge=0.5, contrats=1.15, victoire=0.6, radar=2.0, releves=0.8, delivres=0.25,
        poids_contrats=(0.2, 0.4, 0.4))),
]

# Cibles du deuxième passage (consigne du chef, 16/11 ; L26 et la fiche 05 B11 s'y alignent).
CIBLE_N12 = (12, 16)                      # parties pour le niveau 12 (joueur moyen, joueur du milieu)
CIBLE_N30 = (60, 70)                      # parties pour le niveau 30
CIBLE_GARAGE = (60, 70)                   # parties pour le garage complet (10 voitures)
CIBLE_COURT = 0.02                        # M11 : à court dans moins de 2 % des parties
CIBLE_ARME = 0.25                         # arme voulue remplacée ou absente : moins d'une partie sur 4
TOLERANCE = 0.25                          # ± 25 % (essai ECO.Simulation)
TOLERANCE_XP = 0.20                       # ± 20 % (fiche 06 B1)

# Chiffres du premier passage (16/11, 0 h 10, tables d'avant les corrections du lot 04), pour comparer.
PREMIER = dict(n12="11", n30="50", garage="pas en 84", court="0,5 %", serie="0 / 1", perdu="52,1 %",
               arme="60 % (bande C)", xp="1 964", n30_profils="49 / 50 / 39", reste="244 $",
               garage_profils="81 / pas en 84 / 72")
# Réglages du premier passage, pour écrire « avant → maintenant ».
AVANT = dict(xp_par_niveau=200, partie_moyenne_xp=1550, voitures="500 à 7 600 $ (29 800 $ en tout)",
             kit_c=525, kit_d=790, butin="1 200 / 2 100 / 4 650 / 7 250 $")

# Achats du tableau de la fiche 05 (B11), repris en section 4.
ACHATS_FICHE = ("GILET_CIVIL_1", "ARME_PISTOLET_LOURD_V", "ARME_MITRAILLETTE_V", "VOITURE_car_047", "VOITURE_car_017",
                "ARME_FUSIL_ASSAUT_V", "GILET_CIVIL_3", "RADAR_POLICE", "ARME_MITRAILLEUSE_V",
                "VOITURE_Cotes_Legend", "VOITURE_car_016")

# Options essayées pour les deux conseils du premier passage (XP de l'extraction, argent sale).
# Chaque option change seulement ce qui est écrit ; tout le reste vient des tables.
VARIANTES = (
    ("XP : +300 à chaque extraction (règle du premier passage)",
     dict(xp_extraction_suite="EXTRACTION", extraction_suite_min=0.0)),
    ("XP : +300 la première, puis +300 par extraction d'au moins 200 $",
     dict(xp_extraction_suite=300.0)),
    ("Receleur tout en propre (règle du premier passage)",
     dict(receleur_sale=0.0)),
    ("Receleur tout en propre, armes du marché noir des niveaux 10 et plus × 0,6",
     dict(receleur_sale=0.0, armes_10=0.6)),
)

# =============================================================================
# 2. Lecture des tables
# =============================================================================
LUES = []        # (source, nombre de lignes)
REMARQUES = []   # tables manquantes, valeurs prises ailleurs, exclusions
ECARTS = []      # désaccords entre tables


def nombre(x, defaut=0.0):
    try:
        return float(str(x).strip().replace(",", "."))
    except (TypeError, ValueError):
        return defaut


def lire(lot, nom, obligatoire=True):
    chemin = os.path.join(TABLES, lot, nom)
    source = "tables/%s/%s" % (lot, nom)
    if not os.path.isfile(chemin):
        repli = os.path.join(DATA, nom)
        if os.path.isfile(repli):
            REMARQUES.append("`%s` absente de `tables/%s/` : lue dans `Data/%s` à la place." % (nom, lot, nom))
            chemin, source = repli, "Data/" + nom
        else:
            REMARQUES.append("`%s` absente de `tables/%s/` et de `Data/`." % (nom, lot))
            if obligatoire:
                sys.exit("Table introuvable : %s (ni tables/%s, ni Data/)" % (nom, lot))
            return None
    with open(chemin, encoding="utf-8-sig", newline="") as f:
        lignes = list(csv.DictReader(f))
    LUES.append((source, len(lignes)))
    return lignes


def kv(lignes, colonne="valeur"):
    return {l["Name"]: l.get(colonne, "") for l in lignes}


class Lieu:
    __slots__ = ("type", "niveau", "sec", "grand", "bmin", "bmax", "moy", "instances",
                 "part_objets", "famille", "passages")


class Article:
    __slots__ = ("code", "cat", "niveau", "prix", "monnaie", "objet", "kit", "nom", "marchand")


class Regles:
    """Tout ce que le programme a lu, rangé."""


R = Regles()


def charger():
    # ---- lot 04 : lieux et butin
    types04 = lire("04", "TypesLieux.csv")
    butin04 = lire("04", "Butin.csv")
    objets04 = lire("04", "SacObjets.csv")
    lieux04 = lire("04", "Lieux.csv")
    distrib = lire("04", "VilleNeuve/Distributeurs_VilleNeuve.csv", obligatoire=False)
    # ---- lot 05 : boutique, salon, blanchiment, cibles
    boutique = lire("05", "Boutique.csv")
    salon05 = kv(lire("05", "Salon.csv"))
    blanch = kv(lire("05", "Blanchiment.csv"))
    cibles = lire("05", "EconomieCibles.csv")
    sac05 = lire("05", "Sac.csv")
    radar = kv(lire("05", "Radar.csv"))
    lire("05", "Filieres.csv")
    # ---- lot 06 : expérience (une seule Salon.csv depuis le 16/11 : tables/05)
    progression = kv(lire("06", "Progression.csv"))
    experience = lire("06", "Experience.csv")
    contrats = lire("06", "Contrats.csv")
    # ---- lot 02 : calibre des armes ; lot 01 : vies
    armes02 = lire("02", "Armes.csv", obligatoire=False)
    partie01 = lire("01", "Partie.csv", obligatoire=False)

    # ---- vies (lot 01)
    R.vies = VIES_SOCLE
    if partie01:
        v = kv(partie01).get("vies")
        if v:
            R.vies = int(nombre(v, VIES_SOCLE))
    else:
        REMARQUES.append("Vies par partie : %d, prises du socle B et de la fiche 01 (la table `Partie.csv` "
                         "n'existe pas encore)." % R.vies)

    # ---- salon et plafond (propriétaire : lot 05, L24 et F2)
    R.plafond_base = nombre(salon05["plafond_base"])
    R.plafond_par_niveau = nombre(salon05["plafond_par_niveau"])
    R.plafond_max = nombre(salon05["plafond_max"])
    R.remise_pct = nombre(salon05.get("remise_etat_pct", 10))
    R.propre_depart = nombre(salon05.get("argent_propre_depart", 500))
    R.sale_depart = nombre(salon05.get("argent_sale_depart", 0))
    R.radar_au_plafond = nombre(salon05.get("radar_au_plafond", 0)) > 0

    # ---- blanchiment et receleur
    R.comm_base = nombre(blanch["commission_base_pct"])
    R.comm_flamme = nombre(blanch["commission_par_flamme_pct"])
    R.comm_max = nombre(blanch["commission_max_pct"])
    R.comm_spec = nombre(blanch["filiere_specialisee_points"])
    R.tranche_max = nombre(blanch["tranche_max"])
    R.tranches = nombre(blanch["tranches_simultanees"])
    R.cote_amp = nombre(blanch["cote_amplitude_pct"]) / 100.0
    R.filieres_ouvertes = nombre(blanch["filieres_ouvertes"])
    R.flammes_max = int(nombre(blanch["flammes_max"]))
    R.flamme_forcer = int(nombre(blanch["flamme_forcer"]))
    # part du prix du receleur payée en argent sale (0 si la ligne n'existe pas : tout en propre)
    R.receleur_sale = nombre(blanch.get("receleur_part_sale_pct", 0)) / 100.0
    R.radar_max = int(nombre(radar.get("emportes_max", 1)))
    R.bonus_extraction = nombre(sac05[0].get("extraction_bonus_pct", 25)) / 100.0 if sac05 else 0.25

    # ---- expérience (lot 06)
    R.xp_base = nombre(progression["xp_base"])
    R.xp_par_niveau = nombre(progression["xp_par_niveau"])
    R.niveau_max = int(nombre(progression["niveau_max"]))
    R.temps_xp_min = nombre(progression["temps_xp_par_min"])
    R.temps_xp_max = nombre(progression["temps_xp_max"])
    R.victoire_pct = nombre(progression["victoire_bonus_pct"]) / 100.0
    R.bonus_max = nombre(progression.get("bonus_cumul_max_pct", 60)) / 100.0
    R.xp_partie_ref = nombre(progression.get("partie_moyenne_xp", 1550))
    xp = {l["Name"]: l for l in experience}
    R.xp_butin = nombre(xp["BUTIN_EXTRAIT"]["xp"])
    R.xp_sans_alerte = nombre(xp["COUP_SANS_ALERTE"]["xp_pct"]) / 100.0
    R.xp_extraction = nombre(xp["EXTRACTION"]["xp"])
    # extractions suivantes de la même partie : ligne EXTRACTION_SUIVANTE si elle existe, avec un
    # dépôt minimal (Progression.csv, extraction_suivante_min) ; sinon chacune vaut EXTRACTION
    if "EXTRACTION_SUIVANTE" in xp:
        R.xp_extraction_suite = nombre(xp["EXTRACTION_SUIVANTE"]["xp"])
        R.extraction_suite_min = nombre(progression.get("extraction_suivante_min", 0))
    else:
        R.xp_extraction_suite = R.xp_extraction
        R.extraction_suite_min = 0.0
    R.xp_releve = nombre(xp["ALLIE_RELEVE"]["xp"])
    R.xp_delivre = nombre(xp["ALLIE_DELIVRE"]["xp"])
    R.xp_semee = {2: nombre(xp["POLICE_SEMEE_P2"]["xp"]), 3: nombre(xp["POLICE_SEMEE_P3"]["xp"])}
    calculer_seuils()
    REMARQUES.append("`Experience.csv` : +%s XP à la première extraction de la partie, puis +%s XP par "
                     "extraction suivante qui dépose au moins %s $ (dépôts de 10:00, 20:00, 30:00, fin ; le "
                     "départ avec le convoi compte comme une extraction)."
                     % (nb(R.xp_extraction), nb(R.xp_extraction_suite), nb(R.extraction_suite_min)))
    if R.receleur_sale > 0:
        REMARQUES.append("`Blanchiment.csv` : le receleur paie %s de son prix en argent sale froid (0 flamme), "
                         "le reste en propre." % pct(R.receleur_sale))

    # ---- contrats du jour (voleur)
    R.contrats = {"FACILE": [], "MOYEN": [], "DIFFICILE": []}
    for c in contrats:
        if c["camp"] == "VOLEUR" and c["difficulte"] in R.contrats:
            R.contrats[c["difficulte"]].append((nombre(c["recompense_xp"]), nombre(c["recompense_propre"])))

    # ---- bandes (EconomieCibles.csv)
    R.bandes = []
    for c in cibles:
        R.bandes.append(dict(
            nom=c["Name"], niveau_min=int(nombre(c["niveau_min"])), niveau_max=int(nombre(c["niveau_max"])),
            butin=nombre(c["butin_pris_equipe"]), equipe=nombre(c["equipe_moyenne"]),
            part_extraite=nombre(c["part_extraite_pct"]) / 100.0, contrats=nombre(c["contrats"]),
            kit_complet=nombre(c["kit_complet"]), kit_retour=nombre(c["kit_retour"]),
            vies=nombre(c["vies_perdues"]), fin_sans_convoi=nombre(c["fin_sans_convoi_pct"]) / 100.0,
            kit_perdu=nombre(c["kit_complet_perdu_pct"]) / 100.0,
            revenu_kit_base=nombre(c["revenu_kit_base_pct"]) / 100.0,
            consommables=nombre(c["consommables"]), voiture_rang=int(nombre(c["voiture_rang"])),
            destruction=nombre(c["destruction_pct"]) / 100.0, radar_freq=nombre(c["radar_frequence"])))
    R.bandes.sort(key=lambda b: b["niveau_min"])
    R.bande_du_niveau = {}
    for n in range(1, R.niveau_max + 1):
        choix = R.bandes[-1]
        for b in R.bandes:
            if b["niveau_min"] <= n <= b["niveau_max"]:
                choix = b
                break
        R.bande_du_niveau[n] = choix
    R.equipes = VOLEURS_PAR_PARTIE / R.bandes[0]["equipe"]

    # ---- calibres (lot 02)
    R.calibres = {}
    if armes02:
        R.calibres = {a["Name"]: a.get("calibre", "LEGER") for a in armes02}
    else:
        REMARQUES.append("`Armes.csv` (lot 02) absente : toutes les armes prennent des munitions légères.")

    # ---- boutique (voleur)
    R.articles = {}
    for a in boutique:
        if a["camp"] not in ("VOLEUR", "TOUS"):
            continue
        x = Article()
        x.code, x.cat, x.niveau = a["Name"], a["categorie"], int(nombre(a["niveau"]))
        x.prix, x.monnaie, x.objet = nombre(a["prix"]), a["monnaie"], a["objet"]
        x.kit, x.nom, x.marchand = a["kit"].strip() == "1", a["nom"], a.get("marchand", "")
        R.articles[x.code] = x
    R.voitures = sorted([a for a in R.articles.values() if a.cat == "VOITURE"], key=lambda a: a.prix)
    R.voiture_depart = next(a.code for a in R.voitures if a.kit)
    R.voitures_achat = [a for a in R.voitures if not a.kit]
    R.radar = R.articles.get("RADAR_POLICE")
    R.gilet_min = min(a.prix for a in R.articles.values() if a.cat == "GILET" and not a.kit)
    R.cache_debloques = {}

    # ---- objets : valeurs et familles, une seule table depuis le 16/11 (tables/04/SacObjets.csv, L27, F6)
    val04 = {o["Name"]: o for o in objets04}
    fam04 = {o["Name"]: (o.get("famille") or "").strip() for o in objets04}
    sans_famille = sorted(n for n in val04 if not fam04[n] and nombre(val04[n]["butin"]) == 1)
    if sans_famille:
        ECARTS.append("Objets de butin sans `famille` dans `tables/04/SacObjets.csv` (comptés DIVERS) : "
                      + ", ".join("`%s`" % m for m in sans_famille) + ".")

    # ---- partage billets / objets de chaque type de lieu, d'après Butin.csv
    types = {t["Name"]: t for t in types04}
    objectifs_carte = {}
    for l in lieux04:
        if l.get("objectifs") and l["type"] not in objectifs_carte:
            objectifs_carte[l["type"]] = l["objectifs"]
    par_type = defaultdict(list)
    for b in butin04:
        par_type[b["lieu"]].append(b)
    partage, total_butin = {}, {}
    for typ, rangs in par_type.items():
        texte = (types.get(typ, {}).get("objectifs") or objectifs_carte.get(typ, ""))
        compte = Counter(o for o in texte.split(";") if o)
        billets = objets = 0.0
        familles = Counter()
        # une ligne « de jour » qui a sa jumelle « de nuit » (même objectif) compte pour moitié
        quand_par_objectif = defaultdict(set)
        for b in rangs:
            if b.get("quand") and b["categorie"] == "PIECES":
                quand_par_objectif[b["objectif"]].add(b["quand"])
        for b in rangs:
            n = compte.get(b["objectif"], 0) or 1
            jumelle = b.get("quand") and len(quand_par_objectif.get(b["objectif"], ())) > 1
            poids = n * nombre(b["chance_pct"]) / 100.0 * (0.5 if jumelle else 1.0)
            qte = (nombre(b["quantite_min"]) + nombre(b["quantite_max"])) / 2.0
            if b["categorie"] == "PIECES":
                billets += poids * qte
            elif b["categorie"] == "OBJET":
                o = val04.get(b["objet"])
                if not o or nombre(o["butin"]) != 1:
                    continue            # soins, badge : de l'équipement trouvé, pas du butin
                v = poids * qte * (nombre(o["valeur_min"]) + nombre(o["valeur_max"])) / 2.0
                fam = fam04.get(b["objet"]) or "DIVERS"
                if fam == "ARGENT":
                    billets += v
                else:
                    objets += v
                    familles[fam] += v
        if billets + objets > 0:
            partage[typ] = (objets / (billets + objets), familles.most_common(1)[0][0] if familles else "DIVERS")
            total_butin[typ] = billets + objets
    REMARQUES.append("Armes et munitions trouvées dans les lieux (`Butin.csv`, catégories ARME et MUNITIONS) "
                     "ne sont pas comptées : ce sont des objets trouvés, pas du butin en dollars.")

    # ---- lieux du tableau maître
    instances = Counter(l["type"] for l in lieux04 if l.get("carte") == "L_VilleNeuve")
    grappes = len({d["grappe"] for d in distrib}) if distrib else 14
    R.lieux = []
    exclus = []
    sans_partage = []
    for t in types04:
        typ = t["Name"]
        bmin, bmax = nombre(t["butin_min"]), nombre(t["butin_max"])
        niv = int(nombre(t["niveau_requis"]))
        if bmax <= 0:
            continue
        if niv < 1:
            exclus.append(typ)
            continue
        l = Lieu()
        l.type, l.niveau, l.sec = typ, niv, int(nombre(t["securite"]))
        l.grand = l.sec >= 3 and (int(nombre(t["une_fois_par_partie"])) == 1 or typ in PASSAGES_GRAND_COUP)
        l.bmin, l.bmax, l.moy = bmin, bmax, (bmin + bmax) / 2.0
        n = instances.get(typ, 0)
        if not n:
            n = grappes if typ == "DISTRIBUTEUR" else INSTANCES_DEFAUT.get(typ, 1)
        l.instances = n
        l.passages = PASSAGES_GRAND_COUP.get(typ, 1)
        if typ in partage:
            l.part_objets, l.famille = partage[typ]
        else:
            l.part_objets, l.famille = PARTAGE_DEFAUT.get(typ, (0.5, "DIVERS"))
            sans_partage.append(typ)
        R.lieux.append(l)
        if typ in total_butin and not (bmin * 0.999 <= total_butin[typ] <= bmax * 1.001):
            ECARTS.append("`Butin.csv` donne en moyenne %s $ pour `%s`, hors de sa fourchette %s-%s $ de "
                          "`TypesLieux.csv` (le programme tire le total dans la fourchette de `TypesLieux.csv` "
                          "et ne prend dans `Butin.csv` que le partage billets / objets)."
                          % (nb(total_butin[typ]), typ, nb(bmin), nb(bmax)))
    if exclus:
        REMARQUES.append("Lieux de `TypesLieux.csv` laissés de côté (niveau requis 0, retirés de la carte) : "
                         + ", ".join("`%s`" % e for e in exclus) + ".")
    if sans_partage:
        REMARQUES.append("Partage billets / objets supposé (absent de `Butin.csv`) pour : "
                         + ", ".join("`%s`" % e for e in sans_partage) + ".")
    REMARQUES.append("La salle des scellés (reprendre le butin saisi) n'est pas simulée.")
    R.accessibles = {}
    for n in range(1, R.niveau_max + 1):
        acc = [l for l in R.lieux if l.niveau <= n]
        R.accessibles[n] = (sorted([l for l in acc if not l.grand], key=lambda l: -l.moy),
                            [l for l in acc if l.grand])

    # ---- cadence des contrats du joueur moyen, calée sur la colonne `contrats` (en $ propres)
    poids = PROFILS[1][1]["poids_contrats"]
    esp = 0.0
    for w, dif in zip(poids, ("FACILE", "MOYEN", "DIFFICILE")):
        liste = R.contrats[dif]
        if liste:
            esp += w * sum(p for _, p in liste) / len(liste)
    R.esp_contrat_propre = esp
    for b in R.bandes:
        b["p_contrat"] = min(1.0, b["contrats"] / esp) if esp > 0 else 0.0


def calculer_seuils():
    R.seuils = {1: 0.0}
    total = 0.0
    for n in range(1, R.niveau_max):
        total += R.xp_base + R.xp_par_niveau * (n - 1)
        R.seuils[n + 1] = total


def plafond(niveau):
    return min(R.plafond_max, R.plafond_base + R.plafond_par_niveau * (niveau - 1))


def commission_pct(flammes, specialisee=False):
    c = min(R.comm_max, R.comm_base + R.comm_flamme * flammes)
    if specialisee:
        c -= R.comm_spec
    return max(0.0, c)


def debloques(cat, niveau):
    cle = (cat, niveau)
    if cle not in R.cache_debloques:
        R.cache_debloques[cle] = sorted(
            [a for a in R.articles.values() if a.cat == cat and not a.kit and a.niveau <= niveau
             and a.code not in OUTILS_EXCLUS], key=lambda a: -a.prix)
    return R.cache_debloques[cle]


def remplir(niveau, budget, ordre):
    """Choisit, dans l'ordre des catégories, l'article le plus cher qui tient dans le budget."""
    choix, reste, calibre = [], budget, "LEGER"
    for cat in ordre:
        for a in debloques(cat, niveau):
            if cat == "MUNITIONS" and a.objet != calibre:
                continue
            if a.prix <= reste + 1e-9 and a not in choix:
                choix.append(a)
                reste -= a.prix
                if cat == "ARME":
                    calibre = R.calibres.get(a.objet, "LEGER")
                break
    return choix


def choisir_outil(niveau, prix_max, plaf):
    for a in debloques("OUTIL", niveau):
        if a.prix <= prix_max and a.prix <= plaf / 2.0:
            return a
    return None


def valeur(liste):
    return sum(a.prix for a in liste)


# =============================================================================
# 3. Une partie (le terrain) : coups, vies perdues, dépôts, convoi
# =============================================================================
class Part:
    __slots__ = ("valeur", "objets", "flammes", "famille", "alerte")

    def __init__(self, v, o, f, fam, a):
        self.valeur, self.objets, self.flammes, self.famille, self.alerte = v, o, f, fam, a


class Resultat:
    __slots__ = ("pris_equipe", "pris", "extrait", "extrait_bonus", "depots", "pertes", "fin", "minutes",
                 "extractions", "xp_butin", "xp_butin_sa", "xp_semee", "perdu_butin", "reussis",
                 "xp", "contrat_xp", "contrat_propre", "victoire", "grand_coup", "xp_parts", "xp_extr")

    def __init__(self):
        self.pris_equipe = self.pris = self.extrait = self.extrait_bonus = 0.0
        self.depots = []
        self.pertes = 0
        self.fin = ""
        self.minutes = 0.0
        self.extractions = 0
        self.xp_butin = self.xp_butin_sa = self.xp_semee = self.perdu_butin = 0.0
        self.reussis = 0
        self.xp = self.contrat_xp = self.contrat_propre = 0.0
        self.victoire = False
        self.grand_coup = False
        self.xp_parts = None
        self.xp_extr = 0.0


def poisson(lam, rng):
    if lam <= 0:
        return 0
    seuil, k, p = math.exp(-lam), 0, 1.0
    while True:
        p *= rng.random()
        if p <= seuil:
            return k
        k += 1


def choisir_coups(niveau, prof, rng):
    k = rng.randint(prof["coups"][0], prof["coups"][1])
    normaux, grands = R.accessibles[niveau]
    coups = []
    if grands and rng.random() < prof["tente_grand_coup"]:
        g = max(grands, key=lambda l: l.moy * min(1.0, l.passages / R.equipes))
        if rng.random() < min(1.0, g.passages / R.equipes):
            coups.append(g)
    utilises = Counter()
    essais = 0
    while len(coups) < k and essais < 30:
        essais += 1
        cand = [l for l in normaux if utilises[l.type] < l.instances][:len(prof["poids_choix"])]
        if not cand:
            break
        poids = [w * (prof["poids_n3"] if l.sec >= 3 else 1.0) for w, l in zip(prof["poids_choix"], cand)]
        l = rng.choices(cand, weights=poids)[0]
        dispo = DISPO_LIEU_UNIQUE[min(3, l.sec)] if l.instances == 1 else DISPO_LIEU_MULTIPLE
        if rng.random() < dispo:
            coups.append(l)
            utilises[l.type] += 1
        else:
            utilises[l.type] = l.instances      # pris par une autre équipe, ou en recharge
    return coups


def deposer(r, porte, final, rng):
    """Dépose le butin porté ; compte l'extraction et son XP (première, puis suivantes au-dessus du minimum)."""
    bonus = final and rng.random() < PART_TEMPS_BONUS
    montant = 0.0
    for x in porte:
        billets = x.valeur * (1.0 - x.objets) * ((1.0 + R.bonus_extraction) if bonus else 1.0)
        objets = x.valeur * x.objets
        r.depots.append((billets, objets, x.flammes, x.famille))
        r.extrait += x.valeur
        r.extrait_bonus += billets + objets
        montant += billets + objets
        if x.alerte:
            r.xp_butin += R.xp_butin * (billets + objets)
        else:
            r.xp_butin_sa += R.xp_butin * (billets + objets)
    if r.extractions == 0:
        r.xp_extr += R.xp_extraction
    elif montant + 1e-9 >= R.extraction_suite_min:
        r.xp_extr += R.xp_extraction_suite
    r.extractions += 1


def jouer_partie(niveau, prof, cal, bande, rng, force_kit=1.0):
    r = Resultat()
    coups = choisir_coups(niveau, prof, rng)
    rng.shuffle(coups)
    n = len(coups)
    periodes = [[], [], [], []]
    for j, l in enumerate(coups):
        periodes[min(3, (j * 4) // max(1, n))].append(l)
        if l.grand:
            r.grand_coup = True
    facteur_butin = bande["revenu_kit_base"] + (1.0 - bande["revenu_kit_base"]) * force_kit
    facteur_risque = cal["m"] * prof["risque"] * (1.0 + RISQUE_KIT_BASE * (1.0 - force_kit))
    p_depot = min(0.98, cal["d"] + prof["depot_en_plus"])
    p_convoi = min(0.98, cal["c"] + prof["convoi_en_plus"])
    porte = []
    equipe = bande["equipe"]
    for p in range(4):
        porte_avant = bool(porte)
        risque_coup = 0.0
        alertes = []
        for l in periodes[p]:
            cle = "G" if l.grand else min(3, l.sec)
            if RISQUE_COUP[cle] > risque_coup:
                risque_coup = RISQUE_COUP[cle]
            if rng.random() < min(0.98, SUCCES[cle] + prof["bonus_succes"]):
                pris = rng.uniform(l.bmin, l.bmax) * facteur_butin
                alerte = rng.random() >= prof["sans_alerte"]
                fl = min(R.flammes_max, FLAMMES_BASE[cle] + (R.flamme_forcer if alerte else 0))
                porte.append(Part(pris / equipe, l.part_objets, fl, l.famille, alerte))
                r.pris_equipe += pris
                r.pris += pris / equipe
                r.reussis += 1
                if alerte:
                    alertes.append(cle)
        lam = facteur_risque * (RISQUE_BASE + risque_coup + (RISQUE_PORTE if porte_avant else 0.0))
        if p == 3:
            lam *= FACTEUR_DERNIERE_PERIODE
        k = min(poisson(lam, rng), R.vies - r.pertes)
        if k > 0:
            # M1 : tout ce qu'on porte est perdu (le butin ici ; l'équipement : voir la suite de la partie)
            r.perdu_butin += sum(x.valeur for x in porte)
            porte = []
            r.pertes += k
            if r.pertes >= R.vies:
                r.fin = "ELIMINE"
                r.minutes = max(0.0, FIN_PERIODES[p] - ATTENTE_PAR_VIE_MIN * (R.vies - 1))
                break
        else:
            for cle in alertes:
                palier = 2 if cle == 2 else (3 if cle in (3, "G") else 0)
                r.xp_semee += R.xp_semee.get(palier, 0.0)
        if p < 3:
            if porte and rng.random() < p_depot:
                deposer(r, porte, False, rng)
                porte = []
        else:
            if rng.random() < p_convoi:
                r.fin = "CONVOI"
                deposer(r, porte, True, rng)        # le départ avec le convoi compte comme une extraction
            else:
                r.fin = "EN_VILLE"
                if porte and rng.random() < DEPOT_SANS_CONVOI:
                    deposer(r, porte, True, rng)
                else:
                    r.perdu_butin += sum(x.valeur for x in porte)
            porte = []
    if r.fin != "ELIMINE":
        r.minutes = max(0.0, DUREE_MIN - ATTENTE_PAR_VIE_MIN * r.pertes)
    # ---- expérience de la partie (lot 06)
    r.victoire = rng.random() < prof["victoire"]
    v = R.victoire_pct if r.victoire else 0.0
    xp_temps = min(R.temps_xp_max, R.temps_xp_min * r.minutes)
    xp_equipe = poisson(prof["releves"], rng) * R.xp_releve + poisson(prof["delivres"], rng) * R.xp_delivre
    xp_extr = r.xp_extr
    xp_autres = r.xp_butin + xp_extr + r.xp_semee + xp_temps + xp_equipe
    xp_butin_seul = r.xp_butin + r.xp_butin_sa * (1.0 + min(R.bonus_max, R.xp_sans_alerte))
    r.xp = xp_autres * (1.0 + v) + r.xp_butin_sa * (1.0 + min(R.bonus_max, R.xp_sans_alerte + v))
    xp_victoire = r.xp - (xp_butin_seul + xp_extr + r.xp_semee + xp_temps + xp_equipe)
    # ---- contrat du jour
    if rng.random() < min(1.0, bande["p_contrat"] * prof["contrats"]):
        dif = rng.choices(("FACILE", "MOYEN", "DIFFICILE"), weights=prof["poids_contrats"])[0]
        if R.contrats[dif]:
            gx, gp = rng.choice(R.contrats[dif])
            r.contrat_xp, r.contrat_propre = gx, gp
    r.xp += r.contrat_xp
    r.xp_parts = (xp_butin_seul, xp_extr, xp_temps, r.xp_semee, xp_equipe, xp_victoire, r.contrat_xp)
    return r


# =============================================================================
# 4. Calage du joueur moyen sur EconomieCibles.csv
# =============================================================================
def mesurer(i_bande, cal, n=PARTIES_CALAGE):
    bande = R.bandes[i_bande]
    prof = PROFILS[1][1]
    niveau = (bande["niveau_min"] + bande["niveau_max"]) // 2
    rng = random.Random(GRAINE * 31 + i_bande)
    pertes = pris = extrait = vivants = en_ville = 0.0
    for _ in range(n):
        r = jouer_partie(niveau, prof, cal, bande, rng)
        pertes += r.pertes
        pris += r.pris
        extrait += r.extrait
        if r.fin != "ELIMINE":
            vivants += 1
        if r.fin == "EN_VILLE":
            en_ville += 1
    return dict(vies=pertes / n, part=(extrait / pris) if pris else 0.0, vivant=vivants / n,
                en_ville=en_ville / n)


def dichotomie(f, cible, bas, haut):
    fb, fh = f(bas), f(haut)
    if cible <= fb:
        return bas, False
    if cible >= fh:
        return haut, False
    for _ in range(PAS_DICHOTOMIE):
        milieu = (bas + haut) / 2.0
        if f(milieu) < cible:
            bas = milieu
        else:
            haut = milieu
    return (bas + haut) / 2.0, True


def caler():
    R.calages = []
    for i, b in enumerate(R.bandes):
        cal = {"m": 1.0, "d": 0.5, "c": 0.7}
        ok_m = ok_d = True
        for _ in range(TOURS_CALAGE):
            cal["m"], ok_m = dichotomie(lambda m: mesurer(i, dict(cal, m=m))["vies"], b["vies"], 0.02, 8.0)
            cal["d"], ok_d = dichotomie(lambda d: mesurer(i, dict(cal, d=d))["part"], b["part_extraite"], 0.0, 0.98)
            mes = mesurer(i, cal)
            cal["c"] = min(0.98, max(0.0, 1.0 - b["fin_sans_convoi"] / max(1e-9, mes["vivant"])))
        mes = mesurer(i, cal)
        R.calages.append(dict(cal=cal, mes=mes, ok_m=ok_m, ok_d=ok_d))


# =============================================================================
# 5. L'économie d'un joueur, partie après partie
# =============================================================================
CLES_ACHATS = []   # rempli après la lecture


class Joueur:
    def __init__(self):
        self.niveau = 1
        self.xp = 0.0
        self.sale = R.sale_depart
        self.propre = R.propre_depart
        self.flammes_sale = 0.0
        self.reserve = Counter()
        self.voitures = {R.voiture_depart}
        self.a_reparer = set()
        self.capacite = 0.0
        self.atteint = {1: 0}
        self.premier_achat = {}
        self.abordable = {}
        self.parties = []
        self.serie = 0
        self.series = []
        self.negatif = 0
        self.niveau30_partie = None
        self.collection_partie = None
        self.c = Counter()

    # ---- argent
    def taux(self):
        return 1.0 - commission_pct(self.flammes_sale) / 100.0

    def portefeuille(self):
        return self.propre + self.sale * self.taux()

    def ajouter_sale(self, montant, flammes):
        total = self.sale + montant
        if total > 0:
            self.flammes_sale = (self.flammes_sale * self.sale + flammes * montant) / total
        self.sale = total

    def blanchir(self, besoin, garder=0.0):
        if besoin <= 0:
            return
        taux = self.taux()
        dispo = min(self.sale - garder, self.capacite)
        if dispo <= 0:
            return
        s = min(dispo, besoin / taux)
        self.sale -= s
        self.capacite -= s
        self.propre += s * taux
        self.c["commissions"] += s * (1.0 - taux)

    def payer(self, prix, monnaie, garder=0.0):
        if prix <= 0:
            return True
        if monnaie == "SALE":
            if self.sale + 1e-9 >= prix:
                self.sale = max(0.0, self.sale - prix)
                return True
            return False
        if self.propre + 1e-9 < prix:
            self.blanchir(prix - self.propre, garder)
        if self.propre + 1e-9 >= prix:
            self.propre = max(0.0, self.propre - prix)
            return True
        return False

    def acheter(self, a, n_partie, garder=0.0):
        if self.payer(a.prix, a.monnaie, garder):
            self.premier_achat.setdefault(a.code, n_partie)
            self.c["achats"] += a.prix
            if a.monnaie == "SALE":
                self.c["achats_sale"] += a.prix
            return True
        return False

    def obtenir(self, a, niveau, n_partie):
        """Prend l'article dans la réserve, sinon l'achète, sinon un moins cher de la même catégorie."""
        if self.reserve[a.code] > 0:
            self.reserve[a.code] -= 1
            return a
        if self.acheter(a, n_partie):
            return a
        for b in debloques(a.cat, niveau):
            if b.prix >= a.prix or (a.cat == "MUNITIONS" and b.objet != a.objet):
                continue
            if self.reserve[b.code] > 0:
                self.reserve[b.code] -= 1
                return b
            if self.acheter(b, n_partie):
                return b
        return None

    def valeur_reserve(self):
        return sum(R.articles[c].prix * q for c, q in self.reserve.items() if q > 0)

    def prendre_retour(self, retour, plaf):
        """Écran « Retour en jeu » (M4) : seulement ce qui est dans la réserve, sous le plafond."""
        pris, reste = [], plaf
        for a in retour:
            choix = None
            if self.reserve[a.code] > 0 and a.prix <= reste:
                choix = a
            else:
                for b in debloques(a.cat, self.niveau):
                    if b.prix <= min(a.prix, reste) and self.reserve[b.code] > 0 and \
                            not (a.cat == "MUNITIONS" and b.objet != a.objet):
                        choix = b
                        break
            if choix:
                self.reserve[choix.code] -= 1
                pris.append(choix)
                reste -= choix.prix
        return pris


def tampon_sale(voulu, retour, prof, niveau):
    t = sum(a.prix for a in voulu if a.monnaie == "SALE")
    t += prof["retours_en_stock"] * sum(a.prix for a in retour if a.monnaie == "SALE")
    if R.radar and niveau >= R.radar.niveau and prof["radar"] > 0:
        t += R.radar.prix
    return t


def jouer_carriere(prof, rng, calages):
    j = Joueur()
    n = 0
    while n < PARTIES_MAX:
        n += 1
        niv = j.niveau
        bande = R.bande_du_niveau[niv]
        cal = calages[R.bandes.index(bande)]["cal"]
        j.c = Counter()
        j.capacite = R.tranches * R.tranche_max
        plaf = plafond(niv)

        # ---- au salon, avant d'acheter : ce qu'il peut s'offrir
        pe_dispo = j.propre + min(j.sale, j.capacite) * j.taux()
        for code in CLES_ACHATS:
            a = R.articles[code]
            if code in j.abordable or a.niveau > niv:
                continue
            if (a.monnaie == "SALE" and j.sale >= a.prix) or (a.monnaie != "SALE" and pe_dispo >= a.prix):
                j.abordable[code] = n - 1
        ruine = niv >= 6 and (j.portefeuille() + j.valeur_reserve()) < R.gilet_min

        # ---- ce qu'il veut emporter
        outil = choisir_outil(niv, prof["outil_max"], plaf)
        reste_plaf = plaf - (outil.prix if outil else 0.0)
        voulu = remplir(niv, min(bande["kit_complet"] * prof["budget_kit"], reste_plaf), ORDRE_KIT)
        retour = remplir(niv, min(bande["kit_retour"] * prof["budget_retour"], reste_plaf),
                         prof["retour"] + ("SOIN",))
        tampon = tampon_sale(voulu, retour, prof, niv)

        # ---- l'outil de la poche sûre (il revient toujours, M1)
        poche = None
        if outil:
            if j.reserve[outil.code] > 0:
                j.reserve[outil.code] -= 1
                poche = outil
            elif j.acheter(outil, n):
                poche = outil
            else:
                for b in debloques("OUTIL", niv):
                    if b.prix < outil.prix and j.reserve[b.code] > 0:
                        j.reserve[b.code] -= 1
                        poche = b
                        break
        # ---- le kit du départ
        depart = []
        for a in voulu:
            got = j.obtenir(a, niv, n)
            if got:
                depart.append(got)
        arme_voulue = max([a.prix for a in voulu if a.cat == "ARME"], default=0.0)
        arme_prise = max([a.prix for a in depart if a.cat == "ARME"], default=0.0)
        arme_rabaissee = arme_voulue > 0 and arme_prise < arme_voulue
        if arme_voulue > 0 and arme_prise == 0:
            # pas d'arme (plus d'argent sale) : il met le budget de l'arme dans sa protection (argent propre)
            deja = {a.cat for a in depart}
            libre = min(bande["kit_complet"] * prof["budget_kit"], reste_plaf) - valeur(depart)
            for a in remplir(niv, libre, tuple(c for c in ("GILET", "PLAQUE") if c not in deja)):
                got = j.obtenir(a, niv, n)
                if got:
                    depart.append(got)
        # ---- les kits de retour rangés dans la réserve
        for k in range(prof["retours_en_stock"]):
            for a in retour:
                if j.reserve[a.code] < k + 1:
                    if j.acheter(a, n):
                        j.reserve[a.code] += 1
        # ---- remise en état des voitures
        for code in sorted(j.a_reparer):
            cout = R.articles[code].prix * R.remise_pct / 100.0
            if j.payer(cout, "PROPRE", tampon):
                j.a_reparer.discard(code)
                j.c["remises"] += cout
        # ---- radar (marché noir, au salon seulement : M5)
        radar = False
        if R.radar and niv >= R.radar.niveau and rng.random() < bande["radar_freq"] * prof["radar"]:
            if j.reserve[R.radar.code] > 0:
                j.reserve[R.radar.code] -= 1
                radar = True
            elif j.acheter(R.radar, n):
                radar = True
            if radar:
                j.c["radar"] += R.radar.prix
        # ---- voiture suivante du garage
        prochaine = next((a for a in R.voitures_achat if a.code not in j.voitures), None)
        if prochaine and prochaine.niveau <= niv:
            marge = prof["marge"] * (valeur(voulu) + prof["retours_en_stock"] * valeur(retour))
            if j.propre < prochaine.prix:
                j.blanchir(prochaine.prix - j.propre, tampon)
            apres = (j.propre - prochaine.prix) + j.sale * j.taux()
            if j.propre + 1e-9 >= prochaine.prix and apres >= marge:
                j.payer(prochaine.prix, "PROPRE")
                j.voitures.add(prochaine.code)
                j.premier_achat.setdefault(prochaine.code, n)
                j.c["voitures"] += prochaine.prix
                if len(j.voitures) == len(R.voitures) and j.collection_partie is None:
                    j.collection_partie = n

        # ---- à court ? (M11)
        combat_debloque = bool(debloques("ARME", niv) or debloques("GILET", niv))
        combat = any(a.cat in ("ARME", "GILET") for a in depart)
        a_court = combat_debloque and not combat
        sans_equipement = not depart and poche is None
        v_depart, v_voulu = valeur(depart), valeur(voulu)
        force = min(1.0, v_depart / v_voulu) if v_voulu > 0 else 1.0

        # ---- la partie
        r = jouer_partie(niv, prof, cal, bande, rng, force)

        # ---- M1 : à chaque vie perdue, tout ce qu'il porte est perdu, sauf la poche sûre
        porte = list(depart)
        perdu = 0.0
        retours_kit_base = 0
        plaf_retour = plaf - (poche.prix if poche else 0.0)
        for i in range(r.pertes):
            perdu += valeur(porte)
            porte = []
            if i < R.vies - 1:                     # il lui reste une vie : écran de retour (M4)
                porte = j.prendre_retour(retour, plaf_retour)
                if not porte:
                    retours_kit_base += 1         # réserve vide : kit de base gratuit (M6)
        consommes = 0.0
        if r.fin == "CONVOI":
            for a in porte:
                if a.cat in ("SOIN", "MUNITIONS") and rng.random() < CONSOMMES:
                    consommes += a.prix
                else:
                    j.reserve[a.code] += 1         # rendu à la réserve par le convoi
        elif r.fin == "EN_VILLE":
            perdu += valeur(porte)                 # encore en ville à 45:00 : perdu
        if poche:
            j.reserve[poche.code] += 1             # la poche sûre revient toujours

        # ---- l'argent rapporté
        cotes = {}
        com_receleur = 0.0
        sale_gagne = 0.0
        for billets, objets, fl, fam in r.depots:
            if billets > 0:
                j.ajouter_sale(billets, fl)
                sale_gagne += billets
            if objets > 0:
                if fam not in cotes:
                    cotes[fam] = rng.uniform(-R.cote_amp, R.cote_amp)
                spec = rng.random() < R.filieres_ouvertes / 3.0
                prix = objets * (1.0 + cotes[fam]) * (1.0 - commission_pct(fl, spec) / 100.0)
                if R.receleur_sale > 0:
                    j.ajouter_sale(prix * R.receleur_sale, 0)    # l'argent du receleur est froid (0 flamme)
                    sale_gagne += prix * R.receleur_sale
                j.propre += prix * (1.0 - R.receleur_sale)
                com_receleur += objets - prix
        j.propre += r.contrat_propre
        revenu = r.extrait_bonus + r.contrat_propre

        # ---- voiture détruite ou saisie : à réparer
        utilisables = [a for a in R.voitures if a.code in j.voitures and a.code not in j.a_reparer]
        voiture = max(utilisables, key=lambda a: a.prix) if utilisables else None
        if voiture and voiture.prix > 0 and rng.random() < bande["destruction"]:
            j.a_reparer.add(voiture.code)

        # ---- expérience et niveaux
        j.xp += r.xp
        while j.niveau < R.niveau_max and j.xp >= R.seuils[j.niveau + 1]:
            j.niveau += 1
            j.atteint[j.niveau] = n
        if j.niveau >= R.niveau_max and j.niveau30_partie is None:
            j.niveau30_partie = n

        # ---- séries à court
        if a_court:
            j.serie += 1
        else:
            if j.serie:
                j.series.append(j.serie)
            j.serie = 0

        if j.sale < -0.01 or j.propre < -0.01:
            j.negatif += 1

        # ---- argent qui dort
        pe = j.portefeuille()
        prochaine = next((a for a in R.voitures_achat if a.code not in j.voitures), None)
        besoin_stock = max(0.0, v_voulu + prof["retours_en_stock"] * valeur(retour) - j.valeur_reserve())
        radar_garde = R.radar.prix * j.taux() if (R.radar and niv >= R.radar.niveau and prof["radar"] > 0) else 0.0
        dort = max(0.0, pe - (prochaine.prix if prochaine else 0.0) - besoin_stock - radar_garde)
        commissions = com_receleur + j.c["commissions"]
        reste = revenu - commissions - perdu - consommes - j.c["remises"] - j.c["radar"]
        j.parties.append(dict(
            n=n, niveau=niv, bande=bande["nom"], xp=r.xp, pris_equipe=r.pris_equipe, pris=r.pris,
            extrait=r.extrait, revenu=revenu, pertes=r.pertes, fin=r.fin, perdu=perdu,
            consommes=consommes, remises=j.c["remises"], radar=j.c["radar"], voitures=j.c["voitures"],
            commissions=commissions, reste=reste, portefeuille=pe, dort=dort, v_depart=v_depart,
            v_voulu=v_voulu, v_retour=valeur(retour), a_court=a_court, sans_equipement=sans_equipement,
            retours_kit_base=retours_kit_base, ruine=ruine, achats=j.c["achats"],
            kit_perdu=(r.pertes > 0 or r.fin == "EN_VILLE"), equip_perdus=r.pertes + (1 if r.fin == "EN_VILLE" else 0),
            grand_coup=r.grand_coup, xp_parts=r.xp_parts, sale_gagne=sale_gagne,
            sale_depense=j.c["achats_sale"], arme_rabaissee=arme_rabaissee))

        if j.niveau30_partie is not None and n - j.niveau30_partie >= PARTIES_APRES_30:
            break
    if j.serie:
        j.series.append(j.serie)
    return j


def simuler():
    R.resultats = {}
    for i_prof, (cle, prof) in enumerate(PROFILS):
        joueurs = []
        for k in range(NB_JOUEURS):
            rng = random.Random(GRAINE + 100000 * (i_prof + 1) + k)
            joueurs.append(jouer_carriere(prof, rng, R.calages))
        R.resultats[cle] = joueurs


# =============================================================================
# 6. Mise en forme
# =============================================================================
def nb(x, dec=0):
    if x is None:
        return "—"
    if isinstance(x, float) and (math.isinf(x) or math.isnan(x)):
        return "—"
    if dec == 0:
        s = "{:,.0f}".format(x)
    else:
        s = "{:,.{d}f}".format(x, d=dec)
    s = s.replace(",", " ").replace(".", ",")
    if s in ("-0", "-0,0", "-0,00"):
        s = s[1:]
    return s


def pct(x, dec=0):
    return "—" if x is None else nb(100.0 * x, dec) + " %"


def mediane(v):
    return statistics.median(v) if v else None


def centile(v, q):
    if not v:
        return None
    s = sorted(v)
    i = min(len(s) - 1, max(0, int(math.ceil(q / 100.0 * len(s))) - 1))
    return s[i]


def moyenne(v):
    return sum(v) / len(v) if v else None


def parties_vers(joueurs, getter):
    """Valeurs par joueur ; None (jamais) compte comme l'infini pour la médiane."""
    vals = []
    for j in joueurs:
        x = getter(j)
        vals.append(float("inf") if x is None else float(x))
    return vals


LIMITE_TEXTE = {}   # profil : parties simulées par le joueur le plus court (pour écrire « pas en N »)


def txt_parties(vals, q=50, c=None):
    x = mediane(vals) if q == 50 else centile(vals, q)
    if x is None:
        return "—"
    if math.isinf(x):
        return ("pas en %d" % LIMITE_TEXTE[c]) if c in LIMITE_TEXTE else "jamais"
    return nb(x)


def tenu(ok):
    return "oui" if ok else "**non**"


# =============================================================================
# 7. Statistiques et RESULTAT.md
# =============================================================================
def stats_bande(joueurs, bande, cle, f=mediane):
    v = [p[cle] for j in joueurs for p in j.parties if p["bande"] == bande]
    return f(v) if v else None


def moyenne_bande(joueurs, bande, cle):
    v = [p[cle] for j in joueurs for p in j.parties if p["bande"] == bande]
    return moyenne(v)


def dans(x, bornes):
    return x is not None and not math.isinf(x) and bornes[0] <= x <= bornes[1]


def txt(x):
    return "pas en %d" % LIMITE_TEXTE.get("moyen", PARTIES_MAX) if x is None or math.isinf(x) else nb(x)


def chiffres_cles():
    """Les chiffres qui servent à comparer les options (joueur du milieu ; joueur moyen sauf mention)."""
    J = R.resultats
    out = {}
    for c, _ in PROFILS:
        out["n12_" + c] = mediane(parties_vers(J[c], lambda j: j.atteint.get(12)))
        out["n30_" + c] = mediane(parties_vers(J[c], lambda j: j.atteint.get(R.niveau_max)))
    moy = J["moyen"]
    out["garage"] = mediane(parties_vers(moy, lambda j: j.collection_partie))
    out["court"] = moyenne([1.0 if p["a_court"] else 0.0 for j in moy for p in j.parties])
    arme = {}
    for b in R.bandes:
        v = [1.0 if p["arme_rabaissee"] else 0.0 for j in moy for p in j.parties if p["bande"] == b["nom"]]
        arme[b["nom"]] = moyenne(v) if v else 0.0
    pire = max(arme, key=lambda k: arme[k])
    out["arme"], out["arme_bande"], out["arme_bandes"] = arme[pire], pire, arme
    parts = [p["xp_parts"] for j in moy for p in j.parties if p["niveau"] < R.niveau_max]
    out["xp_extr"] = sum(x[1] for x in parts) / sum(sum(x) for x in parts) if parts else 0.0
    out["reste"] = moyenne([p["reste"] for j in moy for p in j.parties])
    return out


def essayer_variantes():
    """Relance la simulation pour chaque option de VARIANTES (même calage, même graine), puis remet tout."""
    garde_res = R.resultats
    R.variantes = []
    for titre, ch in VARIANTES:
        sauve = {k: getattr(R, k) for k in ("xp_extraction_suite", "extraction_suite_min", "receleur_sale")}
        prix = {}
        for k, v in ch.items():
            if k == "armes_10":
                for a in R.articles.values():
                    if a.cat == "ARME" and a.monnaie == "SALE" and a.niveau >= 10:
                        prix[a.code] = a.prix
                        a.prix = round(a.prix * v / 10.0) * 10.0
                R.cache_debloques = {}
            elif k == "xp_extraction_suite" and v == "EXTRACTION":
                R.xp_extraction_suite = R.xp_extraction
            else:
                setattr(R, k, v)
        simuler()
        R.variantes.append((titre, chiffres_cles()))
        for k, v in sauve.items():
            setattr(R, k, v)
        for code, p in prix.items():
            R.articles[code].prix = p
        R.cache_debloques = {}
    R.resultats = garde_res


def ecrire():
    L = []
    w = L.append
    profils = [c for c, _ in PROFILS]
    titres = {c: p["titre"] for c, p in PROFILS}
    J = R.resultats
    moy = J["moyen"]
    LIMITE_TEXTE.update({c: min(len(j.parties) for j in J[c]) for c in profils})
    noms_bandes = {b["nom"]: "%s (niv. %d-%d)" % (b["nom"].replace("BANDE_", ""), b["niveau_min"], b["niveau_max"])
                   for b in R.bandes}
    K = chiffres_cles()

    def niveau_atteint(joueurs, niv):
        return parties_vers(joueurs, lambda j: j.atteint.get(niv))

    def p_txt(vals, c, q=50):
        return txt_parties(vals, q, c=c)

    xp_partie = {c: moyenne([p["xp"] for j in J[c] for p in j.parties if p["niveau"] < R.niveau_max]) for c in profils}
    max_series = {c: [max(j.series) if j.series else 0 for j in J[c]] for c in profils}
    part_court = {c: moyenne([1.0 if p["a_court"] else 0.0 for j in J[c] for p in j.parties]) for c in profils}
    reste_partie = {c: moyenne([p["reste"] for j in J[c] for p in j.parties]) for c in profils}
    negatifs = sum(j.negatif for c in profils for j in J[c])

    def part_perdue(joueurs):
        rev = per = 0.0
        for j in joueurs:
            for p in j.parties[:(j.niveau30_partie or len(j.parties))]:
                rev += p["revenu"]
                per += p["perdu"]
        return per / rev if rev else 0.0

    perdu_pct = {c: part_perdue(J[c]) for c in profils}
    garage = {c: parties_vers(J[c], lambda j: j.collection_partie) for c in profils}

    # ------------------------------------------------------------ objectifs
    objectifs = []

    def obj(nom, cible, mesure, ok):
        objectifs.append(dict(nom=nom, cible=cible, mesure=mesure, ok=ok))

    def par_bande(f):
        return [f(b) for b in R.bandes]

    serie_med, serie_95 = mediane(max_series["moyen"]), centile(max_series["moyen"], 95)
    obj("M11 : parties jouées à court (joueur moyen)", "moins de 2 %", pct(K["court"], 1), K["court"] < CIBLE_COURT)
    obj("M11 : plus longue série à court (joueur du milieu / 19 sur 20)", "2 / 3 au plus",
        "%s / %s" % (nb(serie_med), nb(serie_95)), serie_med <= 2 and serie_95 <= 3)
    obj("Argent jamais sous 0", "jamais", "%d fois" % negatifs, negatifs == 0)
    obj("Niveau 12 (joueur moyen)", "%d à %d parties" % CIBLE_N12, txt(K["n12_moyen"]), dans(K["n12_moyen"], CIBLE_N12))
    obj("Niveau 30 (joueur moyen)", "%d à %d parties" % CIBLE_N30, txt(K["n30_moyen"]), dans(K["n30_moyen"], CIBLE_N30))
    obj("Garage complet (joueur moyen)", "%d à %d parties" % CIBLE_GARAGE, txt(K["garage"]), dans(K["garage"], CIBLE_GARAGE))
    obj("Le risque paie : niveau 30 du prudent plus tard que celui du moyen", "oui",
        "%s contre %s" % (txt(K["n30_prudent"]), txt(K["n30_moyen"])),
        K["n30_prudent"] is not None and K["n30_moyen"] is not None and K["n30_prudent"] > K["n30_moyen"])
    xpm = xp_partie["moyen"]
    obj("XP d'une partie (avant le niveau 30) contre `partie_moyenne_xp`", "%s XP (± 20 %%)" % nb(R.xp_partie_ref),
        nb(xpm), abs(xpm - R.xp_partie_ref) <= TOLERANCE_XP * R.xp_partie_ref)
    arme = [K["arme_bandes"][b["nom"]] for b in R.bandes]
    obj("Arme voulue remplacée ou absente, bandes A / B / C / D", "moins de 25 %",
        " / ".join(nb(100 * x) for x in arme) + " %", max(arme) < CIBLE_ARME)
    kits = par_bande(lambda b: (stats_bande(moy, b["nom"], "v_voulu") or 0) / (moyenne_bande(moy, b["nom"], "revenu") or 1))
    obj("Kit complet ≤ 60 % du revenu d'une partie, bandes A / B / C / D", "60 % au plus",
        " / ".join(nb(100 * x) for x in kits) + " %", max(kits) <= 0.6)
    dorts = par_bande(lambda b: (stats_bande(moy, b["nom"], "dort") or 0) / max(1.0, moyenne_bande(moy, b["nom"], "reste") or 0))
    obj("Argent qui dort (joueur du milieu), en parties de reste, bandes A / B / C / D", "moins de 3",
        " / ".join(nb(x, 1) for x in dorts), max(dorts) < 3)
    butins = par_bande(lambda b: moyenne_bande(moy, b["nom"], "pris_equipe") or 0)
    obj("Butin pris par l'équipe à ± 25 % de `butin_pris_equipe`, bandes A / B / C / D", "± 25 %",
        " / ".join(nb(x) for x in butins) + " $",
        all(abs(x - b["butin"]) <= TOLERANCE * b["butin"] for x, b in zip(butins, R.bandes)))
    sans = moyenne([1.0 if p["sans_equipement"] else 0.0 for j in moy for p in j.parties])
    obj("Parties sans aucun équipement acheté", "moins de 30 %", pct(sans), sans < 0.30)
    ru = [1.0 if p["ruine"] else 0.0 for j in moy for p in j.parties if p["niveau"] >= 6]
    rum = moyenne(ru) if ru else 0.0
    obj("Joueurs ruinés après le niveau 6 (moins que le gilet léger)", "moins de 5 %", pct(rum, 1), rum < 0.05)

    # ================================================================== texte
    w("# Simulateur de l'économie : résultat (deuxième passage, 16/11)")
    w("")
    w("> Écrit par `simulateur.py` (même dossier) : `python -I -B simulateur.py`, graine fixe %d (même résultat à "
      "chaque lancement) ; le programme lit les tables et n'en modifie aucune. %d voleurs par profil, chacun seul "
      "dans une équipe moyenne de %s (L29), jusqu'au niveau %d puis %d parties de plus ; M1 à chaque vie perdue, "
      "M11 vérifiée." % (GRAINE, NB_JOUEURS, nb(R.bandes[0]["equipe"], 1), R.niveau_max, PARTIES_APRES_30))
    w("> **Tout est non vérifié dans le jeu** : tables proposées et hypothèses du programme, aucune vraie partie "
      "(mesure : chose n° 15 de la fiche 05).")
    w("")
    w("Mots : **joueur du milieu** = la médiane ; **9 sur 10** = 9 joueurs sur 10 y arrivent avant ; **reste** = "
      "ce qu'une partie laisse une fois payés commissions, équipement perdu, soins utilisés, remises en état et "
      "radar ; **à court** = partir sans arme achetée ni gilet, faute d'argent.")
    w("")

    # ---- 1. ce qui a changé
    w("## 1. Ce qui a changé depuis le premier passage")
    w("")
    w("- **Tables du lot 04 corrigées** (autre session) : une seule `SacObjets.csv` (lot 04, avec la colonne "
      "`famille`, lue ici) ; banque, bijouterie et maisons recalées ; fourgon à deux passages (compté comme un "
      "grand coup). " + ("Plus aucun désaccord entre tables." if not ECARTS else
                                 "Désaccords restants : section 6."))
    voit = [a.prix for a in R.voitures_achat]
    w("- **Réglages appliqués** (avant → maintenant) : `xp_par_niveau` %s → **%s** et `partie_moyenne_xp` %s → "
      "**%s** (`Progression.csv`) ; voitures %s → **%s $** (%s $ en tout ; police inchangée, elle ne perd rien ; "
      "`Boutique.csv`) ; `kit_complet` C %s → **%s**, D %s → **%s** et `butin_pris_equipe` %s → **%s $** "
      "(`EconomieCibles.csv`)."
      % (nb(AVANT["xp_par_niveau"]), nb(R.xp_par_niveau), nb(AVANT["partie_moyenne_xp"]), nb(R.xp_partie_ref),
         AVANT["voitures"], " / ".join(nb(x) for x in voit), nb(sum(voit)), nb(AVANT["kit_c"]),
         nb(R.bandes[2]["kit_complet"]), nb(AVANT["kit_d"]), nb(R.bandes[3]["kit_complet"]), AVANT["butin"],
         " / ".join(nb(b["butin"]) for b in R.bandes)))
    w("- **Deux règles choisies** (section 4) : XP d'extraction **+%s la première de la partie, puis +%s par "
      "extraction d'au moins %s $** (`Experience.csv`, ligne `EXTRACTION_SUIVANTE` ; `Progression.csv`, "
      "`extraction_suivante_min`) ; le receleur paie **%s** de son prix en argent sale froid (`Blanchiment.csv`, "
      "`receleur_part_sale_pct`)."
      % (nb(R.xp_extraction), nb(R.xp_extraction_suite), nb(R.extraction_suite_min), pct(R.receleur_sale)))
    w("- **Mesure corrigée** : l'argent sale gardé pour le prochain radar ne compte plus dans « l'argent qui dort ».")
    w("")
    w("| Chiffre (joueur moyen, joueur du milieu) | Premier passage | Maintenant | Cible |")
    w("| --- | --- | --- | --- |")
    w("| Parties pour le niveau 12 | %s | %s | %d à %d |" % ((PREMIER["n12"], txt(K["n12_moyen"])) + CIBLE_N12))
    w("| Parties pour le niveau 30 | %s | %s | %d à %d |" % ((PREMIER["n30"], txt(K["n30_moyen"])) + CIBLE_N30))
    w("| Garage complet (10 voitures) | %s | %s | %d à %d |" % ((PREMIER["garage"], txt(K["garage"])) + CIBLE_GARAGE))
    w("| Parties jouées à court (M11) | %s | %s | moins de 2 %% |" % (PREMIER["court"], pct(K["court"], 1)))
    w("| Plus longue série à court (milieu / 19 sur 20) | %s | %s / %s | 2 / 3 au plus |"
      % (PREMIER["serie"], nb(serie_med), nb(serie_95)))
    w("| Parties où l'arme voulue manque (pire bande) | %s | %s (bande %s) | moins de 25 %% |"
      % (PREMIER["arme"], pct(K["arme"]), K["arme_bande"].replace("BANDE_", "")))
    w("| XP d'une partie (avant le niveau 30) | %s | %s | ± 20 %% de `partie_moyenne_xp` |" % (PREMIER["xp"], nb(xpm)))
    w("| Reste d'une partie (moyenne) | %s | %s $ | — |" % (PREMIER["reste"], nb(reste_partie["moyen"])))
    w("| Niveau 30 : prudent / moyen / bon | %s | %s / %s / %s | prudent après le moyen |"
      % (PREMIER["n30_profils"], txt(K["n30_prudent"]), txt(K["n30_moyen"]), txt(K["n30_bon"])))
    w("| Garage complet : prudent / moyen / bon | %s | %s | — |"
      % (PREMIER["garage_profils"], " / ".join(p_txt(garage[c], c) for c in profils)))
    w("| Part du revenu perdue en équipement, niveaux 1 à 30 (prudent et bon entre parenthèses) | %s | %s (%s et %s) | — |"
      % (PREMIER["perdu"], pct(perdu_pct["moyen"], 1), pct(perdu_pct["prudent"]), pct(perdu_pct["bon"])))
    w("")
    nb_non = sum(1 for o in objectifs if not o["ok"])
    w("**Objectifs** : %d tenus sur %d (section 5)." % (len(objectifs) - nb_non, len(objectifs)))
    w("")

    # ---- 2. une partie du joueur moyen
    w("## 2. Une partie du joueur moyen, bande par bande (B11)")
    w("")
    w("Moyennes par partie ; la bande D compte aussi les %d parties après le niveau 30." % PARTIES_APRES_30)
    w("")
    w("| Bande | Parties | Butin pris par l'équipe | Extrait | Revenu (extrait + contrats) | Kit complet / retour | "
      "Équipement perdu | Commissions | Autres (soins, remises, radar) | Reste | XP | Arme voulue manquante |")
    w("| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    for b in R.bandes:
        nm = b["nom"]
        parties_b = [sum(1 for p in j.parties if p["bande"] == nm) for j in moy]
        autres = sum((moyenne_bande(moy, nm, k) or 0) for k in ("consommes", "remises", "radar"))
        w("| %s | %s | %s $ | %s $ | %s $ | %s / %s $ | %s $ | %s $ | %s $ | %s $ | %s | %s |"
          % (noms_bandes[nm], nb(mediane(parties_b)), nb(moyenne_bande(moy, nm, "pris_equipe")),
             nb(moyenne_bande(moy, nm, "extrait")), nb(moyenne_bande(moy, nm, "revenu")),
             nb(stats_bande(moy, nm, "v_voulu")), nb(stats_bande(moy, nm, "v_retour")),
             nb(moyenne_bande(moy, nm, "perdu")), nb(moyenne_bande(moy, nm, "commissions")), nb(autres),
             nb(moyenne_bande(moy, nm, "reste")), nb(moyenne_bande(moy, nm, "xp")), pct(K["arme_bandes"][nm])))
    w("")
    ev = max(abs(cg["mes"]["vies"] - b["vies"]) for b, cg in zip(R.bandes, R.calages))
    ep = max(max(abs(cg["mes"]["part"] - b["part_extraite"]), abs(cg["mes"]["en_ville"] - b["fin_sans_convoi"]))
             for b, cg in zip(R.bandes, R.calages))
    w("Calage du moyen sur `EconomieCibles.csv` : vies perdues à %s près, part extraite et fins sans convoi à %s "
      "points près." % (nb(ev, 2), nb(100 * ep)))
    w("")

    # ---- 3. achats clés
    w("## 3. Achats clés : parties jouées avant")
    w("")
    w("Ceux du tableau de la fiche 05 (B11). Armes, gilets, radar : avant le premier passage au salon où l'article "
      "est ouvert et payable. Voitures : avant de l'acheter (dans l'ordre, en gardant de quoi se rééquiper). "
      "Joueur du milieu (9 sur 10).")
    w("")
    w("| Achat | Niv. | Prix | Moyen | Prudent | Bon |")
    w("| --- | --- | --- | --- | --- | --- |")
    for code in [c for c in CLES_ACHATS if c in ACHATS_FICHE]:
        a = R.articles[code]
        cells = []
        for c in ("moyen", "prudent", "bon"):
            get = (lambda j, cd=code: j.premier_achat.get(cd)) if a.cat == "VOITURE" else \
                  (lambda j, cd=code: j.abordable.get(cd))
            v = parties_vers(J[c], get)
            cells.append("%s (%s)" % (p_txt(v, c), p_txt(v, c, 90)) if c == "moyen" else p_txt(v, c))
        w("| %s | %d | %s $ %s | %s |" % (a.nom, a.niveau, nb(a.prix), "sale" if a.monnaie == "SALE" else "propre",
                                         " | ".join(cells)))
    w("")

    # ---- 4. options
    w("## 4. Options essayées (deux conseils du premier passage)")
    w("")
    w("Même calage, même graine ; une seule chose change par ligne. « Tables » = les règles retenues.")
    w("")
    w("| Règle | Niveau 30 : prudent / moyen / bon | Niveau 12 | Garage | Arme voulue manquante, A / B / C / D | "
      "À court | Part de l'XP venue des extractions |")
    w("| --- | --- | --- | --- | --- | --- | --- |")
    for titre, k in [("**Tables** (retenu)", K)] + list(getattr(R, "variantes", [])):
        w("| %s | %s / %s / %s | %s | %s | %s %% | %s | %s |"
          % (titre, txt(k["n30_prudent"]), txt(k["n30_moyen"]), txt(k["n30_bon"]), txt(k["n12_moyen"]),
             txt(k["garage"]), " / ".join(nb(100 * k["arme_bandes"][b["nom"]]) for b in R.bandes),
             pct(k["court"], 1), pct(k["xp_extr"])))
    w("")
    w("- **XP de l'extraction** : la règle retenue fait payer le risque (niveau 30 du prudent après celui du "
      "moyen) et ne paie plus les petits dépôts répétés, ce qui comptera quand on pourra s'extraire à tout moment.")
    w("- **Argent sale** : baisser les armes des niveaux 10 et plus ne règle pas la bande C (le moyen y prend déjà "
      "l'arme la plus chère que son kit permet, le fusil à pompe du niveau 7) et charge la bande D (il y prend alors "
      "un fusil plus cher) ; une part du receleur en sale règle toutes les bandes, au prix de quelques parties de "
      "plus pour le garage (le sale se blanchit avant d'acheter une voiture).")
    w("- **Calage à refaire** quand la façon de s'extraire « à tout moment » sera décidée (`96_EXTRACTION-A-TOUT-"
      "MOMENT.md`) : le modèle garde les dépôts de 10:00, 20:00, 30:00 et le départ avec le convoi.")
    w("")

    # ---- 5. objectifs
    w("## 5. Objectifs")
    w("")
    w("| Objectif | Cible | Mesuré | Tenu ? |")
    w("| --- | --- | --- | --- |")
    for o in objectifs:
        w("| %s | %s | %s | %s |" % (o["nom"], o["cible"], o["mesure"], tenu(o["ok"])))
    w("")

    # ---- 6. ce qui reste
    w("## 6. Ce qui reste (non vérifié)")
    w("")
    for t in conseiller(objectifs):
        w("- " + t)
    for e in ECARTS:
        w("- **Désaccord entre tables** : " + e)
    for t in (
        "Risques, chances de déposer, coups par partie et profils sont des **hypothèses** ; seul le moyen est calé, "
        "sur d'autres hypothèses (`EconomieCibles.csv`).",
        "Pas simulés : la carrière de policier, les armes trouvées, la salle des scellés, le sac tombé au sol 4 min (Q1 : ici, tout ce qui est porté est perdu), la "
        "revente à 20 %, la baisse de cote après plusieurs ventes, l'effet du radar ou du gilet sur le combat ; le "
        "blanchiment est supposé fini avant la partie suivante.",
    ):
        w("- " + t)
    w("")

    with open(SORTIE, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))
    return objectifs


def conseiller(objectifs):
    """Une ligne par objectif non tenu : quelle table changer, dans quel sens (le propriétaire décide)."""
    out = []
    ko = [o["nom"] for o in objectifs if not o["ok"]]
    for nom in ko:
        if nom.startswith("Argent qui dort"):
            out.append("**Argent qui dort** : une fois le garage complet, plus rien d'utile à acheter ; il faut un "
                       "débouché sans avantage en partie (tenues, saisons, réputation : lot 06 n° 27).")
        elif nom.startswith("Garage"):
            out.append("**Garage** hors cible : changer les prix des voitures (`Boutique.csv`) dans le même rapport.")
        elif nom.startswith("Niveau"):
            out.append("**%s** hors cible : changer `xp_par_niveau` (`Progression.csv`)." % nom)
        elif nom.startswith("Kit complet"):
            out.append("**Kit trop cher** : baisser `kit_complet` (`EconomieCibles.csv`) ou les prix des armes.")
        elif nom.startswith("Butin"):
            out.append("**Butin des bandes** : remettre `butin_pris_equipe` aux chiffres de la section 2.")
        elif nom.startswith("Arme voulue"):
            out.append("**Argent sale** : monter `receleur_part_sale_pct` (`Blanchiment.csv`).")
        elif nom.startswith("XP d'une partie"):
            out.append("**Partie de référence** : mettre `partie_moyenne_xp` à %s." % nb(
                moyenne([p["xp"] for j in R.resultats["moyen"] for p in j.parties if p["niveau"] < R.niveau_max])))
        else:
            out.append("**%s** : non tenu, à reprendre." % nom)
    return out


# =============================================================================
# 8. Programme principal
# =============================================================================
def preparer():
    """Lit les tables et range la liste des achats clés (sans rien simuler)."""
    charger()
    CLES_ACHATS.extend(
        [a.code for a in sorted(R.articles.values(), key=lambda a: (a.niveau, a.prix))
         if a.cat == "ARME" and not a.kit and a.monnaie == "SALE"] +
        [a.code for a in sorted(R.articles.values(), key=lambda a: (a.niveau, a.prix))
         if a.cat == "GILET" and not a.kit] +
        ([R.radar.code] if R.radar else []) +
        [a.code for a in R.voitures_achat])


def main():
    preparer()
    print("Lecture faite (%d tables) :" % len(LUES))
    for src, n in LUES:
        print("  %s : %d lignes" % (src, n))
    for r in REMARQUES + ECARTS:
        print("  - " + r)
    print("Calage du joueur moyen...")
    caler()
    print("Simulation de %d joueurs x %d profils..." % (NB_JOUEURS, len(PROFILS)))
    simuler()
    print("Options des deux conseils du premier passage (%d essais)..." % len(VARIANTES))
    essayer_variantes()
    objectifs = ecrire()
    ko = sum(1 for o in objectifs if not o["ok"])
    print("RESULTAT.md ecrit : %d objectifs tenus sur %d." % (len(objectifs) - ko, len(objectifs)))


if __name__ == "__main__":
    main()
