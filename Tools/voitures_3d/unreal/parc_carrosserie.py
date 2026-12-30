"""Reconstruire uniquement les deux surfaces du parc après verrouillage LFS."""
import os
import sys
import unreal as u
sys.path.insert(0, os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), "Tools", "voitures_3d", "unreal"))
os.environ["TC1_SANS_MAIN"] = "1"
import importer_voitures as iv

for construire, nom in ((iv.matiere_peinture, "M_LaqueParc"), (iv.matiere_detail, "M_GarnitureParc")):
    surface = construire(nom)
    assert surface.get_editor_property("two_sided")
    u.log_warning("TC1 surface enregistrée " + surface.get_path_name())
