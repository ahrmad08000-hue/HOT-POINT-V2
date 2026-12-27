"""Copies des matières de tenue qui n'acceptent pas la corpulence (27/12), à lancer dans l'éditeur ouvert, par le MCP :

  python -I -B Tools/mcp_unreal.py 18765 "D:/Hot Point/HotPoint" Tools/personnages/matieres_morph.py

Un joueur mince ou fort déforme sa tenue (« morph »). Dans le jeu, une matière sans la case « MorphTargets » est remplacée par le gris du
moteur : la tenue des packs était grise. Les originaux des packs ne changent pas : leurs matières sont copiées dans
/Game/Personnages/Materiaux/Tenue, case cochée, et Data/Personnages/MatieresCopies.csv dit au jeu laquelle remplace laquelle.
Nos propres matières sont corrigées sur place. Relancer après l'ajout d'une pièce de tenue. Résultat : Saved/Claude/matieres_morph.txt
"""
import csv
import glob
import re

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ICI, NOUS = "/Game/Personnages/Materiaux/Tenue", "/Game/Personnages/Materiaux/"
ML, EAL = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary
dit, copies = [], {}


def chemin(a):
    return a.get_path_name().split(".")[0]


def accepte(m):
    return m.get_base_material().get_editor_property("used_with_morph_targets")


def cocher(m):
    m.set_editor_property("used_with_morph_targets", True)
    ML.recompile_material(m)
    dit.append("coché %s : %s" % (chemin(m), EAL.save_loaded_asset(m, False)))


def corriger(m):
    """La matière à mettre à la place de m : elle-même si elle est à nous ou déjà bonne, sinon sa copie."""
    c = chemin(m)
    if c in copies:
        return copies[c]
    if accepte(m):
        return m
    parent = None if isinstance(m, unreal.Material) else corriger(m.get_editor_property("parent"))
    if c.startswith(NOUS):
        cible = m
    else:
        but = "%s/%s" % (ICI, m.get_name())
        cible = unreal.load_asset(but) if EAL.does_asset_exist(but) else EAL.duplicate_asset(c, but)
        copies[c] = cible
    if parent is None:
        cocher(cible)
    else:
        ML.set_material_instance_parent(cible, parent)
        ML.update_material_instance(cible)
        dit.append("%s <- %s : %s" % (chemin(cible), chemin(parent), EAL.save_loaded_asset(cible, False)))
    return cible


trouves = set()
for f in glob.glob(RACINE + "Data/Personnages/*.csv"):
    if not f.endswith("MatieresCopies.csv"):
        trouves |= set(re.findall(r"/Game/[A-Za-z0-9_/\-]+", open(f, encoding="utf-8").read()))
for c in sorted(trouves):
    a = unreal.load_asset(c)
    if isinstance(a, unreal.SkeletalMesh):
        for s in a.materials:
            if s.material_interface:
                corriger(s.material_interface)
    elif isinstance(a, unreal.MaterialInterface):
        corriger(a)
with open(RACINE + "Data/Personnages/MatieresCopies.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["Name", "copie"])
    for c, m in sorted(copies.items()):
        w.writerow([c, chemin(m)])
open(RACINE + "Saved/Claude/matieres_morph.txt", "w", encoding="utf-8").write("\n".join(dit + ["FIN %d copies" % len(copies)]))
