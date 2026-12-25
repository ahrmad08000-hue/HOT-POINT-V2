"""08.2 (fiche 08 (u)) : le commissariat creux dans la carte Ville Neuve, dans l'éditeur OUVERT (MCP, port 18765).

Dans la console Python de l'éditeur (outil MCP d'exécution Python) :
  exec(open(r"D:/Hot Point/HotPoint/Tools/ville_neuve/commissariat_unreal.py", encoding="utf-8").read()); etape("matieres")
Étapes, dans l'ordre :
  matieres  : MI_VN_Interieur_Beton / _Sol / _Plafond et MI_VN_Comptoir_Police (enfants de M_VN_Base, comme construire.py)
  maillage  : réimport de SM_VN_Batiments_12 depuis la greffe (Saved/Claude/TM3/commissariat/VN_Batiments_12.fbx, faite par
              blender/greffer_commissariat.py) : même maillage, mêmes acteurs ; matières par nom de case ; collision complexe = simple
  lumieres  : néons froids au plafond (lumières rectangulaires avec ombres : sans ombre, elles éclaireraient la façade par dedans)
  releve    : tirs de rayon et balayages de capsule (portes, chemins de chaque point police à chaque sortie, vues du trottoir)
Chaque étape écrit son bilan dans Saved/Claude/TM3/commissariat/<etape>.json et le rend.
"""
import json
import math
import os
import sys

import unreal

DOSSIER = "/Game/VilleNeuve"
MAILLAGES = DOSSIER + "/Maillages"
MATIERES = DOSSIER + "/Materiaux"
RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()).rstrip("/")
SORTIE = RACINE + "/Saved/Claude/TM3/commissariat"
FBX = SORTIE + "/VN_Batiments_12.fbx"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
ACTEURS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
# 10/12 soir (STYLE.md : couleurs vives, police #1F4FB8 ; verdict du chef : pas de gris uni) : murs bleu police clair,
# sol bleu nuit, plafond blanc, comptoir bleu police
NOUVELLES = {"VN_Interieur_Beton": ("#A9BEE6", 0.85), "VN_Interieur_Sol": ("#34466E", 0.6),
             "VN_Interieur_Plafond": ("#EEF0F2", 0.9), "VN_Comptoir_Police": ("#1F4FB8", 0.5)}
# Repères (fiche 08 (t), mètres, x nord, y est) : bâtiment x -149,4 ... -129,4 ; y 331 ... 361 ; cloison de l'accueil x -142
# (porte y 333 ... 335) ; cloison du couloir de service x -133 (passage y 345 ... 347) ; comptoir x -145,4 ... -144,6, y 340 ... 352.
PORTES = {"AVANT": ((-149.4, 346.0), (-1, 0)), "SERVICE": ((-129.4, 338.0), (1, 0)), "COUR": ((-144.4, 361.0), (0, 1))}
# néons : (x, y) au plafond ; accueil (2), salle (4), couloir de service (2)
# 10/12 soir (verdict du chef sur hd_salle.png : premier plan noir) : salle en 5 rangées de 2 tous les 5,5 m, accueil en 3
NEONS = [(-146.0, 336.0), (-146.0, 346.0), (-146.0, 356.0),
         (-139.5, 334.0), (-135.5, 334.0), (-139.5, 339.5), (-135.5, 339.5), (-139.5, 345.0), (-135.5, 345.0),
         (-139.5, 350.5), (-135.5, 350.5), (-139.5, 356.0), (-135.5, 356.0),
         (-131.2, 336.0), (-131.2, 352.0)]
ETIQUETTE = "HP_Commissariat_Neon"
# 25/12 (rues naturelles) : les repères ci-dessus sont ceux du dessin ; monde() les pose là où est le commissariat aujourd'hui
sys.path.insert(0, RACINE + "/Tools/ville_neuve")
from commissariat_pose import monde, pose as _pose  # noqa: E402


def _bilan(nom, d):
    os.makedirs(SORTIE, exist_ok=True)
    with open(f"{SORTIE}/{nom}.json", "w", encoding="utf-8") as f:
        json.dump(d, f, ensure_ascii=False, indent=1)
    return d


def _lin(hexa):
    def un(c):
        c = int(c, 16) / 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    h = hexa.lstrip("#")
    return unreal.LinearColor(un(h[0:2]), un(h[2:4]), un(h[4:6]), 1.0)


def matieres():
    base = EAL.load_asset(f"{MATIERES}/M_VN_Base")
    if base is None:
        raise RuntimeError("M_VN_Base absente")
    faites = []
    for nom, (couleur, rug) in NOUVELLES.items():
        chemin = f"{MATIERES}/MI_{nom}"
        mi = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "MI_" + nom, MATIERES, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, base)
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur", _lin(couleur))
        MEL.set_material_instance_scalar_parameter_value(mi, "Rugosite", rug)
        MEL.set_material_instance_scalar_parameter_value(mi, "Metal", 0.0)
        MEL.set_material_instance_scalar_parameter_value(mi, "Lumiere", 0.0)
        EAL.save_loaded_asset(mi, False)
        faites.append(chemin)
    return _bilan("matieres", {"faites": faites})


def maillage():
    if not os.path.exists(FBX):
        raise RuntimeError("greffe absente : lancer blender/greffer_commissariat.py")
    nom = "SM_VN_Batiments_12"
    avant = EAL.load_asset(f"{MAILLAGES}/{nom}")
    n_avant = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_number_verts(avant, 0) if avant else -1
    t = unreal.AssetImportTask()
    t.filename = FBX
    t.destination_path = MAILLAGES
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = False
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    d = ui.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    d.set_editor_property("import_uniform_scale", 1.0)
    d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    d.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t.options = ui
    t.factory = unreal.FbxFactory()
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = EAL.load_asset(f"{MAILLAGES}/{nom}")
    manquantes = []
    for i, s in enumerate(sm.get_editor_property("static_materials")):
        case = str(s.get_editor_property("material_slot_name"))
        chemin = f"{MATIERES}/MI_{case.split('.')[0]}"
        if not EAL.does_asset_exist(chemin):
            manquantes.append(case)
            continue
        sm.set_material(i, EAL.load_asset(chemin))
    corps = sm.get_editor_property("body_setup")
    corps.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(sm, False)
    return _bilan("maillage", {"sommets_avant": n_avant, "sommets_apres": unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_number_verts(sm, 0),
                               "cases": len(sm.get_editor_property("static_materials")), "manquantes": manquantes,
                               "nanite": bool(sm.get_editor_property("nanite_settings").get_editor_property("enabled"))})


def _monde():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def _sol(x, y, haut=2.5, z_ref=None):
    """Tir de rayon vers le bas ; depuis z_ref + haut (dedans) ou depuis 60 m (dehors). Rend (z en m, acteur) ou (None, None)."""
    z0 = (z_ref + haut) * 100 if z_ref is not None else 6000
    r = unreal.SystemLibrary.line_trace_single(_monde(), unreal.Vector(x * 100, y * 100, z0), unreal.Vector(x * 100, y * 100, -3000),
                                               unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    if r is None:
        return None, None
    t = r.to_tuple()
    return t[4].z / 100.0, (t[9].get_name() if t[9] else None)


def lumieres(z_plafond):
    """z_plafond en m (lu par releve()) : 8 lumières rectangulaires tournées vers le bas, 15 cm sous le plafond, et sous chacune
    une lumière d'appoint douce sans ombre, à 1 m sous le plafond, qui éclaire le plafond et les murs (10/12, 17 h 40 : capture
    en jeu : sol 228/255 presque brûlé, plafond 141 terne ; ue-lighting : régler la scène, pas les réglages de Lumen)."""
    for a in ACTEURS.get_all_level_actors():
        if ETIQUETTE in [str(t) for t in a.tags]:
            ACTEURS.destroy_actor(a)
    poses = []
    for i, (x, y) in enumerate(monde(*n) for n in NEONS):
        a = ACTEURS.spawn_actor_from_class(unreal.RectLight, unreal.Vector(x * 100, y * 100, (z_plafond - 0.15) * 100),
                                           unreal.Rotator(roll=0, pitch=-90, yaw=_pose()[2]))
        a.set_actor_label(f"Commissariat_Neon_{i + 1}")
        a.tags = [ETIQUETTE]
        c = a.get_component_by_class(unreal.RectLightComponent)
        c.set_editor_property("source_width", 120.0)
        c.set_editor_property("source_height", 25.0)
        c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        c.set_editor_property("intensity", 2000.0)       # 1800 à 70° brûlait le sol, 1100 à 88° trop sombre (captures du 10/12)
        c.set_editor_property("use_temperature", True)
        c.set_editor_property("temperature", 6500.0)
        c.set_editor_property("attenuation_radius", 500.0)       # 7 m : halo sur le trottoir au pied du mur (capture du 10/12)
        c.set_editor_property("cast_shadows", True)
        c.set_editor_property("barn_door_angle", 88.0)   # plus ouvert : la lumière atteint les murs
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        poses.append(a.get_actor_label())
        f = ACTEURS.spawn_actor_from_class(unreal.PointLight, unreal.Vector(x * 100, y * 100, (z_plafond - 1.0) * 100))
        f.set_actor_label(f"Commissariat_Appoint_{i + 1}")
        f.tags = [ETIQUETTE]
        c = f.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        c.set_editor_property("intensity", 700.0)
        c.set_editor_property("use_temperature", True)
        c.set_editor_property("temperature", 6000.0)
        c.set_editor_property("attenuation_radius", 450.0)
        c.set_editor_property("source_radius", 30.0)
        c.set_editor_property("cast_shadows", False)
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        poses.append(f.get_actor_label())
    return _bilan("lumieres", {"poses": poses, "z_plafond": z_plafond})


def releve():
    """Mesures dans le commissariat (le monde de l'éditeur, collision du maillage réimporté)."""
    d = {}
    sx, sy = monde(-138.0, 342.0)
    z_sol, act = _sol(sx, sy, z_ref=5.0)       # depuis 7,5 m de haut : passe sous le plafond du rez-de-chaussée ?
    d["sol_salle"] = (z_sol, act)
    z_toit, act_t = _sol(sx, sy)
    d["toit"] = (z_toit, act_t)
    if z_sol is not None:
        # plafond : rayon vers le haut depuis 1 m au-dessus du sol
        r = unreal.SystemLibrary.line_trace_single(_monde(), unreal.Vector(sx * 100, sy * 100, (z_sol + 1) * 100),
                                                   unreal.Vector(sx * 100, sy * 100, (z_sol + 20) * 100),
                                                   unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
        d["plafond"] = r.to_tuple()[4].z / 100.0 if r else None
    portes = {}
    for nom, (p, n) in PORTES.items():
        (x, y), (nx, ny) = monde(*p), monde(*n, direction=True)
        # rayon horizontal à 1,2 m du sol, de 2 m dehors à 2 m dedans, dans l'axe de la porte : rien ne doit l'arrêter
        z = ((z_sol or 0) + 1.2) * 100
        a = unreal.Vector((x + nx * 2) * 100, (y + ny * 2) * 100, z)
        b = unreal.Vector((x - nx * 2) * 100, (y - ny * 2) * 100, z)
        r = unreal.SystemLibrary.line_trace_single(_monde(), a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                                   unreal.DrawDebugTrace.NONE, True)
        portes[nom] = "libre" if r is None else f"arrete a {r.to_tuple()[4]} par {r.to_tuple()[9].get_name()}"
    d["portes"] = portes
    # façades du kit (VN_Fac_Kit) ou autres acteurs posés dans l'emprise du bâtiment
    dans = []
    cx, cy, tour = _pose()
    ct, st = math.cos(math.radians(tour)), math.sin(math.radians(tour))
    for a in ACTEURS.get_all_level_actors():
        o, e = a.get_actor_bounds(False)
        if e.x > 6000 or e.y > 6000:
            continue
        dx, dy = o.x / 100 - cx, o.y / 100 - cy
        if abs(dx * ct + dy * st) <= 10.6 and abs(dy * ct - dx * st) <= 15.6:
            dans.append((a.get_actor_label(), a.get_class().get_name(), round(o.x / 100, 1), round(o.y / 100, 1), round(o.z / 100, 1)))
    d["acteurs_dans_emprise"] = dans
    nav = [a.get_actor_label() for a in ACTEURS.get_all_level_actors() if a.get_class().get_name() in ("NavMeshBoundsVolume", "RecastNavMesh")]
    d["navigation"] = nav
    return _bilan("releve", d)


def etape(nom, *args):
    return {"matieres": matieres, "maillage": maillage, "lumieres": lumieres, "releve": releve}[nom](*args)
