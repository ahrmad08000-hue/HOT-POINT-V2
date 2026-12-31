"""DA6 (31/12) : remplace le hangar gris du pack par le modèle de blender/entrepot.py, sans toucher au reste de la ville.
Éditeur sans fenêtre. Relançable.
  1. ôte les acteurs VN_Kit_ENTREPOT_2_M* du hangar (murs, toit, portes, fenêtres ; le grillage de la cour reste) ;
  2. importe VN_Entrepot (plein), VN_Entrepot_Verre (verrières) et VN_Entrepot_Collision (coque), matières MI_VN_Entrepot_* copiées de
     M_VN_Peinte, et les pose ;
  3. pose quatre lampes douces sans ombre à l'intérieur ;
  4. ouvre un passage de 4 m dans le grillage arrière, en face du rideau levé du quai (fuite, et plus tard la halte du train).
ENTREPOT_ESSAI=1 : liste seulement ce qui est dans l'emprise, ne change rien.
Après la pose : recalculer les chemins de la police (navigation.py : calculer, verifier, enregistrer)."""
import collections
import csv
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

ESSAI = os.environ.get("ENTREPOT_ESSAI") == "1"
FBX = R + "Saved/Claude/DA6/fbx"
# les fonctions de la construction (import des maillages, matières, pose) : le fichier sans son lancement
C = {"__name__": "construire_entrepot", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

with open(R + "Data/VilleNeuve/Batiments_VilleNeuve.csv", encoding="utf-8-sig", newline="") as f:
    LIGNE = next(r for r in csv.DictReader(f) if r["lieu"] == "ENTREPOT_2")
EMPRISE = H.emprise(LIGNE)
X, Y, Z = float(LIGNE["x_m"]) * 100, float(LIGNE["y_m"]) * 100, float(LIGNE["z_m"]) * 100
LACET = math.radians(float(LIGNE["lacet_deg"]))
DOSSIER_ACTEURS = "VN_Entrepot"

# matière -> (motif, A, B, joint, réglages) ; motifs de M_VN_Peinte : 0 enduit, 3 briques, 5 uni
REGLAGES = {
    "Brique": (3, "#8E4A39", "#7D3F31", "#B9A58F", dict(Taille=52, Joint=1.8, Variation=0.09, Rugo=0.85, Relief=0.6)),
    "BriqueSombre": (3, "#6C382C", "#5E3026", "#9E8D7C", dict(Taille=52, Joint=1.8, Variation=0.08, Rugo=0.85, Relief=0.6)),
    "Pierre": (0, "#CBC2AE", "#BDB39E", "#000000", dict(Variation=0.04, Rugo=0.8, Relief=0.2)),
    "Socle": (0, "#85847F", "#787772", "#000000", dict(Variation=0.05, Rugo=0.82, Relief=0.25)),
    "Zinc": (0, "#5F6F7E", "#556472", "#000000", dict(Variation=0.03, Rugo=0.45, Metal=0.35)),
    "Bleu": (5, "#355A70", "#000000", "#000000", dict(Rugo=0.42, Metal=0.4)),
    "Acier": (5, "#474C53", "#000000", "#000000", dict(Rugo=0.48, Metal=0.45)),
    "Bois": (0, "#A87A4C", "#96693E", "#000000", dict(Variation=0.08, Rugo=0.75, Lumiere=0.05)),
    "BoisSombre": (0, "#72512F", "#664626", "#000000", dict(Variation=0.08, Rugo=0.75, Lumiere=0.04)),
    "Beton": (0, "#9C968B", "#8D877C", "#000000", dict(Variation=0.06, Rugo=0.8, Relief=0.2)),
    "Marquage": (5, "#B89B55", "#000000", "#000000", dict(Rugo=0.7)),
    "Rouille": (0, "#8E4B36", "#7C4030", "#000000", dict(Variation=0.08, Rugo=0.6, Metal=0.25)),
    "Baril": (5, "#4A6C7E", "#000000", "#000000", dict(Rugo=0.45, Metal=0.35)),
    "Toile": (0, "#66704F", "#5B6446", "#000000", dict(Rugo=0.85)),
    "Noir": (5, "#26282B", "#000000", "#000000", dict(Rugo=0.5)),
    "Lettres": (5, "#EFE6D0", "#000000", "#000000", dict(Rugo=0.55, Lumiere=0.25)),
    "Lampe": (5, "#FFD59A", "#000000", "#000000", dict(Rugo=0.6, Lumiere=4.0)),
}
# lampes : (u, v, z) dans le repère du bâtiment ; portée courte, rien ne traverse les murs
LAMPES = [(-7.0, 1.0, 5.0), (7.2, 1.0, 5.0), (2.0, -2.5, 4.6), (-12.0, 1.0, 2.6)]
PORTEES = [700.0, 700.0, 550.0, 420.0]


def noter(t):
    u.log_warning("ENTREPOT " + t)


def monde(uu, vv, z):
    """(u, v, z) du bâtiment, en mètres -> position Unreal en cm (même passage que blender/gare.py : matrice_monde)."""
    c, s = math.cos(LACET), math.sin(LACET)
    return u.Vector(X + (vv * c - uu * s) * 100, Y + (vv * s + uu * c) * 100, Z + z * 100)


def charger():
    """La ville est découpée : on charge tout ce qui est à moins de 40 m de l'entrepôt."""
    wp = u.WorldPartitionBlueprintLibrary
    ids = []
    for d in wp.get_actor_descs():
        b = d.bounds
        cx, cy = (b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2
        if math.hypot(cx - X, cy - Y) < 4000 and (b.max.x - b.min.x) < 20000:
            ids.append(d.guid)
    wp.load_actors(ids)


def inventaire(acteurs):
    """Ce qui d'autre se trouve dans l'emprise (à l'intérieur des murs, 0,5 m de marge en moins)."""
    restes = collections.defaultdict(list)
    for a in acteurs:
        nom = a.get_actor_label()
        if nom.startswith(("VN_Kit_ENTREPOT_2", "VN_Entrepot")):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if not c.static_mesh:
                continue
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True).translation
                if H.dans(EMPRISE, t.x / 100, t.y / 100, -0.3):
                    restes[nom, c.static_mesh.get_name()].append((round(t.x / 100, 1), round(t.y / 100, 1), round(t.z / 100, 2)))
    for (nom, m), pos in sorted(restes.items()):
        noter(f"dans l'emprise {nom} | {m} : {len(pos)} {pos[:4]}")


def fichiers_a_ecrire(acteurs):
    """Ce que ce script réécrit ou efface : la carte, les acteurs du hangar et les nôtres. Git LFS les garde en lecture seule tant qu'ils
    ne sont pas réservés (git lfs lock) : on s'arrête avant d'avoir rien touché."""
    chemins = [R + "Content/VilleNeuve/L_VilleNeuve.umap"]
    for a in acteurs:
        if a.get_actor_label().startswith(("VN_Kit_ENTREPOT_2_M", "VN_Entrepot")):
            chemins.append(R + "Content/" + a.get_package().get_name()[len("/Game/"):] + ".uasset")
    for dossier, motif in ((R + "Content/VilleNeuve/Maillages", "SM_VN_Entrepot"), (R + "Content/VilleNeuve/Materiaux", "MI_VN_Entrepot_")):
        chemins += [dossier + "/" + n for n in os.listdir(dossier) if n.startswith(motif)]
    bloques = [c[len(R):] for c in chemins if os.path.exists(c) and not os.access(c, os.W_OK)]
    for c in chemins:
        noter(f"fichier concerné {c[len(R):]}")
    assert not bloques, f"à réserver d'abord (git lfs lock) : {' '.join(bloques)}"


def oter(acteurs):
    sous = u.get_editor_subsystem(u.EditorActorSubsystem)
    n = 0
    for a in acteurs:
        nom = a.get_actor_label()
        if not nom.startswith("VN_Kit_ENTREPOT_2_M"):
            continue
        meshes = [c.static_mesh.get_name() for c in a.get_components_by_class(u.InstancedStaticMeshComponent) if c.static_mesh]
        if any("Fence" in m for m in meshes):
            noter(f"gardé {nom} {meshes}")
            continue
        noter(f"ôté {nom} {meshes}")
        if not ESSAI:
            assert sous.destroy_actor(a), nom
        n += 1
    return n


def portillon(acteurs):
    """Ôte le module de grillage arrière en face du rideau levé (u = +4,4 m). Sans effet s'il est déjà ôté."""
    c, s = math.cos(LACET), math.sin(LACET)
    for a in acteurs:
        if not a.get_actor_label().startswith("VN_Kit_ENTREPOT_2_M"):
            continue
        for comp in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if not comp.static_mesh or "Fence" not in comp.static_mesh.get_name():
                continue
            ids = []
            for i in range(comp.get_instance_count()):
                p = u.MathLibrary.transform_location(comp.get_instance_transform(i, True), u.Vector(200, 0, 0))   # milieu du module
                dx, dy = (p.x - X) / 100, (p.y - Y) / 100
                if dx * c + dy * s < -10.0 and abs(-dx * s + dy * c - 4.4) < 2.2:
                    ids.append(i)
            noter(f"passage dans le grillage arrière : {len(ids)} module(s) sur {comp.get_instance_count()}")
            if ids:
                a.modify()
                assert comp.remove_instances(ids), "grillage"


def matieres():
    ml, eal = u.MaterialEditingLibrary, u.EditorAssetLibrary
    mere = u.load_asset(C["MATIERES"] + "/M_VN_Peinte")
    assert mere, "M_VN_Peinte absente"
    mats = {}
    for nom, (motif, a, b, j, plus) in REGLAGES.items():
        mi = C["charger_ou_creer"](f"MI_VN_Entrepot_{nom}", C["MATIERES"], u.MaterialInstanceConstant,
                                   u.MaterialInstanceConstantFactoryNew())
        ml.set_material_instance_parent(mi, mere)
        valeurs = dict(Motif=motif, Taille=40, Joint=0.5, Tourner=0, Angle=float(LIGNE["lacet_deg"]), Couche=0, Variation=0.0,
                       Rugo=0.7, Relief=0.0, Metal=0.0, Lumiere=0.012)
        valeurs.update(plus)
        for k, v in valeurs.items():
            ml.set_material_instance_scalar_parameter_value(mi, k, v)
        for k, v in (("A", C["lineaire"](a)), ("B_", C["lineaire"](b)), ("J", C["lineaire"](j)),
                     ("Origine", u.LinearColor(X, Y, Z, 0))):
            ml.set_material_instance_vector_parameter_value(mi, k, v)
        ml.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, False), nom
        mats[f"VN_Entrepot_{nom}"] = mi
    mi = C["charger_ou_creer"]("MI_VN_Entrepot_Verre", C["MATIERES"], u.MaterialInstanceConstant,
                               u.MaterialInstanceConstantFactoryNew())
    ml.set_material_instance_parent(mi, u.load_asset(C["MATIERES"] + "/M_VN_Verre_Boutique"))
    ml.update_material_instance(mi)
    assert eal.save_loaded_asset(mi, False), "verre"
    mats["VN_Entrepot_Verre"] = mi
    return mats


def neufs(acteurs):
    deja = {a.get_actor_label(): a for a in acteurs}
    mats = matieres()
    sme = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    # la coque de collision : jamais affichée, jamais simplifiée (la version allégée de Nanite a des trous : on traverserait les murs)
    coque = C["importer_fbx"](os.path.join(FBX, "VN_Entrepot_Collision.fbx"), C["MAILLAGES"])
    nanite = coque.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    sme.set_nanite_settings(coque, nanite, True)
    sme.remove_collisions(coque)
    assert u.EditorAssetLibrary.save_loaded_asset(coque, False), "coque"
    for nom_fbx in ("VN_Entrepot", "VN_Entrepot_Verre"):
        sm = C["importer_fbx"](os.path.join(FBX, nom_fbx + ".fbx"), C["MAILLAGES"])
        plein = nom_fbx == "VN_Entrepot"
        manquantes = C["habiller"](sm, mats, plein)        # les verrières sont dans la coque
        assert not manquantes, manquantes
        nanite = sm.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", plein)        # pas de Nanite sur le translucide
        sme.set_nanite_settings(sm, nanite, True)
        if plein:
            sm.set_editor_property("complex_collision_mesh", coque)
            assert sm.get_editor_property("complex_collision_mesh") == coque, "coque non prise"
        assert u.EditorAssetLibrary.save_loaded_asset(sm, False), nom_fbx
        a = deja.get(nom_fbx) or C["poser"](sm, nom_fbx, plein)
        a = a or next(x for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
                      if x.get_actor_label() == nom_fbx)
        a.modify()
        a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if plein
                                                      else u.CollisionEnabled.NO_COLLISION)
        noter(f"{nom_fbx} : posé, collision {a.static_mesh_component.get_collision_enabled()}")


def lampes(acteurs):
    deja = {a.get_actor_label(): a for a in acteurs}
    sous = u.get_editor_subsystem(u.EditorActorSubsystem)
    for i, ((uu, vv, z), portee) in enumerate(zip(LAMPES, PORTEES), 1):
        nom = f"VN_Entrepot_Lampe_{i}"
        a = deja.get(nom) or sous.spawn_actor_from_class(u.PointLight, monde(uu, vv, z))
        a.set_actor_label(nom)
        a.set_folder_path(DOSSIER_ACTEURS)
        a.set_actor_location(monde(uu, vv, z), False, False)
        lc = a.get_component_by_class(u.PointLightComponent)
        lc.set_mobility(u.ComponentMobility.MOVABLE)
        lc.set_editor_property("intensity_units", u.LightUnits.LUMENS)
        lc.set_editor_property("intensity", 1400.0)
        lc.set_editor_property("attenuation_radius", portee)
        lc.set_editor_property("light_color", u.Color(r=255, g=214, b=160, a=255))
        lc.set_editor_property("cast_shadows", False)
        lc.set_editor_property("source_radius", 30.0)
    noter(f"{len(LAMPES)} lampes")


def main():
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    charger()
    sous = u.get_editor_subsystem(u.EditorActorSubsystem)
    inventaire(sous.get_all_level_actors())
    fichiers_a_ecrire(sous.get_all_level_actors())
    noter(f"acteurs du hangar ôtés : {oter(sous.get_all_level_actors())}")
    if ESSAI:
        noter("ESSAI fini, rien changé")
        return
    neufs(sous.get_all_level_actors())
    lampes(sous.get_all_level_actors())
    portillon(sous.get_all_level_actors())
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level(), "carte non enregistrée"
    assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True), "acteurs non enregistrés"
    noter("ENTREPOT POSE")


main()
