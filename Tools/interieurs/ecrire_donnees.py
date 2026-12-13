"""Écrit les fichiers d'échange des intérieurs depuis les plans (fiche TASKS/TM3i-interieurs.md §3) : jamais à la main.

  python -I -B Tools/interieurs/ecrire_donnees.py

  Data/Interieurs/Lieux_Interieurs.csv     lieu, type_lieu, carte, miroir, maillage : l'acteur « intérieur » de chaque lieu
                                           (carte-tm3 le pose ; miroir = 1 : échelle -1 sur Y, variante en miroir, S11)
  Data/Interieurs/Ouvertures.csv           lieu, type_lieu, ouverture, genre, face, centre_m, largeur_m, hauteur_m, allege_m,
                                           verre : ce que carte-tm3 perce dans la façade de chaque lieu (miroir appliqué)
  Data/Interieurs/Reperes_Interieurs.csv   lieu, type_lieu, nom, x_m, y_m, z_m, lacet_deg, notes : les repères des autres sessions
                                           (miroir appliqué)
  Data/Interieurs/Volumes_Interieurs.csv   carte, lieu, type_lieu, boite, x_m, y_m, z_m, longueur_m, largeur_m, hauteur_m,
                                           lacet_deg, dedans : seulement les lieux dont le « dedans » n'est pas la boîte simple
  Data/Interieurs/Mobilier_Interieurs.csv  lieu, type_lieu, objet, maillage, x_m, y_m, z_m, lacet_deg, place_dx_m, place_dy_m,
                                           place_dz_m, matiere, notes : les objets des packs du créateur (fiche §2 bis, 07/11),
                                           posés par l'acteur « intérieur » au milieu du bas de leur place (miroir appliqué aux
                                           positions et aux lacets, jamais à l'objet)

Lieux : ceux de Data/VilleNeuve/Lieux_VilleNeuve.csv dont le type a un plan, et l'intérieur témoin de la carte d'essai
(TABAC_ESSAI_1, Content/Interieurs/L_Interieurs_Essai.umap, réponse Q2 du créateur, 06/11).
"""
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disposition as DP  # noqa: E402

LIEUX_VN = os.path.join(DP.RACINE, "Data", "VilleNeuve", "Lieux_VilleNeuve.csv")
TEMOINS = [("TABAC_ESSAI_1", "TABAC", "L_Interieurs_Essai")]
# types de Lieux_VilleNeuve.csv -> types des plans (le bar-tabac et le café seront placés par carte-tm3, TM3h)
TYPES = {"TABAC": "TABAC", "BAR": "CAFE"}    # types de Lieux_VilleNeuve.csv -> types des plans (carte-tm3 : les cafés sont BAR, 07/11)
ECART_EMPRISE_M = 0.05


def lieux():
    """Les lieux à écrire : les témoins, puis ceux de la carte dont le type a un plan ET dont l'emprise est celle du plan (murs
    compris) ; sinon le lieu est signalé « plan à adapter » et rien n'est écrit pour lui (pas d'intérieur plus petit ou plus grand
    que son bâtiment)."""
    out = list(TEMOINS)
    if os.path.exists(LIEUX_VN):
        gab = DP.gabarits()
        with open(LIEUX_VN, newline="", encoding="utf-8") as f:
            for l in csv.DictReader(f):
                t = TYPES.get(l["type"])
                if t not in DP.PLANS:
                    continue
                L_, l_ = float(l["longueur_m"] or 0), float(l["largeur_m"] or 0)
                W, D = float(gab[t]["longueur_m"]), float(gab[t]["largeur_m"])
                if abs(L_ - W) > ECART_EMPRISE_M or abs(l_ - D) > ECART_EMPRISE_M:
                    print(f"plan à adapter : {l['Name']} ({t}) a une emprise de {L_:g} x {l_:g} m, le plan fait {W:g} x {D:g} m")
                    continue
                out.append((l["Name"], t, l.get("carte") or "L_VilleNeuve"))
    return out


def _ecrire(nom, entetes, lignes):
    os.makedirs(DP.DATA, exist_ok=True)
    with open(os.path.join(DP.DATA, nom), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(entetes)
        w.writerows(lignes)
    return len(lignes)


def main():
    g = DP.gabarits()
    l_lieux, l_ouv, l_rep, l_mob = [], [], [], []
    for nom, type_lieu, carte in lieux():
        miroir = DP.miroir_du_lieu(nom)
        p = DP.plan_du_lieu(type_lieu, nom)
        l_lieux.append([nom, type_lieu, carte, int(miroir), g[type_lieu]["maillage"]])
        for o in p.ouvertures:
            l_ouv.append([nom, type_lieu, o.nom, o.genre, o.face, f"{o.centre:.3f}", f"{o.largeur:.3f}", f"{o.hauteur:.3f}",
                          f"{o.allege:.3f}", o.verre])
        for m in DP.mobilier(p):
            l_mob.append([nom, type_lieu, m.nom, m.maillage, f"{m.x:.3f}", f"{m.y:.3f}", f"{m.z:.3f}", f"{m.lacet:.1f}",
                          f"{m.dx:.3f}", f"{m.dy:.3f}", f"{m.dz:.3f}", m.matiere, m.notes])
        for r in p.reperes:
            l_rep.append([nom, type_lieu, r.nom, f"{r.x:.3f}", f"{r.y:.3f}", f"{r.z:.3f}", f"{r.lacet:.1f}", r.notes])
    n1 = _ecrire("Lieux_Interieurs.csv", ["lieu", "type_lieu", "carte", "miroir", "maillage"], l_lieux)
    n2 = _ecrire("Ouvertures.csv", ["lieu", "type_lieu", "ouverture", "genre", "face", "centre_m", "largeur_m", "hauteur_m",
                                    "allege_m", "verre"], l_ouv)
    n3 = _ecrire("Reperes_Interieurs.csv", ["lieu", "type_lieu", "nom", "x_m", "y_m", "z_m", "lacet_deg", "notes"], l_rep)
    n4 = _ecrire("Volumes_Interieurs.csv", ["carte", "lieu", "type_lieu", "boite", "x_m", "y_m", "z_m", "longueur_m",
                                            "largeur_m", "hauteur_m", "lacet_deg", "dedans"], [])
    n5 = _ecrire("Mobilier_Interieurs.csv", ["lieu", "type_lieu", "objet", "maillage", "x_m", "y_m", "z_m", "lacet_deg",
                                             "place_dx_m", "place_dy_m", "place_dz_m", "matiere", "notes"], l_mob)
    print(f"{n1} lieux, {n2} ouvertures, {n3} repères, {n4} volumes, {n5} objets de pack écrits dans {DP.DATA}")


if __name__ == "__main__":
    main()
