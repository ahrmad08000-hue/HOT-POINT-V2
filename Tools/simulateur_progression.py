"""Simulateur de progression (T13, GDD 06 §8) : heures pour le niveau 30, points de compétence, planque payée.

    python -I -B Tools/simulateur_progression.py [--csv sortie.csv]

Il lit les vraies tables de `Data/` ; ce qu'un joueur fait en une partie (PROFILS) et ce qui lui reste
une fois rééquipé (RESTE, fiche PRODUCTION-AAA/05) sont des HYPOTHÈSES, à remplacer par des mesures.
Aucun hasard : le résultat est le même à chaque lancement.
"""
import argparse
import csv
import sys
from pathlib import Path

RACINE = Path(__file__).resolve().parent.parent
DUREE_PARTIE_H = 50 / 60  # 40 min + 5 de temps bonus + 5 au salon

# Par partie : minutes vivant, extractions, dollars extraits par niveau atteint (part du joueur moyen), etc.
PROFILS = {
    "occasionnel": dict(par_semaine=3, minutes=30, extractions=0.6, dollars=0.6, seme2=0.3, seme3=0.1, seme4=0.0,
                        releve=0.4, delivre=0.1, victoires=0.45, arrestations=0.8, palier=1.5, poursuites=0.3, scenes=1, civils=0.5),
    "regulier": dict(par_semaine=8, minutes=38, extractions=1.1, dollars=1.0, seme2=0.6, seme3=0.3, seme4=0.1,
                     releve=0.8, delivre=0.2, victoires=0.5, arrestations=1.6, palier=2.0, poursuites=0.7, scenes=2, civils=1),
    "acharne": dict(par_semaine=20, minutes=42, extractions=1.7, dollars=1.6, seme2=0.9, seme3=0.6, seme4=0.3,
                    releve=1.2, delivre=0.4, victoires=0.58, arrestations=2.6, palier=2.5, poursuites=1.2, scenes=3, civils=1),
}
# Niveau atteint : dollars extraits par partie, puis ce qui reste après l'équipement perdu et racheté (fiche 05, joueur moyen).
RESTE = [(5, 212, 230), (11, 403, 255), (19, 706, 230), (99, 1147, 200)]
VOITURES = 8400  # les 9 voitures à acheter du voleur (fiche 05)
POLICE_SOLDE = (450, 1200)  # du niveau 1 au niveau 30 (fiche 05) ; elle ne perd pas son équipement


def table(chemin):
    with open(RACINE / "Data" / chemin, encoding="utf-8-sig", newline="") as f:
        return {l["Name"]: l for l in csv.DictReader(f)}


def reglages(chemin):
    return {k: float(l["valeur"]) for k, l in table(chemin).items()}


PROG, EXP, COMP = reglages("Progression.csv"), table("Experience.csv"), reglages("Competences/Reglages.csv")


def xp(acte):
    return float(EXP[acte]["xp"])


def bande(niveau):
    return next((d, r) for m, d, r in RESTE if niveau <= m)


def xp_partie(p, camp, niveau):
    total = min(p["minutes"] * PROG["temps_xp_par_min"], PROG["temps_xp_max"]) + p["releve"] * xp("ALLIE_RELEVE")
    if camp == "VOLEUR":
        total += p["extractions"] * xp("EXTRACTION") + bande(niveau)[0] * p["dollars"] * float(EXP["BUTIN_EXTRAIT"]["xp_par_unite"])
        total += p["seme2"] * xp("POLICE_SEMEE_P2") + p["seme3"] * xp("POLICE_SEMEE_P3") + p["seme4"] * xp("POLICE_SEMEE_P4")
        total += p["delivre"] * xp("ALLIE_DELIVRE")
    else:
        total += p["arrestations"] * (xp("ARRESTATION") + p["palier"] * float(EXP["ARRESTATION"]["xp_par_unite"]))
        # le butin d'un arrêté : la même somme qu'un voleur moyen sort en une partie
        total += p["arrestations"] * bande(niveau)[0] * float(EXP["BUTIN_REPRIS"]["xp_par_unite"])
        total += p["poursuites"] * xp("POURSUITE_GAGNEE") + p["scenes"] * xp("SCENE_RELEVEE") + p["civils"] * xp("CIVIL_SECOURU")
    return total * (1 + p["victoires"] * PROG["victoire_bonus_pct"] / 100)


def argent_partie(p, camp, niveau):
    if camp == "VOLEUR":
        return bande(niveau)[1] * p["dollars"]
    bas, haut = POLICE_SOLDE
    return (bas + (haut - bas) * (min(niveau, 30) - 1) / 29) * p["dollars"]


def points(niveau, paliers):
    return int((niveau - 1) * PROG["points_par_niveau"] + paliers * COMP["points_legende"])


def simuler(p, camp, parties_max=3000):
    """Une ligne par partie : niveau, palier de Légende, argent mis de côté."""
    niveau, reste, cumul, paliers, argent, suite = 1, 0.0, 0.0, 0, 0.0, []
    for partie in range(1, parties_max + 1):
        reste += xp_partie(p, camp, niveau)
        argent += argent_partie(p, camp, niveau)
        while niveau < PROG["niveau_max"] and reste >= PROG["xp_base"] + PROG["xp_par_niveau"] * (niveau - 1):
            reste -= PROG["xp_base"] + PROG["xp_par_niveau"] * (niveau - 1)
            niveau += 1
        if niveau >= PROG["niveau_max"]:
            while reste >= PROG["reputation_palier_xp"]:
                reste -= PROG["reputation_palier_xp"]
                paliers += 1
        suite.append((partie, niveau, paliers, argent))
    return suite


def cout_branches():
    """Points pour une branche construite entière et pour tout, par camp."""
    rangs = [COMP[f"cout_rang_{i}"] for i in range(1, 6)]
    branches, total = table("Competences/Branches.csv"), {}
    for l in table("Competences/Competences.csv").values():
        if l["pret"] != "1":
            continue
        n = len(l["valeurs_1"].split("|"))
        prix = COMP["cout_maitrise"] if n == 1 else sum(rangs[:n])
        camp = branches[l["branche"]]["camp"]
        total.setdefault(camp, {}).setdefault(l["branche"], 0)
        total[camp][l["branche"]] += prix
    return total


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--csv")
    sortie = a.parse_args().csv
    branches = cout_branches()
    modules = table("Planque/Modules.csv")
    niveaux = [(modules[l["module"]]["camp"], int(l["niveau"]), int(l["niveau_joueur"]), float(l["prix"]))
               for l in table("Planque/Niveaux.csv").values()]
    lignes = []
    for camp in ("VOLEUR", "POLICE"):
        b = branches[camp]
        print(f"\n== {camp} : une branche coûte " + ", ".join(f"{k} {v:.0f}" for k, v in b.items()) + f" ; tout : {sum(b.values()):.0f} points")
        par_niveau = {n: sum(p for c, m, _, p in niveaux if c == camp and m == n) for n in range(1, 5)}
        print("   planque, prix de toutes les installations : " + ", ".join(f"niv. {n} {p:.0f} $" for n, p in par_niveau.items() if p))
        for nom, p in PROFILS.items():
            s = simuler(p, camp)
            trouver = lambda f: next((l for l in s if f(l)), None)
            n12, n30 = trouver(lambda l: l[1] >= 12), trouver(lambda l: l[1] >= 30)
            tout = trouver(lambda l: points(l[1], l[2]) >= sum(b.values()))
            l = dict(camp=camp, profil=nom, xp_partie_niv1=round(xp_partie(p, camp, 1)), xp_partie_niv25=round(xp_partie(p, camp, 25)),
                     parties_niv12=n12[0], heures_niv12=round(n12[0] * DUREE_PARTIE_H), parties_niv30=n30[0],
                     heures_niv30=round(n30[0] * DUREE_PARTIE_H), semaines_niv30=round(n30[0] / p["par_semaine"]),
                     points_niv30=points(30, 0), points_100_h=points(*s[int(100 / DUREE_PARTIE_H) - 1][1:3]),
                     heures_tout_prendre=round(tout[0] * DUREE_PARTIE_H) if tout else "", argent_niv30=round(n30[3]))
            cumul = 0.0
            for n, prix in par_niveau.items():
                if prix:
                    cumul += prix
                    x = trouver(lambda e: e[3] >= cumul)
                    l[f"heures_planque_niv{n}"] = round(x[0] * DUREE_PARTIE_H) if x else ""
            logements = [(e["nom"], float(e["fortune_min"])) for e in table("Planque/Logements.csv").values() if float(e["fortune_min"]) > 0] if camp == "VOLEUR" else []
            for maison, fortune in logements:
                x = trouver(lambda e: e[3] >= fortune)
                l[f"heures_{maison}"] = round(x[0] * DUREE_PARTIE_H) if x else ""
            lignes.append(l)
            print(f"   {nom:12} {l['xp_partie_niv1']} à {l['xp_partie_niv25']} XP par partie ; niv. 12 : {l['parties_niv12']} parties ({l['heures_niv12']} h) ; "
                  f"niv. 30 : {l['parties_niv30']} parties, {l['heures_niv30']} h, {l['semaines_niv30']} semaines ; points à 100 h : {l['points_100_h']} ; "
                  f"tout prendre : {l['heures_tout_prendre'] or 'jamais'} h")
            print(f"   {'':12} argent mis de côté au niv. 30 : {l['argent_niv30']} $ ; toutes les installations payées (sans rien acheter d'autre) : "
                  + ", ".join(f"niv. {n} à {l[f'heures_planque_niv{n}'] or 'jamais'} h" for n, x in par_niveau.items() if x))
            if logements:
                print(f"   {'':12} fortune des logements atteinte (rien dépensé) : " + ", ".join(f"{m} {l[f'heures_{m}'] or 'jamais'} h" for m, _ in logements))
    print(f"\nPour mémoire : les 9 voitures du voleur coûtent {VOITURES} $, à retirer de l'argent ci-dessus.")
    if sortie:
        champs = list(dict.fromkeys(k for l in lignes for k in l))
        with open(sortie, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, champs)
            w.writeheader()
            w.writerows(lignes)
    return 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
