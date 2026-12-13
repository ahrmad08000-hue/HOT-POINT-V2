# -*- coding: utf-8 -*-
"""Diagnostic de l'import (notre chaîne, fiche TC1) : noms des emplacements de matière et des matières de quelques morceaux importés.
Lancé par : python -I Tools/voitures_3d/lancer_unreal_tc1.py lire_matieres"""
import os

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
EAL = unreal.EditorAssetLibrary
lignes = []
# TC1_LIRE=Nom1,Nom2 : tous les morceaux de ces voitures (30/11, Kestrane Verdict) ; sans : quelques morceaux de deux voitures
LIRE = [x for x in os.environ.get("TC1_LIRE", "").split(",") if x]
for nom in LIRE or ("Kestrane_Vigie", "Volute_Boucle"):
    for a in EAL.list_assets(f"/Game/Vehicules/Modeles3D/{nom}", recursive=True, include_folder=False):
        d = EAL.find_asset_data(a)
        if str(d.asset_class_path.asset_name) != "StaticMesh":
            continue
        n = str(d.asset_name)
        if not LIRE and (not any(k in n for k in ("CAISSE", "RAMPE", "PORTE_G")) or "VITRE" in n):
            continue
        sm = EAL.load_asset(a)
        if LIRE:
            lignes.append(f"{nom} {n} | triangles={sm.get_num_triangles(0)} | uv={unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).get_num_uv_channels(sm, 0)}")
        for e in sm.get_editor_property("static_materials"):
            mi = e.get_editor_property("material_interface")
            lignes.append(f"{nom} {n} | emplacement={e.get_editor_property('material_slot_name')} | matiere={mi.get_name() if mi else None} | chemin={mi.get_path_name() if mi else None}")
with open(os.path.join(RACINE, "Saved", "Claude", "TC1", "lire_matieres.txt"), "w", encoding="utf-8") as f:
    f.write("\n".join(lignes))
