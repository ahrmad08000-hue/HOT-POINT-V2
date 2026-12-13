"""Les données de la fouille pour les commerces et la banque (S13, 11/11 ; accord demandé à la coordinatrice : la session de la fouille
n'a pas de propriétaire cette vague ; « lot 2b » de la fiche T06a, accord de la coordinatrice du 11/11 à 19 h). Lignes de S13 seulement :
  - Data/TypesLieux.csv : les types TABAC, BAR, BOULANGERIE, SNACK, PHARMACIE, HYPERMARCHE (sans eux, la fouille ne pose pas ces lieux) ;
    les objectifs de BANQUE_1 dans Data/Lieux.csv (2 caisses de guichet, 6 coffres individuels : TB1 B5, B14 ; le type BANQUE reste vide) ;
  - Data/Butin.csv : le butin de leurs objectifs (chiffres de la fiche T06a, Données ; TB1 B5, B14 ; quand OUVERT / FERME pour la banque),
    les objets de valeur que le sac sait ranger (S6 : lingot, bijoux, montre en or, sac de billets, ordinateur ; pansements)
    et les armes demandées par S8 (fusils de l'armurerie, pistolet lourd de la maison ; râtelier toujours vide 42 % des fois) ;
  - Data/Interieurs/Reperes_Interieurs.csv : les repères des lieux de la ville neuve qui n'en ont pas encore, calculés d'après les plans
    (Data/Commerces_Mobilier.csv, Data/Banque_Mobilier.csv : position = fx * L/2 + dx, fy * W/2 + dy, z) ; une ligne existante n'est
    jamais touchée ; les lignes écrites par ce script portent la note « S13 » et sont réécrites à chaque passage (idempotent).

  python -I -B Tools/commerces/fouille.py [dossier_Data_entree] [dossier_Data_sortie]
"""
import csv
import io
import os
import sys

NOTE = "S13 (11/11) : écrit par Tools/commerces/fouille.py d'après les plans"


def _racine():
    d = os.path.dirname(os.path.abspath(__file__))
    while d and not os.path.isfile(os.path.join(d, "HotPoint.uproject")):
        parent = os.path.dirname(d)
        if parent == d:
            break
        d = parent
    return d


TYPES = [
    # Name, objectifs, hauteur_m, fouille_rapide_s, fouille_discrete_s, restock_s, niveau_requis, braquage_ouvre, butin_ecrit_par
    # (fiche T06a, tableau des types et « lot 2b », 11/11 : hauteur 4,6 m de batiments.py ; l'hypermarché a 4 caisses, CAISSE_1 à 4)
    ("TABAC", "CAISSE;COFFRE_BUREAU;STOCK", "4.6", "2", "6", "600", "0", "CAISSE;STOCK", "commerces"),
    ("BAR", "CAISSE;COFFRE_BUREAU", "4.6", "2", "6", "600", "0", "CAISSE", "commerces"),
    ("BOULANGERIE", "CAISSE;COFFRE_BUREAU", "4.6", "2", "6", "600", "0", "CAISSE", "commerces"),
    ("SNACK", "CAISSE;COFFRE_BUREAU", "4.6", "2", "6", "600", "0", "CAISSE", "commerces"),
    ("PHARMACIE", "CAISSE;RAYON;RESERVE", "4.6", "2", "6", "900", "0", "CAISSE", "fouille"),
    ("HYPERMARCHE", "CAISSE;CAISSE;CAISSE;CAISSE;COFFRE_BUREAU", "4.6", "2", "6", "600", "0", "CAISSE", "commerces"),
]
# la banque : le type BANQUE reste sans objectif (essai HotPoint.T06a.Tables) ; BANQUE_1 porte les siens dans Lieux.csv (fiche T06a,
# tableau des types : « BANQUE_1 : 2 caisses et 6 coffres, demande de la banque »)
OBJECTIFS_BANQUE = "CAISSE;CAISSE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE"

BUTIN = [
    # Name, lieu, objectif, categorie, objet, min, max, chance, groupe, quand
    # commerces (fiche T06a, Données : « JEU-commerces.md » §7)
    ("TABAC_CAISSE_PIECES", "TABAC", "CAISSE", "PIECES", "PIECES", 30, 90, 100, "", ""),
    ("TABAC_COFFRE_BUREAU_PIECES", "TABAC", "COFFRE_BUREAU", "PIECES", "PIECES", 30, 90, 100, "", ""),
    ("TABAC_STOCK_CARTOUCHES", "TABAC", "STOCK", "OBJET", "CARTOUCHES", 10, 30, 100, "", ""),
    ("BAR_CAISSE_PIECES", "BAR", "CAISSE", "PIECES", "PIECES", 25, 75, 100, "", ""),
    ("BAR_COFFRE_BUREAU_PIECES", "BAR", "COFFRE_BUREAU", "PIECES", "PIECES", 25, 75, 100, "", ""),
    ("BOULANGERIE_CAISSE_PIECES", "BOULANGERIE", "CAISSE", "PIECES", "PIECES", 25, 75, 100, "", ""),
    ("BOULANGERIE_COFFRE_BUREAU_PIECES", "BOULANGERIE", "COFFRE_BUREAU", "PIECES", "PIECES", 25, 75, 100, "", ""),
    ("SNACK_CAISSE_PIECES", "SNACK", "CAISSE", "PIECES", "PIECES", 25, 75, 100, "", ""),
    ("SNACK_COFFRE_BUREAU_PIECES", "SNACK", "COFFRE_BUREAU", "PIECES", "PIECES", 25, 75, 100, "", ""),
    # l'hypermarché : 50-112 par caisse (4 caisses), 200-450 au coffre de l'accueil ; la recette du jour en sac (S6 : SAC_BILLETS)
    ("HYPERMARCHE_CAISSE_PIECES", "HYPERMARCHE", "CAISSE", "PIECES", "PIECES", 50, 112, 100, "", ""),
    ("HYPERMARCHE_COFFRE_BUREAU_PIECES", "HYPERMARCHE", "COFFRE_BUREAU", "PIECES", "PIECES", 200, 450, 100, "", ""),
    ("HYPERMARCHE_COFFRE_BUREAU_SAC_BILLETS", "HYPERMARCHE", "COFFRE_BUREAU", "OBJET", "SAC_BILLETS", 1, 1, 15, "", ""),
    # la pharmacie (QG, E23 ; objets du sac de S6, catégorie OBJET) : de l'argent à la caisse seulement, et seulement ouverte (fermée,
    # la caisse est vide) ; le rayon et la réserve ne sont que des soins ; la nuit, la réserve donne en plus des autoinjecteurs
    ("PHARMACIE_CAISSE_PIECES", "PHARMACIE", "CAISSE", "PIECES", "PIECES", 300, 450, 100, "", "OUVERT"),
    ("PHARMACIE_RAYON_PANSEMENT", "PHARMACIE", "RAYON", "OBJET", "PANSEMENT", 2, 4, 100, "", ""),
    ("PHARMACIE_RAYON_AUTOINJECTEUR", "PHARMACIE", "RAYON", "OBJET", "AUTOINJECTEUR", 1, 2, 70, "", ""),
    ("PHARMACIE_RESERVE_AUTOINJECTEUR", "PHARMACIE", "RESERVE", "OBJET", "AUTOINJECTEUR", 1, 2, 50, "", "FERME"),
    ("PHARMACIE_RESERVE_TROUSSE_SOINS", "PHARMACIE", "RESERVE", "OBJET", "TROUSSE_SOINS", 1, 1, 60, "", ""),
    ("PHARMACIE_RESERVE_DOSE_RELEVAGE", "PHARMACIE", "RESERVE", "OBJET", "DOSE_RELEVAGE", 1, 1, 40, "", ""),
    # la banque (TB1 B5, B14) ; les coffres individuels : un objet de valeur au plus (groupe VALEUR, le plus rare d'abord : S6)
    ("BANQUE_CAISSE_PIECES", "BANQUE", "CAISSE", "PIECES", "PIECES", 160, 280, 100, "", ""),
    ("BANQUE_COFFRE_PIECES", "BANQUE", "COFFRE", "PIECES", "PIECES", 280, 490, 100, "", "OUVERT"),
    ("BANQUE_COFFRE_PIECES_NUIT", "BANQUE", "COFFRE", "PIECES", "PIECES", 400, 700, 100, "", "FERME"),
    ("BANQUE_COFFRE_BADGE", "BANQUE", "COFFRE", "OBJET", "BADGE", 1, 1, 6, "", ""),
    ("BANQUE_COFFRE_LINGOT", "BANQUE", "COFFRE", "OBJET", "LINGOT", 1, 1, 8, "VALEUR", ""),
    ("BANQUE_COFFRE_BIJOUX", "BANQUE", "COFFRE", "OBJET", "BIJOUX", 1, 1, 20, "VALEUR", ""),
    ("BANQUE_COFFRE_MONTRE_OR", "BANQUE", "COFFRE", "OBJET", "MONTRE_OR", 1, 1, 25, "VALEUR", ""),
    # la maison (fouille) : les pansements (GD §6 du 07/11) et les objets de valeur que le sac sait ranger (S6)
    ("MAISON_RESERVE_PANSEMENT", "MAISON", "RESERVE", "OBJET", "PANSEMENT", 1, 1, 30, "", ""),
    # les armes demandées par S8 (note s8-armes-tir-pour-tous.md, 11/11) ; le râtelier de l'armurerie reste vide 42 % des fois (R21 :
    # 0,70 x 0,80 x 0,75 = 0,42) : couteau 30 % et mitraillette 20 % au lieu de 40 et 30, pour faire place au fusil à pompe
    ("MAISON_COFFRE_PISTOLET_LOURD", "MAISON", "COFFRE", "ARME", "PISTOLET_LOURD", 1, 1, 5, "", ""),
    ("ARMURERIE_COFFRE_FUSIL_ASSAUT", "ARMURERIE", "COFFRE", "ARME", "FUSIL_ASSAUT", 1, 1, 12, "", ""),
    ("ARMURERIE_COFFRE_FUSIL_PRECISION", "ARMURERIE", "COFFRE", "ARME", "FUSIL_PRECISION", 1, 1, 6, "", ""),
    ("ARMURERIE_RATELIER_COUTEAU", "ARMURERIE", "RATELIER", "ARME", "COUTEAU", 1, 1, 30, "", ""),
    ("ARMURERIE_RATELIER_MITRAILLETTE", "ARMURERIE", "RATELIER", "ARME", "MITRAILLETTE", 1, 1, 20, "", ""),
    ("ARMURERIE_RATELIER_FUSIL_POMPE", "ARMURERIE", "RATELIER", "ARME", "FUSIL_POMPE", 1, 1, 25, "", ""),
]
# les lignes de S13 du 11/11 (1er tour) renommées par le lot 2b : retirées (ce sont les siennes)
BUTIN_RETIRES = {"PHARMACIE_RESERVE_TROUSSE", "PHARMACIE_RESERVE_DOSE"}

OBJECTIFS_FOUILLE = {"CAISSE", "COFFRE", "COFFRE_BUREAU", "RESERVE", "STOCK", "RAYON", "RATELIER"}


def lire(chemin):
    with open(chemin, encoding="utf-8", newline="") as f:
        lignes = list(csv.reader(f))
    return lignes[0], lignes[1:]


def ecrire(chemin, tete, lignes):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    sortie = io.StringIO()
    csv.writer(sortie, lineterminator="\n").writerows([tete] + lignes)
    with open(chemin, "w", encoding="utf-8", newline="") as f:
        f.write(sortie.getvalue())


def types_lieux(entree, sortie):
    tete, lignes = lire(os.path.join(entree, "TypesLieux.csv"))
    par_nom = {t[0]: list(t) for t in TYPES}
    lignes = [par_nom.pop(l[0]) if l[0] in par_nom else l for l in lignes] + list(par_nom.values())
    i_obj = tete.index("objectifs")
    for l in lignes:
        # le 1er tour de S13 avait mis les objectifs de BANQUE_1 sur le type : ils vont sur la ligne du lieu (Lieux.csv)
        if l[0] == "BANQUE" and l[i_obj] == OBJECTIFS_BANQUE:
            l[i_obj] = ""
    ecrire(os.path.join(sortie, "TypesLieux.csv"), tete, lignes)
    return len(lignes)


def butin(entree, sortie):
    tete, lignes = lire(os.path.join(entree, "Butin.csv"))
    par_nom = {b[0]: [str(x) for x in b] for b in BUTIN}
    lignes = [par_nom.pop(l[0]) if l[0] in par_nom else l for l in lignes if l[0] not in BUTIN_RETIRES]
    lignes += list(par_nom.values())
    ecrire(os.path.join(sortie, "Butin.csv"), tete, lignes)
    return len(lignes)


def plans(entree_s13):
    """Les lignes de places des plans, par type (rôles autres que DECOR, PRODUITS, HABIT_*)."""
    places = {}
    for nom_fichier in ("Commerces_Mobilier.csv", "Banque_Mobilier.csv"):
        tete, lignes = lire(os.path.join(entree_s13, nom_fichier))
        for l in lignes:
            d = dict(zip(tete, l))
            role = d["role"]
            if role in ("DECOR", "PRODUITS") or role.startswith("HABIT_"):
                continue
            places.setdefault(d["type"], []).append(d)
    return places


def nommer(typ, lignes):
    """Le nom de repère de chaque place : objectifs et présentoirs numérotés s'ils sont plusieurs ; sinon le nom de la ligne."""
    compte = {}
    for d in lignes:
        compte[d["role"]] = compte.get(d["role"], 0) + 1
    rang = {}
    noms = []
    for d in lignes:
        role = d["role"]
        rang[role] = rang.get(role, 0) + 1
        if role in OBJECTIFS_FOUILLE or role == "PRESENTOIR":
            nom = role if (compte[role] == 1 and role != "PRESENTOIR") else "%s_%d" % (role, rang[role])
        else:
            nom = d["Name"][len(typ) + 1:] if d["Name"].startswith(typ + "_") else d["Name"]
            if nom.endswith("_PLACE"):
                nom = nom[:-len("_PLACE")]
        noms.append(nom)
    return noms


def reperes(entree, sortie, entree_s13):
    tete, lignes = lire(os.path.join(entree, "Interieurs", "Reperes_Interieurs.csv"))
    i_notes = tete.index("notes")
    gardees = [l for l in lignes if not l[i_notes].startswith("S13 (11/11)")]
    deja = {l[0] for l in gardees}
    tete_l, lieux = lire(os.path.join(entree, "VilleNeuve", "Lieux_VilleNeuve.csv"))
    par_type = plans(entree_s13)
    ajoutees = []
    for l in lieux:
        d = dict(zip(tete_l, l))
        nom, typ = d["Name"], d["type"]
        if nom in deja or (typ not in par_type and nom not in par_type):
            continue
        # lot de la session carte : +x vers la rue ; la profondeur (largeur_m) le long de x, la façade (longueur_m) le long de y
        L, W = float(d["largeur_m"]), float(d["longueur_m"])
        # un lieu qui a ses propres places (ARMURERIE_1 : armurerie Gun_Shop, Tools/commerces/kit_armurerie.py) les prend avant celles
        # de son type (comme HotPointVilleTables::MobilierDe)
        cle = nom if nom in par_type else typ
        lignes_type = par_type[cle]
        for d_place, nom_rep in zip(lignes_type, nommer(cle, lignes_type)):
            x = float(d_place["fx"]) * L / 2 + float(d_place["dx_m"])
            y = float(d_place["fy"]) * W / 2 + float(d_place["dy_m"])
            z = float(d_place["z_m"])
            ajoutees.append([nom, typ, nom_rep, "%.3f" % x, "%.3f" % y, "%.3f" % z, "%.1f" % float(d_place["lacet_deg"]), NOTE])
    ecrire(os.path.join(sortie, "Interieurs", "Reperes_Interieurs.csv"), tete, gardees + ajoutees)
    return len(ajoutees), len({a[0] for a in ajoutees})


# les horaires des lieux de la ville neuve (Lieux.csv, seule source : GAME_DESIGN §4) ; vide = jour et nuit (la supérette de nuit)
HEURES = {"SUPERETTE": ("6", "24"), "TABAC": ("7", "20"), "BAR": ("7", "1"), "BOULANGERIE": ("7", "20"), "SNACK": ("7", "1"),
          "PHARMACIE": ("9", "20"), "HYPERMARCHE": ("8", "21"), "ARMURERIE": ("9", "19"), "BANQUE": ("9", "17"),
          "BIJOUTERIE": ("10", "19")}
JOUR_ET_NUIT = {"SUPERETTE_1"}
DISPONIBLE = {"BANQUE": "CAISSE:OUVERT;COFFRE:TOUJOURS"}


def lieux(entree, sortie):
    """Les lieux de commerce et la banque de la ville neuve dans Data/Lieux.csv (carte L_VilleNeuve, position et taille laissées
    vides : la fouille les lit dans Data/VilleNeuve/Lieux_VilleNeuve.csv sous le même nom, HotPointLieuxGeometrie.cpp l.193)."""
    tete, lignes = lire(os.path.join(entree, "Lieux.csv"))
    tete_v, villeneuve = lire(os.path.join(entree, "VilleNeuve", "Lieux_VilleNeuve.csv"))
    # carte à 2 km² (S9, 12/11) : un lieu de commerce ou la banque de la ville neuve qui n'est plus sur la carte est retiré (ce sont les
    # lignes de S13 : sans position ni taille, la fouille ne pourrait pas le poser) ; les autres lignes restent telles quelles
    sur_la_carte = {dict(zip(tete_v, v))["Name"] for v in villeneuve}
    i_carte, i_type = tete.index("carte"), tete.index("type")
    retires = [l[0] for l in lignes if l[i_carte] == "L_VilleNeuve" and l[i_type] in HEURES and l[0] not in sur_la_carte]
    lignes = [l for l in lignes if l[0] not in retires]
    if retires:
        print("Lieux.csv : retirés (plus sur la carte) :", ", ".join(retires))
    noms = {l[0] for l in lignes}
    ajoutes = 0
    for v in villeneuve:
        d = dict(zip(tete_v, v))
        if d["type"] not in HEURES or d["Name"] in noms:
            if d["Name"] in noms and d["type"] == "BANQUE":
                for l in lignes:
                    if l[0] == d["Name"] and l[tete.index("carte")] == "L_VilleNeuve":
                        l[tete.index("objectifs")] = OBJECTIFS_BANQUE
            continue
        ligne = {c: "" for c in tete}
        ligne.update({"Name": d["Name"], "type": d["type"], "carte": "L_VilleNeuve", "nom_affiche": d["nom_affiche"],
                      "cameras": "0", "gardes": "0", "vigiles": "0", "alarme": "1", "alarme_bouton_muette": "1"})
        if d["Name"] not in JOUR_ET_NUIT:
            ligne["ouvert_de_h"], ligne["ouvert_a_h"] = HEURES[d["type"]]
        ligne["disponible_si"] = DISPONIBLE.get(d["type"], "CAISSE:OUVERT")
        if d["type"] == "BANQUE":
            ligne["gardes"], ligne["vigiles"], ligne["cameras"] = "2", "4", "2"
            ligne["objectifs"] = OBJECTIFS_BANQUE
        lignes.append([ligne[c] for c in tete])
        ajoutes += 1
    ecrire(os.path.join(sortie, "Lieux.csv"), tete, lignes)
    return ajoutes


if __name__ == "__main__":
    racine = _racine()
    entree = sys.argv[1] if len(sys.argv) > 1 else os.path.join(racine, "Data")
    sortie = sys.argv[2] if len(sys.argv) > 2 else entree
    # les plans viennent de la sortie s'ils y sont (brouillon), sinon de l'entrée
    s13 = sortie if os.path.isfile(os.path.join(sortie, "Commerces_Mobilier.csv")) else entree
    print("Lieux.csv : %d lieux de la ville neuve ajoutés" % lieux(entree, sortie))
    print("TypesLieux.csv :", types_lieux(entree, sortie), "lignes")
    print("Butin.csv :", butin(entree, sortie), "lignes")
    n, lieux = reperes(entree, sortie, s13)
    print("Reperes_Interieurs.csv : %d repères ajoutés pour %d lieux" % (n, lieux))
