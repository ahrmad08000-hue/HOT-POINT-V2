"""TP1 : lit le graphe d'une matière mère du pack Soldier_03 et les réglages de nos instances, pour comprendre un défaut avant de le
corriger (06/11 : taches orangées au dos des coudes du pull sombre, `PULL_SOLDAT`). Python d'Unreal, sans écran ; rien n'est modifié.

Lancé par : python -I Tools/personnages/lancer.py analyser_matiere
Écrit au journal (Saved/Claude/TP1/analyser_matiere.log, lignes « TP1 analyse ») :
  - mode de mélange, double face, seuil du masque d'opacité de la matière mère et des instances ;
  - l'arbre des nœuds qui mènent aux sorties « Opacity Mask », « Opacity » et « Base Color » (8 niveaux), avec le nom des réglages ;
  - la valeur de chaque réglage dans l'instance du pack et dans la nôtre.
"""
import unreal

MERES = {   # matière mère : instances à comparer (celle du pack, la nôtre)
    "/Game/Soldier_03/Materials/Master_Materials/MM_Pulover": [
        "/Game/Soldier_03/Materials/Skin_01_Black/MI_Pulover_Black",
        "/Game/Personnages/Materiaux/MI_Pull_Soldat_SansDrapeau"],
    "/Game/Soldier_03/Materials/Master_Materials/MM_Jacket": [   # témoin : la veste n'a pas le défaut
        "/Game/Soldier_03/Materials/Skin_01_Black/MI_Jacket_Black",
        "/Game/Personnages/Materiaux/MI_Veste_Soldat_SansDrapeau"],
}
SORTIES = [("Opacity Mask", unreal.MaterialProperty.MP_OPACITY_MASK), ("Opacity", unreal.MaterialProperty.MP_OPACITY),
           ("Base Color", unreal.MaterialProperty.MP_BASE_COLOR)]
PROFONDEUR = 8

MEL = unreal.MaterialEditingLibrary


def journal(texte):
    unreal.log("TP1 analyse : " + texte)


def nom_parametre(e):
    try:
        return str(e.get_editor_property("parameter_name"))
    except Exception:
        return ""


def arbre(mat, e, profondeur, lignes, vus):
    p = nom_parametre(e)
    texte = f"{'  ' * profondeur}{e.get_class().get_name()}" + (f" « {p} »" if p else "")
    if isinstance(e, unreal.MaterialExpressionTextureBase):
        try:
            t = e.get_editor_property("texture")
            texte += f" [{t.get_name() if t else 'aucune'}]"
        except Exception:
            pass
    if e.get_path_name() in vus:
        lignes.append(texte + " (déjà vu)")
        return
    vus.add(e.get_path_name())
    lignes.append(texte)
    if profondeur >= PROFONDEUR:
        return
    noms = MEL.get_material_expression_input_names(e)
    for i, n in enumerate(MEL.get_inputs_for_material_expression(mat, e)):
        if n:
            lignes.append(f"{'  ' * (profondeur + 1)}<{noms[i] if i < len(noms) else i}>")
            arbre(mat, n, profondeur + 2, lignes, vus)


def valeurs(mi):
    lignes = []
    for genre, noms_de, lire in (
            ("interrupteur", MEL.get_static_switch_parameter_names, MEL.get_material_instance_static_switch_parameter_value),
            ("nombre", MEL.get_scalar_parameter_names, MEL.get_material_instance_scalar_parameter_value),
            ("couleur", MEL.get_vector_parameter_names, MEL.get_material_instance_vector_parameter_value),
            ("texture", MEL.get_texture_parameter_names, MEL.get_material_instance_texture_parameter_value)):
        for n in noms_de(mi):
            v = lire(mi, n)
            if genre == "texture":
                v = v.get_name() if v else "aucune"
            lignes.append(f"  {genre} « {n} » = {v}")
    return lignes


def main():
    for chemin_mere, instances in MERES.items():
        mere = unreal.load_asset(chemin_mere)
        journal(f"{mere.get_name()} : mélange {mere.get_editor_property('blend_mode')}, double face "
                f"{mere.get_editor_property('two_sided')}, seuil du masque {mere.get_editor_property('opacity_mask_clip_value')}")
        for nom_sortie, sortie in SORTIES:
            depart = MEL.get_material_property_input_node(mere, sortie)
            if not depart:
                journal(f"{mere.get_name()} : sortie « {nom_sortie} » : rien de branché")
                continue
            lignes = []
            arbre(mere, depart, 0, lignes, set())
            journal(f"{mere.get_name()} : sortie « {nom_sortie} »\n" + "\n".join(lignes))
        for chemin in instances:
            mi = unreal.load_asset(chemin)
            if not mi:
                journal(f"{chemin} : introuvable")
                continue
            try:
                seuil = mi.get_editor_property("base_property_overrides").get_editor_property("opacity_mask_clip_value")
            except Exception:
                seuil = "?"
            journal(f"{mi.get_name()} (parent {mi.get_editor_property('parent').get_name()}) : seuil {seuil}\n" + "\n".join(valeurs(mi)))
    journal("FIN")


main()
