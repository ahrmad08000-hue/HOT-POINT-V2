"""TP1, tâche 1 : inventaire des packs pour la personnalisation des joueurs (Python d'Unreal, sans écran).

Lancé par : python -I Tools/personnages/lancer.py inventaire
Sorties (Saved/Claude/TP1/) :
  - squelettes.csv : position de repos (espace du personnage) des os communs, pour le meneur actuel (Quinn), Manny, le corps du pack
    police et celui du pack soldat ; écart à chaque meneur possible, en cm (vérification 1 de la méthode : ≤ 2 cm sur tronc et membres
    → Leader Pose direct ; sinon « Retarget Pose From Mesh ») ;
  - pieces.csv : chaque pièce de Data/Personnages/Pieces.csv : se charge ?, squelette, nombre de points, taille ;
  - matieres.csv : les emplacements de matière de chaque maillage (nom, matière d'origine) ;
  - tetes.txt : la tête « European » et la tête « Afro » du pack police sont-elles le même maillage (même nombre de points, même taille) ?
Rien n'est enregistré dans le projet : les acteurs posés pour la mesure sont retirés, la carte n'est pas sauvegardée.
"""
import csv
import os

import unreal

RACINE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TP1")
os.makedirs(SORTIE, exist_ok=True)

CORPS = {
    "quinn_meneur_actuel": "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple",
    "manny": "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple",
    "police_corps": "/Game/Modular_Police/Mesh/Male/Body_Modules/European/SKM_Body_Full",
    "soldat_corps": "/Game/Soldier_03/Mesh/SK_Soldier_03_Body",
}
MENEURS = ("quinn_meneur_actuel", "manny")
OS = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head",
      "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
      "thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r"]
TETES = ("/Game/Modular_Police/Mesh/Male/Body_Modules/European/SKM_Head",
         "/Game/Modular_Police/Mesh/Male/Body_Modules/Afro/SKM_Head_Afro")
SEUIL_CM = 2.0
# les pièces de corps du pack police en peau « Afro » (leurs matières donnent les textures foncées)
AUTRES_CORPS = [f"/Game/Modular_Police/Mesh/Male/Body_Modules/Afro/{n}" for n in
                ("SKM_Torso_Afro", "SKM_FullHands_Afro", "SKM_Legs_Afro", "SKM_Feet_Afro", "SKM_UnderPants_Afro", "SKM_Body_Full_Afro")]


def journal(texte):
    unreal.log("TP1 inventaire : " + texte)


def acteur_de_mesure(maillage):
    """Un acteur temporaire portant ce maillage, en pose de repos ; renvoie (acteur, composant)."""
    sous = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    acteur = sous.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
    composant = acteur.skeletal_mesh_component
    composant.set_skeletal_mesh_asset(maillage)
    return acteur, composant


def positions_os(chemin):
    maillage = unreal.load_asset(chemin)
    if not maillage:
        journal(f"ERREUR maillage introuvable : {chemin}")
        return {}
    acteur, composant = acteur_de_mesure(maillage)
    resultat = {}
    for nom in OS:
        if composant.get_bone_index(nom) >= 0:
            t = composant.get_socket_transform(nom, unreal.RelativeTransformSpace.RTS_COMPONENT)
            resultat[nom] = t.translation
    unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(acteur)
    return resultat


def ecart(a, b):
    return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5


def mesure_maillage(chemin):
    """(se charge, squelette, nombre de points du LOD 0, taille x, y, z en cm)."""
    maillage = unreal.load_asset(chemin.split(".")[0]) if chemin else None
    if not maillage:
        return (False, "", 0, 0, 0, 0)
    squelette = maillage.skeleton.get_path_name() if maillage.skeleton else ""
    r = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        maillage, unreal.DynamicMesh(), unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    # Geometry Script rend (maillage, issue) : on garde le maillage (comme Tools/pnj/poids_unreal.py)
    dyn = r[0] if isinstance(r, tuple) else r
    points = unreal.GeometryScript_MeshQueries.get_vertex_count(dyn)
    boite = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(dyn)
    taille = boite.max - boite.min
    return (True, squelette, points, round(taille.x, 1), round(taille.y, 1), round(taille.z, 1))


def main():
    # 1. les squelettes (vérification 1)
    poses = {nom: positions_os(chemin) for nom, chemin in CORPS.items()}
    with open(os.path.join(SORTIE, "squelettes.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        entete = ["os"]
        for nom in CORPS:
            entete += [f"{nom}_x", f"{nom}_y", f"{nom}_z"]
        for pack in ("police_corps", "soldat_corps"):
            for meneur in MENEURS:
                entete.append(f"ecart_{pack}_vs_{meneur}_cm")
        w.writerow(entete)
        pires = {}
        for nom_os in OS:
            ligne = [nom_os]
            for nom in CORPS:
                p = poses[nom].get(nom_os)
                ligne += [round(p.x, 2), round(p.y, 2), round(p.z, 2)] if p else ["", "", ""]
            for pack in ("police_corps", "soldat_corps"):
                for meneur in MENEURS:
                    a, b = poses[pack].get(nom_os), poses[meneur].get(nom_os)
                    e = round(ecart(a, b), 2) if a and b else ""
                    ligne.append(e)
                    if e != "":
                        cle = (pack, meneur)
                        if e > pires.get(cle, (0, ""))[0]:
                            pires[cle] = (e, nom_os)
            w.writerow(ligne)
    for (pack, meneur), (e, nom_os) in sorted(pires.items()):
        verdict = "Leader Pose direct" if e <= SEUIL_CM else "Retarget Pose From Mesh"
        journal(f"squelette {pack} contre {meneur} : pire écart {e} cm ({nom_os}) -> {verdict}")

    # 2. les pièces du tableau
    chemin_csv = os.path.join(RACINE, "Data", "Personnages", "Pieces.csv")
    with open(chemin_csv, encoding="utf-8") as f:
        pieces = list(csv.DictReader(f))
    with open(os.path.join(SORTIE, "pieces.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["piece", "emplacement", "se_charge", "squelette", "points", "taille_x_cm", "taille_y_cm", "taille_z_cm", "maillage"])
        for p in pieces:
            mesure = mesure_maillage(p["maillage"])
            w.writerow([p["Name"], p["emplacement"], *mesure, p["maillage"]])
            if not mesure[0]:
                journal(f"ERREUR pièce {p['Name']} : maillage introuvable {p['maillage']}")

    # 3. les emplacements de matière de chaque pièce et des corps (la peau sera remplacée seulement dans son emplacement, tâche 5)
    with open(os.path.join(SORTIE, "matieres.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["maillage", "index", "emplacement", "matiere"])
        chemins = [p["maillage"] for p in pieces] + list(CORPS.values()) + list(TETES) + AUTRES_CORPS
        vues = set()
        for chemin in chemins:
            maillage = unreal.load_asset(chemin.split(".")[0])
            if not maillage:
                continue
            for i, m in enumerate(maillage.materials):
                w.writerow([chemin, i, str(m.material_slot_name), m.material_interface.get_path_name() if m.material_interface else ""])
                if m.material_interface:
                    vues.add(m.material_interface)
    # les textures de chaque matière (pour la matière de peau : textures « European » et « Afro », relief, rugosité)
    mel = unreal.MaterialEditingLibrary
    with open(os.path.join(SORTIE, "matieres_textures.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["matiere", "parent", "parametre", "texture"])
        for mi in sorted(vues, key=lambda x: x.get_path_name()):
            if not isinstance(mi, unreal.MaterialInstanceConstant):
                continue
            parent = mi.parent.get_path_name() if mi.parent else ""
            for nom in mel.get_texture_parameter_names(mi):
                tex = mel.get_material_instance_texture_parameter_value(mi, nom)
                w.writerow([mi.get_path_name(), parent, str(nom), tex.get_path_name() if tex else ""])

    # 4. les deux têtes du pack police
    a, b = mesure_maillage(TETES[0]), mesure_maillage(TETES[1])
    meme = a[2] == b[2] and all(abs(x - y) < 0.5 for x, y in zip(a[3:], b[3:]))
    texte = (f"tête European : {a[2]} points, {a[3:]} cm\ntête Afro : {b[2]} points, {b[3:]} cm\n"
             f"même maillage (points et taille) : {'oui' if meme else 'non'}\n")
    with open(os.path.join(SORTIE, "tetes.txt"), "w", encoding="utf-8") as f:
        f.write(texte)
    journal(texte.replace("\n", " ; "))
    journal("fin")


main()
