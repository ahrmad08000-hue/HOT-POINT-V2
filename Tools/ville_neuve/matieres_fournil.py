"""DA5 : la matière mère peinte (M_VN_Peinte) et les réglages de la grande boutique témoin. Charte DA3 : un seul matériau,
couleur peinte, relief et brillance calculés, aucune photo, murs et sols calmes. Exécuté dans Unreal par poser_fournil.py.

Motifs : 0 enduit ou toile, 1 carreaux en damier, 2 lames de bois, 3 briques, 4 marbre, 5 uni."""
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
    "Tommettes": (1, "#A97763", "#D6C8AE", "#BCAE97", dict(Taille=40, Joint=0.7, Tourner=45, Variation=0.07, Rugo=0.42, Relief=0.35)),
    "Enduit": (0, "#DCD3C0", "#D3C8B2", "#000000", dict(Variation=0.04, Rugo=0.92, Relief=0.2)),
    "Plafond": (0, "#E4DECF", "#D6CDBB", "#000000", dict(Variation=0.04, Rugo=0.95, Relief=0.15)),
    "Chene": (2, "#9A744F", "#6E5036", "#4A3524", dict(Taille=16, Joint=0.35, Variation=0.07, Rugo=0.48, Relief=0.5)),
    "ChenePoutre": (2, "#7F5C3E", "#553C29", "#3A291C", dict(Taille=60, Joint=0.2, Couche=1, Variation=0.05, Rugo=0.6, Relief=0.4)),
    "Marbre": (4, "#E8E4DC", "#A8A297", "#000000", dict(Rugo=0.16)),
    "Brique": (3, "#8E6456", "#74493E", "#C2B49C", dict(Taille=22, Joint=0.9, Variation=0.08, Rugo=0.85, Relief=0.7)),
    "Anthracite": (5, "#3B3D40", "#000000", "#000000", dict(Rugo=0.55)),
    "Toile": (0, "#CFC2A5", "#BCAE90", "#000000", dict(Variation=0.12, Rugo=0.95, Relief=0.6)),
    "Coffre": (5, "#3F5D6B", "#000000", "#000000", dict(Rugo=0.35, Metal=0.5)),
    "Pain": (0, "#B08A5C", "#9C7648", "#000000", dict(Variation=0.08, Rugo=0.9, Relief=0.4)),
    "Pierre": (1, "#9C9A94", "#94928C", "#7C7A75", dict(Taille=50, Joint=1.0, Variation=0.08, Rugo=0.85, Relief=0.4)),
    "Petrole": (5, "#2F5A57", "#000000", "#000000", dict(Rugo=0.4)),
    "Ampoule": (5, "#FFD9A0", "#000000", "#000000", dict(Lumiere=12.0)),
    "Croute": (0, "#C58B4A", "#8E5526", "#000000", dict(Variation=0.45, Rugo=0.6, Relief=0.6)),
    "Farine": (0, "#DDD2BA", "#CFC2A6", "#000000", dict(Variation=0.1, Rugo=0.9, Relief=0.3)),
    "Confiture": (5, "#8A3436", "#000000", "#000000", dict(Rugo=0.22)),
    "Miel": (5, "#B9813A", "#000000", "#000000", dict(Rugo=0.22)),
    "Faience": (5, "#E4DED0", "#000000", "#000000", dict(Rugo=0.3)),
    "Feuillage": (5, "#4C6644", "#000000", "#000000", dict(Rugo=0.75)),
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
    couleur = _calcul(ml, m, COULEUR, u.CustomMaterialOutputType.CMOT_FLOAT4, noms, -300)
    relief = _calcul(ml, m, RELIEF, u.CustomMaterialOutputType.CMOT_FLOAT3, noms, 300)
    for n in (couleur, relief):
        for nom in noms:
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
