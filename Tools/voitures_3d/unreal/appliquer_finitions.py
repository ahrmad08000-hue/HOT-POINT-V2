"""Après verrouillage LFS, TC2_LISTE = fichier de chemins Git des vitrages et carrosseries à convertir.
python -I Tools/voitures_3d/lancer_unreal_tc1.py appliquer_finitions --rendu
TC2_MAITRES_SEULS=1 pour régénérer uniquement les quatre matériaux communs.
"""
import os

import unreal as u

os.environ["TC1_SANS_MAIN"] = "1"
import importer_voitures as iv
import finition as f


def convertir():
    verres = []
    peintures = {}
    if os.environ.get("TC2_MAITRES_SEULS") != "1":
        with open(os.environ["TC2_LISTE"], encoding="utf-8-sig") as src:
            for brut in src:
                chemin = brut.strip()
                if not chemin.startswith("Content/Vehicules/Modeles3D/") or not chemin.endswith(".uasset"):
                    raise ValueError(chemin)
                asset = u.load_asset("/Game/" + chemin[8:-7])
                if not isinstance(asset, u.MaterialInstanceConstant):
                    raise TypeError(chemin)
                parent = asset.get_editor_property("parent").get_name()
                if asset.get_name().lower() == "glass" and parent in ("M_GLTF", "M_GLTF_HotPoint", "M_VitrageVoiture"):
                    verres.append(asset)
                elif parent == "M_CirculationCaisse" and asset.get_name().endswith("_Caisse"):
                    peintures[asset.get_name()[3:-7]] = asset
                else:
                    raise ValueError((chemin, parent))
        if set(peintures) != set(f.PALETTE):
            raise ValueError(set(peintures) ^ set(f.PALETTE))
    iv.matiere_peinture()
    iv.matiere_detail()
    iv.matiere_circulation_caisse()
    verre = f.vitrage()
    for nom, asset in peintures.items():
        f.couleur_rue(asset, nom)
    for asset in verres:
        f.poser_verre(asset, verre)
    for asset in list(peintures.values()) + verres:
        if not f.E.save_loaded_asset(asset, False):
            raise RuntimeError(asset.get_name())
    if os.environ.get("TC2_FANAL") == "1":
        sm = u.load_asset("/Game/Vehicules/Modeles3D/Volute_Fanal/Volute_Fanal_UE/StaticMeshes/CAISSE")
        ns = sm.get_editor_property("nanite_settings")
        if ns.get_editor_property("enabled"):
            ns.set_editor_property("enabled", False)
            sm.set_editor_property("nanite_settings", ns)
            if not f.E.save_loaded_asset(sm, False):
                raise RuntimeError(sm.get_path_name())
    u.log(f"TC2 4 maîtres, {len(peintures)} teintes, {len(verres)} vitrages enregistrés")


convertir()
