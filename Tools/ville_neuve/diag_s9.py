"""S9 (11/11) : diagnostic des feuilles de nos arbres (lancer_unreal.py diag_s9, sans écran) : réglages des textures et de la
matière des feuilles, et des maillages d'arbres, écrits dans Saved/Claude/S9/diag_s9.txt. Rien n'est enregistré."""
import os

import unreal

import plan as P

EAL = unreal.EditorAssetLibrary
lignes = []
for chemin in ("/Game/VilleNeuve/Textures/T_Feuille_Large", "/Game/VilleNeuve/Textures/T_Feuille_Aiguilles",
               "/Game/Fab_VilleNeuve/Textures/T_ItalianTress_Olive_D"):
    t = EAL.load_asset(chemin)
    if t is None:
        lignes.append(f"{chemin} : absente")
        continue
    vals = {}
    for p in ("srgb", "compression_settings", "do_scale_mips_for_alpha_coverage", "alpha_coverage_thresholds", "never_stream",
              "mip_gen_settings", "lod_group", "lod_bias", "max_texture_size", "compression_no_alpha", "filter"):
        try:
            vals[p] = t.get_editor_property(p)
        except Exception as e:  # noqa: BLE001
            vals[p] = f"? {e}"
    lignes.append(f"{chemin} : {vals}")
for chemin in ("/Game/VilleNeuve/Materiaux/M_VN_Feuillage_Carte", "/Game/VilleNeuve/Materiaux/MI_VN_Feuille_Large",
               "/Game/VilleNeuve/Materiaux/MI_VN_Feuille_Aiguilles"):
    m = EAL.load_asset(chemin)
    if m is None:
        lignes.append(f"{chemin} : absente")
        continue
    if isinstance(m, unreal.Material):
        lignes.append(f"{chemin} : blend {m.get_editor_property('blend_mode')}, clip {m.get_editor_property('opacity_mask_clip_value')}, "
                      f"deux faces {m.get_editor_property('two_sided')}")
    else:
        tex = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(m, "Texture")
        lignes.append(f"{chemin} : parent {m.get_editor_property('parent').get_path_name()}, Texture {tex.get_path_name() if tex else None}")
for chemin in ("/Game/VilleNeuve/Modeles/SM_VN_Arbre_Feuillu", "/Game/VilleNeuve/Modeles/SM_VN_Arbre_Platane"):
    sm = EAL.load_asset(chemin)
    if sm is None:
        lignes.append(f"{chemin} : absent")
        continue
    ns = sm.get_editor_property("nanite_settings")
    mats = [str(s.get_editor_property("material_slot_name")) + "=" + (s.get_editor_property("material_interface").get_path_name()
            if s.get_editor_property("material_interface") else "None") for s in sm.get_editor_property("static_materials")]
    lignes.append(f"{chemin} : nanite {ns.get_editor_property('enabled')}, forme {ns.get_editor_property('shape_preservation')}, "
                  f"garder {ns.get_editor_property('keep_percent_triangles')}, matières {mats}")
sortie = os.path.join(os.path.dirname(P.SORTIE), "S9", "diag_s9.txt")
with open(sortie, "w", encoding="utf-8") as f:
    f.write("\n".join(lignes) + "\n")
unreal.log("S9 diag : " + " | ".join(lignes))
