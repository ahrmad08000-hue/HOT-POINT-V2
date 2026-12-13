"""Relevé des matières de feuillage des arbres posés par la carte (S15, 13/11 ; ordre du chef : feuillage en masses simples aux
couleurs franches). Lecture seule : rien n'est modifié ni enregistré.

  python -I Tools/style/lancer.py lire_arbres     -> journal Saved/Claude/S15/lire_arbres.log (lignes « ARBRE »)
"""
import unreal

ARBRES = ["/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_01", "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_02",
          "/Game/City/Assets/Foliage/MM00293-Tree_Kit/SM_MM00293-Tree_03_Var2",
          "/Game/CityStreets/Meshes/Foliage/Trees/SM_BeechTree01", "/Game/CityStreets/Meshes/Foliage/Trees/SM_BeechTree02",
          "/Game/CityStreets/Meshes/Foliage/Trees/SM_BeechTree03",
          "/Game/DZ_Assets/DZ_Trees/Meshes/Cork_Oak/SM_Cork_Oak_1", "/Game/DZ_Assets/DZ_Trees/Meshes/Aspen/SM_Columnar_Aspen_1"]
MEL = unreal.MaterialEditingLibrary


def log(t):
    unreal.log("ARBRE " + t)


for chemin in ARBRES:
    sm = unreal.load_asset(chemin)
    if not sm:
        log(f"{chemin} : introuvable")
        continue
    b = sm.get_bounding_box()
    log(f"{chemin} : boîte {b.min} {b.max} nanite={sm.get_editor_property('nanite_settings').enabled}")
    for i, s in enumerate(sm.static_materials):
        m = s.material_interface
        if not m:
            continue
        base = m.get_base_material() if hasattr(m, "get_base_material") else m
        mode = base.get_editor_property("blend_mode") if base else None
        modele = base.get_editor_property("shading_model") if base else None
        clip = base.get_editor_property("opacity_mask_clip_value") if base else None
        log(f"  [{i}] {s.material_slot_name} {m.get_path_name()} parent={base.get_path_name() if base else ''} {mode} {modele} "
            f"seuil={clip}")
        if isinstance(m, unreal.MaterialInstance):
            for p in m.get_editor_property("texture_parameter_values"):
                t = p.parameter_value
                log(f"      tex {p.parameter_info.name} = {t.get_path_name() if t else ''}")
            for p in m.get_editor_property("vector_parameter_values"):
                log(f"      vec {p.parameter_info.name} = {p.parameter_value}")
        try:
            for n in MEL.get_texture_parameter_names(base):
                log(f"      param-tex-parent {n}")
        except Exception as e:
            log(f"      (noms : {e})")
log("FIN")
