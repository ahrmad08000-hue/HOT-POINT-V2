"""DA5 : les objets de la grande boutique témoin : des COPIES de ses packs, repeintes (aucun original n'est touché), et ce que
les packs n'ont pas, modelé par blender/fournil_decor.py ; le tout dans un seul acteur à instances (VN_Fournil_Objets).
Appelé par poser_fournil.py.

Repère de la boutique : (x, d) comme fournil.py, z au-dessus du sol ; lacet 0 = l'axe long de l'objet suit la façade."""
import math
import os
import random

import unreal as u

import fournil as F

DOSSIER = "/Game/VilleNeuve/Objets/Fournil"
S = "/Game/StorePropsCollection/StaticMeshes/"
H = "/Game/HQ_ResidentialHouse/Meshes/"
V = "/Game/Vendors_And_Customers/Props/"
# copie -> (original, matière MI_VN_F_* de tous les emplacements ou {emplacement: matière}, solide)
OBJETS = {
    "Baguette": (S + "GroceryPack/StaticMeshes/SM_Baguette", "Croute", False),
    "Cafe": (S + "GroceryPack/StaticMeshes/SM_Coffee", "Petrole", False),
    "Confiture": (S + "GroceryPack/StaticMeshes/SM_Jam2", "Confiture", False),
    "Miel": (S + "GroceryPack/StaticMeshes/SM_Jam1", "Miel", False),
    "Assiette": (H + "KitchenWare/SM_PlateA", "Faience", False),
    "Tasse": (H + "KitchenWare/SM_CupA", "Faience", False),
    "Plante": (H + "SM_PlantB", "Feuillage", False),
    "Table": (V + "Furniture/StaticMesh_KitchenTable_Small", {"01 - Default": "Anthracite", "02 - Default": "Chene"}, True),
    "Chaise": (V + "Furniture/StaticMesh_Chair", {"07 - Default": "ChenePoutre", "cushion": "Petrole"}, True),
}
# copie -> solide : les modèles F_<nom>.fbx de fournil_decor.py (leurs emplacements portent le nom de la matière)
MODELES = {"Miche": False, "Batard": False, "Croissant": False, "PainChocolat": False, "Chausson": False, "Brioche": False,
           "Tarte": False, "Corbeille": False, "Sac": True, "Farine": False, "Plateau": False, "Cafetiere": False}


def rangement():
    """La liste des poses : (copie, x, d, z, lacet, échelle (ex, ey, ez), tangage). (x, d) est le milieu de l'objet, z son dessous."""
    alea = random.Random(29)
    poses = []

    def poser(nom, x, d, z, lacet=0.0, e=1.0, tangage=0.0):
        poses.append((nom, x, d, z, lacet, e if isinstance(e, tuple) else (e, e, e), tangage))

    def pile(x, d, z, lacet):
        """Cinq baguettes couchées : trois dessous, deux dessus."""
        a = math.radians(lacet)
        for ecart, haut in ((-0.11, 0), (0.0, 0), (0.11, 0), (-0.055, 0.055), (0.055, 0.055)):
            poser("Baguette", x - math.sin(a) * ecart + alea.uniform(-0.02, 0.02), d + math.cos(a) * ecart, z + haut,
                  lacet + alea.uniform(-3, 3))

    def corbeille(x, d, z, n):
        """Une corbeille et ses baguettes debout, un peu en éventail."""
        poser("Corbeille", x, d, z, alea.uniform(0, 360), (1.0, 1.0, 1.7))
        for k in range(n):
            a = 2 * math.pi * k / n
            r = 0.09 if k else 0.0
            poser("Baguette", x + r * math.cos(a), d + r * math.sin(a), z + 0.07, math.degrees(a), 1.0, alea.uniform(74, 86))

    def panier(x, d, z, quoi):
        """Une corbeille garnie de miches ou de croissants."""
        poser("Corbeille", x, d, z, alea.uniform(0, 360))
        if quoi == "Miche":
            for k in range(3):
                a = 2 * math.pi * k / 3 + 0.4
                poser("Miche", x + 0.068 * math.cos(a), d + 0.068 * math.sin(a), z + 0.015, alea.uniform(0, 360), 0.68)
            poser("Miche", x, d, z + 0.085, alea.uniform(0, 360), 0.68)
        else:
            for n, r, h in ((6, 0.085, 0.015), (3, 0.045, 0.06), (1, 0.0, 0.10)):
                for k in range(n):
                    a = 2 * math.pi * k / n + h * 20
                    poser(quoi, x + r * math.cos(a), d + r * math.sin(a), z + h, math.degrees(a) + 90, 0.85)

    def plateau(x, d, z, quoi):
        """Un plateau bordé de laiton et ses viennoiseries en rangs."""
        poser("Plateau", x, d, z, 0)
        if quoi == "Tarte":
            poser(quoi, x, d, z + 0.012, alea.uniform(0, 360))
            return
        colonnes = (-0.10, 0.10) if quoi == "Chausson" else (-0.14, 0.0, 0.14)
        for dx in colonnes:
            for dd in (-0.066, 0.066):
                poser(quoi, x + dx, d + dd, z + 0.012, alea.uniform(-12, 12), 0.88)

    def rang(noms, x0, x1, d, z, pas, lacet=90.0, e=1.0):
        n = int((x1 - x0) / pas + 1e-6) + 1
        for k in range(n):
            poser(noms[(k // 3) % len(noms)], x0 + k * pas, d + alea.uniform(-0.02, 0.02), z, lacet + alea.uniform(-8, 8), e)

    # les rayons du fond, quatre travées : sacs et pots en bas, miches et bâtards, paniers et baguettes, confitures en haut
    d = F.D_SALLE - F.EP / 2 - 0.21
    for i, x0 in enumerate((-1.4, 0.59, 2.58, 4.57)):
        rang(("Farine", "Cafe"), x0 + 0.2, x0 + 1.85, d, 0.62, 0.27, 0.0)
        if i % 2:
            rang(("Batard",), x0 + 0.27, x0 + 1.75, d, 1.07, 0.365, 15.0)
            pile(x0 + 0.55, d, 1.52, 0)
            pile(x0 + 1.45, d, 1.52, 0)
        else:
            rang(("Miche",), x0 + 0.23, x0 + 1.80, d, 1.07, 0.31, 0.0)
            panier(x0 + 0.55, d, 1.52, "Miche")
            panier(x0 + 1.45, d, 1.52, "Croissant")
        rang(("Confiture", "Miel"), x0 + 0.2, x0 + 1.85, d, 1.97, 0.2)

    # les étagères derrière le vendeur (elles suivent le mur de droite)
    def mur(d_):
        return F.droite(d_) - F.EP - 0.18

    for k in range(16):
        d_ = 2.85 + k * 0.30
        poser("Farine", mur(d_), d_, 0.62, 90 + alea.uniform(-8, 8))
        poser("Confiture" if (k // 3) % 2 else "Cafe", mur(d_), d_, 2.27, alea.uniform(-8, 8), 1.1)
    for k in range(13):
        d_ = 2.95 + k * 0.37
        poser("Batard" if (k // 3) % 2 else "Miche", mur(d_), d_, 1.17, 90 + alea.uniform(-10, 10))
    for k, d_ in enumerate((3.1, 3.85, 4.6, 5.35, 6.1, 6.85, 7.4)):
        panier(mur(d_), d_, 1.72, "Croissant" if k % 2 else "Miche")

    # le comptoir : la vitrine à deux étages (plateaux en bas, tartes et brioches sur le marbre), puis des corbeilles, la
    # caisse (posée par le jeu), la cafetière et ses tasses
    x = F.COMPTOIR_X
    for k, quoi in enumerate(("Croissant", "PainChocolat", "Chausson", "Brioche", "Croissant", "PainChocolat", "Chausson")):
        plateau(x - 0.04, 3.14 + k * 0.32, 1.04, quoi)
    for d_, quoi in ((3.12, "Tarte"), (3.43, "Brioche"), (4.27, "Tarte"), (4.57, "Brioche"), (4.87, "Tarte"), (5.12, "Brioche")):
        poser(quoi, x - 0.05, d_, 1.40, alea.uniform(0, 360), 0.9 if quoi == "Tarte" else 1.0)
    panier(x - 0.1, 5.62, 0.98, "Croissant")
    panier(x - 0.1, 6.10, 0.98, "Miche")
    corbeille(x - 0.1, 7.0, 0.98, 7)
    poser("Cafetiere", x + 0.05, 7.6, 0.98, 90)
    for dx, d_ in ((-0.24, 7.45), (-0.24, 7.6), (-0.24, 7.92)):
        poser("Tasse", x + dx, d_, 0.98, alea.uniform(0, 360), 0.9)
    for k in range(5):
        poser("Assiette", x - 0.08, 6.6, 0.98 + 0.018 * k)

    # la table du milieu : trois corbeilles de baguettes, des miches, des bâtards et deux tartes
    for x0 in (0.65, 1.4, 2.15):
        corbeille(x0, 5.2, 0.80, 8)
    for x0 in (0.95, 1.25, 1.55, 1.85):
        poser("Miche", x0, 4.76, 0.80, alea.uniform(0, 360), 0.9)
    for x0 in (1.0, 1.4, 1.8):
        poser("Batard", x0, 5.64, 0.80, alea.uniform(-12, 12))
    plateau(0.45, 4.76, 0.80, "Tarte")
    plateau(2.33, 4.76, 0.80, "Croissant")
    # la devanture, derrière les vitres
    for x0 in (1.0, 3.0, 5.0):
        corbeille(x0, 0.65, 0.55, 7)
    for x0, quoi in ((2.0, "Croissant"), (4.0, "Tarte")):
        plateau(x0, 0.65, 0.55, quoi)
    for x0 in (1.48, 2.52, 3.48, 4.52):
        poser("Miche", x0, 0.62, 0.55, alea.uniform(0, 360))

    # quelques pains qui refroidissent sur la pierre du four
    for nom, x0, d0, lacet in (("Miche", -2.45, 7.80, 20), ("Miche", -2.32, 8.12, 70), ("Batard", -4.62, 7.82, 50)):
        poser(nom, x0, d0, 1.075, lacet)

    # les sacs de farine près du four
    for x0, d0, e, lacet in ((-5.35, 7.95, 1.75, 15), (-5.8, 8.35, 1.5, -20), (-5.3, 8.5, 1.3, 40)):
        poser("Sac", x0, d0, 0.0, lacet, e)

    # la table des clients, au milieu du tour qu'on fait côté four (controler_fournil.py le vérifie), et deux plantes
    tx, td = -2.4, 4.9
    poser("Table", tx, td, 0.0, 0, 0.9)
    poser("Chaise", tx + 0.445, td - 0.431, 0.0, 46)
    poser("Chaise", tx - 0.445, td + 0.431, 0.0, 226)
    poser("Assiette", tx + 0.1, td - 0.05, 0.71, 0, 0.8)
    poser("Croissant", tx + 0.1, td - 0.05, 0.725, 30, 0.85)
    poser("Tasse", tx - 0.15, td + 0.1, 0.71, 30, 0.9)
    poser("Plante", 8.95, 0.75, 0.0, 0)
    poser("Plante", -4.6, 3.6, 0.0, 120)
    return poses


def _transformation(sm, x, d, z, lacet, echelle, tangage, lacet_boutique):
    """Pose par le milieu et le dessous de la boîte de l'objet, quel que soit le pivot que son pack lui a donné."""
    b = sm.get_bounding_box()
    rotation = u.Rotator(roll=0, pitch=tangage, yaw=lacet_boutique + lacet)
    taille = u.Vector(*echelle)
    brute = u.Transform(u.Vector(0, 0, 0), rotation, taille)
    coins = [u.MathLibrary.transform_location(brute, u.Vector(i, j, k))
             for i in (b.min.x, b.max.x) for j in (b.min.y, b.max.y) for k in (b.min.z, b.max.z)]
    milieu_x = (min(c.x for c in coins) + max(c.x for c in coins)) / 2
    milieu_y = (min(c.y for c in coins) + max(c.y for c in coins)) / 2
    bas = min(c.z for c in coins)
    wx, wy = F.monde(x, d)
    lieu = u.Vector(100 * wx - milieu_x, 100 * wy - milieu_y, 100 * (F.Z + 0.02 + z) - bas)
    return u.Transform(lieu, rotation, taille)


def poser(C, par_nom, verrouiller, a_ecrire, fbx):
    E = u.EditorAssetLibrary
    E.make_directory(DOSSIER)
    copies = {}
    for nom, (original, matieres, solide) in OBJETS.items():
        chemin = f"{DOSSIER}/SM_F_{nom}"
        if E.does_asset_exist(chemin):
            verrouiller(chemin)
            sm = u.load_asset(chemin)
        else:
            sm = E.duplicate_asset(original, chemin)
        assert sm, original
        emplacements = [str(s.get_editor_property("material_slot_name")) for s in sm.get_editor_property("static_materials")]
        if isinstance(matieres, str):
            matieres = {e: matieres for e in emplacements}
        mats = {e: u.load_asset(f"{C['MATIERES']}/MI_VN_F_{m}") for e, m in matieres.items()}
        assert all(mats.values()), (nom, matieres)
        manque = C["habiller"](sm, mats, solide)
        assert not manque, (nom, manque)
        nanite = sm.get_editor_property("nanite_settings")          # objets légers : sans Nanite, les instances suffisent
        nanite.set_editor_property("enabled", False)
        sm.set_editor_property("nanite_settings", nanite)
        assert E.save_loaded_asset(sm, False), nom
        copies[nom] = sm
    for nom, solide in MODELES.items():
        chemin = f"{DOSSIER}/SM_F_{nom}"
        if E.does_asset_exist(chemin):          # à neuf : réimportée par-dessus, une copie garde ses anciennes matières
            verrouiller(chemin)
            assert E.delete_asset(chemin), chemin
        sm = C["importer_fbx"](os.path.join(fbx, f"F_{nom}.fbx"), DOSSIER)
        cases = {str(s.get_editor_property("material_slot_name")) for s in sm.get_editor_property("static_materials")}
        mats = {e: u.load_asset(f"{C['MATIERES']}/MI_{e.split('.')[0]}") for e in cases}
        assert all(mats.values()), (nom, cases)
        manque = C["habiller"](sm, mats, solide)
        assert not manque, (nom, manque)
        nanite = sm.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", False)
        sm.set_editor_property("nanite_settings", nanite)
        assert E.save_loaded_asset(sm, False), nom
        copies[nom] = sm

    acteur = par_nom.get("VN_Fournil_Objets")
    if not acteur:
        acteur = C["finir"](u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0)),
                            "VN_Fournil_Objets")
    acteur.modify()
    composants = list(acteur.get_components_by_class(u.InstancedStaticMeshComponent))
    lacet_boutique = math.degrees(math.atan2(F.U[1], F.U[0]))
    par_objet = {}
    for nom, x, d, z, lacet, echelle, tangage in rangement():
        par_objet.setdefault(nom, []).append(_transformation(copies[nom], x, d, z, lacet, echelle, tangage, lacet_boutique))
    for i, (nom, liste) in enumerate(sorted(par_objet.items())):     # un composant par copie, les mêmes d'une pose à l'autre
        h = composants[i] if i < len(composants) else C["_composant_instances"](acteur)
        h.modify()
        h.clear_instances()
        h.set_static_mesh(copies[nom])
        solide = OBJETS[nom][2] if nom in OBJETS else MODELES[nom]
        h.set_collision_profile_name("BlockAll" if solide else "NoCollision")
        h.add_instances(liste, False, True)
    for h in composants[len(par_objet):]:
        h.modify()
        h.clear_instances()
    a_ecrire.append(acteur.get_package())
    u.log_warning(f"FOURNIL objets : {sum(map(len, par_objet.values()))} poses de {len(par_objet)} copies")
