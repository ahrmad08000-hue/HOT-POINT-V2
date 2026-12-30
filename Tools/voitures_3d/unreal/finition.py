"""Finitions communes TC2. Réutilisées par l'import et par appliquer_finitions.py."""
import unreal as u

M, E, P = u.MaterialEditingLibrary, u.EditorAssetLibrary, u.MaterialProperty
DOSSIER = "/Game/Vehicules/Materiaux"
# Couleurs linéaires. En circulation une teinte fournie par le jeu garde la priorité.
PALETTE = {
    "Embrun_Boitier": (.012, .36, .34), "Embrun_Caravelle": (.12, .23, .42),
    "Embrun_Ricochet": (.78, .032, .016), "Embrun_Sillage": (.18, .045, .36),
    "Garrick_Prelat": (.13, .22, .25), "Kestrane_Escale": (.017, .11, .43),
    "Kestrane_Cabotage": (.105, .29, .145), "Kestrane_Remous": (.43, .017, .058),
    "Volute_Bille": (.98, .42, .017), "Volute_Galet": (.49, .56, .64),
    "Volute_Pastille": (.038, .45, .68), "Volute_Moka": (.83, .137, .055),
    "Volute_Saccade": (.86, .65, .28),
}

# Les lentilles conservent leurs bandes dessinées. Le vernis reflète la scène via Lumen.
REFLETS = """
float3 n = normalize(Normale.xyz);
float3 v = normalize(Vue.xyz);
float3 r = reflect(-v, n);
float bord = 1.0 - saturate(abs(dot(n,v)));
bord *= bord;
float h = r.z + 0.095*r.x - 0.055*r.y;
float aa = min(0.13, fwidth(h));
float ciel = smoothstep(-0.15-aa, 0.18+aa, h);
float ruban = smoothstep(0.12-aa,0.17+aa,h)*(1.0-smoothstep(0.18,0.51+aa,h));
float trait = 1.0 - smoothstep(0.008,0.026+aa,abs(h-0.09));
trait *= saturate(1.0-aa*7.0);
float3 azur = float3(0.48,0.76,1.0);
"""
LAQUE = """
float propre = 1.0 - saturate(Poussiere);
float3 ton = Peinture.rgb;
float lumi = max(max(ton.r,ton.g),ton.b);
float3 pigment = lerp(ton, ton*ton/max(lumi,0.001),0.11);
float3 base = pigment;
return saturate(base * (0.51+0.49*propre));
"""
VITRE = REFLETS + """
Lumiere = float3(0,0,0);
float voile = smoothstep(-0.22,0.85,r.z);
float3 verre = lerp(float3(0.012,0.021,0.035),float3(0.052,0.082,0.115),voile);
Opacite = saturate(0.53 + 0.30*bord);
float3 reflet = verre;
// En ville, le même maillage porte les glaces des feux et des fenêtres.
// Teinter exclusivement les lentilles aux extrémités, en laissant passer la lumière du jeu.
if (Demi.x > 145 && Demi.y > 68 && Demi.z > 48) {
    float x = Lieu.x/Demi.x;
    float y = abs(Lieu.y)/Demi.y;
    float z = Lieu.z/Demi.z;
    float avant = smoothstep(0.71,0.78,x)*smoothstep(0.26,0.35,y)*(1.0-smoothstep(1.32,1.42,z));
    float arriere = smoothstep(0.72,0.81,-x)*smoothstep(0.45,0.57,y)*(1.0-smoothstep(1.25,1.39,z));
    float ligne = z - 0.12*(y-0.60);
    float filtre = min(fwidth(ligne),0.065);
    float led = (1.0-smoothstep(0.012,0.026+filtre,abs(ligne-1.024)))*saturate(1.0-6.0*filtre);
    float lentille = length(float2((y-0.62)*0.82,ligne-0.94));
    float anneau = (1.0-smoothstep(0.009,0.021+filtre,abs(lentille-0.075)))*saturate(1.0-6.0*filtre);
    float3 phare = float3(0.037,0.070,0.108) + azur*(0.18*ciel+0.27*ruban+0.14*trait);
    phare += float3(0.78,0.93,1.0)*max(led,0.75*anneau);
    reflet = lerp(reflet,phare,avant);
    float etage = 1.0-smoothstep(0.012,0.030+filtre,abs(ligne-1.06));
    reflet = lerp(reflet,float3(0.44,0.006,0.011)+float3(0.54,0.072,0.021)*(etage+0.26*ruban),arriere);
    Opacite = lerp(Opacite,0.66,max(avant,arriere));
    // Le serveur a déjà cadencé les clignotants, gauche sur -Y en jeu.
    float cligno = (Lieu.y < 0.0 ? Gauche : Droite) * smoothstep(0.61,0.72,y);
    float3 blanc = float3(0.77,0.90,1.0)*Phares*(1.6+6.0*max(led,anneau));
    float3 rouge = float3(1.0,0.018,0.009)*max(0.86*Phares,4.0*Frein)*(0.58+0.42*etage);
    float3 orange = float3(8.0,2.1,0.028)*max(avant,arriere);
    Lumiere = FeuxIntegres*lerp(avant*blanc+arriere*rouge,orange,cligno);
}
return saturate(reflet);
"""
DETAIL = REFLETS + """
float3 c = Sommet.rgb;
float gris = dot(c,float3(0.30,0.59,0.11));
float chrome = smoothstep(0.10,0.55,gris);
float3 garniture = c * 0.96;
Metal = 0.68*chrome;
Matite = 0.55-0.31*chrome;
// Certains exports de rue ont aplati toutes les garnitures en blanc pur.
// Ne traiter que les coques entières, sans toucher aux livrées en plusieurs pièces.
if (Demi.x > 145 && Demi.y > 68 && Demi.z > 48 && min(c.x,min(c.y,c.z))>0.985) {
    float z = Lieu.z / (2.0*Demi.z);
    float toit = smoothstep(0.94,1.015,z);
    float3 graphite = float3(0.028,0.041,0.068) + azur*(0.012*ciel+0.018*bord);
    garniture = lerp(graphite,float3(0.87,0.87,0.79),toit);
    Metal = 0.19;
    Matite = 0.29;
}
// Roues des deux chaînes de fabrication : axe local Y, origine au moyeu.
float rayon = max(Demi.x,Demi.z);
if (rayon > 17 && rayon < 55 && abs(Demi.x-Demi.z)<2.8 && Demi.y < rayon*0.66) {
    float2 q = Lieu.xz / rayon;
    float d = length(q);
    float face = smoothstep(0.12,0.68,abs(Lieu.y)/max(1.0,Demi.y));
    float aaD = min(fwidth(d),0.07);
    float jante = 1.0-smoothstep(0.645-aaD,0.69+aaD,d);
    float cerclage = 1.0-smoothstep(0.013,0.032+aaD,abs(d-0.628));
    float moyeu = 1.0-smoothstep(0.085,0.125,d);
    float ligne = 1.0-smoothstep(0.004,0.012+aaD,abs(d-0.78));
    float3 gomme = float3(0.016,0.020,0.030) + 0.021*ligne + min(c,0.05)*0.20;
    float3 alu = lerp(float3(0.059,0.084,0.116),float3(0.46,0.51,0.56),face);
    alu *= 0.98;
    alu += (0.27*cerclage+0.15*moyeu)*face;
    garniture = lerp(gomme,alu,jante);
    Matite = lerp(0.72,0.235,jante);
    Metal = 0.82*jante;
}
return saturate(garniture);
"""


def noeud(m, classe, y, **props):
    e = M.create_material_expression(m, classe, -1000, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def relier(a, sortie, b, entree):
    if not M.connect_material_expressions(a, sortie, b, entree):
        raise RuntimeError(f"Liaison impossible {sortie} -> {entree}")


def brancher(c, sortie, prop):
    if not M.connect_material_property(c, sortie, prop):
        raise RuntimeError(f"Propriété non reliée {sortie} -> {prop}")


def finition(m, titre, code, sources, extras=()):
    sources = dict(sources, Normale=noeud(m, u.MaterialExpressionVertexNormalWS, -650),
                   Vue=noeud(m, u.MaterialExpressionCameraVectorWS, -450))
    c = M.create_material_expression(m, u.MaterialExpressionCustom, -400, 0)
    c.set_editor_property("description", titre)
    c.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    sorties = []
    for nom in extras:
        o = u.CustomOutput()
        o.set_editor_property("output_name", nom)
        o.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3 if nom == "Lumiere"
                              else u.CustomMaterialOutputType.CMOT_FLOAT1)
        sorties.append(o)
    c.set_editor_property("additional_outputs", sorties)
    entrees = []
    for nom in sources:
        e = u.CustomInput()
        e.set_editor_property("input_name", nom)
        entrees.append(e)
    c.set_editor_property("inputs", entrees)
    c.set_editor_property("code", code)
    for nom, source in sources.items():
        relier(source, "", c, nom)
    return c


def sauvegarder(m):
    M.layout_material_expressions(m)
    erreurs = M.recompile_material(m)
    if erreurs:
        raise RuntimeError(f'{m.get_path_name()} : {list(erreurs)}')
    if not E.save_loaded_asset(m, False):
        raise RuntimeError(m.get_path_name())
    return m


def poser_verre(mi, verre):
    # Le mode spécial glTF à transmittance colorée court-circuiterait notre opacité.
    mi.set_editor_property("base_property_overrides", u.MaterialInstanceBasePropertyOverrides())
    M.set_material_instance_parent(mi, verre)
    # Les deux modèles qui ont déjà leurs propres optiques conservent leurs matériaux.
    chemin = mi.get_path_name().split("/Legeres/")
    if len(chemin) == 2:
        modele = chemin[1].split("/")[0]
        if modele in PALETTE and modele not in ("Embrun_Sillage", "Volute_Saccade"):
            M.set_material_instance_scalar_parameter_value(mi, "FeuxIntegres", 1.0)
    M.update_material_instance(mi)


def vitrage():
    nom = "M_VitrageVoiture"
    chemin = f"{DOSSIER}/{nom}"
    m = E.load_asset(chemin) if E.does_asset_exist(chemin) else u.AssetToolsHelpers.get_asset_tools().create_asset(
        nom, DOSSIER, u.Material, u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    m.set_editor_property("screen_space_reflections", True)
    m.set_editor_property("output_translucent_velocity", True)
    if not M.has_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
        M.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    etat = {cle: noeud(m, u.MaterialExpressionScalarParameter, 850 + 150*i,
                       parameter_name=cle, use_custom_primitive_data=True, primitive_data_index=4+i, default_value=0.0)
            for i, cle in enumerate(("Frein", "Gauche", "Droite", "Phares"))}
    c = finition(m, "Verre solaire", VITRE, {
        **etat,
        "FeuxIntegres": noeud(m, u.MaterialExpressionScalarParameter, 680, parameter_name="FeuxIntegres", default_value=0.0),
        "Demi": noeud(m, u.MaterialExpressionBounds, 250),
        "Lieu": noeud(m, u.MaterialExpressionLocalPosition, 500)}, ("Opacite", "Lumiere"))
    brancher(c, "Lumiere", P.MP_EMISSIVE_COLOR)
    brancher(c, "", P.MP_BASE_COLOR)
    brancher(c, "Opacite", P.MP_OPACITY)
    brancher(noeud(m, u.MaterialExpressionConstant, 100, r=.14), "", P.MP_ROUGHNESS)
    return sauvegarder(m)


def grain(m, rug, sortie="", detail=False):
    # Repère local du véhicule en cm, y compris les instances en circulation. Les trois axes
    # participent à la projection. Une seule lecture, filtrée, sans bruit recalculé par image.
    tex = E.load_asset("/Game/HotPoint/Style/Grain/T_HP_Vernis")
    if not tex:
        raise RuntimeError("Lancer poser_grains.py avant les finitions")
    code = """
float2 uv = (Lieu.xy + Lieu.z * float2(0.71,0.83)) / 37.0;
float3 g = Texture2DSample(Carte, CarteSampler, uv).rgb;
float proche = 1.0 - smoothstep(0.025,0.16,length(fwidth(uv)));
float mat = smoothstep(0.26,0.68,Rug);
float2 pente = (2*g.rg-1) * proche * (0.034 + 0.19*mat*Gomme);
Rugosite = clamp(Rug + (g.b-0.5)*proche*(0.105 + 0.12*mat),0.045,1.0);
return normalize(float3(pente,1));
"""
    # Vernis tendu sur le parc jouable. La forte pente du grain commun donnait
    # un effet de peau d'orange sur les panneaux et sur les vitres du studio.
    if m.get_name() in ("M_LaqueParc", "M_GarnitureParc"):
        code = code.replace("0.034 + 0.19", "0.007 + 0.035").replace("0.105 + 0.12", "0.022 + 0.04")
    m.set_editor_property("tangent_space_normal", True)
    c = finition(m, "TG4 microrelief", code, dict(
        Lieu=noeud(m, u.MaterialExpressionLocalPosition, 1060),
        Carte=noeud(m, u.MaterialExpressionTextureObject, 1240, texture=tex,
                    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
        Rug=rug, Gomme=noeud(m, u.MaterialExpressionConstant, 1480, r=float(detail))), ("Rugosite",))
    if sortie:
        relier(rug, sortie, c, "Rug")
    return c


def poser_grain(m, rug, sortie="", detail=False):
    c = grain(m, rug, sortie, detail)
    brancher(c, "", P.MP_NORMAL)
    brancher(c, "Rugosite", P.MP_ROUGHNESS)


def detail(m):
    c = finition(m, "Alliage, gomme et garnitures", DETAIL, {
        "Sommet": noeud(m, u.MaterialExpressionVertexColor, 0),
        "Demi": noeud(m, u.MaterialExpressionBounds, 250),
        "Lieu": noeud(m, u.MaterialExpressionLocalPosition, 500)}, ("Metal", "Matite"))
    brancher(c, "", P.MP_BASE_COLOR)
    brancher(c, "Metal", P.MP_METALLIC)
    poser_grain(m, c, "Matite", True)
    return sauvegarder(m)


def couleur_rue(mi, nom):
    if nom in PALETTE:
        teinte = u.LinearColor(*PALETTE[nom], 1)
        for cle in ("Usine", "Teinte"):
            M.set_material_instance_vector_parameter_value(mi, cle, teinte)
        M.update_material_instance(mi)


def circulation(m, teinte, salete):
    usine = noeud(m, u.MaterialExpressionVectorParameter, 300, parameter_name="Usine",
                  default_value=u.LinearColor(.12, .26, .48, 1))
    # Les primitives de rue n'envoient pas toutes de données de peinture.
    code = LAQUE.replace("float3 ton = Peinture.rgb;", """
float3 ton = dot(Peinture.rgb, float3(1,1,1)) > 0.0001 ? Peinture.rgb : Usine.rgb;
""")
    rug = noeud(m, u.MaterialExpressionLinearInterpolate, 550, const_a=.25, const_b=.8)
    relier(salete, "", rug, "Alpha")
    c = finition(m, "Laque de rue", code, dict(Peinture=teinte, Usine=usine, Poussiere=salete, Matite=rug))
    brancher(c, "", P.MP_BASE_COLOR)
    poser_grain(m, rug)
    brancher(noeud(m, u.MaterialExpressionConstant, 750, r=.23), "", P.MP_METALLIC)
    return sauvegarder(m)


def laque(m, couleur, metal, rug, vernis, pail):
    # Micro-paillettes en repère local, filtrées avant de devenir plus petites qu'un pixel.
    code = LAQUE.replace("return saturate(base", """
float3 p = Lieu.xyz * 1.65;
float3 g = frac(floor(p)*float3(0.1031,0.1030,0.0973));
g += dot(g, g.yzx+33.33);
float grain = frac((g.x+g.y)*g.z);
float filtre = saturate(1.0-length(fwidth(p)));
Rugosite = clamp(Matite-0.12*Paillettes*filtre*grain,0.055,1.0);
return saturate(base""")
    c = finition(m, "Laque et vernis", code, dict(
        Peinture=couleur, Matite=rug, Paillettes=pail, Lieu=noeud(m, u.MaterialExpressionLocalPosition, 600),
        Poussiere=noeud(m, u.MaterialExpressionConstant, 800, r=0.0)), ("Rugosite",))
    m.set_editor_property("use_material_attributes", True)
    attr = M.create_material_expression(m, u.MaterialExpressionMakeMaterialAttributes, -150, 0)
    relier(c, "", attr, "BaseColor")
    relier(metal, "", attr, "Metallic")
    surface = grain(m, c, "Rugosite")
    relier(surface, "", attr, "Normal")
    relier(surface, "Rugosite", attr, "Roughness")
    relier(noeud(m, u.MaterialExpressionConstant, 950, r=1.0), "", attr, "ClearCoat")
    relier(vernis, "", attr, "ClearCoatRoughness")
    brancher(attr, "", P.MP_MATERIAL_ATTRIBUTES)
    return sauvegarder(m)
