"""S10 (police jouable, 11/11) : la 3e étape de la méthode de corpulence de TP1 (Tools/personnages/morphs.py, recopiée), pour les
SEULES pièces de police ajoutées par S10 (liste NOUVELLES) : les copies des autres pièces ne sont ni rouvertes ni réenregistrées.
Avant : python -I Tools/personnages/lancer.py sortir_maillages, puis Blender : Tools/personnages/corpulence.py (TP1, inchangés).

  python -I Tools/police/lancer.py morphs_joueurs

Texte de TP1 : écrit les morphs Corpulence_Fort et Corpulence_Mince dans une COPIE de chaque pièce (Python d'Unreal,
sans écran). Le pack n'est jamais modifié : la copie va dans /Game/Personnages/Pieces/<PIECE>/, et Data/Personnages/Pieces.csv
pointe ensuite vers elle (colonne « maillage », réécrite par ce script).


Pour chaque pièce : le maillage dynamique de la copie (mêmes numéros de points que l'étape 1, sortir_maillages.py), ses points
déplacés de Saved/Claude/TP1/corpulence/deplacements/<PIECE>.json, puis CopyMorphTargetToSkeletalMesh
(Plugins/Runtime/GeometryScripting/.../MeshAssetFunctions.h:433-447), morph remplacé s'il existe.
"""
import csv
import io
import json
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DEPLACEMENTS = os.path.join(RACINE, "Saved", "Claude", "TP1", "corpulence", "deplacements")
MAILLAGES = os.path.join(RACINE, "Saved", "Claude", "TP1", "corpulence", "maillages")
PIECES_CSV = os.path.join(RACINE, "Data", "Personnages", "Pieces.csv")
DESTINATION = "/Game/Personnages/Pieces"
EAL = unreal.EditorAssetLibrary
MORPHS = (("fort", "Corpulence_Fort"), ("mince", "Corpulence_Mince"))
# les pièces de police ajoutées par S10 à Data/Personnages/Pieces.csv (police jouable) ; la chemise à manches courtes est écartée
# (11/11) : règle de TP1 « manches longues », le bras du corps resterait sous la manche
NOUVELLES = {"GILET_SERVICE_POLICE", "DOS_POLICE", "CEINTURE_POLICE", "BERET_POLICE", "KEPI_POLICE",
             "CASQUETTE_POLICE_SOUPLE"}


def premier(r, type_):
    return next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, type_))


def copie_de(nom_piece, chemin_objet):
    """La copie de la pièce dans /Game/Personnages/Pieces/<PIECE>/ (créée si besoin) ; renvoie son chemin d'objet."""
    paquet = chemin_objet.split(".")[0]
    nom_asset = paquet.rsplit("/", 1)[1]
    if paquet.startswith(DESTINATION + "/"):
        return chemin_objet                     # déjà une copie
    cible = f"{DESTINATION}/{nom_piece}/{nom_asset}"
    if not EAL.does_asset_exist(cible):
        if not EAL.duplicate_asset(paquet, cible):
            raise RuntimeError(f"ERREUR TP1 copie impossible : {paquet} -> {cible}")
        # enregistrée tout de suite : une pièce sans forme n'est pas réenregistrée plus loin (casquette, moustache le 06/11)
        EAL.save_asset(cible, only_if_is_dirty=False)
    return f"{cible}.{nom_asset}"


# 0,05 cm (et non 0,01 de TP1) : le béret bouge de 0,01 cm au plus, forme qu'Unreal juge vide et refuse (11/11) ; ½ mm est invisible
SEUIL_VIDE_CM = 0.05


def amplitude(liste):
    return max((abs(v[0]) + abs(v[1]) + abs(v[2]) for v in liste), default=0.0)


def ecrire_morphs(chemin_objet, deplacements, reference):
    skm = unreal.load_asset(chemin_objet.split(".")[0])
    for cle, nom_morph in MORPHS:
        if amplitude(deplacements[cle]) < SEUIL_VIDE_CM:
            continue   # une forme vide est refusée par Unreal (« la cible de morphose est vide »)
        m = premier(unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
            skm, unreal.DynamicMesh(), unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()),
            unreal.DynamicMesh)
        pos = list(unreal.GeometryScript_List.convert_vector_list_to_array(
            premier(unreal.GeometryScript_MeshQueries.get_all_vertex_positions(m, False), unreal.GeometryScriptVectorList)))
        d = deplacements[cle]
        if len(d) != len(pos):
            raise RuntimeError(f"ERREUR TP1 {chemin_objet} : {len(pos)} points dans Unreal, {len(d)} déplacements (relancer l'étape 1)")
        # mêmes points, dans le même ordre, qu'à la sortie des maillages (sinon les déplacements iraient aux mauvais points)
        ecart = max(abs(p.x - r[0]) + abs(p.y - r[1]) + abs(p.z - r[2]) for p, r in zip(pos, reference))
        if ecart > 0.01:
            raise RuntimeError(f"ERREUR TP1 {chemin_objet} : points différents de la sortie (écart {ecart:.3f} cm) : relancer l'étape 1")
        neufs = [unreal.Vector(p.x + v[0], p.y + v[1], p.z + v[2]) for p, v in zip(pos, d)]
        unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(m, unreal.GeometryScript_List.convert_array_to_vector_list(neufs))
        options = unreal.GeometryScriptCopyMorphTargetToAssetOptions()
        options.set_editor_property("overwrite_existing_target", True)
        options.set_editor_property("emit_transaction", False)
        r = unreal.GeometryScript_AssetUtils.copy_morph_target_to_skeletal_mesh(m, skm, nom_morph, options, unreal.GeometryScriptMeshWriteLOD())
        issue = next((x for x in (r if isinstance(r, tuple) else ()) if isinstance(x, unreal.GeometryScriptOutcomePins)), None)
        if issue is not None and issue != unreal.GeometryScriptOutcomePins.SUCCESS:
            raise RuntimeError(f"ERREUR TP1 morph {nom_morph} refusé pour {chemin_objet} ({issue})")
    EAL.save_asset(chemin_objet.split(".")[0], only_if_is_dirty=False)


def main():
    with open(PIECES_CSV, encoding="utf-8") as f:
        texte = f.read()
    lignes = list(csv.DictReader(io.StringIO(texte)))
    colonnes = texte.splitlines()[0].split(",")
    faites = 0
    for ligne in lignes:
        if ligne["Name"] not in NOUVELLES:
            continue
        faites += 1
        fichier = os.path.join(DEPLACEMENTS, ligne["Name"] + ".json")
        if not os.path.exists(fichier):
            raise RuntimeError(f"ERREUR TP1 déplacements absents pour {ligne['Name']} (relancer corpulence.py)")
        with open(fichier, encoding="utf-8") as f:
            deplacements = json.load(f)
        copie = copie_de(ligne["Name"], ligne["maillage"])
        ligne["maillage"] = copie
        if max(amplitude(deplacements["fort"]), amplitude(deplacements["mince"])) < SEUIL_VIDE_CM:
            # la pièce ne bouge pas avec la corpulence (casquette, moustache : zone de la tête) : copie sans morph
            unreal.log(f"TP1 morphs : {ligne['Name']} -> {copie} (aucune forme)")
            continue
        with open(os.path.join(MAILLAGES, ligne["Name"] + ".json"), encoding="utf-8") as f:
            reference = json.load(f)["points"]
        ecrire_morphs(copie, deplacements, reference)
        unreal.log(f"TP1 morphs : {ligne['Name']} -> {copie}")
    sortie = io.StringIO()
    w = csv.DictWriter(sortie, fieldnames=colonnes, lineterminator="\n")
    w.writeheader()
    w.writerows(lignes)
    with open(PIECES_CSV, "w", encoding="utf-8", newline="") as f:
        f.write(sortie.getvalue())
    if faites != len(NOUVELLES):
        raise RuntimeError(f"ERREUR S10 : {faites} pièces nouvelles trouvées dans Pieces.csv sur {len(NOUVELLES)}")
    unreal.log(f"S10 morphs : fin ({faites} pièces) ; Data/Personnages/Pieces.csv pointe vers les copies (relancer Atelier.CreerTablesPersonnages)")


try:
    main()
except Exception:
    import traceback
    unreal.log_error("S10 ERREUR morphs : " + traceback.format_exc())
finally:
    unreal.SystemLibrary.quit_editor()
