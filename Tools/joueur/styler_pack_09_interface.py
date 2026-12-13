# Session Joueur (TJ1), reglage n° 9 : premiere passe sur l'interface de jeu du pack (demande du createur, 14/11 : pas « type
# Delta Force, SWAT », mais « Fortnite, ROB RUN » : formes arrondies, couleurs franches, mini-carte ronde avec notre ville).
#   1. la carte de notre ville est dessinee depuis Data/VilleNeuve (dessiner_carte_ville.py) et importee ;
#   2. trois matieres d'interface a nous (dossier /Game/RPG_Engine/HotPoint/Interface, hors Git comme le pack, refaites ici) :
#      barre arrondie (vie, energie), mini-carte ronde a anneau blanc. Elles gardent les NOMS de parametres du pack
#      (Value_New, Value_Current, LocationX, LocationY, MapSize, Zoom, Map) : les graphes du pack les pilotent sans changement ;
#   3. les ecrans du pack sont retouches : barres, chiffres en gras a liseré, fond arrondi des munitions, mini-carte ;
#      la faim, la soif, le niveau et l'experience du pack sont replies (ils ne font pas partie de notre jeu) ;
#   4. la table des cartes du pack recoit la ligne de notre ville.
# Sans danger si rejoue : tout est refait a l'identique.
import io
import json
import os
import sys

import unreal

from editor_toolset.toolsets.data_table import DataTableTools as DT

PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ICI = os.path.join(PROJET, "Tools", "joueur")
DOSSIER = "/Game/RPG_Engine/HotPoint/Interface"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
UMG = unreal.get_default_object(unreal.UMGToolSet)
NL = chr(10)
problemes = []


def log(m):
    unreal.log_warning("TJ1 STYLE : " + m)


def essayer(titre, f):
    try:
        f()
        log("fait : " + titre)
    except Exception as e:
        problemes.append(titre)
        log("ECHEC : %s : %s" % (titre, str(e)[:400]))


def couleur(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


# ------------------------------------------------------------------ 1. la carte de la ville
cadre = {}


def carte():
    sys.path.insert(0, ICI)
    import dessiner_carte_ville as D
    png = os.path.join(PROJET, "Saved", "Claude", "TJ1", "carte", "carte_ville.png")
    cadre.update(D.dessiner(png, 2048))
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", png)
    t.set_editor_property("destination_path", DOSSIER)
    t.set_editor_property("destination_name", "T_HP_Carte_VilleNeuve")
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    AT.import_asset_tasks([t])
    tex = EAL.load_asset(DOSSIER + "/T_HP_Carte_VilleNeuve")
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("never_stream", True)
    EAL.save_loaded_asset(tex, False)
    cadre["texture"] = tex
    log("carte : cadre du monde %s" % {k: v for k, v in cadre.items() if k != "texture"})


essayer("carte de la ville dessinee et importee", carte)


# ------------------------------------------------------------------ 2. les matieres
def matiere(nom):
    ch = DOSSIER + "/" + nom
    m = EAL.load_asset(ch) if EAL.does_asset_exist(ch) else AT.create_asset(nom, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    return m


def scalaire(m, nom, v, y):
    e = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, y)
    e.set_editor_property("parameter_name", nom)
    e.set_editor_property("default_value", v)
    return e


def code(m, texte, sortie, entrees, x=-400, y=0):
    """Un noeud de code : entrees = [(nom dans le code, noeud source, sortie du noeud source)]."""
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, x, y)
    c.set_editor_property("code", texte)
    c.set_editor_property("output_type", sortie)
    liste = []
    for nom, _, _ in entrees:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", nom)
        liste.append(i)
    c.set_editor_property("inputs", liste)
    for nom, source, broche in entrees:
        if not MEL.connect_material_expressions(source, broche, c, nom):
            raise RuntimeError("raccord refuse vers l'entree « %s »" % nom)
    return c


def sorties(m, c4):
    """Le noeud de code rend (rouge, vert, bleu, opacite) : couleur finale et opacite de la matiere d'interface."""
    rvb = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -100, -60)
    for k, v in (("r", True), ("g", True), ("b", True), ("a", False)):
        rvb.set_editor_property(k, v)
    a = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -100, 80)
    for k, v in (("r", False), ("g", False), ("b", False), ("a", True)):
        a.set_editor_property(k, v)
    MEL.connect_material_expressions(c4, "", rvb, "")
    MEL.connect_material_expressions(c4, "", a, "")
    MEL.connect_material_property(rvb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(a, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)


CODE_BARRE = NL.join([
    "float2 T = float2(Largeur, Hauteur);",
    "float2 p = (UV - 0.5) * T;",
    "float r = T.y * 0.5;",
    "float2 q = float2(max(abs(p.x) - (T.x * 0.5 - r), 0.0), abs(p.y));",
    "float d = length(q) - r;",
    "float forme = saturate(0.5 - d);",
    "float b = max(2.0, T.y * 0.15);",
    "float dedans = saturate(0.5 - (d + b));",
    "float v = saturate(lerp(ValeurNouvelle, ValeurCourante, UtiliserCourante));",
    "float plein = dedans * saturate((-T.x * 0.5 + b + v * (T.x - 2.0 * b)) - p.x + 0.5);",
    "float haut = p.y < -T.y * 0.08 ? 1.0 : 0.0;",
    "float3 c = Couleur * lerp(0.78, 1.0, haut) + 0.10 * haut;",
    "float3 sombre = float3(0.012, 0.016, 0.04);",
    "float3 rvb = lerp(sombre, lerp(sombre * 2.0, c, plein), dedans);",
    "float a = forme * lerp(0.92, lerp(0.62, 1.0, plein), dedans);",
    "return float4(rvb, a);"])

CODE_CARTE_UV = NL.join([
    "float2 c = (float2(LocX, LocY) - float2(OrigineX, OrigineY)) / max(Cote, 1.0);",
    "return (UV - 0.5) * Zoom + c;"])

CODE_CARTE_ROND = NL.join([
    "float d = length(UV - 0.5) * 2.0;",
    "float e = max(fwidth(d) * 1.5, 0.0001);",
    "float a = saturate((1.0 - d) / e);",
    "float anneau = saturate((d - 0.91) / e);",
    "float ombre = saturate((d - 0.70) / 0.21) * (1.0 - anneau);",
    "float3 rvb = Carte * (1.0 - 0.22 * ombre * ombre);",
    "rvb = lerp(rvb, float3(1.0, 1.0, 1.0), anneau);",
    "rvb = lerp(rvb, float3(0.012, 0.016, 0.04), saturate((d - 0.975) / e));",
    "return float4(rvb, a);"])


def instance(nom, parent, scalaires, couleurs):
    ch = DOSSIER + "/" + nom
    mi = EAL.load_asset(ch) if EAL.does_asset_exist(ch) else AT.create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    for k, v in scalaires.items():
        MEL.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in couleurs.items():
        MEL.set_material_instance_vector_parameter_value(mi, k, v)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi, False)
    return mi


faites = {}


def matiere_barre():
    m = matiere("M_HP_Barre")
    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, -200)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 500)
    col.set_editor_property("parameter_name", "Couleur")
    col.set_editor_property("default_value", couleur(0.05, 0.72, 0.07))
    c = code(m, CODE_BARRE, unreal.CustomMaterialOutputType.CMOT_FLOAT4, [
        ("UV", uv, ""), ("Largeur", scalaire(m, "Largeur", 300.0, -100), ""), ("Hauteur", scalaire(m, "Hauteur", 26.0, 0), ""),
        ("ValeurNouvelle", scalaire(m, "Value_New", 1.0, 100), ""), ("ValeurCourante", scalaire(m, "Value_Current", 1.0, 200), ""),
        ("UtiliserCourante", scalaire(m, "UtiliserCourante", 0.0, 300), ""), ("Couleur", col, "")])
    sorties(m, c)
    # vie : vert franc ; energie (souffle pour courir) : jaune, plus fine ; le pack ecrit Value_New pour la vie, Value_Current pour l'energie
    faites["vie"] = instance("MI_HP_BarreVie", m, {"Largeur": 300.0, "Hauteur": 26.0, "UtiliserCourante": 0.0}, {"Couleur": couleur(0.05, 0.72, 0.07)})
    faites["energie"] = instance("MI_HP_BarreEnergie", m, {"Largeur": 300.0, "Hauteur": 12.0, "UtiliserCourante": 1.0}, {"Couleur": couleur(1.0, 0.62, 0.04)})


def matiere_carte():
    m = matiere("M_HP_MiniCarte")
    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1300, -200)
    cx = cadre["origine_x_cm"] + cadre["cote_cm"] / 2
    cy = cadre["origine_y_cm"] + cadre["cote_cm"] / 2
    place = code(m, CODE_CARTE_UV, unreal.CustomMaterialOutputType.CMOT_FLOAT2, [
        ("UV", uv, ""), ("LocX", scalaire(m, "LocationX", cx, -100), ""), ("LocY", scalaire(m, "LocationY", cy, 0), ""),
        ("Cote", scalaire(m, "MapSize", cadre["cote_cm"], 100), ""), ("Zoom", scalaire(m, "Zoom", 0.12, 200), ""),
        ("OrigineX", scalaire(m, "OrigineX", cadre["origine_x_cm"], 300), ""), ("OrigineY", scalaire(m, "OrigineY", cadre["origine_y_cm"], 400), "")], x=-700)
    tex = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -450, 0)
    tex.set_editor_property("parameter_name", "Map")
    tex.set_editor_property("texture", cadre["texture"])
    if not MEL.connect_material_expressions(place, "", tex, "UVs"):
        raise RuntimeError("raccord refuse vers les coordonnees de la texture")
    rond = code(m, CODE_CARTE_ROND, unreal.CustomMaterialOutputType.CMOT_FLOAT4, [("UV", uv, ""), ("Carte", tex, "RGB")], x=-250)
    sorties(m, rond)
    faites["carte"] = m


essayer("matiere de la barre arrondie", matiere_barre)
essayer("matiere de la mini-carte ronde", matiere_carte)

# ------------------------------------------------------------------ 3. les ecrans du pack
CHEMINS = {str(a.asset_name): str(a.package_name) for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/RPG_Engine/UI", True)}
GRAS = EAL.load_asset("/Game/RPG_Engine/Font/Poppins/F_Poppins-Bold_Font")
REPLIE = unreal.SlateVisibility.COLLAPSED
ouverts = {}


def ecran(nom):
    if nom not in ouverts:
        ouverts[nom] = EAL.load_asset(CHEMINS[nom])
    return ouverts[nom]


def element(nom_ecran, nom):
    ecran(nom_ecran)
    e = unreal.find_object(None, "%s.%s:WidgetTree.%s" % (CHEMINS[nom_ecran], nom_ecran, nom))
    if e is None:
        raise RuntimeError("element « %s » introuvable dans %s" % (nom, nom_ecran))
    return e


def enregistrer(nom_ecran):
    ok = UMG.call_method("CompileWidgetBlueprint", (ecran(nom_ecran),))
    EAL.save_loaded_asset(ecran(nom_ecran), False)
    if not ok:
        raise RuntimeError("compilation refusee : " + nom_ecran)


def image(e, ressource=None, blanc=True):
    b = e.get_editor_property("brush")
    if ressource is not None:
        b.set_editor_property("resource_object", ressource)
        b.set_editor_property("tint_color", teinte(1, 1, 1, 1))
    e.set_editor_property("brush", b)
    if blanc:
        e.set_editor_property("color_and_opacity", couleur(1, 1, 1, 1))


def teinte(r, g, b, a):
    s = unreal.SlateColor()
    s.set_editor_property("specified_color", couleur(r, g, b, a))
    return s


def police(f, taille=None):
    """Chiffres en gras, blancs, a liseré sombre : lisibles sur toute la ville, facon dessin anime."""
    f.set_editor_property("font_object", GRAS)
    if taille:
        f.set_editor_property("size", taille)
    o = f.get_editor_property("outline_settings")
    o.set_editor_property("outline_size", 2)
    o.set_editor_property("outline_color", couleur(0.012, 0.016, 0.04, 1.0))
    f.set_editor_property("outline_settings", o)
    return f


def barres():
    for nom_ecran, cle, haut in (("WB_Stat_Health", "vie", 26.0), ("WB_Stat_Energy", "energie", 12.0)):
        image(element(nom_ecran, "Line"), faites[cle])
        element(nom_ecran, "Line_Glow").set_editor_property("visibility", REPLIE)
        element(nom_ecran, "SizeBox_23").set_width_override(300.0)
        element(nom_ecran, "SizeBox_23").set_height_override(haut)
        element(nom_ecran, "SizeBox_87").set_height_override(haut)
        enregistrer(nom_ecran)


def bloc_vie():
    # le niveau et l'experience du pack ne sont pas notre progression : replies ; le chiffre de vie en gras blanc
    for nom in ("WB_Stat_Level", "Spacer_164", "WB_Stat_Level_Points", "Spacer_95"):
        element("WB_Stats_Container", nom).set_editor_property("visibility", REPLIE)
    t = element("WB_Stats_Container", "Health")
    t.set_editor_property("font", police(t.get_editor_property("font"), 22))
    t.set_editor_property("color_and_opacity", teinte(1, 1, 1, 1))
    enregistrer("WB_Stats_Container")


def fond_arrondi(nom_ecran, racine):
    """Un fond sombre a bouts ronds derriere un bloc de chiffres (il se replie avec le bloc)."""
    if unreal.find_object(None, "%s.%s:WidgetTree.HP_Fond" % (CHEMINS[nom_ecran], nom_ecran)):
        return
    r = element(nom_ecran, racine)
    UMG.call_method("WrapWidgets", (ecran(nom_ecran), [r], unreal.Overlay.static_class()))
    boite = r.get_parent()
    info = UMG.call_method("AddWidget", (ecran(nom_ecran), unreal.Image.static_class(), "HP_Fond", boite, 0))
    fond = info.get_editor_property("widget")
    b = unreal.SlateBrush()
    b.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
    b.set_editor_property("tint_color", teinte(0.012, 0.016, 0.04, 0.72))
    o = unreal.SlateBrushOutlineSettings()
    o.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.HALF_HEIGHT_RADIUS)
    o.set_editor_property("width", 0.0)
    b.set_editor_property("outline_settings", o)
    fond.set_editor_property("brush", b)
    fond.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    s = fond.get_editor_property("slot")
    s.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    s.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    r.get_editor_property("slot").set_padding(unreal.Margin(18.0, 6.0, 18.0, 6.0))


def munitions():
    for nom_ecran, compteurs in (("WB_Stat_Firearms", (("AmmoinClip", 30), ("TotalAmmo", 18))), ("WB_Stat_Grenades", (("Grenades", 18),))):
        for nom, taille in compteurs:
            c = element(nom_ecran, nom)
            f = c.get_editor_property("Font Info")
            log("police du compteur %s avant : taille %s" % (nom, f.get_editor_property("size")))
            c.set_editor_property("Font Info", police(f, taille))
        fond_arrondi(nom_ecran, "HorizontalBox_26")
        enregistrer(nom_ecran)


def mini_carte():
    image(element("WB_Minimap", "Map"), faites["carte"])
    enregistrer("WB_Minimap")


def ecran_de_jeu():
    # la faim et la soif du pack ne font pas partie de notre jeu (40 minutes de braquage) : repliees
    element("WB_Gameplay_Container", "HorizontalBox_95").set_editor_property("visibility", REPLIE)
    mc = element("WB_Gameplay_Container", "WB_Minimap")
    mc.set_editor_property("MapLength", cadre["cote_cm"] / 2)
    mc.set_editor_property("Zoom", 0.12)        # 240 m de ville dans le rond : on voit les rues voisines, pas tout le quartier
    s = mc.get_editor_property("slot")
    s.set_size(unreal.Vector2D(220.0, 220.0))
    s.set_position(unreal.Vector2D(-28.0, 72.0))     # sous l'heure du jeu, que notre ciel affiche en haut a droite de l'ecran
    enregistrer("WB_Gameplay_Container")


essayer("barres de vie et d'energie", barres)
essayer("bloc de vie (niveau et experience replies, chiffre en gras)", bloc_vie)
essayer("munitions (chiffres en gras, fond arrondi)", munitions)
essayer("mini-carte (matiere ronde)", mini_carte)
essayer("ecran de jeu (faim et soif repliees, mini-carte reglee sur notre ville)", ecran_de_jeu)


# ------------------------------------------------------------------ 4. la table des cartes du pack
def table():
    dt = EAL.load_asset("/Game/RPG_Engine/World/Blueprints/Data/Tables/Maps/DT_MapsContainer")
    if "L_VilleNeuve" not in DT.list_rows(dt):
        DT.add_rows(dt, ["L_VilleNeuve"])
    modele = json.loads(DT.get_rows(dt, ["L_FeaturesOverview_WP"]))["L_FeaturesOverview_WP"]
    log("table des cartes, ligne modele : %s" % json.dumps(modele)[:900])
    tex = cadre["texture"].get_path_name()
    ligne = {}
    for k, v in modele.items():
        b = k.lower()
        if b.startswith("mapsoftreference"):
            ligne[k] = {"WorldAsset": "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"}
        elif b.startswith("name"):
            ligne[k] = "POINT CHAUD"
        elif b.startswith("description"):
            ligne[k] = "La ville. Tout peut être volé."
        elif b.startswith("minimap") or b.startswith("image") or b == "map" or (b.startswith("map") and not b.startswith("mapzones") and not b.startswith("mapsoft")):
            ligne[k] = tex
    DT.set_rows(dt, json.dumps({"L_VilleNeuve": ligne}))
    EAL.save_loaded_asset(dt, False)
    log("table des cartes, notre ligne : %s" % DT.get_rows(dt, ["L_VilleNeuve"])[:900])


essayer("ligne de notre ville dans la table des cartes du pack", table)
log("FINI " + ("vert" if not problemes else "ROUGE : " + " ; ".join(problemes)))
