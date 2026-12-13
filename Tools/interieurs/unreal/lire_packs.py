"""TM3i, tour d'Unreal (07/11) : dans l'éditeur AVEC écran. Lancé par `python -I Tools/interieurs/unreal/lancer.py lire_packs`.

1. Tailles réelles des objets des packs choisis (`Data/Interieurs/Mobilier_Interieurs.csv` et quelques pièces de la banque) :
   boîte englobante (pivot compris), triangles du niveau 0, Nanite, nombre de matières -> `Data/Interieurs/Tailles_Objets.csv` ;
   comparaison avec la place de chaque objet -> `Saved/Claude/TM3i/unreal/tailles_places.txt` (10 cm de jeu au plus, C19).
2. La carte modèle de la banque (`/Game/ModularBank/Level/BankBuild`), ouverte en lecture seule : chaque objet posé (maillage,
   place, rotation, échelle, instances comprises) -> `Saved/Claude/TM3i/unreal/bankbuild_objets.csv` et `bankbuild_resume.json`.
3. Le bar-tabac témoin sur notre carte d'essai `/Game/Interieurs/L_Interieurs_Essai` (nouvelle, à nous) : import des FBX dans
   `/Game/Interieurs/Tabac`, coque au centre, objets des packs posés d'après `Mobilier_Interieurs.csv` (milieu du bas de la place),
   lumières d'après les repères `LUMIERE_n` ; photos dans `Saved/Claude/TM3i/unreal/photos/`.
Rien n'est enregistré dans les packs ni dans `L_VilleNeuve` (consigne de la coordinatrice, 07/11) : seuls nos fichiers.
Méthode des photos et de l'ouverture des cartes : celle de `Tools/ville_neuve/photos.py` (session carte), reprise par la session
banque. Fonctions vérifiées dans les en-têtes 5.8 : StaticMesh.get_bounding_box (Engine/Classes/Engine/StaticMesh.h l.2204),
StaticMesh.get_num_triangles (l.2152-2153), InstancedStaticMeshComponent.get_instance_transform (InstancedStaticMeshComponent.h).
"""
import ast
import csv
import json
import math
import os
import traceback

import unreal

RACINE = os.path.abspath(unreal.Paths.project_dir())
DATA = os.path.join(RACINE, "Data", "Interieurs")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3i", "unreal")
PHOTOS = os.path.join(SORTIE, "photos")
FBX = os.path.join(RACINE, "Saved", "Claude", "TM3i", "blender", "fbx")
EAL = unreal.EditorAssetLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
BANKBUILD = "/Game/ModularBank/Level/BankBuild"
CARTE_ESSAI = "/Game/Interieurs/L_Interieurs_Essai"
DOSSIER_TABAC = "/Game/Interieurs/Tabac"
DOSSIER_MATIERES = "/Game/Interieurs/Materiaux"
MEL = unreal.MaterialEditingLibrary
BLENDER = os.path.join(RACINE, "Tools", "interieurs", "blender", "interieur.py")
LIEU = "TABAC_ESSAI_1"
RESOLUTION = "1600x900"
EN_PLUS = ["/Game/ModularBank/Models/SM_Lobby_Wall1", "/Game/ModularBank/Models/SM_LobbyWall2",
           "/Game/ModularBank/Models/SM_Lobby_Railing", "/Game/ModularBank/Models/Props/SM_Vault_Box",
           "/Game/BankHeistBundlePack/Meshes/SM_VaultDoor", "/Game/BankHeistBundlePack/Meshes/SM_WallDoorVault",
           "/Game/StorePropsCollection/StaticMeshes/StoreShelvings2/SM_Shelving1",
           "/Game/StorePropsCollection/StaticMeshes/StoreShelvings2/SM_Counter_2",
           "/Game/StorePropsCollection/StaticMeshes/GarbagePackage/StaticMeshes/SM_SmallBox1",
           "/Game/Vendors_And_Customers/Props/Bar_Table/StaticMesh_Bar_Table",
           "/Game/Vendors_And_Customers/Props/Furniture/StaticMesh_Chair",
           "/Game/Vendors_And_Customers/Props/Furniture/StaticMesh_KitchenTable_Small",
           "/Game/StorePropsCollection/StaticMeshes/OfficeWoodenFurniture/SM_Stool1",
           # écartés du bar-tabac le 07/11 (trop grands) : gardés au relevé pour mémoire
           "/Game/StorePropsCollection/StaticMeshes/KitchenFurniture/SM_Table1",
           "/Game/StorePropsCollection/StaticMeshes/KitchenFurniture/SM_Chair1",
           "/Game/StorePropsCollection/StaticMeshes/OfficeFurniture/SM_OfficeTable",
           "/Game/StorePropsCollection/StaticMeshes/EengineeringCommunications1/SM_PendantLamp"]

etat = {"pas": "attendre", "attente": 10.0, "journal": [], "tailles": {}, "vues": [], "i": 0}


def note(*morceaux):
    texte = " ".join(str(m) for m in morceaux)
    etat["journal"].append(texte)
    unreal.log("TM3i: " + texte)


def lire_csv(nom):
    with open(os.path.join(DATA, nom), newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


# ---------------------------------------------------------------- 1. tailles
def taille_de(chemin):
    if chemin in etat["tailles"]:
        return etat["tailles"][chemin]
    sm = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else None
    if sm is None:
        etat["tailles"][chemin] = None
        return None
    b = sm.get_bounding_box()
    try:
        nanite = int(bool(sm.get_editor_property("nanite_settings").get_editor_property("enabled")))
    except Exception:  # noqa: BLE001
        nanite = -1
    t = {"min": [b.min.x, b.min.y, b.min.z], "max": [b.max.x, b.max.y, b.max.z], "triangles": sm.get_num_triangles(0),
         "nanite": nanite, "matieres": len(sm.get_editor_property("static_materials"))}
    etat["tailles"][chemin] = t
    return t


def tailles():
    mobilier = [l for l in lire_csv("Mobilier_Interieurs.csv") if l["lieu"] == LIEU]
    chemins = sorted({l["maillage"] for l in mobilier} | set(EN_PLUS))
    lignes = []
    for c in chemins:
        t = taille_de(c)
        if t is None:
            note("ABSENT", c)
            continue
        mn, mx = t["min"], t["max"]
        lignes.append([c] + [f"{mx[k] - mn[k]:.1f}" for k in range(3)] + [f"{v:.1f}" for v in mn + mx] +
                      [t["triangles"], t["nanite"], t["matieres"], 0])
    with open(os.path.join(DATA, "Tailles_Objets.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["maillage", "taille_x_cm", "taille_y_cm", "taille_z_cm", "min_x_cm", "min_y_cm", "min_z_cm", "max_x_cm",
                    "max_y_cm", "max_z_cm", "triangles_lod0", "nanite", "matieres", "marque_verifiee"])
        w.writerows(lignes)
    # comparaison avec les places (meilleur des deux quarts de tour, la face avant du pack n'étant pas connue d'avance)
    rap = ["objet ; maillage ; place (cm) ; objet tourné au mieux (cm) ; écart le plus grand (cm) ; verdict (C19 : 10 cm)"]
    for l in mobilier:
        t = taille_de(l["maillage"])
        if t is None or float(l["place_dx_m"]) == 0:
            rap.append(f"{l['objet']} ; {l['maillage']} ; repère seul (pas de place) ; " +
                       ("absent" if t is None else f"{t['max'][0] - t['min'][0]:.0f} x {t['max'][1] - t['min'][1]:.0f} x "
                                                   f"{t['max'][2] - t['min'][2]:.0f}"))
            continue
        sx, sy, sz = (t["max"][k] - t["min"][k] for k in range(3))
        place = [float(l["place_dx_m"]) * 100, float(l["place_dy_m"]) * 100, float(l["place_dz_m"]) * 100]
        meilleurs = []
        for quart in (0, 90):
            ex, ey = (sx, sy) if quart == 0 else (sy, sx)
            a = math.radians(float(l["lacet_deg"]))
            # étendue dans les axes du lieu
            lx = abs(math.cos(a)) * ex + abs(math.sin(a)) * ey
            ly = abs(math.sin(a)) * ex + abs(math.cos(a)) * ey
            ecart = max(abs(lx - place[0]), abs(ly - place[1]), abs(sz - place[2]))
            meilleurs.append((ecart, quart, lx, ly))
        ecart, quart, lx, ly = min(meilleurs)
        rap.append(f"{l['objet']} ; {l['maillage'].rsplit('/', 1)[1]} ; {place[0]:.0f} x {place[1]:.0f} x {place[2]:.0f} ; "
                   f"{lx:.0f} x {ly:.0f} x {sz:.0f} (quart {quart}) ; {ecart:.0f} ; " + ("OK" if ecart <= 10 else "À REVOIR"))
    os.makedirs(SORTIE, exist_ok=True)
    with open(os.path.join(SORTIE, "tailles_places.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(rap) + "\n")
    note(f"tailles : {len(lignes)} maillages, {len(mobilier)} objets comparés")


# ---------------------------------------------------------------- 2. la banque
def releve_banque():
    objets = []
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        for comp in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = comp.get_editor_property("static_mesh")
            if sm is None:
                continue
            chemin = sm.get_path_name().split(".")[0]
            if isinstance(comp, unreal.InstancedStaticMeshComponent):
                trs = [comp.get_instance_transform(i, True) for i in range(comp.get_instance_count())]
            else:
                trs = [comp.get_world_transform()]
            for tr in trs:
                p, r, s = tr.translation, tr.rotation.rotator(), tr.scale3d
                objets.append([a.get_name(), comp.get_name(), chemin, round(p.x, 1), round(p.y, 1), round(p.z, 1),
                               round(r.pitch, 2), round(r.yaw, 2), round(r.roll, 2), round(s.x, 3), round(s.y, 3), round(s.z, 3)])
    with open(os.path.join(SORTIE, "bankbuild_objets.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["acteur", "composant", "maillage", "x_cm", "y_cm", "z_cm", "tangage", "lacet", "roulis", "echelle_x",
                    "echelle_y", "echelle_z"])
        w.writerows(objets)
    du_pack = [o for o in objets if o[2].startswith(("/Game/ModularBank", "/Game/BankHeistBundlePack"))]
    tri, distincts = 0, {}
    for o in du_pack:
        t = taille_de(o[2])
        tri += t["triangles"] if t else 0
        distincts[o[2]] = distincts.get(o[2], 0) + 1
    xs = [o[3] for o in du_pack]
    ys = [o[4] for o in du_pack]
    zs = [o[5] for o in du_pack]
    resume = {"objets": len(objets), "objets_du_pack": len(du_pack), "maillages_distincts": len(distincts),
              "triangles_lod0_total": tri, "pivots_x_cm": [min(xs), max(xs)] if xs else None,
              "pivots_y_cm": [min(ys), max(ys)] if ys else None, "pivots_z_cm": [min(zs), max(zs)] if zs else None,
              "repere": {n: [o[3:9] for o in du_pack if o[2].rsplit("/", 1)[1] == n]
                         for n in ("SM_Lobby_Wall1", "SM_LobbyWall2", "SM_Ext_FrontPiece1", "SM_Ext_FrontPiece2",
                                   "SM_Ext_FrontPiece3", "SM_Safe_Frame", "SM_Safe_Doors", "SM_Wall_Lobby_Doors")}}
    with open(os.path.join(SORTIE, "bankbuild_resume.json"), "w", encoding="utf-8") as f:
        json.dump(resume, f, ensure_ascii=False, indent=1)
    note(f"banque : {len(objets)} objets ({len(du_pack)} du pack, {len(distincts)} maillages, {tri} triangles au niveau 0)")


# ---------------------------------------------------------------- 3. les matières du style A (08/11)
def palette_style_a():
    """STYLE_A et les matières lumineuses, lus dans le programme Blender (une seule source des couleurs), sans l'importer."""
    arbre = ast.parse(open(BLENDER, encoding="utf-8").read())
    for n in arbre.body:
        if isinstance(n, ast.Assign) and any(getattr(c, "id", "") == "STYLE_A" for c in n.targets):
            return ast.literal_eval(n.value)
    raise RuntimeError("STYLE_A introuvable dans interieur.py")


def lineaire(hexa):
    def un(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(un(int(hexa[1:3], 16)), un(int(hexa[3:5], 16)), un(int(hexa[5:7], 16)), 1.0)


def parametre(m, classe, nom, x, y):
    e = MEL.create_material_expression(m, classe, x, y)
    e.set_editor_property("parameter_name", nom)
    return e


def matiere_mere():
    """M_TM3i_Base : Couleur x (blanc ou couleur des sommets, selon SommetsColores) ; Rugosite, Metal ; Lumiere (émissif)."""
    nom = "M_TM3i_Base"
    chemin = f"{DOSSIER_MATIERES}/{nom}"
    if EAL.does_asset_exist(chemin):
        return EAL.load_asset(chemin)
    m = OUTILS.create_asset(nom, DOSSIER_MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    couleur = parametre(m, unreal.MaterialExpressionVectorParameter, "Couleur", -900, -100)
    couleur.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    sommets = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -900, 150)
    choix = parametre(m, unreal.MaterialExpressionScalarParameter, "SommetsColores", -900, 300)
    melange = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -600, 150)
    melange.set_editor_property("const_a", 1.0)
    MEL.connect_material_expressions(sommets, "", melange, "B")
    MEL.connect_material_expressions(choix, "", melange, "Alpha")
    base = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 0)
    MEL.connect_material_expressions(couleur, "", base, "A")
    MEL.connect_material_expressions(melange, "", base, "B")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = parametre(m, unreal.MaterialExpressionScalarParameter, "Rugosite", -900, 500)
    rug.set_editor_property("default_value", 0.8)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    met = parametre(m, unreal.MaterialExpressionScalarParameter, "Metal", -900, 650)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    lum = parametre(m, unreal.MaterialExpressionScalarParameter, "Lumiere", -900, 800)
    em = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 750)
    MEL.connect_material_expressions(base, "", em, "A")
    MEL.connect_material_expressions(lum, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("used_with_nanite", True)
    MEL.recompile_material(m)
    return m


def matieres_style_a():
    """Une instance MI_<nom> par matière du style A ; retourne {nom de la matière Blender : instance}."""
    mere = matiere_mere()
    lumineuses = {"TM3i_Lumiere": 12.0, "TM3i_Ecran": 1.5}          # comme _matieres() du programme Blender
    sommets = {"TM3i_Tomettes", "TM3i_Objets"}
    out = {}
    for nom, (hexa, rugosite, metal) in palette_style_a().items():
        chemin = f"{DOSSIER_MATIERES}/MI_{nom}"
        mi = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset(
            f"MI_{nom}", DOSSIER_MATIERES, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", mere)
        MEL.set_material_instance_vector_parameter_value(mi, "Couleur", lineaire(hexa))
        MEL.set_material_instance_scalar_parameter_value(mi, "Rugosite", float(rugosite))
        MEL.set_material_instance_scalar_parameter_value(mi, "Metal", float(metal))
        MEL.set_material_instance_scalar_parameter_value(mi, "SommetsColores", 1.0 if nom in sommets else 0.0)
        MEL.set_material_instance_scalar_parameter_value(mi, "Lumiere", lumineuses.get(nom, 0.0))
        MEL.update_material_instance(mi)
        out[nom] = mi
    note(f"matières du style A : {len(out)} instances de M_TM3i_Base dans {DOSSIER_MATIERES}")
    return out


def habiller(sm, matieres):
    """Chaque emplacement de matière du maillage importé porte le nom de sa matière Blender : on y met l'instance du style A."""
    emplacements = sm.get_editor_property("static_materials")
    faits, manquants = 0, []
    for e in emplacements:
        nom = str(e.get_editor_property("material_slot_name"))
        cle = next((k for k in matieres if nom == k or nom.startswith(k + ".") or nom.startswith(k + "_0")), None)
        if cle is None:
            manquants.append(nom)
            continue
        e.set_editor_property("material_interface", matieres[cle])
        faits += 1
    sm.set_editor_property("static_materials", emplacements)
    EAL.save_loaded_asset(sm)
    note(f"{sm.get_name()} : {faits} emplacements habillés au style A" + (f", sans matière : {manquants}" if manquants else ""))


# ---------------------------------------------------------------- 4. le témoin
def importer_fbx(nom):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(FBX, nom + ".fbx")
    t.destination_path = DOSSIER_TABAC
    t.destination_name = nom
    t.replace_existing = True
    t.automated = True
    t.save = True
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)         # matières du style A posées ensuite (habiller)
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
    OUTILS.import_asset_tasks([t])
    sm = EAL.load_asset(f"{DOSSIER_TABAC}/{nom}")
    if sm is None:
        raise RuntimeError(f"maillage non importé : {nom}")
    note("importé", f"{DOSSIER_TABAC}/{nom}", sm.get_num_triangles(0), "triangles")
    return sm


def poser(classe, x, y, z, lacet=0.0, tangage=0.0):
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        classe, unreal.Vector(x, y, z), unreal.Rotator(roll=0.0, pitch=tangage, yaw=lacet))


def poser_maillage(sm, x, y, z, lacet=0.0, echelle=(1.0, 1.0, 1.0), etiquette=""):
    a = poser(unreal.StaticMeshActor, x, y, z, lacet)
    a.static_mesh_component.set_static_mesh(sm)
    a.set_actor_scale3d(unreal.Vector(*echelle))
    if etiquette:
        a.set_actor_label(etiquette)
    return a


def construire_temoin():
    matieres = matieres_style_a()
    coque = importer_fbx("SM_Int_Tabac")
    habiller(coque, matieres)
    for n in ("SM_Int_Battant_Vitre_070", "SM_Int_Battant_Plein_110"):
        try:
            habiller(importer_fbx(n), matieres)
        except Exception as e:  # noqa: BLE001
            note("battant non importé", n, e)
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if EAL.does_asset_exist(CARTE_ESSAI):
        les.load_level(CARTE_ESSAI)
        for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
            unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(a)
    else:
        les.new_level(CARTE_ESSAI)
    # rue et lumière du jour
    plan = EAL.load_asset("/Engine/BasicShapes/Plane")
    poser_maillage(plan, 0, 0, -2, 0, (80.0, 80.0, 1.0), "Rue")
    soleil = poser(unreal.DirectionalLight, 0, 0, 1000, 35.0, -38.0)
    soleil.set_actor_label("Soleil")
    try:
        soleil.light_component.set_editor_property("atmosphere_sun_light", True)
    except Exception:  # noqa: BLE001
        pass
    poser(unreal.SkyAtmosphere, 0, 0, 0).set_actor_label("Ciel")
    ciel = poser(unreal.SkyLight, 0, 0, 500)
    ciel.set_actor_label("Lumiere_du_ciel")
    try:
        ciel.light_component.set_editor_property("real_time_capture", True)
    except Exception:  # noqa: BLE001
        pass
    poser(unreal.ExponentialHeightFog, 0, 0, 0).set_actor_label("Brume")
    poser(unreal.PlayerStart, 1200, -360, 100, 180.0).set_actor_label("Depart")
    # coque (repère commun = repère d'Unreal, mètres -> cm : commun.maillage et exporter_fbx de la carte)
    poser_maillage(coque, 0, 0, 0, 0, (1, 1, 1), "Interieur_Tabac_Coque")
    # objets des packs : milieu du bas de la place, face avant au lacet (+ quart de tour si l'objet tourné va mieux)
    places = {}
    for l in open(os.path.join(SORTIE, "tailles_places.txt"), encoding="utf-8").read().splitlines()[1:]:
        champs = [c.strip() for c in l.split(";")]
        if len(champs) >= 4 and "(quart" in champs[3]:
            places[champs[0]] = int(champs[3].split("(quart")[1].strip(" )"))
    n = 0
    for l in lire_csv("Mobilier_Interieurs.csv"):
        if l["lieu"] != LIEU:
            continue
        sm = EAL.load_asset(l["maillage"]) if EAL.does_asset_exist(l["maillage"]) else None
        if sm is None:
            note("absent", l["maillage"])
            continue
        t = taille_de(l["maillage"])
        lacet = float(l["lacet_deg"]) + places.get(l["objet"], 0)
        cx, cy = (t["min"][0] + t["max"][0]) / 2, (t["min"][1] + t["max"][1]) / 2
        a = math.radians(lacet)
        rx, ry = cx * math.cos(a) - cy * math.sin(a), cx * math.sin(a) + cy * math.cos(a)
        x, y = float(l["x_m"]) * 100 - rx, float(l["y_m"]) * 100 - ry
        z = float(l["z_m"]) * 100 - t["min"][2]
        poser_maillage(sm, x, y, z, lacet, (1, 1, 1), f"Pack_{l['objet']}")
        n += 1
    # lumières : repères LUMIERE_n (rectangulaires, sans ombre, vers le bas, C11)
    k = 0
    for r in lire_csv("Reperes_Interieurs.csv"):
        if r["lieu"] != LIEU or not r["nom"].startswith("LUMIERE_"):
            continue
        lum = poser(unreal.RectLight, float(r["x_m"]) * 100, float(r["y_m"]) * 100, float(r["z_m"]) * 100, 0.0, -90.0)
        lum.set_actor_label(r["nom"])
        c = lum.get_component_by_class(unreal.RectLightComponent)
        try:
            c.set_editor_property("cast_shadows", False)
            c.set_editor_property("intensity", 12.0)
            c.set_editor_property("light_color", unreal.Color(r=255, g=214, b=170, a=255))
            c.set_editor_property("attenuation_radius", 700.0)
            c.set_editor_property("source_width", 100.0)
            c.set_editor_property("source_height", 50.0)
        except Exception as e:  # noqa: BLE001
            note("lumière", r["nom"], e)
        k += 1
    les.save_current_level()
    EAL.save_directory("/Game/Interieurs", True, True)        # seulement notre dossier (matières créées par l'import comprises)
    note(f"témoin : coque, {n} objets de pack, {k} lumières ; carte {CARTE_ESSAI} enregistrée")
    # vues (cm) : dehors face à la vitrine, dedans depuis l'entrée, derrière le comptoir, gros plans des objets à marque possible
    reps = {r["nom"]: r for r in lire_csv("Reperes_Interieurs.csv") if r["lieu"] == LIEU}
    mob = {l["objet"]: l for l in lire_csv("Mobilier_Interieurs.csv") if l["lieu"] == LIEU}

    def p(nom, src):
        d = src[nom]
        return (float(d["x_m"]) * 100, float(d["y_m"]) * 100, float(d["z_m"]) * 100)
    e = p("PORTE_ENTREE", reps)
    etat["vues"] = [("tabac_01_rue", (e[0] + 900, e[1] + 250, 170), (0, 0, 130)),
                    ("tabac_02_entree", (e[0] - 120, e[1], 165), p("COMPTOIR", reps)),
                    ("tabac_03_derriere_comptoir", (-310, 100, 165), (350, -250, 120)),
                    ("tabac_04_salle_tables", (200, -450, 165), (360, 300, 80)),
                    ("tabac_05_caisse", None, p("CAISSE", mob)), ("tabac_06_percolateur", None, p("PERCOLATEUR", mob)),
                    ("tabac_07_arme_gerant", None, p("ARME_GERANT", mob)), ("tabac_08_camera", None, p("CAMERA", mob))]


def vise(depuis, vers):
    dx, dy, dz = vers[0] - depuis[0], vers[1] - depuis[1], vers[2] - depuis[2]
    return math.degrees(math.atan2(dz, math.hypot(dx, dy))), math.degrees(math.atan2(dy, dx))


def poser_camera(vue):
    nom, depuis, vers = vue
    if depuis is None:                     # gros plan : 1,1 m devant l'objet, côté salle, un peu au-dessus
        depuis = (vers[0] + 110, vers[1] + 40, vers[2] + 70)
        if nom.endswith("camera"):
            depuis = (vers[0] + 160, vers[1] - 160, vers[2] - 120)
        vers = (vers[0], vers[1], vers[2] + 15)
    tangage, lacet = vise(depuis, vers)
    unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
        unreal.Vector(*depuis), unreal.Rotator(roll=0, pitch=tangage, yaw=lacet))


# ---------------------------------------------------------------- déroulé (un pas par image, méthode de photos.py)
def finir():
    unreal.unregister_slate_post_tick_callback(etat["rappel"])
    with open(os.path.join(SORTIE, "lire_packs.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(etat["journal"]) + "\n")
    unreal.SystemLibrary.quit_editor()


def tic(dt):
    etat["attente"] -= dt
    if etat["attente"] > 0:
        return
    try:
        pas = etat["pas"]
        if pas == "attendre":
            os.makedirs(PHOTOS, exist_ok=True)
            tailles()
            etat["pas"], etat["attente"] = "en_chargement", 1e9
            unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(BANKBUILD)
            etat["pas"], etat["attente"] = "banque", 5.0
        elif pas == "banque":
            releve_banque()
            etat["pas"], etat["attente"] = "en_chargement", 1e9
            construire_temoin()
            unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_set_game_view(True)
            etat["pas"], etat["attente"] = "poser", 25.0
        elif pas == "poser":
            if etat["i"] >= len(etat["vues"]):
                finir()
                return
            poser_camera(etat["vues"][etat["i"]])
            etat["pas"], etat["attente"] = "photo", 5.0
        elif pas == "photo":
            chemin = os.path.join(PHOTOS, etat["vues"][etat["i"]][0] + ".png").replace("\\", "/")
            if os.path.exists(chemin):
                os.remove(chemin)
            unreal.SystemLibrary.execute_console_command(None, f'HighResShot {RESOLUTION} filename="{chemin}"')
            etat["fichier"], etat["taille"], etat["delai"] = chemin, -1, 60.0
            etat["pas"], etat["attente"] = "ecrite", 0.5
        elif pas == "ecrite":
            etat["delai"] -= 0.5 + dt
            taille = os.path.getsize(etat["fichier"]) if os.path.exists(etat["fichier"]) else -1
            if (taille > 0 and taille == etat["taille"]) or etat["delai"] < 0:
                note("photo", etat["fichier"], taille)
                etat["i"] += 1
                etat["pas"], etat["attente"] = "poser", 1.5
            else:
                etat["taille"], etat["attente"] = taille, 0.5
    except Exception:  # noqa: BLE001
        note("ERREUR", traceback.format_exc())
        unreal.log_error("TM3i: " + traceback.format_exc())
        finir()


etat["rappel"] = unreal.register_slate_post_tick_callback(tic)
