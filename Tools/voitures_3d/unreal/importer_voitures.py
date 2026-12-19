# -*- coding: utf-8 -*-
"""Unreal sans écran (fiche TC1 E1, S2 du 11/11) : importe les voitures propres de Saved/Claude/TC1/propres/<Nom>/<Nom>_UE.glb dans
/Game/Vehicules/Modeles3D/<Nom>/, pose la peinture du jeu sur les matières de caisse, la lumière de police sur les optiques, coupe Nanite
sur les vitres, et construit l'ensemble visuel du plugin DVKPresentation (UDVKCarVisualSet, DA_<Nom>) : morceaux, pivots, roues, ouvrants,
gyrophares, halos. Lancé par : python -I Tools/voitures_3d/lancer_unreal_tc1.py importer_voitures  [TC1_VOITURES=Nom1,Nom2]

Méthode (vérifiée dans les en-têtes 5.8) :
  - import glTF par Interchange (AssetImportTask) : un maillage par morceau, matières et textures du fichier ; Nanite par défaut
    (InterchangeGenericMeshPipeline.h:134 bBuildNanite, l.21 DoNotCombine) ; repère glTF → Unreal (x, z, y)
    (GLTFCore/Private/GLTF/ConversionUtilities.h:16) : les sommets d'un morceau sont dans le repère de son pivot (Blender l'a ramené à 0) ;
  - peinture : M_PeintureVoiture lit la couleur, le métal, la rugosité et le vernis dans les données de primitive
    (MaterialExpressionVectorParameter.h:21-24 bUseCustomPrimitiveData / PrimitiveDataIndex ; posées par
    UPrimitiveComponent::SetCustomPrimitiveDataVector4, PrimitiveComponent.h:1203) : une matière pour toutes les voitures ;
  - optiques de police : M_FeuPolice, lumière bleue (#3A7BFF, STYLE.md §4) allumée par la donnée 8, côtés gauche et droit en alternance
    (position locale), cadence par la donnée 9.
"""
import json
import os

import unreal

# lancé par une amorce (exec) : __file__ est celui de l'amorce, le projet se lit dans Unreal
RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
PROPRES_BASE = os.path.join(RACINE, "Saved", "Claude", "TC1", "propres")
# TC1_PROPRES=legers : les voitures allégées (Tools/voitures_3d/lot_alleger.py, fiche TC1 E22) au lieu des voitures propres d'origine ;
# TC1_PROPRES=fideles : la chaîne fidèle (Tools/voitures_3d/blender/fidele.py, fiche TC1 du 02/12 : forme d'origine en Nanite, sans texture)
SORTE = os.environ.get("TC1_PROPRES", "propres")
LEGER = SORTE in ("legers", "fideles")
PROPRES = os.path.join(RACINE, "Saved", "Claude", "TC1", SORTE if LEGER else "propres")
DETAIL = None      # M_VoitureDetail (couleurs de sommets), posée sur les emplacements « Detail » des voitures allégées
FEU_ROUGE = None   # M_FeuPolice en rouge : la moitié gauche de la barre de police
DOSSIER = "/Game/Vehicules/Modeles3D"
MATIERES = "/Game/Vehicules/Materiaux"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
JOURNAL = []


def note(*a):
    t = " ".join(str(x) for x in a)
    JOURNAL.append(t)
    unreal.log("TC1 " + t)


def charger_ou_creer(nom, dossier, classe, fabrique):
    chemin = f"{dossier}/{nom}"
    if EAL.does_asset_exist(chemin):
        return EAL.load_asset(chemin)
    return OUTILS.create_asset(nom, dossier, classe, fabrique)


def expr(m, classe, x, y):
    return MEL.create_material_expression(m, classe, x, y)


def autoriser(m):
    """T10 (19/12) : sans ces autorisations, Unreal 5.9 dessine la matière en gris en jeu (circulation et voitures garées = instances)."""
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE):
        if not MEL.has_material_usage(m, u):
            MEL.set_material_usage(m, u)


def vitres_du_projet(dossier):
    """T10 : les matières venues du glTF (vitres) ont pour mère celle du moteur, qui n'a pas ces autorisations : copie du projet."""
    chemin = f"{MATIERES}/M_GLTF_HotPoint"
    for a in EAL.list_assets(dossier, recursive=True, include_folder=False):
        if str(EAL.find_asset_data(a).asset_class_path.asset_name) != "MaterialInstanceConstant":
            continue
        mi = EAL.load_asset(a)
        mere = mi.get_editor_property("parent")
        if mere and str(mere.get_path_name()).startswith("/InterchangeAssets/"):
            copie = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else EAL.duplicate_asset(mi.get_base_material().get_path_name(), chemin)
            autoriser(copie)
            EAL.save_loaded_asset(copie)
            MEL.set_material_instance_parent(mi, copie)
            MEL.update_material_instance(mi)
            EAL.save_loaded_asset(mi)


def param_cpd(m, classe, nom, index, x, y, defaut):
    e = expr(m, classe, x, y)
    e.set_editor_property("parameter_name", nom)
    e.set_editor_property("use_custom_primitive_data", True)
    e.set_editor_property("primitive_data_index", index)
    e.set_editor_property("default_value", defaut)
    return e


def matiere_peinture():
    """M_PeintureVoiture : vernis (ClearCoat) ; couleur [0..2], métal [3], rugosité [4], rugosité du vernis [5], paillettes [6]."""
    m = charger_ou_creer("M_PeintureVoiture", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    couleur = param_cpd(m, unreal.MaterialExpressionVectorParameter, "Couleur", 0, -900, -200, unreal.LinearColor(0.55, 0.02, 0.02, 1))
    metal = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Metal", 3, -900, 50, 0.4)
    rug = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Rugosite", 4, -900, 150, 0.35)
    vernis = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Vernis", 5, -900, 250, 0.03)
    pail = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Paillettes", 6, -900, 350, 0.0)
    # paillettes : un grain fin (bruit à haute fréquence en position monde) qui fait varier la rugosité et un peu la teinte au soleil
    bruit = expr(m, unreal.MaterialExpressionNoise, -900, 480)
    bruit.set_editor_property("scale", 400.0)
    bruit.set_editor_property("quality", 1)
    grain = expr(m, unreal.MaterialExpressionMultiply, -600, 420)
    MEL.connect_material_expressions(bruit, "", grain, "A")
    MEL.connect_material_expressions(pail, "", grain, "B")
    rug2 = expr(m, unreal.MaterialExpressionSubtract, -400, 150)
    MEL.connect_material_expressions(rug, "", rug2, "A")
    fois = expr(m, unreal.MaterialExpressionMultiply, -500, 300)
    MEL.connect_material_expressions(grain, "", fois, "A")
    fois.set_editor_property("const_b", 0.15)
    MEL.connect_material_expressions(fois, "", rug2, "B")
    # le vernis (ClearCoat, ClearCoatRoughness) n'a pas d'entrée visible de Python (MP_CustomData0/1 « Hidden », SceneTypes.h:165) :
    # la matière passe par « Make Material Attributes », qui les a
    m.set_editor_property("use_material_attributes", True)
    attr = expr(m, unreal.MaterialExpressionMakeMaterialAttributes, -200, 0)
    un = expr(m, unreal.MaterialExpressionConstant, -400, 400)
    un.set_editor_property("r", 1.0)
    MEL.connect_material_expressions(couleur, "", attr, "BaseColor")
    MEL.connect_material_expressions(metal, "", attr, "Metallic")
    MEL.connect_material_expressions(rug2, "", attr, "Roughness")
    MEL.connect_material_expressions(un, "", attr, "ClearCoat")
    MEL.connect_material_expressions(vernis, "", attr, "ClearCoatRoughness")
    MEL.connect_material_property(attr, "", unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
    autoriser(m)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def matiere_detail():
    """M_VoitureDetail (voitures allégées, TC1 E22) : tout ce qui n'est ni peinture, ni vitre, ni feu ; la couleur est cuite dans les
    sommets (nœud « Vertex Color »), aucune texture ; rugosité moyenne."""
    m = charger_ou_creer("M_VoitureDetail", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    sommets = expr(m, unreal.MaterialExpressionVertexColor, -600, 0)
    rug = expr(m, unreal.MaterialExpressionConstant, -600, 250)
    rug.set_editor_property("r", 0.5)
    MEL.connect_material_property(sommets, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    autoriser(m)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def instance_feu_rouge(feu_police):
    """MI_FeuPolice_Rouge : la même optique que M_FeuPolice, en rouge (la barre : gauche rouge, droite bleue)."""
    chemin = f"{MATIERES}/MI_FeuPolice_Rouge"
    mi = EAL.load_asset(chemin) if EAL.does_asset_exist(chemin) else OUTILS.create_asset("MI_FeuPolice_Rouge", MATIERES, unreal.MaterialInstanceConstant,
                                                                                         unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", feu_police)
    MEL.set_material_instance_vector_parameter_value(mi, "CouleurFeu", unreal.LinearColor(1.0, 0.03, 0.03, 1.0))
    EAL.save_loaded_asset(mi)
    return mi


def matiere_feu_police():
    """M_FeuPolice : optique bleue ; allumée = donnée 8 ; cadence (Hz) = donnée 9 ; gauche et droite en alternance."""
    m = charger_ou_creer("M_FeuPolice", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    couleur = expr(m, unreal.MaterialExpressionVectorParameter, -1200, -300)
    couleur.set_editor_property("parameter_name", "CouleurFeu")
    couleur.set_editor_property("default_value", unreal.LinearColor(0.0423, 0.1981, 1.0, 1))   # #3A7BFF en linéaire
    allume = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Allume", 8, -1200, -100, 0.0)
    cadence = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Cadence", 9, -1200, 0, 2.5)
    temps = expr(m, unreal.MaterialExpressionTime, -1200, 100)
    local = expr(m, unreal.MaterialExpressionLocalPosition, -1200, 200)
    y = expr(m, unreal.MaterialExpressionComponentMask, -1000, 200)
    y.set_editor_property("r", False)
    y.set_editor_property("g", True)
    y.set_editor_property("b", False)
    y.set_editor_property("a", False)
    MEL.connect_material_expressions(local, "", y, "")
    cote = expr(m, unreal.MaterialExpressionMultiply, -850, 200)
    MEL.connect_material_expressions(y, "", cote, "A")
    cote.set_editor_property("const_b", 1000.0)
    cote01 = expr(m, unreal.MaterialExpressionSaturate, -700, 200)
    MEL.connect_material_expressions(cote, "", cote01, "")
    demi = expr(m, unreal.MaterialExpressionMultiply, -550, 200)
    MEL.connect_material_expressions(cote01, "", demi, "A")
    demi.set_editor_property("const_b", 0.5)
    tc = expr(m, unreal.MaterialExpressionMultiply, -1000, 50)
    MEL.connect_material_expressions(temps, "", tc, "A")
    MEL.connect_material_expressions(cadence, "", tc, "B")
    somme = expr(m, unreal.MaterialExpressionAdd, -450, 100)
    MEL.connect_material_expressions(tc, "", somme, "A")
    MEL.connect_material_expressions(demi, "", somme, "B")
    frac = expr(m, unreal.MaterialExpressionFrac, -350, 100)
    MEL.connect_material_expressions(somme, "", frac, "")
    rond = expr(m, unreal.MaterialExpressionRound, -250, 100)
    MEL.connect_material_expressions(frac, "", rond, "")
    eclat = expr(m, unreal.MaterialExpressionMultiply, -150, 0)
    MEL.connect_material_expressions(rond, "", eclat, "A")
    MEL.connect_material_expressions(allume, "", eclat, "B")
    intens = expr(m, unreal.MaterialExpressionMultiply, -50, -100)
    MEL.connect_material_expressions(couleur, "", intens, "A")
    MEL.connect_material_expressions(eclat, "", intens, "B")
    fort = expr(m, unreal.MaterialExpressionMultiply, 50, -100)
    MEL.connect_material_expressions(intens, "", fort, "A")
    fort.set_editor_property("const_b", 60.0)
    base = expr(m, unreal.MaterialExpressionMultiply, -50, -300)
    MEL.connect_material_expressions(couleur, "", base, "A")
    base.set_editor_property("const_b", 0.25)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(fort, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rug = expr(m, unreal.MaterialExpressionConstant, -50, 150)
    rug.set_editor_property("r", 0.1)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    autoriser(m)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def importer_glb(nom, fichier=None, dest=None):
    dest = dest or f"{DOSSIER}/{nom}"
    t = unreal.AssetImportTask()
    t.filename = os.path.join(PROPRES, nom, fichier or f"{nom}_UE.glb")
    t.destination_path = dest
    t.replace_existing = True
    t.automated = True
    t.save = True
    t.set_editor_property("async_", False)
    OUTILS.import_asset_tasks([t])
    vitres_du_projet(dest)
    maillages = {}
    for a in EAL.list_assets(dest, recursive=True, include_folder=False):
        d = EAL.find_asset_data(a)
        if str(d.asset_class_path.asset_name) == "StaticMesh":
            maillages[str(d.asset_name)] = a
    return maillages


PACK_MATS = {}


def norme(n):
    # « MI_MM00588-Body.001 » (copie de matière faite par Blender) vaut « MI_MM00588-Body » ; Unreal écrit « MI_MM00588_Body_001 » pour la copie
    import re
    n = re.sub(r"[._]0\d\d$", "", n)
    return "".join(c if c.isalnum() else "_" for c in n)


def pack_materiaux():
    """Les matières du pack Vehicles_Vol1 : nom normalisé (« MI_MM00617_Body ») → chemin."""
    if not PACK_MATS:
        for a in EAL.list_assets("/Game/Vehicles_Vol1/Materials", recursive=True, include_folder=False):
            d = EAL.find_asset_data(a)
            if "Material" in str(d.asset_class_path.asset_name):
                PACK_MATS.setdefault(norme(str(d.asset_name)), str(d.package_name))
    return PACK_MATS


def morceau_du_maillage(nom_asset, morceaux):
    """Le morceau (CAISSE, PORTE_G…) d'un maillage importé (Interchange garde le nom du nœud, parfois préfixé SM_)."""
    n = nom_asset[3:] if nom_asset.startswith("SM_") else nom_asset
    if n in morceaux:
        return n
    for k in sorted(morceaux, key=len, reverse=True):
        if n.endswith(k) or n.upper() == k:
            return k
    return None


ROLES = {"PORTE_G": unreal.DVKVisualRole.DOOR_LEFT, "PORTE_D": unreal.DVKVisualRole.DOOR_RIGHT,
         "CAPOT": unreal.DVKVisualRole.HOOD, "COFFRE": unreal.DVKVisualRole.TRUNK}
COINS = {"AVG": 0, "AVD": 1, "ARG": 2, "ARD": 3}


def ue(p_m):
    """Repère Blender (m, +Y à gauche) → Unreal (cm, +Y à droite) : (x, -y, z) × 100."""
    return unreal.Vector(p_m[0] * 100.0, -p_m[1] * 100.0, p_m[2] * 100.0)


def lods_unreal(sm):
    """3 niveaux de détail faits par la réduction intégrée d'Unreal (100 %, 50 % dès 30 % de l'écran, 25 % dès 12 %) : un morceau hors
    Nanite (vitre, optique) de la chaîne fidèle ; jamais réduit dans Blender (règle 2 du chef, 30/11).
    StaticMeshEditorSubsystem.set_lods_with_notification, StaticMeshReductionOptions (StaticMeshEditor/Public/StaticMeshEditorSubsystemHelpers.h:37, StaticMeshEditorSubsystem.h:45)."""
    reglages = []
    for pc, ecran in ((1.0, 1.0), (0.5, 0.3), (0.25, 0.12)):
        r = unreal.StaticMeshReductionSettings()
        r.set_editor_property("percent_triangles", pc)
        r.set_editor_property("screen_size", ecran)
        reglages.append(r)
    o = unreal.StaticMeshReductionOptions()
    o.set_editor_property("auto_compute_lod_screen_size", False)
    o.set_editor_property("reduction_settings", reglages)
    n = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).set_lods_with_notification(sm, o, True)
    EAL.save_loaded_asset(sm)
    return n


def construire(nom, peinture, feu_police):
    fiche = json.load(open(os.path.join(PROPRES, nom, f"{nom}.json"), encoding="utf-8"))
    morceaux = fiche["morceaux"]
    if LEGER and os.environ.get("TC1_SANS_EFFACER") != "1" and EAL.does_directory_exist(f"{DOSSIER}/{nom}/{nom}_UE"):
        # les maillages et les textures d'origine (≈ 35 Mo par voiture) sont retirés avant l'import de la voiture allégée
        EAL.delete_directory(f"{DOSSIER}/{nom}/{nom}_UE")
    maillages = importer_glb(nom)
    # Unreal écrit « MI_body_001 » pour « body.001 » et « Car_Paint » pour « Car Paint » (Kestrane Remous, tour d'Unreal n° 29)
    caisse_ue = {c.replace(".", "_").replace(" ", "_") for c in fiche.get("matieres_caisse", [])}
    caisse_ue |= {f"MI_{c}" for c in caisse_ue}
    par_morceau = {}
    for nom_asset, chemin in maillages.items():
        k = morceau_du_maillage(nom_asset, morceaux)
        if not k:
            note(nom, "maillage sans morceau :", nom_asset)
            continue
        sm = EAL.load_asset(chemin)
        par_morceau[k] = sm
        # matières : peinture du jeu sur la caisse ; lumière de police sur les optiques. Unreal écrit « MI_body_001 » pour « MI_body.001 » ;
        # la liste rendue par get_editor_property est une copie : chaque emplacement se change par set_material (11/11)
        change = False
        for index, e in enumerate(sm.get_editor_property("static_materials")):
            mi = e.get_editor_property("material_interface")
            nm = str(e.get_editor_property("material_slot_name"))
            nom_mi = mi.get_name() if mi else ""
            if nom_mi in ("M_PeintureVoiture", "M_FeuPolice"):
                continue
            if fiche.get("pack"):
                # voitures du pack Vehicles_Vol1 (fiche TC1 E24) : les matières d'usine du pack (textures, vitres), repérées par leur nom
                chemin_pack = pack_materiaux().get(norme(nm)) or pack_materiaux().get(norme(nom_mi))
                if chemin_pack:
                    sm.set_material(index, EAL.load_asset(chemin_pack))
                    change = True
                    continue
            if nm in caisse_ue or nom_mi in caisse_ue:
                sm.set_material(index, peinture)
                change = True
            elif "Rampe_Optique_Rouge" in nm or "Rampe_Optique_Rouge" in nom_mi:
                sm.set_material(index, FEU_ROUGE if FEU_ROUGE else feu_police)
                change = True
            elif "Rampe_Optique" in nm or "Rampe_Optique" in nom_mi:
                sm.set_material(index, feu_police)
                change = True
            elif DETAIL and (nm in ("Detail", "MI_Detail") or nom_mi in ("Detail", "MI_Detail")):
                sm.set_material(index, DETAIL)
                change = True
        # vitres : pas de Nanite (verre translucide) ; le reste : Nanite (morceaux rigides) ; chaîne fidèle : aussi les optiques
        # (phares, feux, rampe : émissifs), liste « hors_nanite » de la fiche (règle 2 du chef, 30/11)
        ns = sm.get_editor_property("nanite_settings")
        hors = k.endswith("_VITRE") or k in fiche.get("hors_nanite", [])
        voulu = not hors
        if ns.get_editor_property("enabled") != voulu:
            ns.set_editor_property("enabled", voulu)
            sm.set_editor_property("nanite_settings", ns)
            change = True
        # chaîne fidèle (03/12) : le maillage de secours de Nanite (« Auto » : 3 021 triangles pour la caisse de la Verdict) est celui qu'on
        # voyait dans le jeu (tôle à facettes, passages de roue en segments) ; il garde désormais 100 % des triangles
        # (MeshNaniteSettings.FallbackTarget / FallbackPercentTriangles, Engine/Classes/Engine/EngineTypes.h)
        if voulu and fiche.get("fidele") and (ns.get_editor_property("fallback_target") != unreal.NaniteFallbackTarget.PERCENT_TRIANGLES
                                             or ns.get_editor_property("fallback_percent_triangles") != 1.0):
            ns.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            ns.set_editor_property("fallback_percent_triangles", 1.0)
            sm.set_editor_property("nanite_settings", ns)
            change = True
        # chaîne fidèle (03/12) : normales en haute précision (16 bits au lieu de 8) : sur une peinture vernie, les normales sur 8 bits
        # font des reflets en petits pavés (vus sur la Verdict, tole2/) ; FMeshBuildSettings.bUseHighPrecisionTangentBasis
        if fiche.get("fidele"):
            smes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
            reg = smes.get_lod_build_settings(sm, 0)
            if not reg.use_high_precision_tangent_basis:
                reg.use_high_precision_tangent_basis = True
                smes.set_lod_build_settings(sm, 0, reg)
                change = True
        if change:
            EAL.save_loaded_asset(sm)
        if hors and fiche.get("fidele"):
            lods_unreal(sm)
    # l'ensemble visuel du plugin
    da = charger_ou_creer(f"DA_{nom}", f"{DOSSIER}/{nom}", unreal.DVKCarVisualSet, unreal.DataAssetFactory())
    noeuds = []
    parents = fiche.get("parents", {})
    for k, v in sorted(morceaux.items()):
        n = unreal.DVKVisualNode()
        n.set_editor_property("name", k)
        par = parents.get(k)
        n.set_editor_property("parent", par if par else "None")
        n.set_editor_property("pivot_cm", ue(v["pivot_m"]))
        role, coin = unreal.DVKVisualRole.NONE, -1
        if k.startswith("ROUE_") and not k.endswith("_VITRE"):
            role, coin = unreal.DVKVisualRole.WHEEL, COINS.get(k[5:], -1)
        elif k.startswith("ETRIER_") and not k.endswith("_VITRE"):
            role, coin = unreal.DVKVisualRole.WHEEL_CARRIER, COINS.get(k[7:], -1)
        elif k in ROLES:
            role = ROLES[k]
        n.set_editor_property("role", role)
        n.set_editor_property("corner", coin)
        if k in par_morceau:
            n.set_editor_property("mesh", par_morceau[k])
        noeuds.append(n)
    pol = fiche.get("police") or {}
    gyros = []
    for i, p in enumerate(pol.get("gyrophares_cm", [])):
        n = unreal.DVKVisualNode()
        g = f"GYRO_{i}"
        gyros.append(g)
        n.set_editor_property("name", g)
        n.set_editor_property("parent", "None")
        n.set_editor_property("pivot_cm", unreal.Vector(*p))
        noeuds.append(n)
    da.set_editor_property("car_name", nom)
    da.set_editor_property("nodes", noeuds)
    roues = [v["pivot_m"][2] for k, v in morceaux.items() if k.startswith("ROUE_") and not k.endswith("_VITRE")]
    if roues:
        da.set_editor_property("wheel_radius_cm", float(sum(roues) / len(roues) * 100.0))
    if gyros:
        da.set_editor_property("emergency_lights", config_police(fiche, gyros))
    da.set_editor_property("source", f"{nom} : {len(noeuds)} nœuds, {len(par_morceau)} maillages, depuis {nom}.json (S2, 11/11)")
    EAL.save_loaded_asset(da)
    manquants = [k for k in morceaux if k not in par_morceau]
    note(nom, "maillages", len(par_morceau), "/", len(morceaux), "manquants", manquants[:6], "gyrophares", len(gyros))
    return not manquants


def config_police(fiche, gyros):
    """Gyrophares (deux spots dos à dos qui tournent, valeurs lues du pack, FONCTIONS_POLICE.md §3) en bleu, sans ombre (coût à 14
    joueurs) ; halos : avant et arrière, en alternance gauche / droite (double éclat, 0,12 s allumé, 0,13 s éteint)."""
    c = unreal.DVKEmergencyLightConfig()
    c.set_editor_property("beacon_nodes", gyros)
    s1 = unreal.DVKBeaconSpot()
    s1.set_editor_property("name", "Avant")
    s1.set_editor_property("location_cm", unreal.Vector(-4.113, 0.0, 0.456))
    s2 = unreal.DVKBeaconSpot()
    s2.set_editor_property("name", "Arriere")
    s2.set_editor_property("location_cm", unreal.Vector(3.678, 0.0, 0.456))
    s2.set_editor_property("yaw_deg", 180.0)
    c.set_editor_property("beacon_spots", [s1, s2])
    bleu = unreal.LinearColor(0.0423, 0.1981, 1.0, 1.0)
    c.set_editor_property("beacon_color", bleu)
    c.set_editor_property("beacon_intensity", 8000.0)
    c.set_editor_property("beacon_attenuation_radius_cm", 1800.0)
    c.set_editor_property("beacon_cast_shadows", False)
    m = fiche["morceaux"]

    def boite(k):
        b = m.get(k, {}).get("boite_m")
        return b
    av = boite("PARECHOC_AV") or boite("CAISSE")
    ar = boite("PARECHOC_AR") or boite("CAISSE")
    halos = []
    if av and ar:
        for nom_h, x, z, y, ph in (("Avant_G", av[1][0] - 0.06, 0.55, -0.32, 0.0), ("Avant_D", av[1][0] - 0.06, 0.55, 0.32, 0.125),
                                   ("Arriere_G", ar[0][0] + 0.06, 0.75, -0.40, 0.0), ("Arriere_D", ar[0][0] + 0.06, 0.75, 0.40, 0.125)):
            f = unreal.DVKEmergencyFlare()
            f.set_editor_property("name", nom_h)
            f.set_editor_property("location_cm", unreal.Vector(x * 100.0, y * 100.0, z * 100.0))
            f.set_editor_property("phase_offset_seconds", ph)
            halos.append(f)
    c.set_editor_property("flares", halos)
    c.set_editor_property("flare_on_seconds", 0.12)
    c.set_editor_property("flare_off_seconds", 0.13)
    c.set_editor_property("flare_color", bleu)
    c.set_editor_property("flare_light_intensity_cd", 60.0)
    c.set_editor_property("flare_light_radius_cm", 450.0)
    c.set_editor_property("lights_on_at_start", False)
    c.set_editor_property("siren_on_at_start", False)
    v = unreal.DVKEmergencyVariant()
    v.set_editor_property("name", "POINT_CHAUD")
    v.set_editor_property("is_police", True)
    v.set_editor_property("note", "Police de POINT CHAUD (livrée fictive), S2 du 11/11")
    c.set_editor_property("variants", [v])
    c.set_editor_property("default_variant", "POINT_CHAUD")
    return c


def param_simple(m, classe, nom, x, y, defaut):
    e = expr(m, classe, x, y)
    e.set_editor_property("parameter_name", nom)
    e.set_editor_property("default_value", defaut)
    return e


def matiere_circulation_caisse():
    """M_CirculationCaisse (contrat de la circulation de S3, TASKS/TM4-circulation.md §5) : teinte = données de primitive 0-2 (sa valeur
    par défaut, la couleur d'origine de la voiture, posée par voiture dans son instance), saleté = 3 (0 à 1 : plus sombre, plus mate)."""
    m = charger_ou_creer("M_CirculationCaisse", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    teinte = param_cpd(m, unreal.MaterialExpressionVectorParameter, "Teinte", 0, -900, -100, unreal.LinearColor(0.5, 0.5, 0.5, 1))
    salete = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Salete", 3, -900, 150, 0.0)
    fonce = expr(m, unreal.MaterialExpressionMultiply, -650, 150)
    MEL.connect_material_expressions(salete, "", fonce, "A")
    fonce.set_editor_property("const_b", -0.5)
    un = expr(m, unreal.MaterialExpressionAdd, -500, 150)
    MEL.connect_material_expressions(fonce, "", un, "A")
    un.set_editor_property("const_b", 1.0)
    base = expr(m, unreal.MaterialExpressionMultiply, -350, -50)
    MEL.connect_material_expressions(teinte, "", base, "A")
    MEL.connect_material_expressions(un, "", base, "B")
    rug = expr(m, unreal.MaterialExpressionLinearInterpolate, -350, 250)
    rug.set_editor_property("const_a", 0.3)
    rug.set_editor_property("const_b", 0.8)
    MEL.connect_material_expressions(salete, "", rug, "Alpha")
    metal = expr(m, unreal.MaterialExpressionConstant, -350, 400)
    metal.set_editor_property("r", 0.35)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
    autoriser(m)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def matiere_circulation_feux():
    """M_CirculationFeux (contrat de S3) : feux stop = 4, clignotant gauche = 5, droit = 6, phares = 7 (données de primitive) ; à l'avant
    (x > 0 dans le repère de la caisse) les phares, à l'arrière la veilleuse (35 % des phares) ou le stop ; clignotants orange à 1,5 Hz
    sur le côté de la matière (« Cote » : 1 gauche, 2 droit, 0 aucun) ; textures de la voiture d'origine (Couleur, Emission)."""
    m = charger_ou_creer("M_CirculationFeux", MATIERES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    tc = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, -1400, -400)
    tc.set_editor_property("parameter_name", "Couleur")
    te = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, -1400, -100)
    te.set_editor_property("parameter_name", "Emission")
    stop = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Stop", 4, -1400, 150, 0.0)
    cg = param_cpd(m, unreal.MaterialExpressionScalarParameter, "ClignotantG", 5, -1400, 250, 0.0)
    cd = param_cpd(m, unreal.MaterialExpressionScalarParameter, "ClignotantD", 6, -1400, 350, 0.0)
    ph = param_cpd(m, unreal.MaterialExpressionScalarParameter, "Phares", 7, -1400, 450, 0.0)
    cote = param_simple(m, unreal.MaterialExpressionScalarParameter, "Cote", -1400, 600, 0.0)
    # avant ou arrière
    local = expr(m, unreal.MaterialExpressionLocalPosition, -1200, 700)
    x = expr(m, unreal.MaterialExpressionComponentMask, -1050, 700)
    for c, v in (("r", True), ("g", False), ("b", False), ("a", False)):
        x.set_editor_property(c, v)
    MEL.connect_material_expressions(local, "", x, "")
    x1000 = expr(m, unreal.MaterialExpressionMultiply, -900, 700)
    MEL.connect_material_expressions(x, "", x1000, "A")
    x1000.set_editor_property("const_b", 1000.0)
    avant = expr(m, unreal.MaterialExpressionSaturate, -750, 700)
    MEL.connect_material_expressions(x1000, "", avant, "")
    veille = expr(m, unreal.MaterialExpressionMultiply, -1050, 450)
    MEL.connect_material_expressions(ph, "", veille, "A")
    veille.set_editor_property("const_b", 0.35)
    arriere = expr(m, unreal.MaterialExpressionMax, -900, 300)
    MEL.connect_material_expressions(veille, "", arriere, "A")
    MEL.connect_material_expressions(stop, "", arriere, "B")
    porte = expr(m, unreal.MaterialExpressionLinearInterpolate, -600, 400)
    MEL.connect_material_expressions(arriere, "", porte, "A")
    MEL.connect_material_expressions(ph, "", porte, "B")
    MEL.connect_material_expressions(avant, "", porte, "Alpha")
    # clignotants : (1 - |Cote - 1|) gauche, (1 - |Cote - 2|) droit, 1,5 Hz
    def pres(valeur, y):
        moins = expr(m, unreal.MaterialExpressionSubtract, -1200, y)
        MEL.connect_material_expressions(cote, "", moins, "A")
        moins.set_editor_property("const_b", valeur)
        absv = expr(m, unreal.MaterialExpressionAbs, -1100, y)
        MEL.connect_material_expressions(moins, "", absv, "")
        un_moins = expr(m, unreal.MaterialExpressionOneMinus, -1000, y)
        MEL.connect_material_expressions(absv, "", un_moins, "")
        sat = expr(m, unreal.MaterialExpressionSaturate, -900, y)
        MEL.connect_material_expressions(un_moins, "", sat, "")
        return sat
    g = pres(1.0, 850)
    d = pres(2.0, 950)
    gg = expr(m, unreal.MaterialExpressionMultiply, -750, 850)
    MEL.connect_material_expressions(g, "", gg, "A")
    MEL.connect_material_expressions(cg, "", gg, "B")
    dd = expr(m, unreal.MaterialExpressionMultiply, -750, 950)
    MEL.connect_material_expressions(d, "", dd, "A")
    MEL.connect_material_expressions(cd, "", dd, "B")
    cl = expr(m, unreal.MaterialExpressionAdd, -650, 900)
    MEL.connect_material_expressions(gg, "", cl, "A")
    MEL.connect_material_expressions(dd, "", cl, "B")
    temps = expr(m, unreal.MaterialExpressionTime, -900, 1050)
    t15 = expr(m, unreal.MaterialExpressionMultiply, -800, 1050)
    MEL.connect_material_expressions(temps, "", t15, "A")
    t15.set_editor_property("const_b", 1.5)
    fr = expr(m, unreal.MaterialExpressionFrac, -700, 1050)
    MEL.connect_material_expressions(t15, "", fr, "")
    rd = expr(m, unreal.MaterialExpressionRound, -600, 1050)
    MEL.connect_material_expressions(fr, "", rd, "")
    clig = expr(m, unreal.MaterialExpressionMultiply, -500, 950)
    MEL.connect_material_expressions(cl, "", clig, "A")
    MEL.connect_material_expressions(rd, "", clig, "B")
    # émission : texture × 10 × porte + orange × 20 × clignotant × luminance de la texture
    lum = expr(m, unreal.MaterialExpressionMultiply, -400, 0)
    MEL.connect_material_expressions(te, "RGB", lum, "A")
    MEL.connect_material_expressions(porte, "", lum, "B")
    fort = expr(m, unreal.MaterialExpressionMultiply, -250, 0)
    MEL.connect_material_expressions(lum, "", fort, "A")
    fort.set_editor_property("const_b", 10.0)
    orange = expr(m, unreal.MaterialExpressionConstant3Vector, -400, 200)
    orange.set_editor_property("constant", unreal.LinearColor(1.0, 0.42, 0.0, 1.0))
    masque = expr(m, unreal.MaterialExpressionComponentMask, -400, 300)
    for c, v in (("r", True), ("g", False), ("b", False), ("a", False)):
        masque.set_editor_property(c, v)
    MEL.connect_material_expressions(te, "RGB", masque, "")
    o1 = expr(m, unreal.MaterialExpressionMultiply, -250, 200)
    MEL.connect_material_expressions(orange, "", o1, "A")
    MEL.connect_material_expressions(masque, "", o1, "B")
    o2 = expr(m, unreal.MaterialExpressionMultiply, -150, 250)
    MEL.connect_material_expressions(o1, "", o2, "A")
    MEL.connect_material_expressions(clig, "", o2, "B")
    o3 = expr(m, unreal.MaterialExpressionMultiply, -50, 250)
    MEL.connect_material_expressions(o2, "", o3, "A")
    o3.set_editor_property("const_b", 20.0)
    somme = expr(m, unreal.MaterialExpressionAdd, 50, 100)
    MEL.connect_material_expressions(fort, "", somme, "A")
    MEL.connect_material_expressions(o3, "", somme, "B")
    MEL.connect_material_property(tc, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(somme, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rug = expr(m, unreal.MaterialExpressionConstant, 50, 300)
    rug.set_editor_property("r", 0.2)
    MEL.connect_material_property(rug, "", unreal.MaterialProperty.MP_ROUGHNESS)
    autoriser(m)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    return m


def instance(nom, dossier, parent):
    mi = charger_ou_creer(nom, dossier, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    return mi


def renommer_maillage(dest, nom_voulu):
    """Le seul maillage importé dans dest prend le nom voulu (SM_<Nom>_Caisse) ; rend le maillage."""
    for a in EAL.list_assets(dest, recursive=True, include_folder=False):
        d = EAL.find_asset_data(a)
        if str(d.asset_class_path.asset_name) == "StaticMesh" and str(d.asset_name) != nom_voulu:
            cible = f"{dest}/{nom_voulu}"
            if EAL.does_asset_exist(cible):
                EAL.delete_asset(cible)
            EAL.rename_asset(a, cible)
            return EAL.load_asset(cible)
    return EAL.load_asset(f"{dest}/{nom_voulu}")


def construire_legere(nom, mat_caisse, mat_feux, decor):
    """Voiture légère (circulation de S3, voitures garées) ou scooter de décor : SM_<Nom>_Caisse (d'un seul tenant) et SM_<Nom>_Roue,
    matières au contrat de la circulation, 4 niveaux de détail (pas de Nanite : la caisse garde ses vitres translucides)."""
    fiche = json.load(open(os.path.join(PROPRES, nom, f"{nom}.json"), encoding="utf-8"))
    # Unreal écrit « MI_body_001 » pour « body.001 » et « Car_Paint » pour « Car Paint » (Kestrane Remous, tour d'Unreal n° 29)
    caisse_ue = {c.replace(".", "_").replace(" ", "_") for c in fiche.get("matieres_caisse", [])}
    caisse_ue |= {f"MI_{c}" for c in caisse_ue}
    racine = f"{DOSSIER}/Legeres/{nom}"
    importer_glb(nom, f"{nom}_Caisse.glb", racine + "/Caisse")
    sm = renommer_maillage(racine + "/Caisse", f"SM_{nom}_Caisse")
    roue = None
    if os.path.exists(os.path.join(PROPRES, nom, f"{nom}_Roue.glb")):
        importer_glb(nom, f"{nom}_Roue.glb", racine + "/Roue")
        roue = renommer_maillage(racine + "/Roue", f"SM_{nom}_Roue")
    if not decor:
        for index, e in enumerate(sm.get_editor_property("static_materials")):
            mi = e.get_editor_property("material_interface")
            nm = str(e.get_editor_property("material_slot_name"))
            nom_mi = mi.get_name() if mi else ""
            if nm in caisse_ue or nom_mi in caisse_ue:
                neuf = instance(f"MI_{nom}_Caisse", racine, mat_caisse)
                try:
                    couleur = MEL.get_material_instance_vector_parameter_value(mi, "BaseColorFactor")
                    MEL.set_material_instance_vector_parameter_value(neuf, "Teinte", couleur)
                except Exception:   # sans couleur d'origine lisible : le gris par défaut
                    pass
                EAL.save_loaded_asset(neuf)
                sm.set_material(index, neuf)
            elif DETAIL and fiche.get("fidele") and (nm in ("Detail", "MI_Detail") or nom_mi in ("Detail", "MI_Detail")):
                sm.set_material(index, DETAIL)   # chaîne fidèle (Saccade, 06/12) : détails en couleurs de sommets, comme les rares
            elif "light" in nom_mi.lower():   # fidèle : Light_*_L / _R et leur image de couleur (leger_fidele.py)
                cote = 1.0 if nom_mi.endswith("_L") else (2.0 if nom_mi.endswith("_R") else 0.0)
                neuf = instance(f"MI_{nom}_Feux_{index}", racine, mat_feux)
                for src, dst in (("BaseColorTexture", "Couleur"), ("EmissiveTexture", "Emission")):
                    try:
                        tex = MEL.get_material_instance_texture_parameter_value(mi, src)
                        if tex:
                            MEL.set_material_instance_texture_parameter_value(neuf, dst, tex)
                    except Exception:
                        pass
                MEL.set_material_instance_scalar_parameter_value(neuf, "Cote", cote)
                EAL.save_loaded_asset(neuf)
                sm.set_material(index, neuf)
    if roue and DETAIL and fiche.get("fidele"):   # roue de la chaîne fidèle : Detail en couleurs de sommets (sinon blanche, photo du 06/12)
        for index, e in enumerate(roue.get_editor_property("static_materials")):
            mi = e.get_editor_property("material_interface")
            if str(e.get_editor_property("material_slot_name")) in ("Detail", "MI_Detail") or (mi and mi.get_name() in ("Detail", "MI_Detail")):
                roue.set_material(index, DETAIL)
    for m in [x for x in (sm, roue) if x]:
        ns = m.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", False)
        m.set_editor_property("nanite_settings", ns)
        options = unreal.StaticMeshReductionOptions()
        options.set_editor_property("auto_compute_lod_screen_size", False)
        reglages = []
        for pct, ecran in ((1.0, 1.0), (0.5, 0.3), (0.25, 0.15), (0.1, 0.07)):
            r = unreal.StaticMeshReductionSettings()
            r.set_editor_property("percent_triangles", pct)
            r.set_editor_property("screen_size", ecran)
            reglages.append(r)
        options.set_editor_property("reduction_settings", reglages)
        unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).set_lods(m, options)
        EAL.save_loaded_asset(m)
    note(nom, "légère :", sm.get_name() if sm else None, roue.get_name() if roue else "sans roue")
    return sm is not None


def main():
    if os.environ.get("TC1_GROUPE") == "autres":
        return main_autres()
    global DETAIL, FEU_ROUGE
    lot = json.load(open(os.path.join(PROPRES_BASE, "lot.json"), encoding="utf-8"))
    voulues = [x for x in os.environ.get("TC1_VOITURES", "").split(",") if x]
    EAL.make_directory(MATIERES)
    peinture = matiere_peinture()
    feu = matiere_feu_police()
    if LEGER:
        DETAIL = matiere_detail()
        FEU_ROUGE = instance_feu_rouge(feu)
    note("matières : M_PeintureVoiture, M_FeuPolice" + (", M_VoitureDetail, MI_FeuPolice_Rouge (voitures allégées)" if LEGER else ""))
    bons = 0
    for v in lot:
        if voulues and v["nom"] not in voulues:
            continue
        if not os.path.exists(os.path.join(PROPRES, v["nom"], f"{v['nom']}_UE.glb")):
            note(v["nom"], "ERREUR glb propre absent")
            continue
        try:
            bons += 1 if construire(v["nom"], peinture, feu) else 0
        except Exception as ex:   # une voiture qui rate n'arrête pas les autres (fiche TC1 E1 : jamais d'erreur bloquante)
            note(v["nom"], "ERREUR", repr(ex))
    note(f"FIN {bons} voitures complètes")
    with open(os.path.join(PROPRES, "importer_voitures.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(JOURNAL))


def main_autres():
    """Les voitures rares (comme les 20), les légères et le scooter (lot_autres.json)."""
    global DETAIL, FEU_ROUGE
    lot = json.load(open(os.path.join(PROPRES, "lot_autres.json"), encoding="utf-8"))
    voulues = [x for x in os.environ.get("TC1_VOITURES", "").split(",") if x]
    EAL.make_directory(MATIERES)
    peinture = matiere_peinture()
    feu = matiere_feu_police()
    caisse = matiere_circulation_caisse()
    feux = matiere_circulation_feux()
    if LEGER:   # voitures allégées : les emplacements « Detail » prennent M_VoitureDetail (couleurs de sommets), les optiques de police le rouge (13/11 : roues blanches des rares)
        DETAIL = matiere_detail()
        FEU_ROUGE = instance_feu_rouge(feu)
    note("matières : M_PeintureVoiture, M_FeuPolice, M_CirculationCaisse, M_CirculationFeux")
    bons = 0
    for v in lot:
        if voulues and v["nom"] not in voulues:
            continue
        try:
            if v["camp"] == "rare":
                bons += 1 if construire(v["nom"], peinture, feu) else 0
            else:
                bons += 1 if construire_legere(v["nom"], caisse, feux, v["camp"] == "decor") else 0
        except Exception as ex:
            note(v["nom"], "ERREUR", repr(ex))
    note(f"FIN {bons} voitures complètes")
    with open(os.path.join(PROPRES, "importer_voitures.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(JOURNAL))


if os.environ.get("TC1_SANS_MAIN") != "1":
    main()
