"""DA5 : la matière mère peinte (M_VN_Peinte) et les réglages de la grande boutique témoin. Charte DA3 : un seul matériau,
couleur peinte, relief et brillance calculés, aucune photo, murs et sols calmes. Exécuté dans Unreal par poser_fournil.py.

Motifs : 0 enduit ou toile, 1 carreaux en damier, 2 lames de bois, 3 briques, 4 marbre, 5 uni, 6 flamme (de A en bas, à la
hauteur Joint, vers B, Taille cm plus haut ; elle vacille), 7 taches en volume (tout ce qui est rond :
pains, osier, toile, briques : une projection à plat y ferait des veines)."""
import unreal as u

NOM = "M_VN_Peinte"

# ce que les deux calculs ont en commun : le repère de la face (uv en cm, T et B dans le monde) et le bruit
DEBUT = """
float3 N = normalize(Nrm);
float3 p = Pos - Origine.xyz;
float a = radians(Angle);
float3 T, B;
if (abs(N.z) > 0.7)
{
    if (Motif > 0.5 && Motif < 1.5) a += radians(Tourner);
    T = float3(cos(a), sin(a), 0);
    B = float3(-sin(a), cos(a), 0);
}
else
{
    T = normalize(float3(-N.y, N.x, 0));
    B = float3(0, 0, 1);
}
if (Couche > 0.5) { float3 t = T; T = B; B = t; }
float2 uv = float2(dot(p, T), dot(p, B));
struct FBruit
{
    float h(float2 c) { return frac(sin(dot(c, float2(127.1, 311.7))) * 43758.5453); }
    float n(float2 q)
    {
        float2 i = floor(q), f = frac(q);
        f = f * f * (3 - 2 * f);
        return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), f.x), f.y);
    }
    float h3(float3 c) { return frac(sin(dot(c, float3(127.1, 311.7, 74.7))) * 43758.5453); }
    float n3(float3 q)
    {
        float3 i = floor(q), f = frac(q);
        f = f * f * (3 - 2 * f);
        float bas = lerp(lerp(h3(i), h3(i + float3(1, 0, 0)), f.x), lerp(h3(i + float3(0, 1, 0)), h3(i + float3(1, 1, 0)), f.x), f.y);
        float haut = lerp(lerp(h3(i + float3(0, 0, 1)), h3(i + float3(1, 0, 1)), f.x),
                          lerp(h3(i + float3(0, 1, 1)), h3(i + float3(1, 1, 1)), f.x), f.y);
        return lerp(bas, haut, f.z);
    }
} F;
"""

COULEUR = DEBUT + """
float3 col = A.rgb;
float rough = Rugo;
float aa = max(max(fwidth(uv.x), fwidth(uv.y)), 0.05);
float dist = 1000;
if (Motif < 0.5)
{
    float m = F.n(uv / 95) * 0.65 + F.n(uv / 27) * 0.35;
    col = lerp(A.rgb, B_, smoothstep(0.30, 0.75, m));
    col *= 1 + (F.n(uv / 2.6) - 0.5) * Variation;
}
else if (Motif < 1.5)
{
    float2 c = floor(uv / Taille), f = frac(uv / Taille);
    col = frac((c.x + c.y) * 0.5) > 0.25 ? B_ : A.rgb;
    col *= 1 + (F.h(c) - 0.5) * 2 * Variation + (F.n(uv / 9 + c * 7) - 0.5) * Variation * 1.5;
    dist = min(min(f.x, 1 - f.x), min(f.y, 1 - f.y)) * Taille;
}
else if (Motif < 2.5)
{
    float i = floor(uv.x / Taille), fx = frac(uv.x / Taille);
    float g = F.n(float2(uv.x / 2.2 + i * 17.3, (uv.y + F.h(float2(i, 3.7)) * 400) / 38));
    float veine = smoothstep(0.30, 0.50, abs(frac(g * 5) - 0.5));
    col = lerp(A.rgb, B_, saturate(g * 0.8 + veine * 0.35 - 0.15));
    col *= 1 + (F.h(float2(i, 1.3)) - 0.5) * 2 * Variation;
    dist = min(fx, 1 - fx) * Taille;
}
else if (Motif < 3.5)
{
    float hr = Taille * 0.45, r = floor(uv.y / hr);
    float x = uv.x / Taille + frac(r * 0.5);
    float2 f = float2(frac(x), frac(uv.y / hr));
    col = lerp(A.rgb, B_, F.h(float2(floor(x), r)));
    col *= 1 + (F.n(uv / 4) - 0.5) * Variation * 2;
    dist = min(min(f.x, 1 - f.x) * Taille, min(f.y, 1 - f.y) * hr);
}
else if (Motif < 4.5)
{
    float w = F.n(uv / 31) * 2.4 + F.n(uv / 11);
    float v = 1 - smoothstep(0.0, 0.09, abs(F.n(uv / 22 + w) - 0.5));
    col = lerp(A.rgb, B_, v * 0.75 + F.n(uv / 60) * 0.25);
}
else if (Motif > 6.5)
{
    float m = F.n3(p / 7) * 0.65 + F.n3(p / 2.6) * 0.35;
    col = lerp(A.rgb, B_, smoothstep(0.32, 0.72, m));
    col *= 1 + (F.n3(p / 1.3) - 0.5) * Variation;
}
else if (Motif > 5.5)
{
    col = lerp(A.rgb, B_, saturate((p.z - Joint) / Taille));
    col *= 0.75 + 0.6 * F.n(float2(Temps * 7 + p.x * 0.11, p.y * 0.13 + p.z * 0.06 - Temps * 4));
}
if (dist < 999)
{
    float j = 1 - smoothstep(Joint * 0.5 - aa, Joint * 0.5 + aa, dist);
    col = lerp(col, J.rgb, j);
    rough = lerp(rough, 0.9, j);
}
if (abs(N.z) < 0.7) col *= lerp(0.80, 1.0, saturate((Pos.z - Origine.z) / 45));
return float4(col, rough);
"""

RELIEF = DEBUT + """
if (Motif > 6.5)
{
    float e = 0.6, h0 = F.n3(p / 5);
    float3 g = float3(F.n3((p + float3(e, 0, 0)) / 5) - h0, F.n3((p + float3(0, e, 0)) / 5) - h0,
                      F.n3((p + float3(0, 0, e)) / 5) - h0) / e * 1.6;
    g -= N * dot(g, N);
    return normalize(N - g * Relief * saturate(1.5 - length(fwidth(p))));
}
float bev = 1.1;
float2 pente = 0;
if (Motif < 0.5)
{
    float e = 1.5, h0 = F.n(uv / 13);
    pente = -float2(F.n((uv + float2(e, 0)) / 13) - h0, F.n((uv + float2(0, e)) / 13) - h0) * 4;
}
else if (Motif < 1.5)
{
    float2 f = frac(uv / Taille);
    pente = saturate(1 - min(f, 1 - f) * Taille / bev) * (step(0.5, f) * 2 - 1);
}
else if (Motif < 2.5)
{
    float fx = frac(uv.x / Taille);
    pente.x = saturate(1 - min(fx, 1 - fx) * Taille / bev) * (step(0.5, fx) * 2 - 1);
}
else if (Motif < 3.5)
{
    float hr = Taille * 0.45;
    float x = uv.x / Taille + frac(floor(uv.y / hr) * 0.5);
    float2 f = float2(frac(x), frac(uv.y / hr)), s = float2(Taille, hr);
    pente = saturate(1 - min(f, 1 - f) * s / bev) * (step(0.5, f) * 2 - 1);
}
float loin = saturate(1.5 - max(fwidth(uv.x), fwidth(uv.y)));
return normalize(N + (T * pente.x + B * pente.y) * Relief * loin);
"""

SCALAIRES = ("Motif", "Taille", "Joint", "Tourner", "Angle", "Couche", "Variation", "Rugo", "Relief", "Metal", "Lumiere")
VECTEURS = ("A", "B_", "J", "Origine")

# nom : motif, couleurs A, B et joint (sRGB), puis les réglages
REGLAGES = {
    # 45° vus depuis la porte du pan coupé (la salle est tournée de -32,5°)
    "Tommettes": (1, "#8A5A45", "#AE9679", "#705B4B", dict(Taille=36, Joint=0.7, Tourner=12.5, Variation=0.17, Rugo=0.52, Relief=0.45)),
    "Enduit": (0, "#BBB09B", "#A99D87", "#000000", dict(Variation=0.07, Rugo=0.92, Relief=0.35)),
    "Cagette": (2, "#B98D5A", "#8E683F", "#6B4E30", dict(Taille=11, Joint=0.3, Variation=0.16, Rugo=0.8, Relief=0.4)),
    "PierreFacade": (0, "#CDB487", "#BCA176", "#000000", dict(Variation=0.12, Rugo=0.9, Relief=0.5)),
    "PlafondBois": (2, "#57412F", "#402F22", "#2A1F16", dict(Taille=22, Joint=0.5, Variation=0.09, Rugo=0.7, Relief=0.35)),
    "Plafond": (0, "#E4DECF", "#D6CDBB", "#000000", dict(Variation=0.04, Rugo=0.95, Relief=0.15)),
    "Chene": (2, "#7F6144", "#5B4533", "#3B2D20", dict(Taille=16, Joint=0.35, Variation=0.07, Rugo=0.48, Relief=0.5)),
    "ChenePoutre": (2, "#634B36", "#433224", "#2D2118", dict(Taille=60, Joint=0.2, Couche=1, Variation=0.05, Rugo=0.6, Relief=0.4)),
    "Marbre": (4, "#E8E4DC", "#A8A297", "#000000", dict(Rugo=0.16)),
    "Brique": (3, "#8E6456", "#74493E", "#C2B49C", dict(Taille=22, Joint=0.9, Variation=0.08, Rugo=0.85, Relief=0.7)),
    "Anthracite": (5, "#3B3D40", "#000000", "#000000", dict(Rugo=0.55)),
    "Toile": (7, "#CFC2A5", "#BCAE90", "#000000", dict(Variation=0.12, Rugo=0.95, Relief=0.6)),
    "Coffre": (5, "#3F5D6B", "#000000", "#000000", dict(Rugo=0.35, Metal=0.5)),
    "Pain": (0, "#B08A5C", "#9C7648", "#000000", dict(Variation=0.08, Rugo=0.9, Relief=0.4)),
    "Pierre": (1, "#9C9A94", "#94928C", "#7C7A75", dict(Taille=50, Joint=1.0, Variation=0.08, Rugo=0.85, Relief=0.4)),
    "Petrole": (5, "#2F5A57", "#000000", "#000000", dict(Rugo=0.4)),
    "Ampoule": (5, "#FFD9A0", "#000000", "#000000", dict(Lumiere=12.0)),
    "Croute": (7, "#C58B4A", "#8E5526", "#000000", dict(Variation=0.3, Rugo=0.6, Relief=0.6)),
    "Farine": (7, "#DDD2BA", "#CFC2A6", "#000000", dict(Variation=0.1, Rugo=0.9, Relief=0.3)),
    "Confiture": (5, "#8A3436", "#000000", "#000000", dict(Rugo=0.22)),
    "Miel": (5, "#B9813A", "#000000", "#000000", dict(Rugo=0.22)),
    "Faience": (5, "#E4DED0", "#000000", "#000000", dict(Rugo=0.3)),
    "Feuillage": (5, "#4C6644", "#000000", "#000000", dict(Rugo=0.75)),
    "BriqueA": (7, "#94705A", "#7E5C48", "#000000", dict(Variation=0.25, Rugo=0.85, Relief=0.7)),
    "BriqueB": (7, "#7C5A46", "#664837", "#000000", dict(Variation=0.25, Rugo=0.85, Relief=0.7)),
    "BriqueC": (7, "#A68468", "#8F6E55", "#000000", dict(Variation=0.25, Rugo=0.85, Relief=0.7)),
    "Mortier": (7, "#8F8173", "#776B5F", "#000000", dict(Variation=0.2, Rugo=0.95, Relief=0.5)),
    "PierreFour": (7, "#ADA598", "#8D867B", "#000000", dict(Variation=0.22, Rugo=0.8, Relief=0.8)),
    "Suie": (5, "#17120F", "#000000", "#000000", dict(Rugo=0.95)),
    "Flamme": (6, "#FF5A08", "#FFB428", "#000000", dict(Joint=113, Taille=34, Lumiere=4.0)),
    "FlammeCoeur": (6, "#FFC040", "#FFF0B0", "#000000", dict(Joint=113, Taille=24, Lumiere=7.0)),
    "Buche": (7, "#6A4A30", "#47301F", "#000000", dict(Variation=0.3, Rugo=0.9, Relief=0.9)),
    "Coupe": (7, "#CDA56E", "#B38A55", "#000000", dict(Variation=0.2, Rugo=0.8, Relief=0.3)),
    "Mie": (7, "#EBCB92", "#DCB474", "#000000", dict(Variation=0.2, Rugo=0.85, Relief=0.4)),
    "Dore": (7, "#D08C3C", "#A8601F", "#000000", dict(Variation=0.3, Rugo=0.42, Relief=0.4)),
    "Chocolat": (5, "#3B2317", "#000000", "#000000", dict(Rugo=0.35)),
    "Osier": (7, "#9C7242", "#7C572F", "#000000", dict(Variation=0.2, Rugo=0.7, Relief=0.4)),
    "OsierClair": (7, "#BC935C", "#A07944", "#000000", dict(Variation=0.2, Rugo=0.7, Relief=0.4)),
    "Laiton": (5, "#B99A5C", "#000000", "#000000", dict(Rugo=0.3, Metal=0.85)),
    "Ardoise": (0, "#2B3330", "#242B29", "#000000", dict(Variation=0.1, Rugo=0.85, Relief=0.1)),
    "Craie": (5, "#E9E6DC", "#000000", "#000000", dict(Rugo=0.95)),
    "Cadran": (5, "#EDE6D4", "#000000", "#000000", dict(Rugo=0.35)),
    "Braise": (5, "#E8621C", "#000000", "#000000", dict(Lumiere=1.6)),
}


def _noeud(ml, m, classe, x, y, **props):
    e = ml.create_material_expression(m, classe, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def _calcul(ml, m, code, sortie, entrees, y):
    liste = []
    for nom in entrees:
        i = u.CustomInput()
        i.set_editor_property("input_name", nom)
        liste.append(i)
    return _noeud(ml, m, u.MaterialExpressionCustom, -500, y, code=code, output_type=sortie, inputs=liste)


def matiere(c, lineaire):
    """Refait M_VN_Peinte. c : les outils de construire.py."""
    ml, eal = u.MaterialEditingLibrary, u.EditorAssetLibrary
    m = c["charger_ou_creer"](NOM, c["MATIERES"], u.Material, u.MaterialFactoryNew())
    ml.delete_all_material_expressions(m)
    m.set_editor_property("tangent_space_normal", False)
    m.set_editor_property("used_with_instanced_static_meshes", True)    # sans quoi, en jeu : gris à carreaux
    entrees = {"Pos": _noeud(ml, m, u.MaterialExpressionWorldPosition, -1000, -600),
               "Nrm": _noeud(ml, m, u.MaterialExpressionVertexNormalWS, -1000, -500)}
    for i, nom in enumerate(SCALAIRES):
        entrees[nom] = _noeud(ml, m, u.MaterialExpressionScalarParameter, -1000, -380 + 90 * i, parameter_name=nom)
    for i, nom in enumerate(VECTEURS):
        entrees[nom] = _noeud(ml, m, u.MaterialExpressionVectorParameter, -1300, -380 + 200 * i, parameter_name=nom)
    noms = ("Pos", "Nrm", "A", "B_", "J", "Origine", "Motif", "Taille", "Joint", "Tourner", "Angle", "Couche",
            "Variation", "Rugo", "Relief")
    entrees["Temps"] = _noeud(ml, m, u.MaterialExpressionTime, -1000, -700)
    couleur = _calcul(ml, m, COULEUR, u.CustomMaterialOutputType.CMOT_FLOAT4, noms + ("Temps",), -300)
    relief = _calcul(ml, m, RELIEF, u.CustomMaterialOutputType.CMOT_FLOAT3, noms, 300)
    for n, lus in ((couleur, noms + ("Temps",)), (relief, noms)):
        for nom in lus:
            assert ml.connect_material_expressions(entrees[nom], "", n, nom), nom
    rvb = _noeud(ml, m, u.MaterialExpressionComponentMask, -200, -300, r=True, g=True, b=True, a=False)
    rugo = _noeud(ml, m, u.MaterialExpressionComponentMask, -200, -150, r=False, g=False, b=False, a=True)
    ml.connect_material_expressions(couleur, "", rvb, "")
    ml.connect_material_expressions(couleur, "", rugo, "")
    lueur = _noeud(ml, m, u.MaterialExpressionMultiply, 0, 0)
    ml.connect_material_expressions(rvb, "", lueur, "A")
    ml.connect_material_expressions(entrees["Lumiere"], "", lueur, "B")
    ml.connect_material_property(rvb, "", u.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(rugo, "", u.MaterialProperty.MP_ROUGHNESS)
    ml.connect_material_property(entrees["Metal"], "", u.MaterialProperty.MP_METALLIC)
    ml.connect_material_property(lueur, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.connect_material_property(relief, "", u.MaterialProperty.MP_NORMAL)
    ml.recompile_material(m)
    assert eal.save_loaded_asset(m, False), NOM
    return m


def reglages(c, lineaire, origine, angle):
    """Une copie réglée par matière : MI_VN_F_<nom>. origine : (x, y, z) cm du coin de la boutique ; angle : sa façade."""
    ml, eal = u.MaterialEditingLibrary, u.EditorAssetLibrary
    mere = matiere(c, lineaire)
    for nom, (motif, a, b, j, plus) in REGLAGES.items():
        mi = c["charger_ou_creer"](f"MI_VN_F_{nom}", c["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ml.set_material_instance_parent(mi, mere)
        valeurs = dict(Motif=motif, Taille=40, Joint=0.5, Tourner=0, Angle=angle, Couche=0, Variation=0.0, Rugo=0.7,
                       Relief=0.0, Metal=0.0, Lumiere=0.012)
        valeurs.update(plus)
        for k, v in valeurs.items():
            ml.set_material_instance_scalar_parameter_value(mi, k, v)
        for k, v in (("A", lineaire(a)), ("B_", lineaire(b)), ("J", lineaire(j)),
                     ("Origine", u.LinearColor(origine[0], origine[1], origine[2], 0))):
            ml.set_material_instance_vector_parameter_value(mi, k, v)
        ml.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, False), nom
