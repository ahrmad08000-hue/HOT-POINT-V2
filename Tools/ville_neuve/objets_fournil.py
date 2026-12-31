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
    """La liste des poses : (copie, x, d, z, lacet, échelle (ex, ey, ez), tangage). (x, d) est le milieu de l'objet, z son dessous.
    La plupart sont dites dans le repère de la salle (g, s) : `salle` les tourne ; `rue` les dit en (x, d)."""
    alea = random.Random(29)
    poses = []

    def rue(nom, x, d, z, lacet=0.0, e=1.0, tangage=0.0):
        poses.append((nom, x, d, z, lacet, e if isinstance(e, tuple) else (e, e, e), tangage))

    def poser(nom, g, s, z, lacet=0.0, e=1.0, tangage=0.0):
        x, d = F.salle(g, s)
        rue(nom, x, d, z, lacet + F.ANGLE_SALLE, e, tangage)

    def corbeille(g, s, z, n, ou=poser):
        """Une corbeille et ses baguettes debout, un peu en éventail."""
        ou("Corbeille", g, s, z, alea.uniform(0, 360), (1.0, 1.0, 1.7))
        for k in range(n):
            a = 2 * math.pi * k / n
            r = 0.09 if k else 0.0
            ou("Baguette", g + r * math.cos(a), s + r * math.sin(a), z + 0.07, math.degrees(a), 1.0, alea.uniform(74, 86))

    def panier(g, s, z, quoi, ou=poser, e=1.0):
        """Une corbeille garnie de miches ou de croissants."""
        ou("Corbeille", g, s, z, alea.uniform(0, 360), e)
        if quoi == "Miche":
            for k in range(3):
                a = 2 * math.pi * k / 3 + 0.4
                ou("Miche", g + 0.068 * e * math.cos(a), s + 0.068 * e * math.sin(a), z + 0.015, alea.uniform(0, 360), 0.68 * e)
            ou("Miche", g, s, z + 0.085 * e, alea.uniform(0, 360), 0.68 * e)
        else:
            for n, r, h in ((6, 0.085, 0.015), (3, 0.045, 0.06), (1, 0.0, 0.10)):
                for k in range(n):
                    a = 2 * math.pi * k / n + h * 20
                    ou(quoi, g + r * e * math.cos(a), s + r * e * math.sin(a), z + h * e, math.degrees(a) + 90, 0.85 * e)

    def plateau(g, s, z, quoi, lacet=0.0):
        """Un plateau bordé de laiton et ses viennoiseries en rangs."""
        poser("Plateau", g, s, z, lacet, 0.86)
        if quoi == "Tarte":
            poser(quoi, g, s, z + 0.012, alea.uniform(0, 360), 0.95)
            return
        c, sn = math.cos(math.radians(lacet)), math.sin(math.radians(lacet))
        colonnes = (-0.085, 0.085) if quoi == "Chausson" else (-0.12, 0.0, 0.12)
        for du in colonnes:
            for dv in (-0.056, 0.056):
                poser(quoi, g + du * c - dv * sn, s + du * sn + dv * c, z + 0.012, lacet + alea.uniform(-12, 12), 0.80)

    # ---- le comptoir : des plateaux sur le marbre côté salle, un étage de tartes et de brioches, la place de la caisse (posée
    # par le jeu) laissée libre, puis les corbeilles, la cafetière et ses tasses
    def axe(s, ecart=0.0):
        """(g, s) sur le comptoir à la profondeur s, écarté vers la salle ; et le lacet de ses plateaux (grand côté le long)."""
        cap = F.comptoir_cap(s)
        a = math.radians(cap - 90)                  # la normale vers la salle
        return F.comptoir_g(s) + ecart * math.cos(a), s + ecart * math.sin(a), cap

    fournees = ("Croissant", "PainChocolat", "Chausson", "Brioche")
    # les deux places que le jeu garnit (boutiques_donnees : PRESENTOIR et PRESENTOIR_2) restent libres
    g, s_, cap = axe(F.VENDEUR[1] - 1.6, 0.10)
    poser("Plateau", g, s_, 0.985, cap, 0.86)                                   # sous les sandwichs
    for k, s in enumerate((2.68, 3.05, 3.42, 3.79, 4.16, 4.53, 5.87, 6.24)):
        if abs(s - (F.VENDEUR[1] - 1.6)) < 0.45 or abs(s - (F.VENDEUR[1] + 1.0)) < 0.3:
            continue
        g, s_, cap = axe(s, 0.10)
        plateau(g, s_, 0.985, fournees[k % 4] if k % 5 != 4 else "Tarte", cap)
    for k, s in enumerate((2.72, 3.08, 3.44, 3.80, 4.16, 4.50, 5.90, 6.24)):
        g, s_, _ = axe(s, -0.07)
        quoi = ("Tarte", "Brioche", "Croissant")[k % 3]
        if quoi == "Croissant":
            panier(g, s_, 1.265, quoi, e=0.72)
        else:
            poser(quoi, g, s_, 1.265, alea.uniform(0, 360), 0.78 if quoi == "Tarte" else 1.0)
    panier(*axe(2.34, 0.0)[:2], 0.985, "Brioche")
    for s, quoi in ((6.68, "Croissant"), (7.05, "Miche")):
        panier(*axe(s, 0.02)[:2], 0.985, quoi)
    g, s_, cap = axe(7.40, 0.05)
    plateau(g, s_, 0.985, "PainChocolat", cap)
    g, s_, cap = axe(7.72, -0.02)
    poser("Cafetiere", g, s_, 0.985, cap)          # sa face utile (+Y) vers le vendeur
    for s, ecart in ((7.45, -0.22), (4.82, -0.20), (4.90, -0.24)):
        g, s_, _ = axe(s, ecart)
        poser("Tasse", g, s_, 0.985, alea.uniform(0, 360), 0.9)
    for k in range(5):
        g, s_, _ = axe(6.55, -0.22)
        poser("Assiette", g, s_, 0.985 + 0.018 * k)

    # ---- le mur de droite, derrière le vendeur
    def droit(s, e):
        """g à e mètres de la face du mur de droite."""
        return F.mur_droit(s) + F.EP / 2 + e

    cap_droit = math.degrees(math.atan2(F.SALLE_S, F.DROIT_FOND - F.mur_droit(0.0)))
    for k in range(7):                              # le meuble bas : pots et paquets
        s = 2.15 + k * 0.30
        poser(("Confiture", "Miel", "Cafe")[k % 3], droit(s, 0.17), s, 0.90, alea.uniform(0, 360), 1.15)
    for s, quoi in ((3.0, "Farine"), (3.2, "Cafe"), (3.38, "Cafe"), (4.1, "Farine")):     # la haute étagère, entre les caisses
        poser(quoi, droit(s, 0.13), s, 2.38, alea.uniform(-15, 15), 1.1)
    for i, (s0, s1) in enumerate(((6.64, 7.37), (7.41, 8.14), (8.18, 8.91))):        # le grand casier, trois travées
        m = (s0 + s1) / 2
        for k in range(3):                                                           # miches en bas
            poser("Miche", droit(m, 0.23), s0 + 0.13 + k * 0.235, 0.90, alea.uniform(0, 360), 0.9)
        for k in range(4):                                                           # bâtards au-dessus
            poser("Batard", droit(m, 0.22), s0 + 0.11 + k * 0.175, 1.32, cap_droit - 90 + alea.uniform(-8, 8), 0.92)
        if i < 2:                                                                    # les baguettes debout
            corbeille(droit(m - 0.2, 0.22), m - 0.2, 1.74, 9)
            corbeille(droit(m + 0.2, 0.22), m + 0.2, 1.74, 9)
        else:
            panier(droit(m - 0.19, 0.22), m - 0.19, 1.74, "Croissant")
            panier(droit(m + 0.19, 0.22), m + 0.19, 1.74, "Miche")
        for k in range(3):                                                           # pots en haut
            poser("Confiture" if (i + k) % 2 else "Miel", droit(m, 0.20), s0 + 0.13 + k * 0.235, 2.16, 0, 1.25)
    for s in (6.85, 7.75, 8.65):                                                     # des paniers sur la corniche
        panier(droit(s, 0.24), s, 2.66, "Miche")
    poser("Plante", droit(4.88, 0.14), 4.88, 2.62, 40, 0.6)

    # ---- le mur de gauche : le petit meuble, le meuble à pain, les sacs, les pains au bord du four
    face = F.SALLE_G - F.EP / 2
    poser("Plante", face - 0.27, 4.28, 0.92, 0, 0.5)
    poser("Farine", face - 0.25, 4.65, 0.92, 100, 1.1)
    for s in (5.27, 5.65, 6.04):
        panier(face - 0.27, s, 0.92, "Miche")
    for k in range(5):
        poser("Batard", face - 0.21, 5.14 + k * 0.265, 1.40, alea.uniform(-10, 10), 0.95)
    for k in range(6):
        poser("Confiture" if k % 2 else "Cafe", face - 0.18, 5.12 + k * 0.22, 1.88, alea.uniform(0, 360), 1.2)
    corbeille(face - 0.2, 5.30, 2.12, 9)
    corbeille(face - 0.2, 6.00, 2.12, 7)
    for g, s, e, lacet in ((2.12, 4.30, 1.75, 215), (2.22, 4.82, 1.45, 235), (2.40, 3.98, 1.25, 205)):   # « FARINE » vers la porte
        poser("Sac", g, s, 0.0, lacet, e)
    poser("Plante", 2.55, 3.55, 0.0, 120)
    for nom, g, s, lacet in (("Miche", 1.05, 7.30, 20), ("Miche", 1.18, 7.50, 70), ("Batard", 2.48, 7.34, 80)):
        poser(nom, g, s, 1.075, lacet)

    # ---- derrière les vitres : le coin à gauche de la porte (en (x, d)), la vitrine à droite (dans la salle)
    for x in (0.85, 1.75, 2.65):
        corbeille(x, 0.57, 0.58, 8, rue)
    for x in (1.3, 2.2):
        panier(x, 0.55, 0.58, "Miche", rue)
    for g in (-4.25, -3.3, -2.35):
        panier(g, 0.53, 0.58, "Miche" if g == -3.3 else "Croissant")
    for g in (-3.77, -2.82):
        corbeille(g, 0.56, 0.58, 8)

    # ---- l'atelier : sur le pétrin, des pâtons et de la farine ; des sacs ; les échelles chargées
    for k in range(5):
        rue("Miche", 5.8 + 0.27 * k, 3.95, 0.92, alea.uniform(0, 360), 0.8)
        rue("Batard", 5.82 + 0.27 * k, 4.35, 0.92, 90 + alea.uniform(-8, 8), 0.9)
    rue("Farine", 6.95, 3.75, 0.92, 30)
    for x, d, e, lacet in ((8.85, 1.7, 1.75, 15), (8.95, 2.25, 1.5, -20), (8.45, 1.95, 1.3, 40), (5.2, 0.7, 1.6, 200)):
        rue("Sac", x, d, 0.0, lacet, e)
    for k in (0.55, 1.05, 1.55, 2.05):
        for i in range(14):
            d = 3.2 + i * 0.34
            rue("Batard" if (i // 2 + int(k * 2)) % 2 else "Miche", F.droite(d) - F.EP - 0.23, d, k, 90 + alea.uniform(-10, 10), 0.9)
    # ---- dehors : les pains des cagettes du trottoir (cotes : fournil.CAGETTES)
    for x, d, cap, z0, quoi in F.CAGETTES:
        if not quoi:
            continue
        c, sn = math.cos(math.radians(cap)), math.sin(math.radians(cap))
        fond = z0 + F.HAUT_CAGETTE - 0.09                       # le faux fond : les pains dépassent du bord
        def dans(u, v, c=c, sn=sn, x=x, d=d):                   # u le long, v vers le fond de la cagette
            return x + u * c - v * sn, d + u * sn + v * c
        if quoi == "Baguette":
            for k in range(14):
                u, v = -0.24 + (k % 7) * 0.08, -0.07 + 0.14 * (k // 7)
                rue("Baguette", *dans(u + alea.uniform(-0.015, 0.015), v), fond, cap + alea.uniform(-25, 25), 1.05,
                    alea.uniform(70, 86))
        elif quoi == "Miche":
            for i, u in enumerate((-0.2, 0.0, 0.2)):
                for v in (-0.09, 0.09):
                    rue("Miche", *dans(u, v), fond, alea.uniform(0, 360), 0.95)
            for u in (-0.1, 0.1):
                rue("Miche", *dans(u, 0.0), fond + 0.08, alea.uniform(0, 360), 0.95)
        else:
            for u in (-0.2, -0.07, 0.07, 0.2):
                rue("Batard", *dans(u, 0.0), fond, cap + 90 + alea.uniform(-8, 8), 1.0)
            for u in (-0.13, 0.0, 0.13):
                rue("Batard", *dans(u, 0.0), fond + 0.065, cap + 90 + alea.uniform(-10, 10), 0.95)
    # ---- les vitrines : des corbeilles et des pains en escalier derrière les vitres (fournil.PRESENTOIRS)
    for nom, t0, t1 in F.PRESENTOIRS:
        (ux, ud) = F.FACADES[nom][1]
        cap = math.degrees(math.atan2(ud, ux))
        n = int((t1 - t0) / 0.40)
        for etage, (haut, o0, o1) in enumerate(F.MARCHES):
            o = (o0 + o1) / 2
            for i in range(n):
                t = t0 + (i + 0.5) * (t1 - t0) / n
                x, d = F.facade(nom, t, o)
                sorte = (i + etage) % 3
                if sorte == 2 and etage:                           # des bâtards couchés, en tas
                    for du, dz in ((-0.09, 0.0), (0.0, 0.0), (0.09, 0.0), (-0.045, 0.06), (0.045, 0.06)):
                        rue("Batard", *F.facade(nom, t + du, o), haut + dz, cap + 90 + alea.uniform(-8, 8), 0.8)
                    continue
                quoi = "Croissant" if sorte == 1 else "Miche"
                rue("Corbeille", x, d, haut, alea.uniform(0, 360), 1.05)
                for k in range(5):
                    a = 2 * math.pi * k / 5
                    r = 0.075 if k else 0.0
                    rue(quoi, x + r * math.cos(a), d + r * math.sin(a), haut + (0.02 if k else 0.09),
                        alea.uniform(0, 360), 0.68 if quoi == "Miche" else 0.85)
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
