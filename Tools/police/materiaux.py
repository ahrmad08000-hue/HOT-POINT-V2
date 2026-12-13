"""S10 (forces de l'ordre) : les matières à nous, sans écran (Python d'Unreal). Les packs ne sont jamais modifiés.

  python -I Tools/police/lancer.py materiaux

1. /Game/Police/Materiaux/MI_Veste_Militaire_SansDrapeau et MI_Pull_Militaire_SansDrapeau : enfants des matières vertes du pack
   Soldier_03 (MI_Jacket_Green, MI_Pulover_Green), drapeau coupé. Même méthode que TP1 (Tools/personnages/sans_drapeau.py, 06/11) :
   dans la matière mère, on part du nœud de texture « Flag_Texture » et on suit le graphe vers l'avant ; un interrupteur statique dont
   l'entrée « True » y mène est mis à False, ou un mélange dont « B » y mène et dont « Alpha » est un réglage est mis à 0. Rien de deviné :
   sans prise trouvée, le script s'arrête en erreur. Règle : aucun drapeau ni insigne réel sur une tenue (GAME_DESIGN §13).
2. /Game/Police/Materiaux/M_ProtectionPolice : le reflet du policier protégé à sa réapparition (fiche T08c, E3) : matière additive
   sans éclairage, bord lumineux bleu (Fresnel) qui pulse doucement, posée en « matière par-dessus » (overlay) sur ses pièces.
"""
import unreal

DOSSIER = "/Game/Police/Materiaux"
VERTES = {   # notre instance : (matière verte du pack, sa matière mère)
    "MI_Veste_Militaire_SansDrapeau": ("/Game/Soldier_03/Materials/Skin_03_Green/MI_Jacket_Green",
                                       "/Game/Soldier_03/Materials/Master_Materials/MM_Jacket"),
    "MI_Pull_Militaire_SansDrapeau": ("/Game/Soldier_03/Materials/Skin_03_Green/MI_Pulover_Green",
                                      "/Game/Soldier_03/Materials/Master_Materials/MM_Pulover"),
}
TEXTURE_DRAPEAU = "Flag_Texture"
PROFONDEUR = 8
REFLET = "M_ProtectionPolice"

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()


def journal(texte):
    unreal.log("S10 materiaux : " + texte)


def nom_parametre(e):
    try:
        return str(e.get_editor_property("parameter_name"))
    except Exception:
        return ""


def decrire(e):
    p = nom_parametre(e)
    return f"{e.get_class().get_name()}" + (f" « {p} »" if p else "")


def entrees(mat, e):
    noms = MEL.get_material_expression_input_names(e)
    noeuds = MEL.get_inputs_for_material_expression(mat, e)
    return [(noms[i] if i < len(noms) else str(i), n) for i, n in enumerate(noeuds) if n]


def prises(mat):
    """Les réglages qui coupent le drapeau dans la matière mère (méthode de TP1)."""
    expressions = MEL.get_material_expressions(mat)
    depart = [e for e in expressions if nom_parametre(e) == TEXTURE_DRAPEAU]
    if not depart:
        raise RuntimeError(f"ERREUR S10 {mat.get_name()} : pas de nœud « {TEXTURE_DRAPEAU} »")
    utilisateurs = {}
    for e in expressions:
        for nom, n in entrees(mat, e):
            utilisateurs.setdefault(n.get_path_name(), []).append((e, nom))
    trouvees, chemin, vus = [], [], set()
    a_voir = [(d, 0) for d in depart]
    while a_voir:
        e, profondeur = a_voir.pop(0)
        if e.get_path_name() in vus or profondeur > PROFONDEUR:
            continue
        vus.add(e.get_path_name())
        for u, entree in utilisateurs.get(e.get_path_name(), []):
            chemin.append(f"{'  ' * profondeur}{decrire(e)} → {decrire(u)} (entrée {entree})")
            if isinstance(u, unreal.MaterialExpressionStaticSwitchParameter) and entree.lower() == "true":
                trouvees.append(("interrupteur", nom_parametre(u)))
                continue
            if isinstance(u, unreal.MaterialExpressionLinearInterpolate) and entree == "B":
                alpha = [n for nom, n in entrees(mat, u) if nom == "Alpha"]
                if alpha and isinstance(alpha[0], unreal.MaterialExpressionScalarParameter):
                    trouvees.append(("melange", nom_parametre(alpha[0])))
                    continue
            a_voir.append((u, profondeur + 1))
    return trouvees, chemin


def instance(nom, parent):
    chemin = f"{DOSSIER}/{nom}"
    if EAL.does_asset_exist(chemin):
        mi = unreal.load_asset(chemin)
    else:
        mi = OUTILS.create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.clear_all_material_instance_parameters(mi)
    return mi


def sans_drapeau():
    for nom, (chemin_parent, chemin_mere) in VERTES.items():
        parent = unreal.load_asset(chemin_parent)
        mere = unreal.load_asset(chemin_mere)
        if not parent or not mere:
            raise RuntimeError(f"ERREUR S10 {nom} : matière du pack introuvable ({chemin_parent}, {chemin_mere})")
        trouvees, chemin = prises(mere)
        journal(f"{mere.get_name()} : chemin du drapeau\n" + "\n".join(chemin))
        if not trouvees:
            raise RuntimeError(f"ERREUR S10 {mere.get_name()} : ni interrupteur ni mélange réglable sur le chemin du drapeau")
        mi = instance(nom, parent)
        for genre, reglage in trouvees:
            # on relit la valeur (en 5.8, SetMaterialInstanceStaticSwitchParameterValue renvoie toujours faux : note de TP1)
            if genre == "interrupteur":
                MEL.set_material_instance_static_switch_parameter_value(mi, reglage, False)
                ok = MEL.get_material_instance_static_switch_parameter_value(mi, reglage) is False
            else:
                MEL.set_material_instance_scalar_parameter_value(mi, reglage, 0.0)
                ok = abs(MEL.get_material_instance_scalar_parameter_value(mi, reglage)) < 1e-6
            journal(f"{nom} : {genre} « {reglage} » → coupé ({'fait' if ok else 'REFUSÉ'})")
            if not ok:
                raise RuntimeError(f"ERREUR S10 {nom} : réglage « {reglage} » refusé")
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi, only_if_is_dirty=False)
        journal(f"{nom} : enregistrée (parent {parent.get_name()})")


def expression(mat, classe, x, y):
    return MEL.create_material_expression(mat, classe, x, y)


def reflet():
    chemin = f"{DOSSIER}/{REFLET}"
    if EAL.does_asset_exist(chemin):
        EAL.delete_asset(chemin)          # refait de zéro à chaque lancement : aucun nœud d'un essai précédent ne reste
    mat = OUTILS.create_asset(REFLET, DOSSIER, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)

    # bord lumineux : Fresnel (exposant 3) × couleur bleue × intensité × pulsation (0,65 à 1, deux fois par seconde)
    fresnel = expression(mat, unreal.MaterialExpressionFresnel, -900, 0)
    fresnel.set_editor_property("exponent", 3.0)
    fresnel.set_editor_property("base_reflect_fraction", 0.02)
    couleur = expression(mat, unreal.MaterialExpressionVectorParameter, -900, 200)
    couleur.set_editor_property("parameter_name", "Couleur")
    couleur.set_editor_property("default_value", unreal.LinearColor(0.12, 0.45, 1.0, 1.0))
    intensite = expression(mat, unreal.MaterialExpressionScalarParameter, -900, 400)
    intensite.set_editor_property("parameter_name", "Intensite")
    intensite.set_editor_property("default_value", 3.0)
    temps = expression(mat, unreal.MaterialExpressionTime, -1300, 600)
    sinus = expression(mat, unreal.MaterialExpressionSine, -1100, 600)
    sinus.set_editor_property("period", 0.5)
    ecart = expression(mat, unreal.MaterialExpressionConstantBiasScale, -900, 600)
    ecart.set_editor_property("bias", 1.0)
    ecart.set_editor_property("scale", 0.175)   # (sin + 1) × 0,175 + … : de 0,65 à 1 avec l'ajout ci-dessous
    base = expression(mat, unreal.MaterialExpressionAdd, -700, 600)
    base.set_editor_property("const_b", 0.65)
    m1 = expression(mat, unreal.MaterialExpressionMultiply, -600, 100)
    m2 = expression(mat, unreal.MaterialExpressionMultiply, -400, 200)
    m3 = expression(mat, unreal.MaterialExpressionMultiply, -200, 300)

    MEL.connect_material_expressions(temps, "", sinus, "")
    MEL.connect_material_expressions(sinus, "", ecart, "")
    MEL.connect_material_expressions(ecart, "", base, "A")
    MEL.connect_material_expressions(fresnel, "", m1, "A")
    MEL.connect_material_expressions(couleur, "", m1, "B")
    MEL.connect_material_expressions(m1, "", m2, "A")
    MEL.connect_material_expressions(intensite, "", m2, "B")
    MEL.connect_material_expressions(m2, "", m3, "A")
    MEL.connect_material_expressions(base, "", m3, "B")
    MEL.connect_material_property(m3, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat, only_if_is_dirty=False)
    journal(f"{REFLET} : enregistrée (additive, sans éclairage, Fresnel bleu qui pulse)")


def main():
    if not EAL.does_directory_exist(DOSSIER):
        EAL.make_directory(DOSSIER)
    sans_drapeau()
    reflet()
    journal("FIN")


main()
