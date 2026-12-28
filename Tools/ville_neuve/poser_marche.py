"""DA2 (28/12) : pose dans la carte les pièces de blender/marche.py. Éditeur sans fenêtre avec -EnablePlugins=GeometryScripting.
  1. ôte la boîte verte du marché des tuiles SM_VN_Batiments_* (et ce qui était accroché à ses murs) ;
  2. importe et pose VN_Marche, VN_Place_Halles et VN_Barrage_Amont ;
  3. plante les arbres et les buissons, pose les bancs de place.json (acteur VN_Place_Halles_Vegetation).
Relançable."""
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
sys.dont_write_bytecode = True
import instances  # noqa: E402
import plan as P  # noqa: E402

DA2 = os.path.join(P.RACINE, "Saved", "Claude", "DA2")
C = {"__name__": "construire_marche", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

with open(os.path.join(P.DATA, "Lieux_VilleNeuve.csv"), encoding="utf-8-sig", newline="") as f:
    LIEU = next(r for r in csv.DictReader(f) if r["Name"] == "MARCHE_1")
CX, CY = float(LIEU["x_m"]), float(LIEU["y_m"])
A = math.radians(float(LIEU["lacet_deg"]))


def dans_marche(x, y, marge):
    dx, dy = x - CX, y - CY
    v, w = dx * math.cos(A) + dy * math.sin(A), -dx * math.sin(A) + dy * math.cos(A)
    return abs(w) <= float(LIEU["longueur_m"]) / 2 + marge and abs(v) <= float(LIEU["largeur_m"]) / 2 + marge


def noter(t):
    u.log_warning("MARCHE " + t)


def vider_la_boite():
    AU, QU, ED, LI = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits, u.GeometryScript_List
    SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    total = 0
    for chemin in sorted(glob.glob(os.path.join(R, "Content", "VilleNeuve", "Maillages", "SM_VN_Batiments_*.uasset"))):
        nom = os.path.splitext(os.path.basename(chemin))[0]
        sm = u.load_asset("/Game/VilleNeuve/Maillages/" + nom)
        nanite, dm = sm.get_editor_property("nanite_settings"), u.DynamicMesh()
        AU.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
        ids = []
        for t in range(QU.get_num_triangle_i_ds(dm)):
            ok = QU.get_triangle_positions(dm, t)
            if not isinstance(ok, tuple):
                continue
            v = [(e.x / 100, e.y / 100) for e in ok if isinstance(e, u.Vector)]
            if len(v) == 3 and dans_marche(sum(p[0] for p in v) / 3, sum(p[1] for p in v) / 3, 0.7):
                ids.append(t)
        noter(f"{nom} : {len(ids)} triangles de la boîte ôtés")
        total += len(ids)
        if not ids:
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


def decrocher(acteurs):
    """Les pièces de façade restées sur les murs de la boîte."""
    total = 0
    for a in acteurs:
        nom = a.get_actor_label()
        if nom == "VN_Fac_Halles" or not (nom.startswith(("VN_Fac_", "VN_Relief_")) or nom == "VN_Pignons"):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True).translation
                if dans_marche(t.x / 100, t.y / 100, 1.0):
                    ids.append(i)
            if ids:
                a.modify()
                assert c.remove_instances(ids), nom
                total += len(ids)
    return total


def pieces(acteurs):
    deja = {a.get_actor_label() for a in acteurs}
    for nom in ("VN_Marche", "VN_Place_Halles", "VN_Barrage_Amont", "VN_Enseignes"):
        sm = C["importer_fbx"](os.path.join(DA2, "fbx", nom + ".fbx"), C["MAILLAGES"])
        mats = {}
        for s in sm.get_editor_property("static_materials"):
            case = str(s.get_editor_property("material_slot_name")).split(".")[0]
            if u.EditorAssetLibrary.does_asset_exist(f"{C['MATIERES']}/MI_{case}"):
                mats[case] = u.load_asset(f"{C['MATIERES']}/MI_{case}")
        manquantes = C["habiller"](sm, mats, True)
        assert not manquantes, manquantes
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
        if nom not in deja:
            C["poser"](sm, nom, True)
        noter(f"posé {nom}")


def vegetation(acteurs):
    with open(os.path.join(DA2, "place.json"), encoding="utf-8") as f:
        place = json.load(f)
    chemins = {}
    for a in acteurs:
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if c.static_mesh and c.static_mesh.get_name() in ("SM_NAT_Platane_C", "SM_OBJ_Banc"):
                chemins[c.static_mesh.get_name()] = c.static_mesh.get_path_name()
    z = place["z"] * 100
    genres = {
        "platane": dict(maillage=chemins["SM_NAT_Platane_C"], collision=True, ombre=True,
                        poses=[[x * 100, y * 100, z, lacet, e, e, e] for x, y, lacet, e in place["arbres"]]),
        "banc": dict(maillage=chemins["SM_OBJ_Banc"], collision=True, ombre=True,
                     poses=[[x * 100, y * 100, z, lacet, 1, 1, 1] for x, y, lacet in place["bancs"]]),
    }
    for k, nom in enumerate(("SM_NAT_Buisson_A", "SM_NAT_Buisson_B")):
        sm = u.load_asset("/Game/VilleNeuve/Nature/" + nom)
        boite = sm.get_bounding_box()
        haut, bas = boite.max.z - boite.min.z, boite.min.z          # la hauteur demandée, le pied posé au sol
        noter(f"{nom} : {(boite.max.x - boite.min.x):.0f} x {(boite.max.y - boite.min.y):.0f} x {haut:.0f} cm")
        poses = []
        for x, y, zz, lacet, h in place["buissons"][k::2]:
            e = h * 100 / haut
            poses.append([x * 100, y * 100, zz * 100 - bas * e, lacet, e, e, e])
        genres[nom] = dict(maillage=sm.get_path_name(), collision=False, ombre=True, poses=poses)
    noter(str(instances.appliquer(u, "VN_Place_Halles_Vegetation", genres)))


def main():
    C["verifier_ecriture"]()
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    noter(f"boîte : {vider_la_boite()} triangles")
    noter(f"accroches ôtées : {decrocher(acteurs)}")
    pieces(acteurs)
    vegetation(acteurs)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorAssetLibrary.save_directory(C["DOSSIER"], True, True), "des fichiers de la ville n'ont pas été enregistrés"
    noter("MARCHE POSE")


main()
