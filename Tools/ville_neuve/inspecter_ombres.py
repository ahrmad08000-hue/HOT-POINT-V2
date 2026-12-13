"""Pourquoi la ville neuve n'a plus d'ombres portées (juges des tours 23-24 ; les photos de TM3d en avaient, plus depuis
l'habillage du 05/11 au soir) : lit dans L_VilleNeuve les réglages réels du soleil, de la lumière du ciel, de l'étalonnage et
de HotPointCiel, et les variables d'ombres du moteur. Rien n'est modifié. Écrit Saved/Claude/TM3/inspecter_ombres.txt.
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py inspecter_ombres`.
"""
import os

import unreal

CARTE = "/Game/VilleNeuve/L_VilleNeuve"
SORTIE = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "TM3", "inspecter_ombres.txt")


def props(objet, noms):
    sortie = []
    for n in noms:
        try:
            sortie.append(f"  {n} = {objet.get_editor_property(n)}")
        except Exception as e:  # noqa: BLE001
            sortie.append(f"  {n} : ({str(e)[:60]})")
    return sortie


def main():
    lignes = []
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(CARTE)
    acteurs = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    lumieres = [a for a in acteurs if isinstance(a, unreal.DirectionalLight)]
    lignes.append(f"lumières directionnelles : {[str(a.get_actor_label()) for a in lumieres]}")
    for a in lumieres:
        c = a.get_component_by_class(unreal.DirectionalLightComponent)
        lignes.append(f"{a.get_actor_label()} rotation {a.get_actor_rotation()}")
        lignes += props(c, ["mobility", "intensity", "cast_shadows", "cast_dynamic_shadows", "cast_static_shadows",
                            "affects_world", "dynamic_shadow_distance_movable_light", "dynamic_shadow_cascades",
                            "atmosphere_sun_light", "atmosphere_sun_light_index", "light_source_angle",
                            "cast_cloud_shadows", "shadow_amount", "use_ray_traced_distance_field_shadows",
                            "contact_shadow_length", "forward_shading_priority", "visible"])
    for a in acteurs:
        if isinstance(a, unreal.SkyLight):
            c = a.get_component_by_class(unreal.SkyLightComponent)
            lignes.append(f"{a.get_actor_label()} (lumière du ciel)")
            lignes += props(c, ["intensity", "real_time_capture", "cast_shadows", "source_type", "lower_hemisphere_is_black"])
        if str(a.get_actor_label()).startswith("VN_Ciel_Meteo"):
            lignes.append(f"{a.get_actor_label()} (HotPointCiel)")
            lignes += props(a, ["lux_soleil", "heure_de_depart", "soleil", "lumiere_ciel"])
        if isinstance(a, unreal.PostProcessVolume):
            s = a.get_editor_property("settings")
            lignes.append(f"{a.get_actor_label()} (étalonnage), infini : {a.get_editor_property('unbound')}")
            lignes += props(s, ["override_auto_exposure_method", "auto_exposure_method", "override_local_exposure_shadow_contrast_scale",
                                "local_exposure_shadow_contrast_scale", "override_local_exposure_highlight_contrast_scale",
                                "local_exposure_highlight_contrast_scale", "override_dynamic_global_illumination_method",
                                "override_lumen_skylight_leaking", "lumen_skylight_leaking", "override_indirect_lighting_intensity",
                                "indirect_lighting_intensity"])
    for v in ("r.Shadow.Virtual.Enable", "r.ShadowQuality", "sg.ShadowQuality", "r.Shadow.CSM.MaxCascades",
              "r.Shadow.DistanceScale", "r.Shadow.MaxResolution", "r.Shadow.RadiusThreshold", "r.MegaLights.EnableForProject",
              "r.MegaLights.Allow", "r.Lumen.DiffuseIndirect.Allow", "r.ContactShadows", "r.DistanceFieldShadowing"):
        try:
            lignes.append(f"{v} = {unreal.SystemLibrary.get_console_variable_float_value(v)}")
        except Exception as e:  # noqa: BLE001
            lignes.append(f"{v} : ({str(e)[:60]})")
    os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
    with open(SORTIE, "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    unreal.log("TM3 inspecter_ombres : " + SORTIE)


main()
