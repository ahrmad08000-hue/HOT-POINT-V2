# -*- coding: utf-8 -*-
"""Textures des voitures (fiche TC1, « Textures », 30/11) : mesure, puis fusion des doublons des voitures légères.
Lancé par : python -I Tools/voitures_3d/lancer_unreal_tc1.py textures_voitures   avec TC1_TEX=mesurer | fusionner  [TC1_ETIQUETTE=avant]

mesurer   : chaque texture de /Game/Vehicules/Modeles3D : taille du fichier, taille en px (Texture2D.Blueprint_GetSizeX/Y), plafond
            (max_texture_size), lod_bias, réglage (compression_settings, srgb) ; total par voiture ; écrit
            Saved/Claude/TC1/textures_3011/mesure_<etiquette>.txt. Plafonds (ordre du chef) : 2048 carrosserie des 20 jouables, 1024 rares
            et légères, 512 petites pièces : signalés « AU-DESSUS ».
fusionner : légères seulement. Une image du fichier d'import (Saved/Claude/TC1/textures_3011/images_legeres.json, Tools/voitures_3d/
            images_legeres.py) a donné plusieurs textures (T_X, T_X1, T_X2…, et une copie dans le dossier de la roue). Groupe = même
            image d'origine ET même réglage (normale ou couleur, srgb) ; on garde celle du dossier de la caisse au nom le plus court ;
            les autres : copie du fichier en quarantaine (D:\\Hot Point\\HorsProjet\\quarantaine_3011\\textures_legeres\\), puis
            EditorAssetLibrary.ConsolidateAssets (EditorAssetLibrary.h:104-110 : les matières pointent vers celle gardée, les autres
            sont effacées, les matières enregistrées).
"""
import json
import os
import re
import shutil

import unreal

RACINE = os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
EAL = unreal.EditorAssetLibrary
BASE = "/Game/Vehicules/Modeles3D"
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TC1", "textures_3011")
QUARANTAINE = r"D:\Hot Point\HorsProjet\quarantaine_3011\textures_legeres"
os.makedirs(SORTIE, exist_ok=True)
lignes = []


def fichier(chemin):
    return os.path.join(RACINE, "Content", chemin[len("/Game/"):].split(".")[0].replace("/", os.sep) + ".uasset")


def textures(dossier):
    out = []
    for a in EAL.list_assets(dossier, recursive=True, include_folder=False):
        d = EAL.find_asset_data(a)
        if str(d.asset_class_path.asset_name) == "Texture2D":
            out.append(str(d.package_name))
    return out


def voiture_de(chemin):
    p = chemin[len(BASE) + 1:].split("/")
    return "Legeres/" + p[1] if p[0] == "Legeres" else p[0]


def mesurer():
    etiquette = os.environ.get("TC1_ETIQUETTE", "mesure")
    jouables = set()
    with open(os.path.join(RACINE, "Data", "VoituresJouables.csv"), encoding="utf-8") as f:
        for i, l in enumerate(f):
            if i:
                jouables.add(l.split(",")[1])
    par_voiture = {}
    for c in sorted(textures(BASE)):
        t = EAL.load_asset(c)
        sx, sy = t.blueprint_get_size_x(), t.blueprint_get_size_y()
        ko = os.path.getsize(fichier(c)) / 1024 if os.path.exists(fichier(c)) else 0
        v = voiture_de(c)
        plafond = 2048 if v in jouables else 1024
        if "Plaque" in c or "Logo" in c or "Inscription" in c:
            plafond = 512
        dessus = "AU-DESSUS" if max(sx, sy) > plafond and not (0 < t.get_editor_property("max_texture_size") <= plafond) else ""
        par_voiture.setdefault(v, [0, 0.0])
        par_voiture[v][0] += 1
        par_voiture[v][1] += ko
        lignes.append(f"T {c} | {sx}x{sy} | {ko:.0f} Ko | max={t.get_editor_property('max_texture_size')} lod={t.get_editor_property('lod_bias')}"
                      f" | {t.get_editor_property('compression_settings')} srgb={t.get_editor_property('srgb')} | plafond {plafond} {dessus}")
    total = 0.0
    for v, (n, ko) in sorted(par_voiture.items(), key=lambda kv: -kv[1][1]):
        total += ko
        lignes.append(f"V {v} | {n} textures | {ko / 1024:.1f} Mo")
    lignes.append(f"TOTAL {sum(n for n, _ in par_voiture.values())} textures | {total / 1024:.1f} Mo")
    with open(os.path.join(SORTIE, f"mesure_{etiquette}.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lignes))


def fusionner():
    images = json.load(open(os.path.join(SORTIE, "images_legeres.json"), encoding="utf-8"))
    os.makedirs(QUARANTAINE, exist_ok=True)
    for nom, ims in images.items():
        groupes = {}
        for c in textures(f"{BASE}/Legeres/{nom}"):
            court = c.rsplit("/", 1)[1]
            base = next((b for b in ims if court == b or re.fullmatch(re.escape(b) + r"\d+", court)), None)
            if base is None:
                lignes.append(f"SEULE {c} (pas une image du fichier)")
                continue
            t = EAL.load_asset(c)
            cle = (base, str(t.get_editor_property("compression_settings")), bool(t.get_editor_property("srgb")))
            groupes.setdefault(cle, []).append(c)
        for cle, membres in groupes.items():
            if len(membres) < 2:
                continue
            membres.sort(key=lambda c: ("/Caisse/" not in c, len(c.rsplit("/", 1)[1]), c))
            garde, autres = membres[0], membres[1:]
            for c in autres:
                src = fichier(c)
                dst = os.path.join(QUARANTAINE, nom, os.path.relpath(src, os.path.join(RACINE, "Content")))
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                shutil.copy2(src, dst)
            ok = EAL.consolidate_assets(EAL.load_asset(garde), [EAL.load_asset(c) for c in autres])
            lignes.append(f"FUSION {nom} {cle[0]} ({cle[1]}, srgb={cle[2]}) : garde {garde} <- {len(autres)} : {'ok' if ok else 'ECHEC'} : "
                          + ", ".join(a.rsplit('/', 1)[1] for a in autres))
        EAL.save_directory(f"{BASE}/Legeres/{nom}", only_if_is_dirty=True, recursive=True)
    restes = [c for c in textures(f"{BASE}/Legeres") if not EAL.find_package_referencers_for_asset(c)]
    lignes.append(f"SANS RENVOI apres fusion : {len(restes)} {restes[:20]}")
    with open(os.path.join(SORTIE, "fusion.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lignes))


if os.environ.get("TC1_TEX") == "fusionner":
    fusionner()
else:
    mesurer()
