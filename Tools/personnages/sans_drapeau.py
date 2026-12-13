"""TP1 : retire les drapeaux des vestes et des pulls du pack Soldier_03 (consigne du 06/11 : « retire les drapeaux des vestes de
Soldier_03 (T_Jacket_Flag*, T_Pullover_Flag*) »). Python d'Unreal, sans écran.

Lancé par : python -I Tools/personnages/lancer.py sans_drapeau
Fabrique /Game/Personnages/Materiaux/MI_Veste_Soldat_SansDrapeau et MI_Pull_Soldat_SansDrapeau, enfants des matières noires du
pack (MI_Jacket_Black, MI_Pulover_Black), que Data/Personnages/Pieces.csv donne aux pièces VESTE_SOLDAT et PULL_SOLDAT (colonne
« matiere »). Le pack n'est jamais modifié.

Méthode (aucun réglage deviné) : dans la matière mère (MM_Jacket, MM_Pulover), on part du nœud de texture « Flag_Texture » et on
suit le graphe vers l'avant (qui utilise sa sortie) :
  - un interrupteur statique (StaticSwitchParameter) dont l'entrée « True » mène au drapeau → mis à False dans notre instance ;
  - un mélange (LinearInterpolate) dont l'entrée « B » mène au drapeau et dont « Alpha » est un réglage (ScalarParameter) → mis à 0.
Le chemin parcouru est écrit dans le journal ; si aucune de ces deux prises n'est trouvée, le script s'arrête en erreur (on regarde
le graphe, on ne devine pas). La vérification se fait sur photo (manche et poitrine de près).
"""
import unreal

DOSSIER = "/Game/Personnages/Materiaux"
PIECES = {   # notre instance : (matière noire du pack, sa matière mère)
    "MI_Veste_Soldat_SansDrapeau": ("/Game/Soldier_03/Materials/Skin_01_Black/MI_Jacket_Black",
                                    "/Game/Soldier_03/Materials/Master_Materials/MM_Jacket"),
    "MI_Pull_Soldat_SansDrapeau": ("/Game/Soldier_03/Materials/Skin_01_Black/MI_Pulover_Black",
                                   "/Game/Soldier_03/Materials/Master_Materials/MM_Pulover"),
}
TEXTURE_DRAPEAU = "Flag_Texture"
PROFONDEUR = 8

# Pull : taches orangées au dos des coudes (photos du 06/11). Hypothèse essayée puis ÉCARTÉE le 06/11 : teindre la zone de couleur F
# (« 7 Color F », laissée brute dans MI_Pulover_Black) ne change rien sur la photo. La matière est opaque, double face, sans masque
# (analyser_matiere.py) : ce n'est pas elle. Cause retenue : la pièce d'avant-bras du corps (CORPS_POIGNETS) que le pull ne cachait
# pas (Pieces.csv). Rien à régler ici : chaque lancement repart des réglages du parent (overrides effacés), puis coupe le drapeau.
ZONES_EN_PLUS = {}

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary


def journal(texte):
    unreal.log("TP1 sans_drapeau : " + texte)


def nom_parametre(e):
    try:
        return str(e.get_editor_property("parameter_name"))
    except Exception:
        return ""


def decrire(e):
    p = nom_parametre(e)
    return f"{e.get_class().get_name()}" + (f" « {p} »" if p else "")


def entrees(mat, e):
    """[(nom de l'entrée, nœud branché)] : les deux listes du moteur sont dans le même ordre (une case par entrée)."""
    noms = MEL.get_material_expression_input_names(e)
    noeuds = MEL.get_inputs_for_material_expression(mat, e)
    return [(noms[i] if i < len(noms) else str(i), n) for i, n in enumerate(noeuds) if n]


def prises(mat):
    """Les réglages qui coupent le drapeau : [("interrupteur", nom) | ("melange", nom)], et le chemin suivi pour le journal."""
    expressions = MEL.get_material_expressions(mat)
    depart = [e for e in expressions if nom_parametre(e) == TEXTURE_DRAPEAU]
    if not depart:
        raise RuntimeError(f"ERREUR {mat.get_name()} : pas de nœud « {TEXTURE_DRAPEAU} »")
    utilisateurs = {}   # nœud → [(utilisateur, nom de l'entrée)]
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
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, unreal.MaterialInstanceConstant,
                                                                     unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    # on repart des réglages du parent : un essai précédent ne doit pas rester dans l'instance
    MEL.clear_all_material_instance_parameters(mi)
    return mi


def main():
    for nom, (chemin_parent, chemin_mere) in PIECES.items():
        parent = unreal.load_asset(chemin_parent)
        mere = unreal.load_asset(chemin_mere)
        if not parent or not mere:
            raise RuntimeError(f"ERREUR {nom} : matière du pack introuvable ({chemin_parent}, {chemin_mere})")
        trouvees, chemin = prises(mere)
        journal(f"{mere.get_name()} : chemin du drapeau\n" + "\n".join(chemin))
        if not trouvees:
            raise RuntimeError(f"ERREUR {mere.get_name()} : ni interrupteur ni mélange réglable sur le chemin du drapeau")
        mi = instance(nom, parent)
        for genre, reglage in trouvees:
            # on relit la valeur : en 5.8, SetMaterialInstanceStaticSwitchParameterValue renvoie toujours faux, même quand il a
            # réussi (bResult jamais mis à vrai : Engine/Source/Editor/MaterialEditor/Private/MaterialEditingLibrary.cpp l.1596-1614)
            if genre == "interrupteur":
                avant = MEL.get_material_instance_static_switch_parameter_value(parent, reglage)
                MEL.set_material_instance_static_switch_parameter_value(mi, reglage, False)
                apres = MEL.get_material_instance_static_switch_parameter_value(mi, reglage)
                ok = apres is False
                journal(f"{nom} : interrupteur « {reglage} » {avant} → {apres} ({'fait' if ok else 'REFUSÉ'})")
            else:
                avant = MEL.get_material_instance_scalar_parameter_value(parent, reglage)
                MEL.set_material_instance_scalar_parameter_value(mi, reglage, 0.0)
                apres = MEL.get_material_instance_scalar_parameter_value(mi, reglage)
                ok = abs(apres) < 1e-6
                journal(f"{nom} : mélange « {reglage} » {avant} → {apres} ({'fait' if ok else 'REFUSÉ'})")
            if not ok:
                raise RuntimeError(f"ERREUR {nom} : réglage « {reglage} » refusé")
        for interrupteur, teinte, modele in ZONES_EN_PLUS.get(nom, []):
            # ce que l'interrupteur choisit, écrit au journal (preuve du chemin) avant de le changer
            for e in MEL.get_material_expressions(mere):
                if nom_parametre(e) == interrupteur:
                    journal(f"{mere.get_name()} : « {interrupteur} » : " + ", ".join(
                        f"<{n}> {decrire(x)}" for n, x in entrees(mere, e)))
            MEL.set_material_instance_static_switch_parameter_value(mi, interrupteur, True)
            couleur = MEL.get_material_instance_vector_parameter_value(parent, modele)
            MEL.set_material_instance_vector_parameter_value(mi, teinte, couleur)
            apres = (MEL.get_material_instance_static_switch_parameter_value(mi, interrupteur),
                     MEL.get_material_instance_vector_parameter_value(mi, teinte))
            journal(f"{nom} : zone « {interrupteur} » → {apres[0]}, « {teinte} » = {apres[1]} (comme « {modele} »)")
            if apres[0] is not True:
                raise RuntimeError(f"ERREUR {nom} : interrupteur « {interrupteur} » refusé")
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi, only_if_is_dirty=False)
        journal(f"{nom} : enregistrée (parent {parent.get_name()})")
    journal("FIN")


main()
