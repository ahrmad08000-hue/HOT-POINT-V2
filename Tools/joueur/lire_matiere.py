# Session Joueur (TJ1) : LIT (sans rien modifier) le graphe d'une matiere : pour chaque sortie utile, la chaine des noeuds qui la nourrit.
#   chemin dans Saved/Claude/TJ1/lire_matiere.txt ; .\Tools\joueur\lancer_script.ps1 -Nom lire_matiere -Motif "TJ1 MATIERE"
import io

import unreal

MEL = unreal.MaterialEditingLibrary
racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())


def log(t):
    unreal.log_warning("TJ1 MATIERE : " + t)


def decrire(n):
    texte = n.get_class().get_name().replace("MaterialExpression", "")
    for prop in ("parameter_name", "default_value", "r", "constant", "const_a", "const_b", "texture", "sampler_source", "mip_value_mode", "coordinate_index", "u_tiling", "v_tiling",
                 "code", "desc", "exponent", "const_exponent", "min_default", "max_default", "material_function", "input_name", "r_mask", "g_mask", "b_mask", "a_mask", "function_input_name"):
        try:
            v = n.get_editor_property(prop)
        except Exception:
            continue
        if v is None or v == "" or v is False:
            continue
        if isinstance(v, unreal.Object):
            v = v.get_name()
        texte += " %s=%s" % (prop, str(v)[:90])
    return texte


def chaine(mat, n, vus, niveau, sortie=""):
    if n is None or niveau > 14:
        return
    cle = n.get_name()
    log("%s%s%s%s" % ("  " * niveau, ("[%s] " % sortie) if sortie else "", decrire(n), "  (deja vu)" if cle in vus else ""))
    if cle in vus:
        return
    vus.add(cle)
    try:
        entrees = MEL.get_inputs_for_material_expression(mat, n)
        noms = MEL.get_material_expression_input_names(n)
    except Exception:
        entrees, noms = [], []
    for i, e in enumerate(entrees):
        if e is not None:
            chaine(mat, e, vus, niveau + 1, str(noms[i]) if i < len(noms) else "")


for chemin in io.open(racine + "Saved/Claude/TJ1/lire_matiere.txt", encoding="utf-8").read().split():
    mat = unreal.EditorAssetLibrary.load_asset(chemin)
    if not mat:
        log("introuvable : " + chemin)
        continue
    log("##### " + chemin)
    for nom, prop in (("OPACITE", unreal.MaterialProperty.MP_OPACITY), ("EMISSIF", unreal.MaterialProperty.MP_EMISSIVE_COLOR), ("MASQUE", unreal.MaterialProperty.MP_OPACITY_MASK)):
        n = MEL.get_material_property_input_node(mat, prop)
        log("=== %s : %s" % (nom, "rien" if n is None else ""))
        chaine(mat, n, set(), 1)
log("FINI")
