"""S13 (13/11 au soir) : la bijouterie, 1er lieu des 8 images du créateur (image 6 : vitrines dorées, lustre, marbre).

Écrit, lignes de S13 seulement (réécrites à chaque passage) :
  - Data/Commerces.csv : le commerce BIJOUTERIE (un bijoutier non armé : il appuie sur l'alarme (réaction BOUTON), comme le
    bijoutier de *GTA Online* et les bijouteries de *Payday 2*) ;
  - Data/Commerces_Mobilier.csv : la salle (lot de la carte : 10 m de façade le long de y, 8 m de profondeur le long de x,
    façade en +x) : comptoir et caisse au fond, 4 vitrines le long des murs (objectifs VITRINE, habillées par les vitrines de
    ModularBank), coffre dans l'arrière-boutique, caméra, alarme, enregistreur ;
  - Data/TypesLieux.csv : objectifs de BIJOUTERIE ; Data/Butin.csv : ce que donnent la caisse, les vitrines et le coffre.
Les bijoux (fabriqués par l'équipe, consigne §23 : Saved/Claude/Bijoux) seront posés plus tard sur les EMPLACEMENTS ci-dessous :
6 par vitrine (2 rangs de 3 sur le dessus, à 0,95 m), dans le repère de la vitrine.
  python -I -B Tools/commerces/bijouterie.py
"""
import csv
import io
import math
import os

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = os.path.join(RACINE, "Data")
NOTE = "S13 (13/11 soir) : bijouterie, Tools/commerces/bijouterie.py"
# la vitrine : le comptoir vitré du pack Gun_Shop (210 × 80 × 110 cm, plateau intérieur SM_table_2_box à 59,4 cm) ; SM_Display de
# ModularBank, essayé d'abord, est un panneau de 84 × 7 × 53 cm (relevé de l'éditeur du 13/11, 21 h 53), pas une vitrine
VITRINE = "/Game/Gun_Shop/Static_meshes/SM_table_2"
PLATEAU = "/Game/Gun_Shop/Static_meshes/SM_table_2_box"
COMPTOIR = "/Game/StorePropsCollection/StaticMeshes/StoreShelvings2/SM_Counter_4"
COFFRE = "/Game/Gun_Shop/Static_meshes/SM_safe_deposit"

# rôle, nom, fx, fy, dx, dy, z, lacet, collision, maillages, notes   (fx, fy : -1/0/1 = bord du lot ; dx, dy en m)
PLACES = [
    ("COMPTOIR", "BIJOUTERIE_COMPTOIR_PLACE", -1, 0, 1.4, 0.0, 0.0, 0.0, 1, "", "le bijoutier, derrière son comptoir, face à l'entrée"),
    ("DECOR", "BIJOUTERIE_COMPTOIR", -1, 0, 2.1, 0.0, 0.0, 90.0, 1, COMPTOIR, "le comptoir"),
    ("CAISSE", "BIJOUTERIE_CAISSE", -1, 0, 2.1, 1.0, 1.0, 180.0, 0, "", "objectif : la caisse du comptoir"),
    ("HABIT_CAISSE", "BIJOUTERIE_CAISSE_HABIT", 0, 0, 0, 0, 0, 180.0, 0, "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CashRegister", ""),
    ("VITRINE", "BIJOUTERIE_VITRINE_1", 0, -1, 1.2, 0.8, 0.0, 90.0, 0, "", "objectif : vitrine le long du mur -y, côté rue"),
    ("VITRINE", "BIJOUTERIE_VITRINE_2", 0, -1, -1.2, 0.8, 0.0, 90.0, 0, "", "objectif : vitrine le long du mur -y, côté fond"),
    ("VITRINE", "BIJOUTERIE_VITRINE_3", 0, 1, 1.2, -0.8, 0.0, -90.0, 0, "", "objectif : vitrine le long du mur +y, côté rue"),
    ("VITRINE", "BIJOUTERIE_VITRINE_4", 0, 1, -1.2, -0.8, 0.0, -90.0, 0, "", "objectif : vitrine le long du mur +y, côté fond"),
    ("HABIT_VITRINE", "BIJOUTERIE_VITRINE_HABIT", 0, 0, 0, 0, 0, 0.0, 0, "-", "les vitrines sont posées par le kit (Commerces_Kit.csv), "
     "bloquantes : seulement le cube gris caché"),
    ("COFFRE", "BIJOUTERIE_COFFRE", -1, -1, 0.6, 0.8, 0.0, 0.0, 0, "", "objectif : le coffre de l'arrière-boutique"),
    ("HABIT_COFFRE", "BIJOUTERIE_COFFRE_HABIT", 0, 0, 0, 0, 0, 90.0, 0, COFFRE, ""),
    ("BOUTON_ALARME", "BIJOUTERIE_BOUTON_ALARME", -1, 0, 2.0, -0.8, 0.8, 180.0, 1, "", "sous le comptoir"),
    ("ENREGISTREUR", "BIJOUTERIE_ENREGISTREUR", -1, 1, 0.6, -0.8, 1.0, 180.0, 1, "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_PC", ""),
    ("DECOR", "BIJOUTERIE_ENR_TABLE", -1, 1, 0.7, -0.8, 0.0, 180.0, 1, "/Game/StorePropsCollection/StaticMeshes/OfficeFurniture/SM_OfficeTable", ""),
    ("PORTE_SERVICE", "BIJOUTERIE_PORTE_SERVICE", -1, -1, 0.3, 2.5, 0.0, 180.0, 1, "", ""),
    ("CAMERA", "BIJOUTERIE_CAMERA", 1, 1, -0.3, -0.3, 2.75, -140.0, 1, "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera", ""),
    ("PANNEAU", "BIJOUTERIE_PANNEAU", 1, -1, -0.1, 1.5, 1.7, 0.0, 1, "", "derrière la vitrine de la façade"),
    ("CLIENT", "BIJOUTERIE_CLIENT_1", 0, 0, 0.6, 0.6, 0.0, 180.0, 1, "", "un client devant les vitrines"),
]
# les emplacements des bijoux sur chaque vitrine (repère de la vitrine : x le long, y en profondeur, z sur le dessus)
EMPLACEMENTS = [(x, y, 0.95) for y in (-0.12, 0.12) for x in (-0.5, 0.0, 0.5)]

COMMERCE = {"Name": "BIJOUTERIE", "portique": "0", "clients_min": "0", "clients_max": "2", "verif_arme_s": "0.5", "fermeture_fuite_s": "120",
            "reaction_arme": "BOUTON", "zone_alarme": "", "tenue": "POLO", "serveur_terrasse": "0", "aliments": "",
            "riposte_arme_feu_pct": "0", "riposte_couteau_pct": "0", "riposte_sans_arme_pct": "0", "riposte_etalage_pct": "0",
            "riposte_repete_pts": "0", "gerant_arme": "NON", "degainer_s": "1.8", "precision_pct": "25", "riposte_max_s": "10",
            "mains_levees_s": "6", "braquage_s": "20", "tir_intimidation": "0.5", "coup_degats": "10", "a_terre_releve_s": "10",
            "fermeture_mort_min_s": "600", "mefiance_s": "3600", "arme_retour_s": "600", "dos_tourne_s": "1", "dos_tourne_deg": "90",
            "enregistreur": "1", "enregistreur_consulter_s": "3", "enregistreur_casser_s": "2", "enregistreur_memoire_s": "300",
            "camera_entree_portee_m": "20", "menace_portee_m": "8", "menace_s": "6", "menace_alarme_s": "0", "menace_cone_deg": "15",
            "ouvert_de_h": "10", "ouvert_a_h": "19", "ouverts_24h": "", "gestes": "CAISSIER", "sante": "100", "vue_cone_deg": "120",
            "vue_portee_m": "12", "portee_e_m": "2.5", "coup_portee_m": "1.6", "etalage_s": "1", "stock_presentoir": "6", "fuite_s": "4",
            "menace_ouvre": "COFFRE"}

TYPE = ("BIJOUTERIE", "CAISSE;VITRINE;VITRINE;VITRINE;VITRINE;COFFRE")
# butin : (Name, objectif, catégorie, objet, min, max, chance, groupe, quand)
BUTIN = [
    ("BIJOUTERIE_CAISSE_PIECES", "CAISSE", "PIECES", "PIECES", "150", "300", "100", "", ""),
    ("BIJOUTERIE_VITRINE_BIJOUX", "VITRINE", "OBJET", "BIJOUX", "1", "1", "100", "VALEUR", ""),
    ("BIJOUTERIE_COFFRE_BIJOUX", "COFFRE", "OBJET", "BIJOUX", "1", "1", "100", "VALEUR", ""),
    ("BIJOUTERIE_COFFRE_PIECES_NUIT", "COFFRE", "PIECES", "PIECES", "150", "300", "100", "", "FERME"),
]


# ---- les bijoux de l'équipe (consigne §23 ; Saved/Claude/Bijoux, planche validée par le chef) posés dans les 4 vitrines ----
# Thème par vitrine, comme les vitrines des vraies bijouteries (et celles de *Payday 2*) : le joueur voit d'un coup d'œil ce qu'il vole.
# Le butin reste celui du type (BUTIN ci-dessus, le même pour chaque vitrine, comme *Payday 2*) ; les paliers servent à doser.
VITRINES = {
    "BIJOUTERIE_VITRINE_1": ("BAGUES", ["CoussinBague", "Alliance", "Solitaire", "BagueRubis", "BagueEmeraude", "GrosDiamant"]),
    "BIJOUTERIE_VITRINE_2": ("MONTRES", ["PlateauMontres", "MontreAcier", "MontreOr", "MontreSport", "Jonc", "Tennis"]),
    "BIJOUTERIE_VITRINE_3": ("COLLIERS", ["Buste", "ColPerles", "ChainePendentif", "Riviere", "Boucles", "Diademe"]),
    "BIJOUTERIE_VITRINE_4": ("PRESTIGE", ["GrosDiamant", "Diademe", "Riviere", "MontreOr", "Solitaire", "Tennis"]),
}
BIJOUX_UE = "/Game/Commerces/Bijouterie/Bijoux"
RELEVE = os.path.join(RACINE, "Saved", "Claude", "S13", "unreal", "releve")
LISTE = os.path.join(RACINE, "Saved", "Claude", "Bijoux", "liste.csv")
KIT = os.path.join(DATA, "Commerces_Kit.csv")
LOT_CM = (800.0, 1000.0)          # BIJOUTERIE_1 : 8 m de profondeur (x), 10 m de façade (y) (Lieux_VilleNeuve.csv, repère de S9)
LAMPES = [(-1.5, -2.5), (-1.5, 2.5), (1.8, 0.0)]   # au-dessus des vitrines et du comptoir
LAMPE_Z_M, LAMPE_INTENSITE, LAMPE_RAYON_M, LAMPE_COULEUR = 2.9, 3500.0, 7.0, "1:0.9:0.75"   # or chaud (image 6 du créateur)


# repère du maillage SM_table_2 (cm) : centré, bas à 0, long selon x ; le plateau (dessus de SM_table_2_box) à 59,4 cm, 200 × 40 cm
PLATEAU_CM = (59.4, 200.0, 40.0, 0.0, 0.0, "x", "intérieur")
VITRINE_LACET = 90.0     # le long du mur (les places sont tournées de ±90° vers l'allée)


def tailles():
    t = {}
    chemin = os.path.join(RELEVE, "bijoux_tailles.csv")
    if os.path.exists(chemin):
        for l in csv.DictReader(open(chemin, newline="", encoding="utf-8")):
            t[l["maillage"].rsplit("/", 1)[-1]] = {k: float(l[k]) for k in ("min_x", "min_y", "min_z", "max_x", "max_y", "max_z")}
    return t


def kit_bijoux():
    """Lignes CONTENU_VITRINE (cachées une à une quand LEUR vitrine est vidée, HotPointDecor::MontrerContenus) et LUMIERE."""
    plateau, t = PLATEAU_CM, tailles()
    if not t:
        print("bijoux : pas encore de relevé de l'éditeur (Tools/commerces/unreal/import_bijoux.py) : kit non écrit")
        return None
    h, lx, ly, cx, cy, axe, sorte = plateau
    liste = {l["nom"]: l for l in csv.DictReader(open(LISTE, encoding="utf-8-sig"), delimiter=";")}
    places = {nom: (fx, fy, dx, dy, lacet) for _, nom, fx, fy, dx, dy, _, lacet, *_ in PLACES}
    long_, prof = (lx, ly) if axe == "x" else (ly, lx)
    lignes, rapport = [], []
    for vitrine, (theme, noms) in VITRINES.items():
        fx, fy, dx, dy, lacet = places[vitrine]
        px, py = fx * LOT_CM[0] / 200 + dx, fy * LOT_CM[1] / 200 + dy   # m, repère du lot (HotPointVille::PositionLocale)
        lacet = lacet + VITRINE_LACET
        a = math.radians(lacet)
        for role, maillage, coll in (("DECOR", VITRINE, "1"), ("DECOR", PLATEAU, "0")):
            lignes.append({"Name": "BIJOUTERIE_KIT_%02d" % len(lignes), "type": "BIJOUTERIE", "carte": "L_VilleNeuve", "role": role,
                           "maillage": maillage, "x_m": "%.3f" % px, "y_m": "%.3f" % py, "z_m": "0", "lacet_deg": "%.1f" % lacet,
                           "tangage_deg": "0", "roulis_deg": "0", "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": coll,
                           "distance_m": "" if coll == "1" else "25", "intensite": "", "rayon_m": "", "couleur": "",
                           "notes": f"S13 (13/11 soir) : {vitrine}, comptoir vitré du pack Gun_Shop, Tools/commerces/bijouterie.py"})
        for k, nom in enumerate(noms):
            m = "SM_Bijou_" + nom
            if m not in t:
                rapport.append(f"{m} absent du relevé")
                continue
            b = t[m]
            u = (k % 3 - 1) * long_ / 3.4       # 3 le long de la vitrine
            w = (k // 3 - 0.5) * prof / 2.6     # 2 rangs
            # repère de la vitrine (Calage : centrée sur sa boîte, bas au sol, tournée du lacet de la place)
            vx, vy = (cx + u, cy + w) if axe == "x" else (cx + w, cy + u)
            # le bijou : centré sur son emplacement, bas sur le plateau
            vx -= (b["min_x"] + b["max_x"]) / 2
            vy -= (b["min_y"] + b["max_y"]) / 2
            x = px + (vx * math.cos(a) - vy * math.sin(a)) / 100
            y = py + (vx * math.sin(a) + vy * math.cos(a)) / 100
            z = (h - b["min_z"]) / 100 + 0.005
            lignes.append({"Name": "BIJOUTERIE_KIT_%02d" % len(lignes), "type": "BIJOUTERIE", "carte": "L_VilleNeuve", "role": "CONTENU_VITRINE",
                           "maillage": f"{BIJOUX_UE}/{m}", "x_m": "%.3f" % x, "y_m": "%.3f" % y, "z_m": "%.3f" % z, "lacet_deg": "%.1f" % lacet,
                           "tangage_deg": "0", "roulis_deg": "0", "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": "0", "distance_m": "15",
                           "intensite": "", "rayon_m": "", "couleur": "",
                           "notes": f"S13 (13/11 soir) : {vitrine} ({theme}), palier {liste.get(m, {}).get('palier_valeur', '?')}, "
                                    "Tools/commerces/bijouterie.py"})
    for i, (x, y) in enumerate(LAMPES):
        lignes.append({"Name": "BIJOUTERIE_KIT_L%d" % i, "type": "BIJOUTERIE", "carte": "L_VilleNeuve", "role": "LUMIERE", "maillage": "",
                       "x_m": "%.1f" % x, "y_m": "%.1f" % y, "z_m": "%.2f" % LAMPE_Z_M, "lacet_deg": "0", "tangage_deg": "0", "roulis_deg": "0",
                       "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": "0", "distance_m": "", "intensite": "%.0f" % LAMPE_INTENSITE,
                       "rayon_m": "%.0f" % LAMPE_RAYON_M, "couleur": LAMPE_COULEUR,
                       "notes": "S13 (13/11 soir) : lumière dorée de la bijouterie (image 6), Tools/commerces/bijouterie.py"})
    tete, autres = lire(KIT)
    ecrire(KIT, tete, [l for l in autres if l["type"] != "BIJOUTERIE" or l["Name"].startswith("BIJOUTERIE_INT_")] + lignes)
    nb = sum(1 for l in lignes if l["role"] == "CONTENU_VITRINE")
    print(f"bijoux : plateau {sorte} à {h:.1f} cm, {long_:.0f} × {prof:.0f} cm ; {nb} bijoux, {len(VITRINES)} vitrines, {len(LAMPES)} lampes"
          + ("" if not rapport else " ; " + " ; ".join(rapport)))
    # contrôle de l'échelle : taille relevée dans Unreal contre la liste de l'équipe (cm)
    for m, b in sorted(t.items()):
        if m in liste:
            attendu = sorted(float(liste[m][k]) for k in ("largeur_cm", "profondeur_cm", "hauteur_cm"))
            vu = sorted((b["max_x"] - b["min_x"], b["max_y"] - b["min_y"], b["max_z"] - b["min_z"]))
            if any(abs(p - q) > max(0.5, 0.15 * q) for p, q in zip(vu, attendu)):
                print(f"  ÉCHELLE ? {m} : relevé {[round(x, 1) for x in vu]} cm, liste {attendu} cm")
    return lignes


def lire(chemin):
    with open(chemin, newline="", encoding="utf-8") as f:
        texte = f.read()
    l = csv.DictReader(io.StringIO(texte))
    return l.fieldnames, list(l)


def ecrire(chemin, tete, lignes):
    t = io.StringIO()
    w = csv.DictWriter(t, fieldnames=tete, lineterminator="\n")
    w.writeheader()
    w.writerows(lignes)
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        f.write(t.getvalue())


def main():
    # commerce : on garde les modèles de PNJ de l'armurerie (civils stylisés)
    tete, lignes = lire(os.path.join(DATA, "Commerces.csv"))
    modeles = next(l["modeles"] for l in lignes if l["Name"] == "ARMURERIE")
    c = {k: "" for k in tete}
    c.update(COMMERCE)
    c["modeles"] = modeles
    ecrire(os.path.join(DATA, "Commerces.csv"), tete, [l for l in lignes if l["Name"] != "BIJOUTERIE"] + [c])

    tete, lignes = lire(os.path.join(DATA, "Commerces_Mobilier.csv"))
    gardees = [l for l in lignes if l["type"] != "BIJOUTERIE"]
    neuves = []
    for role, nom, fx, fy, dx, dy, z, lacet, coll, maillages, notes in PLACES:
        neuves.append({"Name": nom, "type": "BIJOUTERIE", "role": role, "maillages": maillages, "fx": str(fx), "fy": str(fy),
                       "dx_m": "%.2f" % dx, "dy_m": "%.2f" % dy, "z_m": "%.2f" % z, "lacet_deg": "%.1f" % lacet, "taille_m": "0", "nx": "1",
                       "ny": "1", "nz": "1", "pas_x_m": "0", "pas_y_m": "0", "pas_z_m": "0", "collision": str(coll), "aliment": "", "quand": "",
                       "notes": (notes + " ; " if notes else "") + NOTE})
    ecrire(os.path.join(DATA, "Commerces_Mobilier.csv"), tete, gardees + neuves)

    tete, lignes = lire(os.path.join(DATA, "TypesLieux.csv"))
    for l in lignes:
        if l["Name"] == TYPE[0]:
            l["objectifs"] = TYPE[1]
            l["butin_ecrit_par"] = "S13 (bijouterie)"
    ecrire(os.path.join(DATA, "TypesLieux.csv"), tete, lignes)

    tete, lignes = lire(os.path.join(DATA, "Butin.csv"))
    gardees = [l for l in lignes if l["lieu"] != "BIJOUTERIE"]
    neuves = [dict(zip(tete, (n, "BIJOUTERIE", o, c_, ob, mi, ma, ch, g, q))) for n, o, c_, ob, mi, ma, ch, g, q in BUTIN]
    ecrire(os.path.join(DATA, "Butin.csv"), tete, gardees + neuves)
    print(f"bijouterie : {len(PLACES)} places, {len(BUTIN)} lignes de butin, {len(EMPLACEMENTS)} emplacements de bijoux par vitrine")
    kit_bijoux()


if __name__ == "__main__":
    main()
