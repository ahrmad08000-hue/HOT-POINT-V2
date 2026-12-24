# T47 (24/12) : contrôle des données d'accès (Data/Acces/, fiche TASKS/T47-donnees-acces.md). Sans Unreal, moins d'une seconde :
#   python -I -B Tools/acces/verifier_acces.py            contrôle, puis essai du contrôle lui-même (il doit refuser des données fausses)
#   python -I -B Tools/acces/verifier_acces.py --tableau  écrit aussi chaque serrure et ses façons d'ouvrir
# Règle (Docs/GDD-COMPLET/09) : chaque serrure s'ouvre d'au moins 4 façons, de 3 voies différentes ou plus, dont une silencieuse et une sans achat.
import copy
import csv
import os
import sys

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SILENCE_M = 10.0
TRACES_A_PART = {"AUCUNE", "JOURNAL", "TEMOIN"}
PRENDRE = {"VOLER", "MENACER", "ASSOMMER", "CLONER", "RUSE", "A_TERRE"}
# Lieux du GDD qui ne sont pas encore dans TypesLieux.csv
LIEUX_A_VENIR = {"IMMEUBLE", "MUSEE", "YACHT", "PORT", "FOURGON", "RUE"}
OBJETS_A_PART = {"CLE_DE_LA_SERRURE", "ARME_A_FEU"}
# Le même chiffre écrit à deux endroits : ils doivent être égaux. (table, ligne, colonne) = (table, ligne, colonne)
MEMES = [
    (("Methodes", "PINCE_COUPANTE", "duree_s"), ("PINCE_COUPANTE", "ouvre_s")), (("Methodes", "PINCE_COUPANTE", "bruit_m"), ("PINCE_COUPANTE", "bruit_m")),
    (("Methodes", "PERCEUSE", "duree_s"), ("PERCEUSE", "coffre_s")), (("Methodes", "PERCEUSE", "bruit_m"), ("PERCEUSE", "bruit_m")),
    (("Methodes", "PERCEUSE_SILENCIEUSE", "duree_s"), ("PERCEUSE_SILENCIEUSE", "coffre_s")), (("Methodes", "PERCEUSE_SILENCIEUSE", "bruit_m"), ("PERCEUSE_SILENCIEUSE", "bruit_m")),
    (("Methodes", "THERMITE", "duree_s"), ("GRENADE_THERMITE", "perce_s")), (("Methodes", "THERMITE", "bruit_m"), ("GRENADE_THERMITE", "bruit_m")),
    (("Methodes", "CHARGE_PORTE", "duree_s"), ("CHARGE_PORTE", "ouvre_s")), (("Methodes", "CHARGE_PORTE", "bruit_m"), ("CHARGE_PORTE", "bruit_m")),
    (("Methodes", "VENTOUSE", "duree_s"), ("VENTOUSE", "vitrine_s")), (("Methodes", "CROCHET_VOITURE", "duree_s"), ("CROCHET_VOITURE", "ouvre_s")),
    (("Methodes", "CLONER_BADGE", "duree_s"), ("CLONEUR_BADGE", "copie_s")), (("Methodes", "CLE_MENOTTES", "duree_s"), ("CLE_MENOTTES", "defait_s")),
    (("Methodes", "HACHE", "bruit_m"), ("HACHE_POMPIER", "bruit_porte_m")),
    (("Cles", "CLE_PORTE", "usages"), ("CLE_PORTE", "usages")), (("Cles", "CLE_COFFRE", "usages"), ("CLE_COFFRE", "usages")),
    (("Cles", "CLE_VITRINE", "usages"), ("CLE_VITRINE", "usages")), (("Cles", "DOUBLE_CLE", "usages"), ("DOUBLE_CLE", "usages")),
    (("Cles", "BADGE_NUIT", "niveau"), ("BADGE_NUIT", "niveau_badge")), (("Trousseau", "double_parties", "valeur"), ("DOUBLE_CLE", "parties")),
    (("Mandats", "duree_s", "valeur"), ("MANDAT", "duree_s")),
]


def lire(chemin, erreurs):
    with open(os.path.join(R, chemin), encoding="utf-8-sig", newline="") as f:
        lignes = list(csv.DictReader(f))
    t = {}
    for l in lignes:
        if None in l or None in l.values():
            erreurs.append("%s : %s n'a pas le bon nombre de colonnes" % (chemin, l.get("Name")))
        if l["Name"] in t:
            erreurs.append("%s : %s écrit deux fois" % (chemin, l["Name"]))
        t[l["Name"]] = l
    return t


def liste(texte):
    return [x for x in (texte or "").split(";") if x]


def charger():
    erreurs = []
    D = {n: lire("Data/Acces/%s.csv" % n, erreurs) for n in
         ("Voies", "Methodes", "TypesSerrure", "Serrures", "Cles", "Porteurs", "Cachettes", "Codes", "Journal", "Trousseau", "Mandats")}
    for n, p in (("Dispositifs", "Data/Dispositifs.csv"), ("Signalements", "Data/Signalements.csv"), ("Sons", "Data/SonsIndices.csv"),
                 ("Traces", "Data/Indices_Traces.csv"), ("Objets", "Data/Catalogue/Objets.csv"), ("Sac", "Data/SacObjets.csv"),
                 ("Lieux", "Data/TypesLieux.csv"), ("Civils", "Data/PNJ/Civils.csv"), ("Banque", "Data/Banque.csv"), ("Menottes", "Data/Menottes.csv")):
        D[n] = lire(p, erreurs)
    with open(os.path.join(R, "Data/Catalogue/Chiffres.csv"), encoding="utf-8-sig", newline="") as f:
        D["Chiffres"] = {(l["objet"], l["cle"]): l["valeur"] for l in csv.DictReader(f)}
    return D, erreurs


def facons(D, s):
    """Les façons d'ouvrir cette serrure : {méthode: durée}. « METHODE=12 » fixe la durée ; sinon la dureté multiplie les méthodes qui la comptent."""
    f = {}
    for m in liste(D["TypesSerrure"][s["type"]]["methodes"]) + liste(s["methodes_en_plus"]):
        nom, _, fixe = m.partition("=")
        if nom not in D["Methodes"]:
            raise KeyError("méthode %s inconnue" % nom)
        l = D["Methodes"][nom]
        f[nom] = float(fixe) if fixe else float(l["duree_s"]) * (float(s["durete"]) if l["durete_compte"] == "1" else 1.0)
    return f


def verifier(D):
    E = []

    def voir(ok, texte):
        if not ok:
            E.append(texte)

    lieux = set(D["Lieux"]) | LIEUX_A_VENIR
    for n, m in D["Methodes"].items():
        voir(m["voie"] in D["Voies"], "méthode %s : voie %s inconnue" % (n, m["voie"]))
        voir(not m["son"] or m["son"] in D["Sons"], "méthode %s : son %s absent de SonsIndices.csv" % (n, m["son"]))
        voir(m["trace"] in TRACES_A_PART or m["trace"] in D["Traces"], "méthode %s : trace %s inconnue" % (n, m["trace"]))
        voir(not m["signalement"] or m["signalement"] in D["Signalements"], "méthode %s : signalement %s inconnu" % (n, m["signalement"]))
        for o in liste(m["objets"].replace("+", ";")):
            voir(o in OBJETS_A_PART or o in D["Objets"] or o in D["Sac"], "méthode %s : objet %s inconnu" % (n, o))
        voir(m["achat"] == "0" or m["objets"], "méthode %s : un achat sans objet" % n)
        voir(float(m["bruit_m"]) > SILENCE_M or m["alarme"] == "0", "méthode %s : silencieuse et pourtant elle déclenche l'alarme" % n)
    for v in D["Voies"]:
        voir(any(m["voie"] == v for m in D["Methodes"].values()), "voie %s : aucune méthode" % v)
    for n, t in D["TypesSerrure"].items():
        voir(not t["dispositif"] or t["dispositif"] in D["Dispositifs"], "type %s : dispositif %s inconnu" % (n, t["dispositif"]))
        voir(t["sans_courant"] in ("SANS", "OUVRE", "FERME"), "type %s : sans_courant %s" % (n, t["sans_courant"]))
        voir(("COUPER_COURANT" in liste(t["methodes"])) == (t["sans_courant"] == "OUVRE"), "type %s : couper le courant doit ouvrir cette serrure, ni plus ni moins" % n)
        voir(any(s["type"] == n for s in D["Serrures"].values()), "type %s : aucune serrure ne s'en sert" % n)
    for n, d in D["Dispositifs"].items():
        voir(liste(d["voies"]), "dispositif %s : aucune voie" % n)
        for v in liste(d["voies"]):
            voir(v in D["Voies"], "dispositif %s : voie %s inconnue" % (n, v))
        for t in liste(d["serrure"]):
            voir(t in D["TypesSerrure"] and D["TypesSerrure"][t]["dispositif"] == n, "dispositif %s : type %s inconnu, ou lié à un autre" % (n, t))
        voulues = {D["Methodes"][m.partition("=")[0]]["voie"] for t in liste(d["serrure"]) if t in D["TypesSerrure"] for m in liste(D["TypesSerrure"][t]["methodes"]) if m.partition("=")[0] in D["Methodes"]}
        voir(not voulues or voulues == set(liste(d["voies"])), "dispositif %s : voies %s au lieu de %s" % (n, d["voies"], ";".join(sorted(voulues))))
    for n, k in D["Cles"].items():
        voir(k["objet"] in D["Objets"], "clé %s : objet %s absent du catalogue" % (n, k["objet"]))
        voir(k["trace"] in TRACES_A_PART, "clé %s : trace %s" % (n, k["trace"]))
        for t in liste(k["types_serrure"]):
            voir(t in D["TypesSerrure"], "clé %s : type %s inconnu" % (n, t))
        voir(n == "DOUBLE_CLE" or any(n in liste(s["cles"]) for s in D["Serrures"].values()), "clé %s : n'ouvre aucune serrure" % n)
    for n, p in D["Porteurs"].items():
        voir(not p["civil"] or p["civil"] in D["Civils"], "porteur %s : civil %s inconnu" % (n, p["civil"]))
        voir(liste(p["prendre"]) and set(liste(p["prendre"])) <= PRENDRE, "porteur %s : prendre %s" % (n, p["prendre"]))
        for k in liste(p["cles"]):
            voir(k in D["Cles"], "porteur %s : clé %s inconnue" % (n, k))
        for l in liste(p["types_lieu"]):
            voir(l in lieux, "porteur %s : lieu %s inconnu" % (n, l))
        voir(any(n in liste(s["porteurs"]) for s in D["Serrures"].values()), "porteur %s : aucune serrure" % n)
    for n, c in D["Cachettes"].items():
        voir(set(liste(c["donne"])) and set(liste(c["donne"])) <= {"CLE", "CODE"}, "cachette %s : donne %s" % (n, c["donne"]))
        for l in liste(c["types_lieu"]):
            voir(l in lieux, "cachette %s : lieu %s inconnu" % (n, l))
        voir(any(n in liste(s["cachettes"]) for s in D["Serrures"].values()), "cachette %s : aucune serrure" % n)
    for n, s in D["Serrures"].items():
        voir(s["type_lieu"] in lieux, "serrure %s : lieu %s inconnu" % (n, s["type_lieu"]))
        voir(s["type"] in D["TypesSerrure"], "serrure %s : type %s inconnu" % (n, s["type"]))
        if s["type"] not in D["TypesSerrure"]:
            continue
        try:
            f = facons(D, s)
        except KeyError as x:
            E.append("serrure %s : %s" % (n, x.args[0]))
            continue
        M = D["Methodes"]
        voir(len(f) >= 4, "serrure %s : %d façon(s) d'ouvrir, il en faut 4" % (n, len(f)))
        voir(len({M[m]["voie"] for m in f}) >= 3, "serrure %s : moins de 3 voies différentes" % n)
        voir(any(float(M[m]["bruit_m"]) <= SILENCE_M for m in f), "serrure %s : aucune façon silencieuse" % n)
        voir(any(M[m]["achat"] == "0" for m in f), "serrure %s : aucune façon sans achat" % n)
        voir(any(M[m]["achat"] == "0" and M[m]["joueurs"] == "1" for m in f) or s["type"] in ("MENOTTES", "DEUX_CLES"), "serrure %s : rien pour un joueur seul sans achat" % n)
        # une clé ou un code demandé doit exister quelque part, sinon la voie est un mensonge
        porteurs, cachettes = liste(s["porteurs"]), liste(s["cachettes"])
        for p in porteurs:
            voir(p in D["Porteurs"] and s["type_lieu"] in liste(D["Porteurs"][p]["types_lieu"]), "serrure %s : porteur %s inconnu ou jamais dans ce lieu" % (n, p))
        for c in cachettes:
            voir(c in D["Cachettes"] and s["type_lieu"] in liste(D["Cachettes"][c]["types_lieu"]), "serrure %s : cachette %s inconnue ou jamais dans ce lieu" % (n, c))
        voir(not cachettes or 2 <= len(cachettes) <= 3, "serrure %s : %d cachette(s), il en faut 2 ou 3" % (n, len(cachettes)))
        portees = {k for p in porteurs if p in D["Porteurs"] for k in liste(D["Porteurs"][p]["cles"])}
        cachee = any("CLE" in liste(D["Cachettes"][c]["donne"]) for c in cachettes if c in D["Cachettes"])
        besoin_cle = any("CLE" in M[m]["objets"].replace("+", ";").split(";")[0] for m in f if M[m]["voie"] == "INFORMATION" and M[m]["objets"])
        voir(not besoin_cle or liste(s["cles"]), "serrure %s : s'ouvre avec une clé, mais laquelle ?" % n)
        for k in liste(s["cles"]):
            voir(k in D["Cles"] and s["type"] in liste(D["Cles"][k]["types_serrure"]), "serrure %s : la clé %s n'ouvre pas ce type" % (n, k))
            voir(k not in D["Cles"] or not int(D["Cles"][k]["niveau"]) or int(D["Cles"][k]["niveau"]) >= int(s["niveau"]), "serrure %s : badge %s trop bas" % (n, k))
            voir(k in portees or cachee, "serrure %s : personne ne porte %s et aucune cachette ne la donne" % (n, k))
        code_porte = any(D["Porteurs"][p]["code"] == "1" for p in porteurs if p in D["Porteurs"])
        code_cache = any("CODE" in liste(D["Cachettes"][c]["donne"]) for c in cachettes if c in D["Cachettes"])
        voir(("CODE" in f) <= (s["code"] == "1"), "serrure %s : méthode CODE sans code" % n)
        voir(s["code"] != "1" or code_porte or code_cache, "serrure %s : personne ne connaît le code" % n)
        voir("MENACER" not in f or porteurs, "serrure %s : menacer qui ?" % n)
        voir("CLONER_BADGE" not in f or any(k.startswith("BADGE") for k in portees), "serrure %s : aucun porteur de badge à cloner" % n)
        if s["type"] == "DEUX_CLES":
            voir(sum("CLE_COFFRE" in liste(D["Porteurs"][p]["cles"]) for p in porteurs if p in D["Porteurs"]) >= 2, "serrure %s : il faut deux porteurs de clé" % n)
        objectifs = liste(D["Lieux"].get(s["type_lieu"], {}).get("objectifs"))
        voir(not s["objectif"] or not objectifs or s["objectif"] in objectifs, "serrure %s : objectif %s absent de TypesLieux.csv" % (n, s["objectif"]))
    for (t, l, col), cle in MEMES:
        a, b = D[t].get(l, {}).get(col), D["Chiffres"].get(cle)
        voir(a is not None and b is not None and float(a) == float(b), "%s %s %s = %s, mais le catalogue dit %s" % (t, l, col, a, b))
    M, C, B = D["Methodes"], D["Codes"], D["Banque"]["BANQUE_1"]
    for nom, a, b in (("délivrance", M["LIBERER_EQUIPIER"]["duree_s"], D["Menottes"]["MENOTTES"]["delivrance_s"]),
                      ("saisie du code", M["CODE"]["duree_s"], B["code_entrer_s"]), ("code du coffre", facons(D, D["Serrures"]["BANQUE_COFFRE"])["CODE"], float(B["code_entrer_s"]) + float(B["temporisation_s"])),
                      ("perceuse", M["PERCEUSE"]["duree_s"], B["perceuse_s"]),
                      ("alarme silencieuse", C["alarme_delai_s"]["valeur"], D["Dispositifs"]["ALARME_SILENCIEUSE"]["delai_s"]),
                      ("mandat", D["Mandats"]["delai_s"]["valeur"], D["Signalements"].get("DEMANDE_MANDAT", {}).get("delai_s", -1)),
                      ("courant coupé", D["Signalements"].get("COUPURE_COURANT", {}).get("delai_s", -1), 20)):
        voir(float(a) == float(b), "%s : %s ici, %s dans la table du jeu" % (nom, a, b))
    for lieu, ligne in (("BANQUE_BUREAUX", "BANQUE_1"), ("INTERNATIONALE_BUREAUX", "BANQUE_INTERNATIONALE_1")):
        if lieu in D["Serrures"]:
            f = facons(D, D["Serrures"][lieu])
            voir(f.get("CROCHETER") == float(D["Banque"][ligne]["bureau_crocheter_s"]) and f.get("FORCER") == float(D["Banque"][ligne]["bureau_forcer_s"]),
                 "serrure %s : crocheter et forcer ne valent pas ceux de Banque.csv" % lieu)
    T = {k: float(v["valeur"]) for k, v in D["Trousseau"].items()}
    voir(T["places"] + T["places_legende_max"] + T["places_tableau_cles"] == T["places_max"], "Trousseau.csv : le plafond n'est pas la somme des places")
    # une façon battue en tout par une autre qui ne demande pas plus : personne ne s'en servirait
    rang = {"AUCUNE": 0, "TEMOIN": 1, "JOURNAL": 1, "PORTE_CROCHETEE": 1, "VITRE": 2, "PORTE_FORCEE": 2}
    for n, s in D["Serrures"].items():
        try:
            f = facons(D, s)
        except KeyError:
            continue
        for a in f:
            for b in f:
                x, y = D["Methodes"][a], D["Methodes"][b]
                if a == b or x["objets"] or "INFORMATION" in (x["voie"], y["voie"]) or y["voie"] == "PATIENCE" or a in ("CLIENT", "MINUTERIE", "MENACER", "SORTIE_SERVICE", "SORTIR_SAS"):
                    continue      # une façon qui dépend d'une clé, d'une heure ou d'une personne n'est pas toujours là
                if (y["achat"] == "1" or y["objets"]) and f[a] <= f[b] and float(x["bruit_m"]) <= float(y["bruit_m"]) and rang.get(x["trace"], 2) <= rang.get(y["trace"], 2) \
                        and not x["signalement"] and x["alarme"] <= y["alarme"] and int(x["joueurs"]) <= int(y["joueurs"]):
                    E.append("serrure %s : %s ne sert à rien, %s fait mieux sans rien porter" % (n, b, a))
    return E


def essai_du_controle(D):
    """Des données fausses exprès : chacune doit être refusée, sinon le contrôle ne vaut rien."""
    def change(t, l, c, v):
        def f(d):
            d[t][l][c] = v
        return f
    cas = [("trois façons seulement", change("TypesSerrure", "VOITURE", "methodes", "CLE_CONTACT;CROCHET_VOITURE;FORCER_VOITURE")),
           ("aucune façon silencieuse", change("TypesSerrure", "CADENAS", "methodes", "FORCER;PIED_DE_BICHE;TIR_SERRURE;THERMITE;PERCEUSE")),
           ("tout s'achète", change("TypesSerrure", "GRILLE", "methodes", "PINCE_COUPANTE;DISQUEUSE;VENTOUSE;CHARGE_PORTE;CROCHET_VOITURE")),
           ("clé introuvable", change("Serrures", "MENOTTES", "porteurs", "")), ("badge trop bas", change("Serrures", "BANQUE_COULOIR", "cles", "BADGE_1")),
           ("méthode inconnue", change("Serrures", "MAISON_PORTE", "methodes_en_plus", "MAGIE")), ("chiffre différent du catalogue", change("Cles", "CLE_PORTE", "usages", "41")),
           ("code que personne ne connaît", lambda d: (d["Porteurs"]["HABITANT"].update(code="0"), d["Serrures"]["MAISON_COFFRE"].update(cachettes="POT_DE_FLEURS;PAILLASSON"))),
           ("une seule cachette", change("Serrures", "SNACK_RUE", "cachettes", "TIROIR_CAISSE")), ("un seul porteur pour deux clés", change("Serrures", "FOURGON_ARRIERE", "porteurs", "CONVOYEUR_1"))]
    rates = []
    for nom, f in cas:
        d = copy.deepcopy(D)
        f(d)
        if not set(verifier(d)) - set(verifier(D)):
            rates.append(nom)
    return len(cas), rates


def main():
    D, erreurs = charger()
    erreurs += verifier(D)
    if "--tableau" in sys.argv:
        for n, s in D["Serrures"].items():
            print("%-26s %-10s %s" % (n, s["type"], " ; ".join("%s %gs%s" % (m, d, "" if float(D["Methodes"][m]["bruit_m"]) > SILENCE_M else "*") for m, d in sorted(facons(D, s).items(), key=lambda x: x[1]))))
        print("* : silencieuse")
    nombre, rates = essai_du_controle(D)
    for e in erreurs:
        print("ERREUR " + e)
    for r in rates:
        print("ERREUR le contrôle laisse passer : " + r)
    print("T47 : %d serrures, %d types, %d méthodes, %d clés, %d porteurs, %d cachettes ; %d erreur(s) ; %d données fausses refusées sur %d"
          % (len(D["Serrures"]), len(D["TypesSerrure"]), len(D["Methodes"]), len(D["Cles"]), len(D["Porteurs"]), len(D["Cachettes"]), len(erreurs), nombre - len(rates), nombre))
    return 1 if erreurs or rates else 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
