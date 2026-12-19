"""T10 : réglages du ciel du pack et de sa matière ; lecture seule. Écrit Saved/Claude/T10/goodsky.txt."""
import unreal
M = unreal.MaterialEditingLibrary
c = unreal.load_class(None, "/Game/GoodSkyV3/Blueprints/BP_GoodSkyV3.BP_GoodSkyV3_C")
d = unreal.get_default_object(c)
l = []
for n in ("CloudStyle", "SkyTint", "HorizonFalloffMultiplier", "TextureAnimationSpeed", "SunSizeMultiplier", "TimeOfDayHours", "SkyBrightness", "SkyPreset", "CloudCoverage", "SkyEffect"):
    try:
        l.append(f"{n} = {d.get_editor_property(n)}")
    except Exception as e:
        l.append(f"{n} : absent")
for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/GoodSkyV3", True):
    k = str(a.asset_class_path.asset_name)
    l.append(f"{k} {a.package_name}")
    if k in ("Material", "MaterialInstanceConstant"):
        m = a.get_asset()
        i = k != "Material"
        l.append("   S " + ", ".join(f"{s}={(M.get_material_instance_scalar_parameter_value if i else M.get_material_default_scalar_parameter_value)(m, s):.3g}" for s in M.get_scalar_parameter_names(m)))
        l.append("   V " + ", ".join(str(s) for s in M.get_vector_parameter_names(m)))
open(unreal.Paths.project_saved_dir() + "Claude/T10/goodsky.txt", "w", encoding="utf-8").write("\n".join(l))
