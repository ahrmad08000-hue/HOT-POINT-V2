"""DA6 (30/12) : remplace la boîte de la gare centrale par le modèle de blender/gare.py, sans toucher au reste de la ville.
Éditeur sans fenêtre lancé avec -EnablePlugins=GeometryScripting. Relançable.
  1. ôte des tuiles SM_VN_Batiments_* les murs et toits de l'ancienne boîte (emprise de la ligne GARE_1, et elle seule) ;
  2. ôte les pièces de façade instanciées qui tombent dans l'emprise ;
  2 bis. ôte les arbres d'alignement plantés devant la grande entrée ;
  3. importe VN_Gare (plein) et VN_Gare_Verre (vitres), matières MI_VN_Gare_* copiées de M_VN_Peinte, et les pose.
GARE_ESSAI=1 : compte et liste seulement, ne change rien."""
import collections
import csv
import glob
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

ESSAI = os.environ.get("GARE_ESSAI") == "1"
FBX = R + "Saved/Claude/DA6/fbx"
# les fonctions de la construction (import des maillages, matières, pose) : le fichier sans son lancement
C = {"__name__": "construire_gare", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

with open(R + "Data/VilleNeuve/Batiments_VilleNeuve.csv", encoding="utf-8-sig", newline="") as f:
    LIGNE = next(r for r in csv.DictReader(f) if r["lieu"] == "GARE_1")
EMPRISE = H.emprise(LIGNE)
MARGE_M = 1.5           # corniches et reliefs de l'ancienne boîte ; les voisins sont à 2 m au moins (MARGE_LIEU_M)

# matière -> (motif, A, B, joint, réglages) ; motifs de M_VN_Peinte : 0 enduit, 3 briques, 5 uni
REGLAGES = {
    "Brique": (3, "#9C5645", "#8A4A3B", "#C9B8A4", dict(Taille=52, Joint=1.8, Variation=0.09, Rugo=0.85, Relief=0.6)),
    "BriqueSombre": (3, "#7E4334", "#6E3A2E", "#B7A693", dict(Taille=52, Joint=1.8, Variation=0.08, Rugo=0.85, Relief=0.6)),
    "Pierre": (0, "#CFC8B8", "#C1B9A8", "#000000", dict(Variation=0.04, Rugo=0.8, Relief=0.2)),
    "Socle": (0, "#8D8F92", "#808287", "#000000", dict(Variation=0.05, Rugo=0.82, Relief=0.25)),
    "Vert": (5, "#2F6459", "#000000", "#000000", dict(Rugo=0.38, Metal=0.45)),
    "Zinc": (0, "#66798B", "#5C6E80", "#000000", dict(Variation=0.03, Rugo=0.45, Metal=0.35)),
    "Or": (5, "#C9A14A", "#000000", "#000000", dict(Rugo=0.34, Metal=0.8)),
    "Cadran": (5, "#F2ECDC", "#000000", "#000000", dict(Rugo=0.45, Lumiere=0.35)),
    "Noir": (5, "#26282B", "#000000", "#000000", dict(Rugo=0.5)),
    "Int": (0, "#C89C6E", "#BA8F63", "#000000", dict(Rugo=0.9, Lumiere=0.28)),
    "IntSol": (5, "#A98466", "#000000", "#000000", dict(Rugo=0.6, Lumiere=0.1)),
    "IntSombre": (5, "#5B4A42", "#000000", "#000000", dict(Rugo=0.9, Lumiere=0.08)),
    "Bois": (5, "#8A6242", "#000000", "#000000", dict(Rugo=0.55, Lumiere=0.1)),
    "Toile": (0, "#3E6E64", "#376258", "#000000", dict(Rugo=0.85)),
    "Rouge": (5, "#A8483D", "#000000", "#000000", dict(Rugo=0.65, Lumiere=0.1)),
    "Bleu": (5, "#4F6F93", "#000000", "#000000", dict(Rugo=0.65, Lumiere=0.1)),
    "Lampe": (5, "#FFD59A", "#000000", "#000000", dict(Rugo=0.6, Lumiere=4.0)),
    "Vitrage": (5, "#8FB3C4", "#000000", "#000000", dict(Rugo=0.16, Metal=0.55)),
}
VERRE = "/Game/VilleNeuve/Materiaux/MI_VN_Gare_Verre"


def noter(t):
    u.log_warning("GARE " + t)


def dedans(x, y, marge=MARGE_M):
    return H.dans(EMPRISE, x, y, marge)


def murs():
    """1. les triangles de l'ancienne boîte cuits dans les tuiles."""
    AU, QU, ED, LI = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits, u.GeometryScript_List
    SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    total = 0
    for chemin in sorted(glob.glob(os.path.join(R, "Content", "VilleNeuve", "Maillages", "SM_VN_Batiments_*.uasset"))):
        nom = os.path.splitext(os.path.basename(chemin))[0]
        sm = u.load_asset("/Game/VilleNeuve/Maillages/" + nom)
        nanite, dm = sm.get_editor_property("nanite_settings"), u.DynamicMesh()
        AU.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
        nb = dm.get_triangle_count()
        ids, hauts = [], []
        for t in range(QU.get_num_triangle_i_ds(dm)):
            ok = QU.get_triangle_positions(dm, t)
            if not isinstance(ok, tuple):
                continue
            v = [(e.x / 100, e.y / 100, e.z / 100) for e in ok if isinstance(e, u.Vector)]
            if len(v) == 3 and all(dedans(p[0], p[1]) for p in v):     # les trois coins : rien d'un voisin
                ids.append(t)
                hauts.append(max(p[2] for p in v))
        if not ids:
            continue
        noter(f"{nom} : {nb} triangles, {len(ids)} de l'ancienne gare (jusqu'à {max(hauts):.1f} m)")
        total += len(ids)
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
    return total


def instances(acteurs):
    """2. ce qui est instancié ou posé dans l'emprise : seules les pièces de façade sont ôtées, le reste est listé."""
    otes, restes = collections.Counter(), collections.Counter()
    for a in acteurs:
        nom = a.get_actor_label()
        if nom.startswith("VN_Gare"):
            continue
        facade = nom.startswith(("VN_Fac_", "VN_Pignons", "VN_Relief_"))
        for c in a.get_components_by_class(u.StaticMeshComponent):
            if not c.static_mesh:
                continue
            m = c.static_mesh.get_name()
            if isinstance(c, u.InstancedStaticMeshComponent):
                ids = []
                for i in range(c.get_instance_count()):
                    t = c.get_instance_transform(i, True)
                    if dedans(t.translation.x / 100, t.translation.y / 100, 1.0):
                        ids.append(i)
                if not ids:
                    continue
                if facade:
                    otes[nom, m] += len(ids)
                    if not ESSAI:
                        a.modify()
                        assert c.remove_instances(ids), (nom, m)
                else:
                    restes[nom, m] += len(ids)
            elif not m.startswith(("SM_VN_Batiments_", "SM_VN_Sol_", "SM_VN_Decor_")):
                p = c.get_world_location()
                if (p.x or p.y) and dedans(p.x / 100, p.y / 100, 1.0):
                    restes[nom, m] += 1
    return otes, restes


def degager(acteurs):
    """Les arbres d'alignement plantés juste devant la grande entrée la cachaient : ôtés (trottoir côté gare seulement)."""
    x0, y0, l = float(LIGNE["x_m"]), float(LIGNE["y_m"]), math.radians(float(LIGNE["lacet_deg"]))
    total = 0
    for a in acteurs:
        if not a.get_actor_label().startswith("VN_Alignements"):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True).translation
                x, y = t.x / 100 - x0, t.y / 100 - y0
                le_long, devant = -x * math.sin(l) + y * math.cos(l), x * math.cos(l) + y * math.sin(l)
                if abs(le_long) <= 15.0 and 22.5 <= devant <= 36.0:
                    ids.append(i)
            if ids:
                noter(f"arbre ôté devant l'entrée {a.get_actor_label()} | {c.static_mesh.get_name()} : {len(ids)}")
                total += len(ids)
                if not ESSAI:
                    a.modify()
                    assert c.remove_instances(ids), a.get_actor_label()
    return total


def matieres():
    ml, eal = u.MaterialEditingLibrary, u.EditorAssetLibrary
    mere = u.load_asset(C["MATIERES"] + "/M_VN_Peinte")
    assert mere, "M_VN_Peinte absente"
    x, y, z = float(LIGNE["x_m"]) * 100, float(LIGNE["y_m"]) * 100, float(LIGNE["z_m"]) * 100
    mats = {}
    for nom, (motif, a, b, j, plus) in REGLAGES.items():
        mi = C["charger_ou_creer"](f"MI_VN_Gare_{nom}", C["MATIERES"], u.MaterialInstanceConstant,
                                   u.MaterialInstanceConstantFactoryNew())
        ml.set_material_instance_parent(mi, mere)
        valeurs = dict(Motif=motif, Taille=40, Joint=0.5, Tourner=0, Angle=float(LIGNE["lacet_deg"]), Couche=0, Variation=0.0,
                       Rugo=0.7, Relief=0.0, Metal=0.0, Lumiere=0.012)
        valeurs.update(plus)
        for k, v in valeurs.items():
            ml.set_material_instance_scalar_parameter_value(mi, k, v)
        for k, v in (("A", C["lineaire"](a)), ("B_", C["lineaire"](b)), ("J", C["lineaire"](j)),
                     ("Origine", u.LinearColor(x, y, z, 0))):
            ml.set_material_instance_vector_parameter_value(mi, k, v)
        ml.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, False), nom
        mats[f"VN_Gare_{nom}"] = mi
    return mats


def verre():
    """Vitres translucides, copie de la vitre des boutiques."""
    ml = u.MaterialEditingLibrary
    mi = C["charger_ou_creer"]("MI_VN_Gare_Verre", C["MATIERES"], u.MaterialInstanceConstant,
                               u.MaterialInstanceConstantFactoryNew())
    ml.set_material_instance_parent(mi, u.load_asset(C["MATIERES"] + "/M_VN_Verre_Boutique"))
    ml.update_material_instance(mi)
    assert u.EditorAssetLibrary.save_loaded_asset(mi, False), "verre"
    return mi


def sonder_verres():
    for nom in ("M_VN_Verre_Boutique", "M_VN_Vitres", "MI_VN_Verre", "M_VN_Peinte"):
        m = u.load_asset(C["MATIERES"] + "/" + nom)
        if not m:
            noter(f"{nom} : absente")
            continue
        base = m.get_base_material()
        ml = u.MaterialEditingLibrary
        noter(f"{nom} : base {base.get_name()}, mélange {base.get_editor_property('blend_mode')}, "
              f"deux faces {base.get_editor_property('two_sided')}, scalaires {[str(x) for x in ml.get_scalar_parameter_names(base)]}, "
              f"vecteurs {[str(x) for x in ml.get_vector_parameter_names(base)]}")


def neufs(acteurs):
    """3. les deux maillages."""
    deja = {a.get_actor_label(): a for a in acteurs}
    mats = matieres()
    mats["VN_Gare_Verre"] = verre()
    SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    # la coque de collision : jamais affichée, jamais simplifiée (la version allégée de Nanite avait des trous : on traversait les murs)
    coque = C["importer_fbx"](os.path.join(FBX, "VN_Gare_Collision.fbx"), C["MAILLAGES"])
    nanite = coque.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    SME.set_nanite_settings(coque, nanite, True)
    SME.remove_collisions(coque)
    assert u.EditorAssetLibrary.save_loaded_asset(coque, False), "coque"
    for nom_fbx in ("VN_Gare", "VN_Gare_Verre"):
        sm = C["importer_fbx"](os.path.join(FBX, nom_fbx + ".fbx"), C["MAILLAGES"])
        plein = nom_fbx == "VN_Gare"
        manquantes = C["habiller"](sm, mats, plein)        # les vitres sont dans la coque : la gare ne se visite pas
        assert not manquantes, manquantes
        nanite = sm.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", plein)        # pas de Nanite sur le translucide
        SME.set_nanite_settings(sm, nanite, True)
        if plein:
            sm.set_editor_property("complex_collision_mesh", coque)
            assert sm.get_editor_property("complex_collision_mesh") == coque, "coque non prise"
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom_fbx
        if nom_fbx not in deja:
            deja[nom_fbx] = C["poser"](sm, nom_fbx, plein)
        a = deja[nom_fbx] or next(x for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
                                  if x.get_actor_label() == nom_fbx)
        a.modify()
        a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if plein
                                                      else u.CollisionEnabled.NO_COLLISION)
        noter(f"{nom_fbx} : collision {a.static_mesh_component.get_collision_enabled()}")
        noter(f"maillage {nom_fbx} : {SME.get_number_verts(sm, 0)} sommets (repli), posé")


def main():
    if not ESSAI:
        C["verifier_ecriture"]()
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    if ESSAI:
        sonder_verres()
    noter(f"triangles de l'ancienne gare : {murs()}")
    otes, restes = instances(acteurs)
    for (nom, m), n in sorted(otes.items()):
        noter(f"ôté {nom} | {m} : {n}")
    for (nom, m), n in sorted(restes.items()):
        noter(f"reste dans l'emprise {nom} | {m} : {n}")
    noter(f"arbres ôtés devant l'entrée : {degager(acteurs)}")
    if ESSAI:
        noter("ESSAI fini, rien changé")
        return
    neufs(acteurs)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorAssetLibrary.save_directory(C["DOSSIER"], True, True), "dossier non enregistré"
    noter("GARE POSEE")


main()
