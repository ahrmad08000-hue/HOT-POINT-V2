"""S9 decor-ville (11/11) : sort des archives .zip fournies (Fab, itch) les seuls fichiers que la carte utilise, chacun dans un
dossier neuf de Saved/Claude/S9/sources/<nom>/ (hors Git). Jamais de .rar (le créateur les ouvre lui-même).

  python -I -B Tools/ville_neuve/preparer_s9.py [--refaire]

Ensuite, dans Blender sans fenêtre : Tools/ville_neuve/blender/textures_s9.py (textures au format de la chaîne :
Saved/Claude/TM3/telechargements/<id>/couleur.jpg, normale_dx.jpg, rugosite.jpg). Fiche : TASKS/TM3-ville-neuve.md, « S9 ».
"""
import os
import shutil
import sys
import zipfile

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(ICI))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S9", "sources")
FAB = os.path.join(os.path.dirname(RACINE), "Telechargements_Fab")
ITCH = os.path.join(os.path.dirname(RACINE), "Telechargements_itch")
MED = "Mediterranean_Ground_and_Walls_33_seamless_textures_v1.zip"

# nom -> (archive, [fichiers voulus dans l'archive])
SOURCES = {
    "conteneur": (os.path.join(FAB, "shipping_container_20ft", "pk16_shipping_container_20ft_fbx.zip"),
                  ["PK16_Shipping_Container_20ft.fbx"]),
    "bitte": (os.path.join(FAB, "tee_mooring_bollard", "pk01_tee_bollard_30t_fbx.zip"), ["PK01_Tee_Bollard_30t.fbx"]),
    "olivier": (os.path.join(FAB, "olive_tree", "olive_tree_source.zip"),
                ["SM_ItalianTress_Olive.FBX", "T_ItalianTress_Olive_D.PNG", "T_ItalianTress_Olive_N.PNG",
                 "T_ItalianTress_Olive_AORM.PNG", "T_ItalianTress_Olivio_Tronco_D.PNG", "T_ItalianTress_Olivio_N.PNG"]),
    "ms_asphalt_road": (os.path.join(FAB, "asphalt_road", "asphalt_road_tigkfb3o_2k.zip"),
                        [f"Asphalt_Road_tigkfb3o_2K_{c}.jpg" for c in ("BaseColor", "Normal", "Roughness", "Displacement")]),
    "ms_stucco_facade": (os.path.join(FAB, "stucco_facade", "stucco_facade_tjmgedhg_2k.zip"),
                         [f"Stucco_Facade_tjmgedhg_2K_{c}.jpg" for c in ("BaseColor", "Normal", "Roughness", "Displacement")]),
    "med": (os.path.join(ITCH, "textures_mediterraneennes", MED),
            [f"1024/med_{n}_1024.png" for n in ("earth_cracked_01", "soil_vineyard_02", "floor_pine_01", "floor_cobble_01",
                                                "floor_flagstone_01", "wall_drystone_02")]),
}


def extraire(nom, archive, voulus, refaire):
    dossier = os.path.join(SORTIE, nom)
    if os.path.isdir(dossier):
        if not refaire:
            return f"{nom} : déjà là"
        shutil.rmtree(dossier)
    os.makedirs(dossier)
    with zipfile.ZipFile(archive) as z:
        noms = set(z.namelist())
        for v in voulus:
            if v not in noms:
                raise RuntimeError(f"{os.path.basename(archive)} : {v} absent")
            cible = os.path.join(dossier, os.path.basename(v))        # aucun chemin de l'archive n'est suivi
            with z.open(v) as src, open(cible, "wb") as dst:
                shutil.copyfileobj(src, dst)
    return f"{nom} : {len(voulus)} fichier(s)"


def main():
    refaire = "--refaire" in sys.argv
    for nom, (archive, voulus) in SOURCES.items():
        print(extraire(nom, archive, voulus, refaire))


if __name__ == "__main__":
    main()
