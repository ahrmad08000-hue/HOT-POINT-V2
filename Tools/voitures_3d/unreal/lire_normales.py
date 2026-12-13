# -*- coding: utf-8 -*-
"""Lecture seule (fiche TC1, 03/12) : pourquoi la tôle lisse de Blender paraît à facettes dans le jeu ; réglages de construction et Nanite
des maillages de la Verdict (StaticMeshEditorSubsystem.get_lod_build_settings ; MeshNaniteSettings, Engine/Classes/Engine/EngineTypes.h)."""
import unreal

SMES = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
for chemin in unreal.EditorAssetLibrary.list_assets("/Game/Vehicules/Modeles3D/Kestrane_Verdict/Kestrane_Verdict_UE/StaticMeshes", recursive=False):
    sm = unreal.EditorAssetLibrary.load_asset(chemin)
    if not isinstance(sm, unreal.StaticMesh) or sm.get_name() not in ("CAISSE", "PORTE_D", "PARECHOC_AR"):
        continue
    b = SMES.get_lod_build_settings(sm, 0)
    ns = sm.get_editor_property("nanite_settings")
    champs = {}
    for c in ("enabled", "keep_percent_triangles", "trim_relative_error", "fallback_percent_triangles", "fallback_relative_error",
              "position_precision", "normal_precision", "fallback_target"):
        try:
            champs[c] = ns.get_editor_property(c)
        except Exception as e:
            champs[c] = "?"
    unreal.log(f"TC1 NANITE {sm.get_name()} lod0_triangles={sm.get_num_triangles(0)} lods={sm.get_num_lods()} recompute_normals={b.recompute_normals} {champs}")
