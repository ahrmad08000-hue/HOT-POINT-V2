"""S13 (13/11 au soir) : l'armurerie LÉGÈRE. Dans l'éditeur, sans compilation, rien du pack modifié ni la scène du pack enregistrée.

Le créateur (essai du 13/11, 19 h) : « le sol est énormément buggé, et même se déplacer dedans fait laguer » : 1 154 composants
mobiles et 1,5 million de triangles. Méthode des intérieurs de jeux (un décor fusionné) : la boutique de la scène du pack
(/Game/Gun_Shop/Scenes/Gun_shop, sans son bâtiment BP_Building ni ses lampes) est fusionnée en 4 maillages à nous,
/Game/Commerces/Armurerie/SM_Armurerie_<Groupe>, pivot à l'origine de la scène (= centre de la boutique) :
  MEUBLES   : comptoirs, vitrines, présentoirs, râtelier, coffres (collision des pièces gardée), Nanite ;
  OBJETS    : armes posées, boîtes, sacs, trophées, cibles (sans collision), Nanite ;
  MUR_ARMES : les armes du mur vert (le contenu du râtelier de la fouille : cachées quand il est vidé), Nanite ;
  VITRES    : les pièces à matière transparente (verre des vitrines), sans Nanite (le verre n'y est pas pris en charge).
Fonctions vérifiées dans les en-têtes 5.8 : StaticMeshEditorSubsystem::MergeStaticMeshActors (StaticMeshEditorSubsystem.h l.629),
FMergeStaticMeshActorsOptions (StaticMeshEditorSubsystemHelpers.h), FMeshMergingSettings (MeshMerge/MeshMergingSettings.h :
bMergePhysicsData, PivotType, NaniteSettings).
Lancé par : python -I Saved/Claude/S13/unreal/lancer.py ../../../../Tools/commerces/unreal/fusion_armurerie  (voir lancer.py)
"""
import csv
import os
import traceback

import unreal

RACINE = os.path.abspath(unreal.Paths.project_dir())
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S13", "unreal", "releve", "fusion_armurerie.txt")
SCENE = "/Game/Gun_Shop/Scenes/Gun_shop"
DOSSIER = "/Game/Commerces/Armurerie"
HORS = ("BP_Building_C", "BP_Sky_Sphere_C", "PlayerStart", "SkyLight", "DirectionalLight", "AtmosphericFog", "PostProcessVolume",
        "SphereReflectionCapture", "LightmassImportanceVolume", "Landscape", "InstancedFoliageActor", "BP_Lamp_C")
BLOQUANTS = ("SM_table_1", "SM_table_2", "SM_table_3", "SM_stand", "SM_stand_3", "SM_stand_4", "SM_stand_5", "SM_rack", "SM_safe_deposit",
             "SM_Box_1", "SM_Box_2", "SM_addaks", "SM_drofa", "SM_hyena", "SM_Trashbin")
ARMES = ("/Rifle", "/Pistol", "SM_Shotgun", "SM_Rifle_x")
PIECES = ("_trigger", "_Trigger", "_pin", "_hammer", "Cartrige", "_piston", "_receiver", "_slide_catch", "_Bullet", "_Shell", "cartridge_",
          "_lock", "Logo_case", "rack_text", "SM_Box_3", "SM_Rifle_x_bolt")
journal = []


def note(*m):
    t = " ".join(str(x) for x in m)
    journal.append(t)
    unreal.log("S13: " + t)


def transparent(comp):
    for i in range(comp.get_num_materials()):
        m = comp.get_material(i)
        base = m.get_base_material() if m else None
        if base and base.get_editor_property("blend_mode") in (unreal.BlendMode.BLEND_TRANSLUCENT, unreal.BlendMode.BLEND_ADDITIVE,
                                                                unreal.BlendMode.BLEND_MODULATE):
            return True
    return False


def groupe(acteur, comp, sm):
    nom = sm.get_name()
    t = comp.get_world_transform()
    if transparent(comp):
        return "VITRES"
    if nom in BLOQUANTS and comp.get_collision_enabled() != unreal.CollisionEnabled.NO_COLLISION:
        return "MEUBLES"
    if t.translation.y > 400.0 and t.translation.z > 80.0 and any(a in sm.get_path_name() for a in ARMES):
        return "MUR_ARMES"
    return "OBJETS"


def principal():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.load_level(SCENE)
    sous = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    groupes = {}
    for a in list(sous.get_all_level_actors()):
        if a.get_class().get_name() in HORS:
            continue
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = c.get_editor_property("static_mesh")
            if not sm or not c.is_visible() or isinstance(c, unreal.InstancedStaticMeshComponent):
                continue
            # les pièces minuscules (gâchettes, goupilles, cartouches, douilles) : invisibles en jeu, laissées de côté
            if any(p in sm.get_name() for p in PIECES):
                continue
            g = groupe(a, c, sm)
            t = c.get_world_transform()
            copie = sous.spawn_actor_from_class(unreal.StaticMeshActor, t.translation, t.rotation.rotator())
            copie.set_actor_scale3d(t.scale3d)
            smc = copie.static_mesh_component
            smc.set_static_mesh(sm)
            for i in range(c.get_num_materials()):
                smc.set_material(i, c.get_material(i))
            smc.set_collision_enabled(c.get_collision_enabled() if g == "MEUBLES" else unreal.CollisionEnabled.NO_COLLISION)
            groupes.setdefault(g, []).append(copie)
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    lignes = []
    for g, acteurs in sorted(groupes.items()):
        opts = unreal.MergeStaticMeshActorsOptions()
        opts.set_editor_property("destroy_source_actors", True)
        opts.set_editor_property("spawn_merged_actor", False)
        # le moteur ajoute « SM_ » devant le nom donné
        opts.set_editor_property("base_package_name", f"{DOSSIER}/Armurerie_{g.title().replace('_', '')}")
        reg = opts.get_editor_property("mesh_merging_settings")
        reg.set_editor_property("merge_physics_data", g == "MEUBLES")
        reg.set_editor_property("merge_materials", False)
        reg.set_editor_property("pivot_type", unreal.MeshMergePivotType.WORLD_ORIGIN)
        reg.set_editor_property("generate_light_map_uv", False)
        nanite = reg.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", g != "VITRES")
        reg.set_editor_property("nanite_settings", nanite)
        opts.set_editor_property("mesh_merging_settings", reg)
        ok = sme.merge_static_mesh_actors(acteurs, opts)
        chemin = f"{DOSSIER}/SM_Armurerie_{g.title().replace('_', '')}"
        sm = unreal.EditorAssetLibrary.load_asset(chemin)
        tri = sm.get_num_triangles(0) if sm else -1
        if sm:
            unreal.EditorAssetLibrary.save_asset(chemin, only_if_is_dirty=False)
        note(f"{g} : {len(acteurs)} pièces fusionnées -> {chemin} ({tri} triangles), {'ok' if ok and sm else 'ÉCHEC'}")
        lignes.append([g, chemin, len(acteurs), tri])
    with open(os.path.join(os.path.dirname(SORTIE), "fusion_armurerie.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["groupe", "maillage", "pieces", "triangles"])
        w.writerows(lignes)


try:
    unreal.SystemLibrary.execute_console_command(None, "r.ShadowQuality 0")
    principal()
except Exception:  # noqa: BLE001
    note("ERREUR", traceback.format_exc())
    unreal.log_error("S13: ERREUR " + traceback.format_exc())
finally:
    with open(SORTIE, "w", encoding="utf-8") as f:
        f.write("\n".join(journal) + "\n")
    unreal.SystemLibrary.quit_editor()
