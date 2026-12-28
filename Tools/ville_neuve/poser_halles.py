"""DA2 secteur 1 (28/12) : remplace dans la carte les immeubles des Halles, et eux seuls. Le reste de la ville porte des retouches
posées depuis sa construction (cathédrale, arbres, balcons ôtés, raccords…) : on ne la reconstruit pas. Après maquette.py,
exporter.py et halles_donnees.py ; éditeur sans fenêtre lancé avec -EnablePlugins=GeometryScripting. Relançable.
  1. ôte les façades, pignons et reliefs des anciens immeubles, puis ce qui tomberait dans les nouveaux (arbres, objets, étals) ;
  2. ôte leurs murs et toits des tuiles SM_VN_Batiments_* ;
  3. pose le nouveau maillage VN_Halles_* et les pièces des immeubles modernes (acteur VN_Fac_Halles).
HALLES_ESSAI=1 : compte seulement, ne change rien."""
import collections
import glob
import json
import os
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
ICI = R + "Tools/ville_neuve"
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import facades_kit as FK  # noqa: E402
import halles_donnees as H  # noqa: E402
import instances  # noqa: E402
import moderne as M  # noqa: E402
import plan as P  # noqa: E402

ESSAI = os.environ.get("HALLES_ESSAI") == "1"
with open(H.BILAN, encoding="utf-8") as f:
    DONNEES = json.load(f)
VIEUX, NEUFS, MARGE = DONNEES["anciens"], DONNEES["contours"], DONNEES["facade_m"]
# les fonctions de la construction (import des maillages, matières, pose) : le fichier sans son lancement
C = {"__name__": "construire_halles", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

GRILLE = collections.defaultdict(list)
for e in VIEUX:
    for i in range(int((e[0] - 40) // 20), int((e[0] + 40) // 20) + 1):
        for j in range(int((e[1] - 40) // 20), int((e[1] + 40) // 20) + 1):
            GRILLE[i, j].append(e)


def ancien(x, y, marge):
    return any(H.dans(e, x, y, marge) for e in GRILLE.get((int(x // 20), int(y // 20)), ()))


def nouveau(x, y):
    return any(P.dans_polygone((x, y), q) for q in NEUFS)


PLAN = P.Plan()
ZONES = [q["poly"] for q in PLAN.quartiers if q["Name"] in M.QUARTIERS]
_t, _l, _, _ = H.lire(os.path.join(H.DONNEES, "Batiments_VilleNeuve.csv"))
MARCHES = [H.emprise(r) for r in (dict(zip(_t, l)) for l in _l)          # les lieux de jeu du quartier (le marché) restent
           if r["lieu"] and any(P.dans_polygone((float(r["x_m"]), float(r["y_m"])), z) for z in ZONES)]


def quartier(x, y):
    """Dans le quartier refait (à 2 m près) et hors des lieux gardés : tout l'ancien y part."""
    if any(H.dans(e, x, y, 3.0) for e in MARCHES):
        return False
    return any(P.dans_polygone((x, y), z) for z in ZONES) or recul_de(ZONES, x, y) <= 2.0


def recul_de(contours, x, y):
    """Distance (m) au contour le plus proche."""
    mini = 1e9
    for q in contours:
        for k in range(len(q)):
            (ax, ay), (bx, by) = q[k], q[(k + 1) % len(q)]
            dx, dy = bx - ax, by - ay
            t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy + 1e-9)))
            mini = min(mini, ((x - ax - dx * t) ** 2 + (y - ay - dy * t) ** 2) ** 0.5)
    return mini


def noter(t):
    u.log_warning("HALLES " + t)


def instances_a_oter(acteurs):
    """1. {(acteur, maillage): nombre} ôté."""
    bilan = collections.Counter()
    for a in acteurs:
        nom = a.get_actor_label()
        if nom == "VN_Fac_Halles":
            continue
        facade = nom in ("VN_Fac_Kit", "VN_Fac_Raccords", "VN_Pignons") or nom.startswith("VN_Relief_")
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if not c.static_mesh:
                continue
            m = c.static_mesh.get_name()
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                x, y = t.translation.x / 100, t.translation.y / 100
                if facade or m.startswith("SM_FAC_Etal_"):   # les étals flottaient devant les nouvelles façades : ôtés
                    oter = quartier(x, y) or nouveau(x, y)
                elif m == "Cube":                            # les cubes sont les bordures de trottoir : elles restent
                    oter = False
                else:
                    oter = nouveau(x, y)
                if oter:
                    ids.append(i)
            if ids:
                bilan[nom, m] += len(ids)
                if not ESSAI:
                    a.modify()
                    assert c.remove_instances(ids), (nom, m)
    return bilan


def murs():
    """2. les triangles des anciens immeubles cuits dans les tuiles."""
    AU, QU, ED, LI = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits, u.GeometryScript_List
    SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    total = 0
    for chemin in sorted(glob.glob(os.path.join(R, "Content", "VilleNeuve", "Maillages", "SM_VN_Batiments_*.uasset"))):
        nom = os.path.splitext(os.path.basename(chemin))[0]
        sm = u.load_asset("/Game/VilleNeuve/Maillages/" + nom)
        nanite, dm = sm.get_editor_property("nanite_settings"), u.DynamicMesh()
        AU.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
        nb = dm.get_triangle_count()
        ids = []
        for t in range(QU.get_num_triangle_i_ds(dm)):
            ok = QU.get_triangle_positions(dm, t)
            if not isinstance(ok, tuple):
                continue
            v = [(e.x / 100, e.y / 100) for e in ok if isinstance(e, u.Vector)]
            if len(v) == 3 and quartier(sum(p[0] for p in v) / 3, sum(p[1] for p in v) / 3):
                ids.append(t)
        noter(f"{nom} : {nb} triangles, {len(ids)} des anciens immeubles des Halles")
        total += len(ids)
        if not ids or ESSAI:
            continue
        li = LI.convert_array_to_index_list(ids, u.GeometryScriptIndexType.TRIANGLE)
        ED.delete_triangles_from_mesh(dm, li if not isinstance(li, tuple) else li[0])
        o = u.GeometryScriptCopyMeshToAssetOptions()
        for k, val in (("enable_recompute_normals", False), ("enable_recompute_tangents", False), ("replace_materials", False)):
            o.set_editor_property(k, val)
        AU.copy_mesh_to_static_mesh(dm, sm, o, u.GeometryScriptMeshWriteLOD())
        SME.set_nanite_settings(sm, nanite, True)
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
    return total


def neufs(acteurs):
    """3. le maillage des Halles et les pièces des immeubles modernes."""
    deja = {a.get_actor_label() for a in acteurs}
    fichiers = sorted(glob.glob(os.path.join(C["BLENDER"], "fbx", "VN_Halles_*.fbx")))
    assert fichiers, "aucun VN_Halles_*.fbx : lancer maquette.py puis exporter.py"
    for chemin in fichiers:
        nom = os.path.splitext(os.path.basename(chemin))[0]
        sm = C["importer_fbx"](chemin, C["MAILLAGES"])
        mats = {}                                            # les seules matières de ce maillage, telles qu'elles sont
        for s in sm.get_editor_property("static_materials"):
            case = str(s.get_editor_property("material_slot_name")).split(".")[0]
            chemin_mi = f"{C['MATIERES']}/MI_{case}"
            if u.EditorAssetLibrary.does_asset_exist(chemin_mi):
                mats[case] = u.load_asset(chemin_mi)
        manquantes = C["habiller"](sm, mats, True)
        assert not manquantes, manquantes
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
        if nom not in deja:
            C["poser"](sm, nom, True)
        noter(f"maillage {nom} posé")
    facades()


def facades():
    """Les seules pièces des immeubles modernes (HALLES_PIECES=1 : après un changement de moderne.py, sans rien d'autre)."""
    genres = {}
    for piece, pos, lacet, ech, mur, accent, salissure in FK.modernes():
        g = genres.setdefault(piece, dict(maillage=FK.PIECES + piece, collision=piece not in FK.SANS_COLLISION, ombre=piece in FK.OMBRE, poses=[]))
        hasard = abs(pos[0] * 0.0127 + pos[1] * 0.0311 + pos[2] * 0.0473) * 43758.5453 % 1.0
        g["poses"].append(list(pos) + [lacet] + list(ech) + FK.lineaire(mur) + FK.lineaire(accent) + [salissure, hasard])
    for piece in genres:
        assert u.EditorAssetLibrary.does_asset_exist(FK.PIECES + piece), piece
    instances.appliquer(u, "VN_Fac_Halles", genres)
    noter(f"façades modernes : {sum(len(g['poses']) for g in genres.values())} pièces, {len(genres)} genres")


def main():
    if not ESSAI:
        C["verifier_ecriture"]()
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    if os.environ.get("HALLES_PIECES") == "1":
        facades()
        assert u.EditorAssetLibrary.save_directory(C["DOSSIER"], True, True), "façades non enregistrées"
        noter("FACADES POSEES")
        return
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    for (nom, m), n in sorted(instances_a_oter(acteurs).items()):
        noter(f"ôté {nom} | {m} : {n}")
    noter(f"triangles des anciens immeubles : {murs()}")
    if ESSAI:
        noter("ESSAI FINI (rien de changé)")
        return
    neufs(acteurs)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorAssetLibrary.save_directory(C["DOSSIER"], True, True), "des fichiers de la ville n'ont pas été enregistrés"
    noter("HALLES POSEES")


main()
