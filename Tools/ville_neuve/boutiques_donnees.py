"""DA2 (28/12, demande du créateur) : les boutiques ouvertes des Halles (boutiques.json, écrit par boutiques_plan.py) dans les
tables du jeu : un lieu par boutique, le type ECHOPPE (et ECHOPPE_VIVRES pour l'alimentaire), son mobilier, son butin.
Ne touche que les lignes HALLES_B*, ECHOPPE* ; relançable. Ensuite : python -I -B Tools/commerces/fouille.py (les repères).

  python -I -B -X utf8 Tools/ville_neuve/boutiques_donnees.py
"""
import csv
import io
import json
import math
import sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RACINE / "Tools" / "ville_neuve"))
import fournil as F  # noqa: E402
DATA = RACINE / "Data"
PLAN = RACINE / "Saved" / "Claude" / "TM3" / "blender" / "boutiques.json"
VIVRES = ("BOULANGERIE", "PÂTISSERIE", "TRAITEUR", "CAFÉ", "BISTROT", "ÉPICERIE", "PRIMEURS", "FROMAGERIE", "BOUCHERIE",
          "POISSONNERIE", "TABAC PRESSE")
TYPES = ("ECHOPPE", "ECHOPPE_VIVRES")
# caisse : petite (8 à 20 pièces) et longue à se remplir (900 s) — braquer toute la rue rapporte peu et fait monter la chaleur
BUTIN_MIN, BUTIN_MAX, RESTOCK_S = 8, 20, 900
# les vendeurs : des civils en tenue de ville (pas l'ouvrier casqué du modèle BOULANGERIE)
VENDEURS = "|".join(f"/Game/PNJ/Civils/Civil_{n}/SKM_Civil_{n}" for n in ("14", "11", "01", "17", "12", "13"))
TIROIR = "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CashRegister"


def lire(chemin):
    brut = chemin.read_bytes()
    texte = brut.decode("utf-8-sig")
    lignes = list(csv.reader(io.StringIO(texte, newline="")))
    return brut.startswith(b"\xef\xbb\xbf"), b"\r\n" in brut, lignes[0], lignes[1:]


def ecrire(chemin, bom, crlf, tete, lignes):
    s = io.StringIO()
    csv.writer(s, lineterminator="\r\n" if crlf else "\n").writerows([tete] + lignes)
    chemin.write_bytes((b"\xef\xbb\xbf" if bom else b"") + s.getvalue().encode("utf-8"))


def remplacer(chemin, a_oter, nouvelles):
    """nouvelles : des dictionnaires ; les colonnes non dites restent vides."""
    bom, crlf, tete, lignes = lire(chemin)
    inconnues = {k for n in nouvelles for k in n} - set(tete)
    assert not inconnues, (chemin.name, inconnues)
    lignes = [l for l in lignes if not a_oter(dict(zip(tete, l)))]
    lignes += [[str(n.get(c, "")) for c in tete] for n in nouvelles]
    ecrire(chemin, bom, crlf, tete, lignes)


def commerces():
    chemin = DATA / "Commerces.csv"
    bom, crlf, tete, lignes = lire(chemin)
    if "proximite_m" not in tete:                      # le vendeur n'existe que si un joueur est à moins de tant de mètres
        tete = tete + ["proximite_m"]
        lignes = [l + ["0"] for l in lignes]
    lignes = [l for l in lignes if l[0] not in TYPES]
    modele = dict(zip(tete, next(l for l in lignes if l[0] == "BOULANGERIE")))
    for nom in TYPES:
        d = dict(modele, Name=nom, clients_min="0", clients_max="0", gerant_arme="NON", braquage_s="12", ouvert_de_h="0",
                 ouvert_a_h="24", ouverts_24h="", proximite_m="60", stock_presentoir="4", modeles=VENDEURS,
                 aliments="CAFE|CROISSANT|SANDWICH" if nom == "ECHOPPE_VIVRES" else "")
        lignes.append([d[c] for c in tete])
    ecrire(chemin, bom, crlf, tete, lignes)


def mobilier():
    """Le plan d'une boutique, quelle que soit sa taille : la caisse au fond face à la porte, le milieu libre."""
    out = []
    for typ in TYPES:
        def ligne(nom, role, fx=0, fy=0, dx=0, dy=0, z=0, lacet=0, maillages="", collision=1, aliment="", notes=""):
            out.append(dict(Name=f"{typ}_{nom}", type=typ, role=role, maillages=maillages, fx=fx, fy=fy, dx_m=dx, dy_m=dy, z_m=z,
                            lacet_deg=lacet, taille_m=0, nx=1, ny=1, nz=1, pas_x_m=0, pas_y_m=0, pas_z_m=0, collision=collision,
                            aliment=aliment, notes=notes))
        ligne("COMPTOIR_PLACE", "COMPTOIR", fx=-1, dx=1.0, notes="le vendeur, face à la porte")
        ligne("CAISSE_HABIT", "HABIT_CAISSE", fx=-1, dx=1.65, lacet=180, maillages="-")                      # le comptoir est dans le décor (salles.py)
        ligne("CAISSE", "CAISSE", fx=-1, dx=1.65, lacet=180, collision=0)
        ligne("TIROIR_CAISSE", "DECOR", fx=-1, dx=1.6, dy=0.2, z=0.98, lacet=180, maillages=TIROIR, collision=0)
        ligne("CLIENT_1", "CLIENT", fx=-1, dx=2.45, lacet=180, notes="client au comptoir (S11)")
        ligne("CLIENT_2", "CLIENT", fx=-1, dx=2.45, dy=0.95, lacet=180, notes="le suivant")
        ligne("PORTE_SERVICE", "PORTE_SERVICE", fx=1, dx=-0.3, lacet=180, notes="la fuite : par la porte d'entrée")
        ligne("BOUTON_ALARME", "BOUTON_ALARME", fx=-1, dx=1.4, dy=0.55, z=0.8, lacet=180)
        ligne("PANNEAU", "PANNEAU", fx=1, dx=0.12, dy=-1.25, z=1.7)
        if typ == "ECHOPPE_VIVRES":
            ligne("PRESENTOIR", "PRESENTOIR", fx=-1, dx=1.8, dy=-0.7, z=1.05, aliment="CROISSANT")
            ligne("PRESENTOIR_2", "PRESENTOIR", fx=-1, dx=1.8, dy=0.7, z=1.05, aliment="SANDWICH")
    out += fournil()
    remplacer(DATA / "Commerces_Mobilier.csv", lambda d: d["type"] in TYPES + (F.NOM,), out)


def fournil():
    """Le plan propre à la grande boutique (DA5) : ses lignes remplacent celles du type pour ce seul lieu."""
    out = []

    def ligne(nom, role, x, d, z=0, lacet=180, maillages="", collision=1, aliment="", notes=""):
        dx, dy = F.lieu(x, d)
        out.append(dict(Name=f"{F.NOM}_{nom}", type=F.NOM, role=role, maillages=maillages, fx=0, fy=0, dx_m=dx, dy_m=dy, z_m=z,
                        lacet_deg=lacet, taille_m=0, nx=1, ny=1, nz=1, pas_x_m=0, pas_y_m=0, pas_z_m=0, collision=collision,
                        aliment=aliment, notes=notes))

    x = F.COMPTOIR_X
    ligne("COMPTOIR_PLACE", "COMPTOIR", x + 0.75, F.CENTRE_D, lacet=0, notes="le vendeur, derrière le comptoir")
    ligne("CAISSE_HABIT", "HABIT_CAISSE", x, F.CENTRE_D, maillages="-")
    ligne("CAISSE", "CAISSE", x, F.CENTRE_D, collision=0)
    ligne("TIROIR_CAISSE", "DECOR", x + 0.05, F.CENTRE_D + 0.2, z=0.98, maillages=TIROIR, collision=0)
    ligne("CLIENT_1", "CLIENT", x - 0.85, F.CENTRE_D, notes="client au comptoir (S11)")
    ligne("CLIENT_2", "CLIENT", x - 0.85, F.CENTRE_D - 0.95, notes="le suivant")
    ligne("PORTE_SERVICE", "PORTE_SERVICE", 7.9, 0.5, notes="la fuite : la porte de la petite rue")
    ligne("BOUTON_ALARME", "BOUTON_ALARME", x + 0.3, F.CENTRE_D + 0.55, z=0.8)
    ligne("PANNEAU", "PANNEAU", 6.5, 0.3, z=1.7, lacet=90)
    ligne("PRESENTOIR", "PRESENTOIR", x - 0.1, F.CENTRE_D + 0.9, z=1.05, lacet=0, aliment="CROISSANT")
    ligne("PRESENTOIR_2", "PRESENTOIR", x - 0.1, F.CENTRE_D - 1.6, z=1.4, lacet=0, aliment="SANDWICH")
    return out


def main():
    plan = json.loads(PLAN.read_text(encoding="utf-8"))["boutiques"]
    lieux, lieux_vn = [], []
    for b in sorted((b for b in plan if b.get("ouverte") and not b.get("absorbee")), key=lambda b: b["nom"]):
        (x0, y0), (ux, uy), (nx, ny) = b["p0"], b["u"], b["n"]
        g, d = b["utile"]
        s, prof = (g + d) / 2, b["prof"]
        x, y = x0 + ux * s - nx * prof / 2, y0 + uy * s - ny * prof / 2
        typ = "ECHOPPE_VIVRES" if b["metier"] in VIVRES else "ECHOPPE"
        nom = b["metier"].capitalize() + " des Halles"
        lacet, longueur = math.degrees(math.atan2(ny, nx)), d - g
        if b.get("fournil"):                                      # DA5 : la grande salle, caisse le long du mur de droite
            (x, y), lacet, longueur, prof, nom = F.monde(F.CENTRE_X, F.CENTRE_D), F.LACET, F.LARGEUR, F.PROFONDEUR, F.AFFICHE
        lieux_vn.append(dict(Name=b["nom"], type=typ, carte="L_VilleNeuve", x_m=f"{x:.2f}", y_m=f"{y:.2f}", z_m=f"{b['z'] + 0.02:.2f}",
                             lacet_deg=f"{lacet:.1f}", longueur_m=f"{longueur:.2f}", largeur_m=f"{prof:.2f}",
                             points_fouille=1, fouille_rapide_s=2, fouille_discrete_s=6, restock_s=RESTOCK_S, nom_affiche=nom))
        lieux.append(dict(Name=b["nom"], type=typ, carte="L_VilleNeuve", nom_affiche=nom, cameras=0, gardes=0, vigiles=0,
                          alarme=1, alarme_bouton_muette=1, disponible_si="CAISSE:OUVERT"))
    ancien = lambda d: d["Name"].startswith("HALLES_B")
    remplacer(DATA / "VilleNeuve" / "Lieux_VilleNeuve.csv", ancien, lieux_vn)
    remplacer(DATA / "Lieux.csv", ancien, lieux)
    remplacer(DATA / "TypesLieux.csv", lambda d: d["Name"] in TYPES,
              [dict(Name=t, objectifs="CAISSE", hauteur_m=3.45, fouille_rapide_s=2, fouille_discrete_s=6, restock_s=RESTOCK_S,
                    niveau_requis=0, braquage_ouvre="CAISSE", butin_ecrit_par="commerces") for t in TYPES])
    remplacer(DATA / "Butin.csv", lambda d: d["lieu"] in TYPES,
              [dict(Name=f"{t}_CAISSE_PIECES", lieu=t, objectif="CAISSE", categorie="PIECES", objet="PIECES", quantite_min=BUTIN_MIN,
                    quantite_max=BUTIN_MAX, chance_pct=100) for t in TYPES])
    commerces()
    mobilier()
    print(f"{len(lieux)} boutiques dans les tables, dont {sum(l["type"] == "ECHOPPE_VIVRES" for l in lieux)} d'alimentation")


if __name__ == "__main__":
    main()
