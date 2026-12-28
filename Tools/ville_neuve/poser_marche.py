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


# DA2 (28/12) : les matières des intérieurs de boutiques (couleur, lumière propre) ; l'intérieur s'éclaire un peu lui-même
MATIERES_INT = {"Int_Mur": ((0.30, 0.16, 0.07), 0.30), "Int_Mur_Bis": ((0.15, 0.10, 0.07), 0.30),
                "Int_Bois": ((0.11, 0.05, 0.022), 0.25), "Int_Clair": ((0.55, 0.45, 0.30), 0.30),
                "Int_Rouge": ((0.24, 0.055, 0.035), 0.30), "Int_Vert": ((0.065, 0.13, 0.07), 0.30),
                "Int_Bleu": ((0.05, 0.085, 0.16), 0.30), "Int_Ocre": ((0.45, 0.24, 0.06), 0.30),
                "Int_Sombre": ((0.045, 0.038, 0.035), 0.15), "Int_Pain": ((0.45, 0.21, 0.05), 0.35),
                "Int_Feuillage": ((0.06, 0.14, 0.04), 0.25), "Int_Lumiere": ((1.0, 0.58, 0.24), 1.6),
                "Int_Croix": ((0.05, 0.75, 0.25), 2.0), "Int_Miroir": ((0.16, 0.24, 0.30), 0.25),
                "Toile_Parasol": ((0.72, 0.62, 0.44), 0.0), "Int_Piste": ((0.23, 0.055, 0.035), 0.0),
                "Int_Sol": ((0.17, 0.12, 0.082), 0.22), "Int_Sol_Bis": ((0.148, 0.103, 0.07), 0.22)}


def matieres():
    ML = u.MaterialEditingLibrary
    base = u.load_asset(f"{C['MATIERES']}/M_VN_Base")
    for nom, ((r, g, b), lumiere) in MATIERES_INT.items():
        chemin = f"{C['MATIERES']}/MI_VN_{nom}"
        mi = u.load_asset(chemin) if u.EditorAssetLibrary.does_asset_exist(chemin) else u.AssetToolsHelpers.get_asset_tools().create_asset(
            f"MI_VN_{nom}", C["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ML.set_material_instance_parent(mi, base)
        ML.set_material_instance_vector_parameter_value(mi, "Couleur", u.LinearColor(r, g, b, 1))
        ML.set_material_instance_scalar_parameter_value(mi, "Lumiere", lumiere)
        ML.set_material_instance_scalar_parameter_value(mi, "Rugosite", 0.7)
        assert u.EditorAssetLibrary.save_loaded_asset(mi, False), nom


def verre(nom, teinte, face, biais_max):
    """Un verre clair, qui ne reflète fort que de biais."""
    ML = u.MaterialEditingLibrary
    chemin = f"{C['MATIERES']}/{nom}"
    m = u.load_asset(chemin) if u.EditorAssetLibrary.does_asset_exist(chemin) else u.AssetToolsHelpers.get_asset_tools().create_asset(
        nom, C["MATIERES"], u.Material, u.MaterialFactoryNew())
    ML.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    couleur = ML.create_material_expression(m, u.MaterialExpressionConstant3Vector, -600, 0)
    couleur.set_editor_property("constant", u.LinearColor(*teinte, 1))
    ML.connect_material_property(couleur, "", u.MaterialProperty.MP_BASE_COLOR)
    for prop, valeur, y in ((u.MaterialProperty.MP_ROUGHNESS, 0.03, 150), (u.MaterialProperty.MP_SPECULAR, 1.0, 250)):
        c = ML.create_material_expression(m, u.MaterialExpressionConstant, -600, y)
        c.set_editor_property("r", valeur)
        ML.connect_material_property(c, "", prop)
    biais = ML.create_material_expression(m, u.MaterialExpressionFresnel, -800, 400)
    biais.set_editor_property("exponent", 4.0)
    biais.set_editor_property("base_reflect_fraction", 0.04)
    op = ML.create_material_expression(m, u.MaterialExpressionLinearInterpolate, -500, 400)
    op.set_editor_property("const_a", face)
    op.set_editor_property("const_b", biais_max)
    ML.connect_material_expressions(biais, "", op, "Alpha")
    ML.connect_material_property(op, "", u.MaterialProperty.MP_OPACITY)
    # sans écran, pas de compilation ici : l'éditeur la fait à l'ouverture de la carte
    assert u.EditorAssetLibrary.save_loaded_asset(m, False), nom
    return m


def verre_clair(acteurs):
    """Les vitres du secteur étaient laiteuses : on voit maintenant les boutiques."""
    m = verre("M_VN_Verre_Boutique", (0.015, 0.03, 0.045), 0.07, 0.55)
    nb = 0
    for a in acteurs:
        if a.get_actor_label() != "VN_Fac_Halles":
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if c.static_mesh and c.static_mesh.get_name() == "SM_FAC_Vitre":
                a.modify()
                c.modify()
                c.set_material(0, m)
                nb += c.get_instance_count()
    assert nb, "vitres du secteur introuvables"
    return nb


def verre_casse():
    """Le verre cassé (CasseMonde) : sa matière transparente, l'éclat triangulaire et les dents qui restent au cadre."""
    verre("M_VN_Eclat", (0.30, 0.48, 0.55), 0.30, 0.80)
    for nom in ("SM_VN_Verre_Eclat", "SM_VN_Verre_Dents"):
        sm = C["importer_fbx"](os.path.join(DA2, "fbx", nom[3:] + ".fbx"), C["MAILLAGES"])
        ns = sm.get_editor_property("nanite_settings")          # du verre transparent : jamais de Nanite
        ns.set_editor_property("enabled", False)
        sm.set_editor_property("nanite_settings", ns)
        sm.set_material(0, u.load_asset(f"{C['MATIERES']}/M_VN_Eclat"))
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
        noter(f"verre cassé : {sm.get_name()} {sm.get_bounding_box().max}")


def pieces(acteurs):
    deja = {a.get_actor_label() for a in acteurs}
    matieres()
    balcon = verre("M_VN_Verre_Balcon", (0.03, 0.09, 0.13), 0.30, 0.75)
    verre_casse()
    for nom in ("VN_Marche", "VN_Place_Halles", "VN_Barrage_Amont", "VN_Enseignes", "VN_Boutiques", "VN_Salles", "VN_Terrasses", "VN_Balcons", "VN_Pistes"):
        sm = C["importer_fbx"](os.path.join(DA2, "fbx", nom + ".fbx"), C["MAILLAGES"])
        mats = {}
        for s in sm.get_editor_property("static_materials"):
            case = str(s.get_editor_property("material_slot_name")).split(".")[0]
            if u.EditorAssetLibrary.does_asset_exist(f"{C['MATIERES']}/MI_{case}"):
                mats[case] = u.load_asset(f"{C['MATIERES']}/MI_{case}")
        if any(str(s.get_editor_property("material_slot_name")).startswith("VN_Verre_Balcon")
               for s in sm.get_editor_property("static_materials")):
            mats["VN_Verre_Balcon"] = balcon
        solide = nom not in ("VN_Boutiques", "VN_Pistes")     # derrière le verre ou à plat : rien à heurter
        manquantes = C["habiller"](sm, mats, solide)
        assert not manquantes, manquantes
        if nom == "VN_Boutiques":                             # des centaines de petits objets : Nanite
            ns = sm.get_editor_property("nanite_settings")
            ns.set_editor_property("enabled", True)
            sm.set_editor_property("nanite_settings", ns)
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom
        if nom not in deja:
            acteur = C["poser"](sm, nom, solide)
            if nom in ("VN_Boutiques", "VN_Salles"):
                acteur.static_mesh_component.set_editor_property("cast_shadow", False)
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
    if os.environ.get("MARCHE_VERRE") == "1":                 # après HALLES_PIECES=1 : les vitres claires, sans rien d'autre
        verre_casse()
        noter(f"vitres éclaircies : {verre_clair(acteurs)}")
        assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
        return
    noter(f"boîte : {vider_la_boite()} triangles")
    noter(f"accroches ôtées : {decrocher(acteurs)}")
    pieces(acteurs)
    if os.environ.get("MARCHE_PIECES") != "1":                 # 1 : les arbres et les bancs restent comme ils sont
        vegetation(acteurs)
    noter(f"vitres éclaircies : {verre_clair(acteurs)}")
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorAssetLibrary.save_directory(C["DOSSIER"], True, True), "des fichiers de la ville n'ont pas été enregistrés"
    noter("MARCHE POSE")


main()
