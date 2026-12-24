"""S13 (13/11) : l'armurerie Gun_Shop jouable sur les lots de la ville neuve.

Entrée : le relevé de la scène de démonstration du pack (/Game/Gun_Shop/Scenes/Gun_shop, fait dans l'éditeur par
Saved/Claude/S13/unreal/releve_gunshop2.py -> gunshop_composants.csv : chaque maillage posé, transformée complète).
Sorties (lignes de S13 seulement, réécrites à chaque passage) :
  - Data/Commerces_Kit.csv : le mobilier du pack posé tel quel dans le lot (type ARMURERIE, carte L_VilleNeuve). Le bâtiment
    (BP_Building : murs, vitrines, portes, plafond, ses lampes) est posé par la session carte (S9, Tools/ville_neuve/kits.py) au
    centre du lot décalé de -45 cm en x : repère du pack -> repère du lot = (x - 0,45 m, y, z).
  - Data/Commerces_Mobilier.csv : les places de jeu de ARMURERIE_1 et ARMURERIE_3 (lignes propres au lieu : elles passent avant
    celles du type, que garde l'armurerie grise de L_Quartier_Proto) posées sur les vrais meubles du pack.
Rien du pack n'est ouvert ni modifié : seulement ses noms de maillages et la scène relevée.

  python -I -B Tools/commerces/kit_armurerie.py [releve.csv]
"""
import csv
import io
import math
import os
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RELEVE = os.path.join(RACINE, "Saved", "Claude", "S13", "unreal", "releve", "gunshop_composants.csv")
COQUE_PACK_TEMP = False        # (13/11 soir) la carte porte encore le BP_Building du pack : ses réglages tant que S9 n'a pas posé la coque de S19
DECALAGE_X_CM = -45.0 if COQUE_PACK_TEMP else 0.0   # BP_Building : -45 cm ; coque de S19 : centrée sur le lot
SOL_Z_M = 0.0 if COQUE_PACK_TEMP else 0.16          # sol de la coque de S19 : pied au z du lot (0,14 m) + 2 cm (S9, 13/11)
FUSION = os.path.join(RACINE, "Saved", "Claude", "S13", "unreal", "releve", "fusion_armurerie.csv")
COQUE_PACK = COQUE_PACK_TEMP   # l'ancien bâtiment du pack (portes forcées, murs invisibles) ; abandonné dès que la coque de S19 est posée
CARTE = "L_VilleNeuve"
LIEUX = ("ARMURERIE_1", "ARMURERIE_3")
NOTE_KIT = "S13 (13/11) : Tools/commerces/kit_armurerie.py, scène Gun_shop du pack"
NOTE_PLACE = "S13 (13/11) : armurerie Gun_Shop, Tools/commerces/kit_armurerie.py"

# acteurs de la scène qui ne sont pas du mobilier : le bâtiment (S9), le ciel, les lumières, les volumes
HORS_KIT = ("BP_Building_C", "BP_Sky_Sphere_C", "PlayerStart", "SkyLight", "DirectionalLight", "AtmosphericFog", "PostProcessVolume",
            "SphereReflectionCapture", "LightmassImportanceVolume", "Landscape", "InstancedFoliageActor")
# meubles qui bloquent (les joueurs et les balles) : comptoirs, vitrines, présentoirs, râtelier, coffres, gros cartons
BLOQUANTS = ("SM_table_1", "SM_table_2", "SM_table_3", "SM_stand", "SM_stand_3", "SM_stand_4", "SM_stand_5", "SM_rack", "SM_safe_deposit",
             "SM_Box_1", "SM_Box_2", "SM_addaks", "SM_drofa", "SM_hyena", "SM_Trashbin")
# le mur d'armes (côté +y du pack, vert) : ses armes sont le contenu du râtelier de la fouille (cachées quand il est vidé)
MUR_ARMES_Y_CM = 400.0
ARMES = ("/Rifle", "/Pistol", "SM_Shotgun", "SM_Rifle_x")


def lire(chemin):
    with open(chemin, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def kit_fusionne():
    """L'armurerie légère (13/11 au soir) : les 4 maillages fusionnés par Tools/commerces/unreal/fusion_armurerie.py, pivot au centre
    de la boutique : 4 lignes au lieu de 1 154 objets."""
    roles = {"MEUBLES": ("DECOR", "1", ""), "OBJETS": ("DECOR", "0", "40"), "MUR_ARMES": ("CONTENU_RATELIER", "0", "40"),
             "VITRES": ("DECOR", "0", "40")}
    lignes = []
    for r in lire(FUSION):
        role, coll, dist = roles[r["groupe"]]
        lignes.append({"type": "ARMURERIE", "carte": CARTE, "role": role, "maillage": r["maillage"],
                       "x_m": "%.3f" % (DECALAGE_X_CM / 100.0), "y_m": "0", "z_m": "%.2f" % SOL_Z_M, "lacet_deg": "0", "tangage_deg": "0", "roulis_deg": "0",
                       "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": coll, "distance_m": dist, "intensite": "", "rayon_m": "",
                       "couleur": "", "notes": "S13 (13/11 soir) : boutique fusionnée, %s pièces, %s triangles" % (r["pieces"], r["triangles"])})
    return lignes


def kit(releve):
    if os.path.exists(FUSION):
        return kit_fusionne()
    lignes = []
    for r in releve:
        if r["genre"] != "MAILLAGE" or r["classe"] in HORS_KIT or r["visible"] != "1":
            continue
        nom = r["maillage"].rsplit("/", 1)[-1]
        x, y, z = float(r["x"]), float(r["y"]), float(r["z"])
        bloque = 1 if (nom in BLOQUANTS and r["collision"] == "1") else 0
        role = "DECOR"
        if y > MUR_ARMES_Y_CM and z > 80.0 and any(a in r["maillage"] for a in ARMES):
            role = "CONTENU_RATELIER"
        lignes.append({
            "type": "ARMURERIE", "carte": CARTE, "role": role, "maillage": r["maillage"],
            "x_m": "%.3f" % ((x + DECALAGE_X_CM) / 100.0), "y_m": "%.3f" % (y / 100.0), "z_m": "%.3f" % (z / 100.0),
            "lacet_deg": "%.2f" % float(r["lacet"]), "tangage_deg": "%.2f" % float(r["tangage"]), "roulis_deg": "%.2f" % float(r["roulis"]),
            "ech_x": "%.3f" % float(r["ech_x"]), "ech_y": "%.3f" % float(r["ech_y"]), "ech_z": "%.3f" % float(r["ech_z"]),
            "collision": str(bloque), "distance_m": "" if bloque else "45", "intensite": "", "rayon_m": "", "couleur": "", "notes": NOTE_KIT})
    return lignes


def ligne_vide(role, maillage, notes):
    return {"type": "ARMURERIE", "carte": CARTE, "role": role, "maillage": maillage, "x_m": "0", "y_m": "0", "z_m": "0", "lacet_deg": "0",
            "tangage_deg": "0", "roulis_deg": "0", "ech_x": "1", "ech_y": "1", "ech_z": "1", "collision": "0", "distance_m": "", "intensite": "",
            "rayon_m": "", "couleur": "", "notes": "S13 (13/11) : " + notes}


def lot(x_cm, y_cm):
    """Repère du pack (cm) -> repère du lot (m)."""
    return (x_cm + DECALAGE_X_CM) / 100.0, y_cm / 100.0


# Les places de jeu, dans le repère du pack (cm), posées sur les meubles relevés (gunshop_composants.csv) :
#   caisse : BP_Cash_machine (-478,9 ; 147,6 ; 93,9) sur le comptoir SM_table_1 (-445 ; 195,5) ; l'armurier derrière, côté fond ;
#   râtelier : la vitrine BP_Table6 (SM_table_2, -106 ; 424) devant le mur d'armes vert (armes à y ≈ 462) ;
#   coffre : BP_Safe_deposit (-672,4 ; 44,9, porte vers -x) ; réserve : l'étagère BP_Rack (-819 ; 237,6) au fond ;
#   porte de service : la porte du mur du fond (SM_Door, x = -980, y ≈ 380) ; entrée : porte métallique de la façade (1001 ; -447).
PLACES = [
    # role, nom, x_cm, y_cm, z_m, lacet, collision, maillages, notes
    ("COMPTOIR", "COMPTOIR_PLACE", -560.0, 215.0, 0.0, 0.0, 1, "", "l'armurier, derrière le comptoir du pack (face à l'entrée)"),
    ("CAISSE", "CAISSE", -478.9, 147.6, 1.0, 0.0, 0, "", "objectif : la caisse du pack (BP_Cash_machine, sur le comptoir)"),
    ("HABIT_CAISSE", "CAISSE_HABIT", 0, 0, 0.0, 0.0, 0, "-", "habillée par le kit (la caisse du pack)"),
    ("RATELIER", "RATELIER", -106.2, 424.3, 0.0, 90.0, 0, "", "objectif : la vitrine devant le mur d'armes ; vidé, les armes du mur disparaissent"),
    ("HABIT_RATELIER", "RATELIER_HABIT", 0, 0, 0.0, 0.0, 0, "-", "habillé par le kit (vitrine et mur d'armes du pack)"),
    ("COFFRE", "COFFRE", -672.4, 44.9, 0.0, 180.0, 0, "", "objectif : le coffre du pack (BP_Safe_deposit)"),
    ("HABIT_COFFRE", "COFFRE_HABIT", 0, 0, 0.0, 0.0, 0, "-", "habillé par le kit (le coffre du pack)"),
    ("RESERVE", "RESERVE", -819.0, 237.6, 0.0, 0.0, 0, "", "objectif : l'étagère de la réserve (BP_Rack)"),
    ("HABIT_RESERVE", "RESERVE_HABIT", 0, 0, 0.0, 0.0, 0, "-", "habillée par le kit (l'étagère du pack)"),
    ("ENREGISTREUR", "ENREGISTREUR", -560.0, 410.0, 1.0, 180.0, 1, "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_PC",
     "l'enregistreur des caméras, au fond derrière le comptoir"),
    ("DECOR", "ENR_TABLE", -560.0, 410.0, 0.0, 180.0, 1, "/Game/StorePropsCollection/StaticMeshes/OfficeFurniture/SM_OfficeTable", ""),
    ("PORTE_SERVICE", "PORTE_SERVICE", -940.0, 380.0, 0.0, 180.0, 1, "", "la porte du mur du fond"),
    ("BOUTON_ALARME", "BOUTON_ALARME", -470.0, 235.0, 0.8, 180.0, 1, "", "sous le comptoir, côté armurier"),
    ("ARME_GERANT", "ARME_GERANT", -520.0, 250.0, 1.0, 0.0, 1, "", "l'armurier : armé au départ (O11)"),
    ("CAMERA", "CAMERA", 940.0, 440.0, 2.75, -150.0, 1, "/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera",
     "au-dessus de l'entrée, vers le comptoir"),
    ("PANNEAU", "PANNEAU", 975.0, -150.0, 1.7, 0.0, 1, "", "derrière la vitrine de la façade"),
    ("DECOR", "CLOCHE_ALARME", 960.0, 0.0, 2.55, 180.0, 0,
     "/Game/StorePropsCollection/StaticMeshes/EengineeringCommunications1/SM_FireAlarm1", "cloche de l'alarme"),
    ("CLIENT", "CLIENT_1", -330.0, 150.0, 0.0, 180.0, 1, "", "client PNJ au comptoir (S11)"),
    ("CLIENT", "CLIENT_2", -250.0, 60.0, 0.0, 180.0, 1, "", "le suivant, dans la file"),
]


def places():
    lignes = []
    for lieu in LIEUX:
        for role, nom, xc, yc, z, lacet, coll, maillages, notes in PLACES:
            x, y = lot(xc, yc) if role and not role.startswith("HABIT_") else (0.0, 0.0)
            lignes.append({"Name": f"{lieu}_{nom}", "type": lieu, "role": role, "maillages": maillages, "fx": "0", "fy": "0",
                           "dx_m": "%.3f" % x, "dy_m": "%.3f" % y, "z_m": "%.2f" % (z + SOL_Z_M), "lacet_deg": "%.1f" % lacet, "taille_m": "0",
                           "nx": "1", "ny": "1", "nz": "1", "pas_x_m": "0", "pas_y_m": "0", "pas_z_m": "0", "collision": str(coll),
                           "aliment": "", "quand": "", "notes": (notes + " ; " if notes else "") + NOTE_PLACE})
    return lignes


def ecrire(chemin, tete, lignes):
    tampon = io.StringIO()
    w = csv.DictWriter(tampon, fieldnames=tete, lineterminator="\n")
    w.writeheader()
    w.writerows(lignes)
    with open(chemin, "w", newline="", encoding="utf-8") as f:
        f.write(tampon.getvalue())


def main(releve_chemin=RELEVE):
    data = os.path.join(RACINE, "Data")
    releve = lire(releve_chemin)
    k = kit(releve)
    tete_kit = ["Name", "type", "carte", "role", "maillage", "x_m", "y_m", "z_m", "lacet_deg", "tangage_deg", "roulis_deg", "ech_x",
                "ech_y", "ech_z", "collision", "distance_m", "intensite", "rayon_m", "couleur", "notes"]
    if COQUE_PACK:   # l'ancien bâtiment du pack (BP_Building) : porte forcée et murs invisibles
        # la porte métallique de la façade du bâtiment de la carte (BP_Building, fermée et bloquante) : ouverte par le jeu (S9, 13/11)
        k.append({"type": "ARMURERIE", "carte": CARTE, "role": "PORTE_OUVERTE", "maillage": "/Game/Gun_Shop/Static_meshes/Building/SM_Door_metal",
                  "x_m": "0", "y_m": "0", "z_m": "0", "lacet_deg": "0", "tangage_deg": "0", "roulis_deg": "0", "ech_x": "1", "ech_y": "1",
                  "ech_z": "1", "collision": "0", "distance_m": "", "intensite": "", "rayon_m": "", "couleur": "",
                  "notes": "porte de devant du bâtiment de la carte : ouverte (boutique ouverte sur la rue, comme les commerces de GTA)"})
        # les murs du bâtiment du pack bouchent la porte pour les personnages (collision simple du mur de façade : essais du 13/11) :
        # ils ne bloquent plus les personnages (balles et caméra : toujours), des murs invisibles « personnages seulement » les remplacent,
        # avec le trou de la porte de devant (centrée sur y = -4,0 m, 1,2 m) et celui de la porte de service (y = 3,8 m)
        for nom in ("SM_Wall_out", "SM_Wall", "SM_Window", "SM_Door_metal_frame", "SM_Door_frame", "SM_Door", "SM_Wall_wood", "SM_Jalousie",
                    "SM_Jalousie_2", "SM_Open", "SM_Door_system"):
            k.append(ligne_vide("SANS_COLLISION_PION", "/Game/Gun_Shop/Static_meshes/Building/" + nom, "ne bloque plus les personnages"))
        x0, x1, y1, h = -10.45, 9.55, 4.7, 3.5          # faces intérieures des murs du bâtiment (repère du lot, m), hauteur
        for (cx, cy, sx, sy, quoi) in (
                (x1 + 0.15, (-3.4 + y1 + 0.3) / 2, 0.3, (y1 + 0.3) - (-3.4), "façade, à droite de la porte"),
                (x1 + 0.15, (-(y1 + 0.3) - 4.6) / 2, 0.3, (y1 + 0.3) - 4.6, "façade, à gauche de la porte"),
                (x0 - 0.15, (-(y1 + 0.3) + 3.2) / 2, 0.3, 3.2 + (y1 + 0.3), "fond, jusqu'à la porte de service"),
                (x0 - 0.15, (4.4 + y1 + 0.3) / 2, 0.3, (y1 + 0.3) - 4.4, "fond, après la porte de service"),
                ((x0 + x1) / 2, y1 + 0.15, (x1 - x0) + 0.6, 0.3, "côté +y"),
                ((x0 + x1) / 2, -(y1 + 0.15), (x1 - x0) + 0.6, 0.3, "côté -y")):
            l = ligne_vide("MUR_INVISIBLE", "", "mur pour les personnages : " + quoi)
            l.update({"x_m": "%.3f" % cx, "y_m": "%.3f" % cy, "z_m": "%.2f" % (h / 2), "ech_x": "%.3f" % sx, "ech_y": "%.3f" % sy, "ech_z": "%.2f" % h})
            k.append(l)
    for i, l in enumerate(k):
        l["Name"] = "ARMURERIE_KIT_%04d" % i
    # Conserver aussi les plafonniers de la salle lors de la regeneration du mobilier.
    chemin_kit = os.path.join(data, "Commerces_Kit.csv")
    autres = [l for l in lire(chemin_kit) if l["type"] != "ARMURERIE" or l["role"] == "LUMIERE"] if os.path.exists(chemin_kit) else []
    ecrire(chemin_kit, tete_kit, k + autres)

    chemin = os.path.join(data, "Commerces_Mobilier.csv")
    with open(chemin, newline="", encoding="utf-8") as f:
        texte = f.read()
    lecteur = csv.DictReader(io.StringIO(texte))
    tete = lecteur.fieldnames
    gardees = [l for l in lecteur if l["type"] not in LIEUX]
    ecrire(chemin, tete, gardees + places())
    roles = {}
    for l in k:
        roles[l["role"]] = roles.get(l["role"], 0) + 1
    print(f"Commerces_Kit.csv : {len(k)} objets ({roles}), {sum(1 for l in k if l['collision'] == '1')} bloquants, "
          f"{len({l['maillage'] for l in k})} maillages ; Commerces_Mobilier.csv : {len(places())} places pour {', '.join(LIEUX)}")


if __name__ == "__main__":
    main(*sys.argv[1:])
