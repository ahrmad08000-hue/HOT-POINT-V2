"""TSA-0 (S15) : relevé du contenu par le registre des assets, sans charger les assets (éditeur sans écran).

  python -I Tools/style/lancer.py mesurer_registre      (puis python -I Tools/style/mesurer.py fait le tableau)

Écrit Saved/Claude/S15/registre.json : nombre d'assets par dossier de premier niveau et par classe, textures par taille
(étiquette « Dimensions » du registre), matériaux maîtres (classe Material) par dossier, et les 50 maillages statiques qui ont le
plus de triangles (étiquette « Triangles »). Les étiquettes sont celles que l'éditeur affiche dans le navigateur de contenu
(Texture.cpp et StaticMesh.cpp, GetAssetRegistryTags).
"""
import json
import os

import unreal

SORTIE = os.path.join(unreal.Paths.project_saved_dir(), "Claude", "S15", "registre.json")

registre = unreal.AssetRegistryHelpers.get_asset_registry()
filtre = unreal.ARFilter(package_paths=["/Game"], recursive_paths=True)
assets = registre.get_assets(filtre)

par_dossier, par_classe, textures, materiaux, maillages = {}, {}, {"4096+": 0, "2048": 0, "1024": 0, "512-": 0, "?": 0}, {}, []
tex_dossier = {}
for a in assets:
    chemin = str(a.package_name)
    dossier = chemin.split("/")[2] if chemin.count("/") >= 2 else "(racine)"
    classe = str(a.asset_class_path.asset_name)
    par_dossier[dossier] = par_dossier.get(dossier, 0) + 1
    par_classe[classe] = par_classe.get(classe, 0) + 1
    if classe in ("Texture2D", "TextureCube"):
        dim = str(a.get_tag_value("Dimensions") or "")
        try:
            cote = max(int(float(x)) for x in dim.lower().replace(" ", "").split("x")[:2])
        except ValueError:
            cote = 0
        k = "4096+" if cote >= 4096 else "2048" if cote >= 2048 else "1024" if cote >= 1024 else "512-" if cote > 0 else "?"
        textures[k] += 1
        t = tex_dossier.setdefault(dossier, {"4096+": 0, "2048": 0, "1024": 0, "512-": 0, "?": 0})
        t[k] += 1
    elif classe == "Material":
        materiaux[dossier] = materiaux.get(dossier, 0) + 1
    elif classe == "StaticMesh":
        tri = str(a.get_tag_value("Triangles") or "0").replace(",", "").replace(" ", "")
        try:
            maillages.append((int(float(tri)), chemin))
        except ValueError:
            pass
maillages.sort(reverse=True)
os.makedirs(os.path.dirname(SORTIE), exist_ok=True)
json.dump({"assets": len(assets), "par_dossier": par_dossier, "par_classe": par_classe, "textures": textures,
           "textures_par_dossier": tex_dossier, "materiaux_maitres": materiaux, "maillages_lourds": maillages[:50],
           "maillages": len(maillages)}, open(SORTIE, "w", encoding="utf-8"), indent=1)
unreal.log(f"TSA mesurer_registre : {len(assets)} assets -> {SORTIE}")
