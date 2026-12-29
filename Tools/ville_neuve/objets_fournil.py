"""DA5 : les objets de la grande boutique témoin : des COPIES de ses packs, repeintes (aucun original n'est touché),
rangées dans un seul acteur à instances (VN_Fournil_Objets). Appelé par poser_fournil.py.

Repère de la boutique : (x, d) comme fournil.py, z au-dessus du sol ; lacet 0 = l'axe long de l'objet suit la façade."""
import math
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
    "Farine": (S + "GroceryPack/StaticMeshes/SM_Flour", "Farine", False),
    "Cafe": (S + "GroceryPack/StaticMeshes/SM_Coffee", "Petrole", False),
    "Confiture": (S + "GroceryPack/StaticMeshes/SM_Jam2", "Confiture", False),
    "Miel": (S + "GroceryPack/StaticMeshes/SM_Jam1", "Miel", False),
    "Corbeille": (V + "Dishes/StaticMesh_Bowl", "Chene", False),
    "Assiette": (H + "KitchenWare/SM_PlateA", "Faience", False),
    "Tasse": (H + "KitchenWare/SM_CupA", "Faience", False),
    "Cafetiere": (H + "SM_CoffeeMachine", "Anthracite", False),
    "Plante": (H + "SM_PlantB", "Feuillage", False),
    "Sac": (S + "GroceryPack/StaticMeshes/SM_Flour", "Toile", True),
    "Table": (V + "Furniture/StaticMesh_KitchenTable_Small", {"01 - Default": "Anthracite", "02 - Default": "Chene"}, True),
    "Chaise": (V + "Furniture/StaticMesh_Chair", {"07 - Default": "ChenePoutre", "cushion": "Petrole"}, True),
}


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
        poser("Corbeille", x, d, z, 0, (1.3, 1.3, 2.2))
        for k in range(n):
            a = 2 * math.pi * k / n
            r = 0.09 if k else 0.0
            poser("Baguette", x + r * math.cos(a), d + r * math.sin(a), z + 0.07, math.degrees(a), 1.0, alea.uniform(74, 86))

    def rang(noms, x0, x1, d, z, pas, lacet=90.0, e=1.0):
        n = int((x1 - x0) / pas) + 1
        for k in range(n):
            poser(noms[(k // 3) % len(noms)], x0 + k * pas, d + alea.uniform(-0.02, 0.02), z, lacet + alea.uniform(-8, 8), e)

    # les rayons du fond, quatre travées
    d = F.D_SALLE - F.EP / 2 - 0.21
    for x0 in (-1.4, 0.59, 2.58, 4.57):
        rang(("Farine", "Cafe"), x0 + 0.2, x0 + 1.85, d, 0.62, 0.27)
        for z in (1.07, 1.52):
            pile(x0 + 0.55, d, z, 0)
            pile(x0 + 1.45, d, z, 0)
        rang(("Confiture", "Miel"), x0 + 0.2, x0 + 1.85, d, 1.97, 0.2)

    # les étagères derrière le vendeur (elles suivent le mur de droite)
    def mur(d_):
        return F.droite(d_) - F.EP - 0.18

    for k in range(16):
        d_ = 2.85 + k * 0.30
        poser("Farine", mur(d_), d_, 0.62, 0 + alea.uniform(-8, 8))
        poser("Confiture" if (k // 3) % 2 else "Miel", mur(d_), d_, 1.72, 0, 1.2)
        poser("Cafe", mur(d_), d_, 2.27, alea.uniform(-8, 8))
    for d_ in (3.45, 4.35, 5.25, 6.15, 7.05):
        pile(mur(d_), d_, 1.17, 90)

    # le comptoir : la vitrine à deux étages, puis la caisse (posée par le jeu), une corbeille, la cafetière et ses tasses
    x = F.COMPTOIR_X
    for d_ in (3.45, 4.2, 4.9):
        pile(x - 0.05, d_, 1.04, 90)
    for k in range(9):
        d_ = 3.1 + k * 0.25
        if not 3.55 < d_ < 4.1:                        # la place du présentoir du jeu
            poser("Confiture" if k % 2 else "Miel", x - 0.05, d_, 1.40, 0, 1.1)
    corbeille(x - 0.1, 7.0, 0.98, 7)
    poser("Cafetiere", x + 0.05, 7.6, 0.98, 90, 1.2)
    for dx, d_ in ((-0.2, 7.5), (-0.2, 7.68), (-0.2, 7.86)):
        poser("Tasse", x + dx, d_, 0.98, alea.uniform(0, 360), 0.9)
    for k in range(5):
        poser("Assiette", x - 0.08, 6.6, 0.98 + 0.018 * k)

    # la table du milieu : trois corbeilles
    for x0 in (0.65, 1.4, 2.15):
        corbeille(x0, 5.2, 0.80, 8)
    # la devanture, derrière les vitres
    for x0 in (1.0, 3.0, 5.0):
        corbeille(x0, 0.65, 0.55, 7)
    for x0 in (1.7, 3.7):
        rang(("Confiture", "Miel"), x0, x0 + 0.6, 0.55, 0.55, 0.15)
        rang(("Farine",), x0, x0 + 0.6, 0.78, 0.55, 0.22)

    # les sacs de farine près du four
    for x0, d0, e, lacet in ((-6.05, 9.95, 2.7, 15), (-5.5, 10.05, 2.3, -20), (-5.8, 9.45, 2.0, 55)):
        poser("Sac", x0, d0, 0.0, lacet, e)

    # la table des clients, au milieu du tour qu'on fait côté four (controler_fournil.py le vérifie), et deux plantes
    tx, td = -2.4, 4.9
    poser("Table", tx, td, 0.0, 0, 0.9)
    poser("Chaise", tx + 0.445, td - 0.431, 0.0, 46)
    poser("Chaise", tx - 0.445, td + 0.431, 0.0, 226)
    poser("Assiette", tx + 0.1, td - 0.05, 0.71, 0, 0.8)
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


def poser(C, par_nom, verrouiller, a_ecrire):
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

    acteur = par_nom.get("VN_Fournil_Objets")
    if not acteur:
        acteur = C["finir"](u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.Actor, u.Vector(0, 0, 0)),
                            "VN_Fournil_Objets")
    acteur.modify()
    composants = {c.static_mesh.get_name(): c for c in acteur.get_components_by_class(u.InstancedStaticMeshComponent)
                  if c.static_mesh}
    lacet_boutique = math.degrees(math.atan2(F.U[1], F.U[0]))
    par_objet = {}
    for nom, x, d, z, lacet, echelle, tangage in rangement():
        par_objet.setdefault(nom, []).append(_transformation(copies[nom], x, d, z, lacet, echelle, tangage, lacet_boutique))
    for nom, liste in par_objet.items():
        h = composants.get(f"SM_F_{nom}")
        if not h:
            h = C["_composant_instances"](acteur)
            h.set_static_mesh(copies[nom])
        h.modify()
        h.clear_instances()
        h.set_collision_profile_name("BlockAll" if OBJETS[nom][2] else "NoCollision")
        h.add_instances(liste, False, True)
    a_ecrire.append(acteur.get_package())
    u.log_warning(f"FOURNIL objets : {sum(map(len, par_objet.values()))} poses de {len(par_objet)} copies")
