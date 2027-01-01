"""DA8 (31/12) : pose le train dans la ville (fiche TASKS/DA8-train.md). Éditeur sans fenêtre, -EnablePlugins=GeometryScripting.
Relançable. Avant : voie_train.py (tableaux), blender/train_voie.py et blender/train.py (--fbx Saved/Claude/TM3/blender/train).
  1. démolit les immeubles de Train_Demolitions.csv (triangles cuits dans les maillages de la ville, pièces instanciées) ;
  2. dégage ce qui est posé sous la voie, sur les quais, les escaliers et les appuis (arbres, lampadaires, objets) ;
  3. importe la voie, les gares et les voitures, matières MI_VN_Train_* et MI_VN_Rame_*, les pose, et place les trois rames.
TRAIN_ESSAI=1 : compte et liste seulement, ne change rien ; écrit les fichiers à réserver (git lfs lock) dans
Saved/Claude/DA8/fichiers.txt. Après la pose : recalculer les chemins de la police (navigation.py)."""
import collections
import csv
import glob
import json
import math
import os
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
ICI = R + "Tools/ville_neuve"
sys.path.insert(0, ICI)
sys.path.insert(0, ICI + "/blender")
sys.dont_write_bytecode = True
import halles_donnees as H  # noqa: E402

ESSAI = os.environ.get("TRAIN_ESSAI") == "1"
FBX = R + "Saved/Claude/TM3/blender/train"
DOSSIER = "/Game/VilleNeuve/Train"
C = {"__name__": "construire_train", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)


def lire(nom):
    with open(R + "Data/VilleNeuve/" + nom, encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


BATIMENTS = {r["Name"]: r for r in lire("Batiments_VilleNeuve.csv")}
OTES = [r["Name"] for r in lire("Train_Demolitions.csv")]
EMPRISES = [H.emprise(BATIMENTS[n]) for n in OTES]
VOISINS = [H.emprise(r) for n, r in BATIMENTS.items() if n not in OTES
           and any(math.hypot(float(r["x_m"]) - e[0], float(r["y_m"]) - e[1]) < 60 for e in EMPRISES)]
with open(FBX + "/emprises.json", encoding="utf-8") as f:
    DEGAGER = json.load(f)
FACADES = ("VN_Fac_", "VN_Pignons", "VN_Relief_")
GARDES = ("VN_Mob_Feu",)      # les feux tricolores restent : la circulation les connaît
# les maillages de la ville où des immeubles peuvent être cuits
MAILLAGES_VILLE = ("SM_VN_Batiments_", "SM_VN_Salles", "SM_VN_Enseignes", "SM_VN_Terrasses", "SM_VN_Verre_")


def noter(t):
    u.log_warning("TRAIN " + t)


# ---------------------------------------------------------------- la voie, pour savoir ce qui la gêne
def troncons():
    voie = collections.defaultdict(list)
    for r in lire("Train_Voie.csv"):
        voie[r["ligne"]].append((float(r["x_m"]), float(r["y_m"]), float(r["z_m"]), r["genre"]))
    cases = collections.defaultdict(list)
    for nom, pts in voie.items():
        for i in range(len(pts) if nom == "BOUCLE" else len(pts) - 1):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            if a[3] == "TUNNEL":
                continue
            for cx in range(int((min(a[0], b[0]) - 8) // 10), int((max(a[0], b[0]) + 8) // 10) + 1):
                for cy in range(int((min(a[1], b[1]) - 8) // 10), int((max(a[1], b[1]) + 8) // 10) + 1):
                    cases[cx, cy].append((a, b))
    return cases


CASES = troncons()


def voie_proche(x, y):
    """(distance en plan à la voie, hauteur du rail) ; (99, 0) si rien à moins de 8 m."""
    mieux = (99.0, 0.0)
    for a, b in CASES.get((int(x // 10), int(y // 10)), ()):
        dx, dy = b[0] - a[0], b[1] - a[1]
        t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0)))
        d = math.hypot(x - a[0] - dx * t, y - a[1] - dy * t)
        if d < mieux[0]:
            mieux = (d, a[2] + (b[2] - a[2]) * t)
    return mieux


def dans_rect(rect, x, y, marge):
    a, b, _, d = rect
    lu, lw = math.dist(a, b), math.dist(a, d)
    uu = ((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / lu
    ww = ((x - a[0]) * (d[0] - a[0]) + (y - a[1]) * (d[1] - a[1])) / lw
    return -marge <= uu <= lu + marge and -marge <= ww <= lw + marge


def gene(x, y, z0, z1, rayon):
    """Vrai si un objet (pied x, y, de z0 à z1, de ce rayon) touche la voie, un quai, un escalier ou un appui."""
    if any(math.hypot(x - px, y - py) < pr + min(rayon, 0.6) for px, py, pr in DEGAGER["pieds"]):
        return "appui"
    if any(dans_rect(e, x, y, 0.3) for e in DEGAGER["escaliers"]):
        return "escalier"
    d, rail = voie_proche(x, y)
    if d < 90 and z1 > rail - 1.2 and z0 < rail + 4.5:
        if d < 2.6 + min(rayon, 2.0):
            return "voie"
        if d < 14 and any(dans_rect(q, x, y, 0.3) for q in DEGAGER["quais"]):
            return "quai"
    return None


def ecart(e, x, y):
    """Distance signée (négative dedans) du point à l'emprise d'un immeuble."""
    ex, ey, c, s, dp, dl = e
    a, b = abs((x - ex) * c + (y - ey) * s) - dp, abs(-(x - ex) * s + (y - ey) * c) - dl
    return math.hypot(max(a, 0.0), max(b, 0.0)) + min(max(a, b), 0.0)


def a_oter(x, y, loin, avance):
    """Vrai si ce point est à un immeuble ôté : à moins de `loin` de lui, et plus près de lui (d'au moins `avance`) que de tout
    voisin gardé. Les murs cuits et les façades débordent des rectangles des tableaux de 1 à 3 m (îlots à pans obliques) ; un mur
    partagé avec un voisin gardé reste, il ferme le voisin."""
    d = min(ecart(e, x, y) for e in EMPRISES)
    return d <= loin and d < min((ecart(e, x, y) for e in VOISINS), default=99.0) - avance


# ---------------------------------------------------------------- 1. les immeubles
def murs():
    AU, QU, ED, LI = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits, u.GeometryScript_List
    SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    x0, x1 = min(e[0] for e in EMPRISES) - 30, max(e[0] for e in EMPRISES) + 30
    y0, y1 = min(e[1] for e in EMPRISES) - 30, max(e[1] for e in EMPRISES) + 30
    touches = []
    for chemin in sorted(glob.glob(os.path.join(R, "Content", "VilleNeuve", "Maillages", "SM_VN_*.uasset"))):
        nom = os.path.splitext(os.path.basename(chemin))[0]
        if not nom.startswith(MAILLAGES_VILLE):
            continue
        sm = u.load_asset("/Game/VilleNeuve/Maillages/" + nom)
        boite = sm.get_bounding_box()
        if boite.max.x / 100 < x0 or boite.min.x / 100 > x1 or boite.max.y / 100 < y0 or boite.min.y / 100 > y1:
            continue
        nanite, dm = sm.get_editor_property("nanite_settings"), u.DynamicMesh()
        AU.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
        nb = dm.get_triangle_count()
        ids = []
        for t in range(QU.get_num_triangle_i_ds(dm)):
            ok = QU.get_triangle_positions(dm, t)
            if not isinstance(ok, tuple):
                continue
            v = [(e.x / 100, e.y / 100) for e in ok if isinstance(e, u.Vector)]
            if len(v) != 3 or not (x0 < v[0][0] < x1 and y0 < v[0][1] < y1):
                continue
            if a_oter(sum(p[0] for p in v) / 3, sum(p[1] for p in v) / 3, 3.5, 0.5):
                ids.append(t)
        noter(f"{nom} : {len(ids)} triangles des immeubles ôtés sur {nb}")
        if not ids:
            continue
        touches.append(R + f"Content/VilleNeuve/Maillages/{nom}.uasset")
        if ESSAI:
            continue
        li = LI.convert_array_to_index_list(ids, u.GeometryScriptIndexType.TRIANGLE)
        ED.delete_triangles_from_mesh(dm, li if not isinstance(li, tuple) else li[0])
        o = u.GeometryScriptCopyMeshToAssetOptions()
        for k, val in (("enable_recompute_normals", False), ("enable_recompute_tangents", False), ("replace_materials", False)):
            o.set_editor_property(k, val)
        AU.copy_mesh_to_static_mesh(dm, sm, o, u.GeometryScriptMeshWriteLOD())
        SME.set_nanite_settings(sm, nanite, True)
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
    return touches


# ---------------------------------------------------------------- 1 bis et 2. les objets posés
def objets(acteurs):
    touches, compte, fixes = [], collections.Counter(), []
    bornes = {}
    for a in acteurs:
        nom = a.get_actor_label()
        if nom.startswith("VN_Train"):
            continue
        facade = nom.startswith(FACADES)
        for c in a.get_components_by_class(u.StaticMeshComponent):
            sm = c.static_mesh
            if not sm:
                continue
            m = sm.get_name()
            if m not in bornes:
                bornes[m] = sm.get_bounding_box()
            b = bornes[m]
            rayon_local = max(abs(b.min.x), abs(b.max.x), abs(b.min.y), abs(b.max.y)) / 100
            if not isinstance(c, u.InstancedStaticMeshComponent):
                if rayon_local < 8 and not m.startswith("SM_VN_"):
                    p = c.get_world_location()
                    cause = gene(p.x / 100, p.y / 100, (p.z + b.min.z) / 100, (p.z + b.max.z) / 100, rayon_local)
                    if (p.x or p.y) and (cause or a_oter(p.x / 100, p.y / 100, 0.5, 0.3)):
                        fixes.append((nom, m, cause or "immeuble", round(p.x / 100), round(p.y / 100)))
                continue
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                x, y, z = t.translation.x / 100, t.translation.y / 100, t.translation.z / 100
                s = t.scale3d
                if a_oter(x, y, 2.0 if facade else 0.5, 0.3):      # les pièces de façade sont posées devant leur mur
                    ids.append(i)
                    compte[nom, m, "immeuble"] += 1
                    continue
                rayon = rayon_local * max(abs(s.x), abs(s.y))
                haut = z + b.max.z * s.z / 100
                if facade or rayon > 8 or haut - z < 0.15:
                    continue
                if nom in GARDES:
                    proche = min(math.hypot(x - px, y - py) - pr for px, py, pr in DEGAGER["pieds"])
                    if proche < 1.0:
                        noter(f"feu gardé à {proche:.2f} m d'un appui ({round(x)}, {round(y)})")
                    continue
                cause = gene(x, y, z + b.min.z * s.z / 100, haut, rayon)
                if cause:
                    ids.append(i)
                    compte[nom, m, cause] += 1
            if ids:
                touches.append(a)
                if not ESSAI:
                    a.modify()
                    assert c.remove_instances(ids), (nom, m)
    for (nom, m, cause), n in sorted(compte.items()):
        noter(f"ôté ({cause}) {nom} | {m} : {n}")
    for f in fixes[:40]:
        noter(f"reste en place (non instancié) {f}")
    noter(f"objets ôtés : {sum(compte.values())} ; objets non instanciés qui gênent : {len(fixes)}")
    return [R + "Content/" + a.get_package().get_name()[len("/Game/"):] + ".uasset" for a in touches]


# ---------------------------------------------------------------- 3. le train
# matière -> (motif, A, B, joint, réglages) ; motifs de M_VN_Peinte : 0 enduit, 3 briques, 5 uni
REGLAGES = {
    "Train_Beton": (0, "#B3AFA6", "#A49F96", "#000000", dict(Variation=0.05, Rugo=0.85, Relief=0.2)),
    "Train_Pierre": (0, "#CFC8B8", "#C0B8A7", "#000000", dict(Variation=0.05, Rugo=0.8, Relief=0.2)),
    "Train_Brique": (3, "#8A4B3A", "#7A4033", "#B7A693", dict(Taille=52, Joint=1.8, Variation=0.08, Rugo=0.85, Relief=0.6)),
    "Train_Ballast": (0, "#77716A", "#645F59", "#000000", dict(Variation=0.25, Rugo=0.95, Relief=0.6)),
    "Train_Traverse": (0, "#55453A", "#483A31", "#000000", dict(Variation=0.08, Rugo=0.9)),
    "Train_Rail": (5, "#6E7377", "#000000", "#000000", dict(Rugo=0.35, Metal=0.8)),
    "Train_Vert": (5, "#2F6459", "#000000", "#000000", dict(Rugo=0.4, Metal=0.45)),
    "Train_Noir": (5, "#26282B", "#000000", "#000000", dict(Rugo=0.5)),
    "Train_Bois": (5, "#8A6242", "#000000", "#000000", dict(Rugo=0.6)),
    "Train_Dalle": (0, "#B9B2A4", "#ABA496", "#000000", dict(Variation=0.04, Rugo=0.85, Relief=0.15)),
    "Train_Bande": (5, "#E7DCC3", "#000000", "#000000", dict(Rugo=0.7)),
    "Train_Lampe": (5, "#FFD59A", "#000000", "#000000", dict(Rugo=0.6, Lumiere=4.0)),
    "Train_Nuit": (5, "#08080B", "#000000", "#000000", dict(Rugo=1.0, Lumiere=0.0)),
    "Rame_Brique": (5, "#9C5645", "#000000", "#000000", dict(Rugo=0.45, Metal=0.15)),
    "Rame_Vert": (5, "#2F6459", "#000000", "#000000", dict(Rugo=0.45, Metal=0.15)),
    "Rame_Creme": (5, "#E7DCC3", "#000000", "#000000", dict(Rugo=0.5, Metal=0.05)),
    "Rame_Toit": (5, "#66798B", "#000000", "#000000", dict(Rugo=0.45, Metal=0.35)),
    "Rame_Noir": (5, "#232528", "#000000", "#000000", dict(Rugo=0.55, Metal=0.2)),
    "Rame_Metal": (5, "#7A7D80", "#000000", "#000000", dict(Rugo=0.35, Metal=0.8)),
    "Rame_Acier": (5, "#8D9093", "#000000", "#000000", dict(Rugo=0.5, Metal=0.55)),
    "Rame_Or": (5, "#C9A14A", "#000000", "#000000", dict(Rugo=0.35, Metal=0.8)),
    "Rame_Int": (5, "#D6C4A4", "#000000", "#000000", dict(Rugo=0.85, Lumiere=0.18)),
    "Rame_Sol": (5, "#6E5A4A", "#000000", "#000000", dict(Rugo=0.8, Lumiere=0.05)),
    "Rame_Siege": (5, "#2F6459", "#000000", "#000000", dict(Rugo=0.75, Lumiere=0.05)),
    "Rame_Lampe": (5, "#FFE4B5", "#000000", "#000000", dict(Rugo=0.6, Lumiere=2.5)),
    "Rame_Phare": (5, "#FFF3D0", "#000000", "#000000", dict(Rugo=0.3, Lumiere=4.0)),
    "Rame_Feu": (5, "#C0392B", "#000000", "#000000", dict(Rugo=0.4, Lumiere=1.6)),
}
# rame -> le maillage de chaque type de voiture (la navette a sa voiture du milieu en vert)
MODELES = {"RAME_PONT": {"VOITURE": "VOITURE_NAVETTE"}}


def matieres():
    ml, eal = u.MaterialEditingLibrary, u.EditorAssetLibrary
    mere = u.load_asset(C["MATIERES"] + "/M_VN_Peinte")
    assert mere, "M_VN_Peinte absente"
    mats = {}
    for nom, (motif, a, b, j, plus) in REGLAGES.items():
        mi = C["charger_ou_creer"](f"MI_VN_{nom}", C["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ml.set_material_instance_parent(mi, mere)
        valeurs = dict(Motif=motif, Taille=40, Joint=0.5, Tourner=0, Angle=0, Couche=0, Variation=0.0, Rugo=0.7, Relief=0.0,
                       Metal=0.0, Lumiere=0.012)
        valeurs.update(plus)
        for k, v in valeurs.items():
            ml.set_material_instance_scalar_parameter_value(mi, k, v)
        for k, v in (("A", C["lineaire"](a)), ("B_", C["lineaire"](b)), ("J", C["lineaire"](j)), ("Origine", u.LinearColor(0, 0, 0, 0))):
            ml.set_material_instance_vector_parameter_value(mi, k, v)
        ml.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, False), nom
        mats[f"VN_{nom}"] = mi
    for nom in ("Train_Verre", "Rame_Verre"):
        mi = C["charger_ou_creer"](f"MI_VN_{nom}", C["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ml.set_material_instance_parent(mi, u.load_asset(C["MATIERES"] + "/M_VN_Verre_Boutique"))
        ml.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, False), nom
        mats[f"VN_{nom}"] = mi
    return mats


def neuf(nom):
    """Toujours un maillage neuf : réimporté par-dessus lui-même, celui de la Gare centrale perd sa description (bloque ou disparaît)."""
    chemin = f"{DOSSIER}/SM_{nom}"
    if u.EditorAssetLibrary.does_asset_exist(chemin):
        assert u.EditorAssetLibrary.delete_asset(chemin), chemin


def importer(nom, mats, solide, nanite, coque=None):
    sme = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    neuf(nom)
    sm = C["importer_fbx"](os.path.join(FBX, nom + ".fbx"), DOSSIER)
    manquantes = C["habiller"](sm, mats, solide)
    assert not manquantes, (nom, manquantes)
    reglage = sm.get_editor_property("nanite_settings")
    reglage.set_editor_property("enabled", nanite)
    sme.set_nanite_settings(sm, reglage, True)
    if coque:
        sm.set_editor_property("complex_collision_mesh", coque)
        assert sm.get_editor_property("complex_collision_mesh") == coque, ("coque non prise", nom)
    assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
    return sm


def coque_de(nom):
    """La coque de collision : jamais affichée, jamais simplifiée (la version allégée de Nanite a des trous)."""
    sme = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    neuf(nom)
    sm = C["importer_fbx"](os.path.join(FBX, nom + ".fbx"), DOSSIER)
    reglage = sm.get_editor_property("nanite_settings")
    reglage.set_editor_property("enabled", False)
    sme.set_nanite_settings(sm, reglage, True)
    sme.remove_collisions(sm)
    assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
    return sm


def acteur(deja, nom, classe):
    a = deja.pop(nom, None)
    if a is None:
        a = u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(classe, u.Vector(0, 0, 0))
        a = C["finir"](a, nom)
    a.set_folder_path("VN_Train")
    a.modify()
    return a


def voie(deja, mats):
    noms = sorted(os.path.splitext(os.path.basename(f))[0] for f in glob.glob(FBX + "/VN_Train_*.fbx"))
    for nom in [n for n in noms if not n.endswith("_Collision") and n != "VN_Train_Murs"]:
        verre = nom.endswith("_Verre")
        coque = coque_de(nom + "_Collision") if nom + "_Collision" in noms else None
        sm = importer(nom, mats, not verre, not verre, coque)
        a = acteur(deja, nom, u.StaticMeshActor)
        comp = a.static_mesh_component
        comp.set_static_mesh(sm)
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION if verre else u.CollisionEnabled.QUERY_AND_PHYSICS)
    # les murs invisibles : ils arrêtent les gens et les voitures, ni les balles ni la vue
    sm = importer("VN_Train_Murs", {m: mats["VN_Train_Noir"] for m in mats}, True, False)
    a = acteur(deja, "VN_Train_Murs", u.StaticMeshActor)
    comp = a.static_mesh_component
    comp.set_static_mesh(sm)
    comp.set_editor_property("use_default_collision", False)
    comp.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
    comp.set_collision_object_type(u.CollisionChannel.ECC_WORLD_STATIC)
    comp.set_collision_response_to_all_channels(u.CollisionResponseType.ECR_IGNORE)
    for canal in (u.CollisionChannel.ECC_PAWN, u.CollisionChannel.ECC_VEHICLE):
        comp.set_collision_response_to_channel(canal, u.CollisionResponseType.ECR_BLOCK)
    comp.set_editor_property("visible", False)
    comp.set_editor_property("hidden_in_game", True)
    comp.set_editor_property("cast_shadow", False)
    noter(f"voie posée : {len(noms)} maillages")


def rames(deja, mats):
    faits = {}

    def piece(modele, suffixe):
        nom = f"VN_Rame_{modele}{suffixe}"
        if nom not in faits:
            existe = os.path.exists(f"{FBX}/{nom}.fbx")
            faits[nom] = importer(nom, mats, suffixe != "_Vitres", False) if existe else None
        return faits[nom]

    for r in lire("Train_Rames.csv"):
        types = [MODELES.get(r["Name"], {}).get(t, t) for t in r["voitures"].split("|")]
        manquantes = sorted({t for t in types if not os.path.exists(f"{FBX}/VN_Rame_{t}.fbx")})
        assert not manquantes, f"voitures sans fbx (lancer blender/train.py --fbx) : {manquantes}"
        a = acteur(deja, "VN_Train_" + r["Name"], u.HotPointTrain)
        a.set_editor_property("rame", r["Name"])
        for prop, suffixe in (("caisses", ""), ("vitres", "_Vitres"), ("portes_avant", "_PortesAvant"), ("portes_arriere", "_PortesArriere")):
            a.set_editor_property(prop, [piece(t, suffixe) for t in types])
        noter(f"{r['Name']} : {types}")


def main():
    if not ESSAI:       # ce que la pose réécrit doit être réservé (git lfs lock) : on s'arrête avant d'avoir rien touché
        with open(R + "Saved/Claude/DA8/fichiers.txt", encoding="utf-8") as f:
            voulus = [R + x for x in f.read().split()]
        voulus += glob.glob(R + "Content/VilleNeuve/Train/*.uasset") + glob.glob(R + "Content/VilleNeuve/Materiaux/MI_VN_Train_*.uasset")
        voulus += glob.glob(R + "Content/VilleNeuve/Materiaux/MI_VN_Rame_*.uasset")
        bloques = [c[len(R):] for c in voulus if os.path.exists(c) and not os.access(c, os.W_OK)]
        assert not bloques, f"à réserver d'abord (git lfs lock) : {' '.join(bloques)}"
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    wp = u.WorldPartitionBlueprintLibrary
    wp.load_actors([d.guid for d in wp.get_actor_descs()])
    sous = u.get_editor_subsystem(u.EditorActorSubsystem)
    acteurs = sous.get_all_level_actors()
    noter(f"{len(acteurs)} acteurs chargés, {len(OTES)} immeubles à ôter")
    fichiers = murs() + objets(acteurs)
    if ESSAI:
        fichiers += [R + "Content/VilleNeuve/L_VilleNeuve.umap"]
        os.makedirs(R + "Saved/Claude/DA8", exist_ok=True)
        with open(R + "Saved/Claude/DA8/fichiers.txt", "w", encoding="utf-8") as f:
            f.write("\n".join(sorted({c[len(R):] for c in fichiers})) + "\n")
        noter(f"ESSAI fini, rien changé ; {len(set(fichiers))} fichiers à réserver")
        return
    mats = matieres()
    deja = {a.get_actor_label(): a for a in acteurs if a.get_actor_label().startswith("VN_Train")}
    voie(deja, mats)
    rames(deja, mats)
    for nom, a in deja.items():        # les morceaux d'une pose précédente qui n'existent plus
        noter(f"ôté (ancien) {nom}")
        assert sous.destroy_actor(a), nom
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True), "acteurs non enregistrés"
    noter("TRAIN POSE")


main()
