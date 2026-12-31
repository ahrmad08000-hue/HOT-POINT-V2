"""DA5 : pose dans la carte le gabarit de la grande boutique témoin (cotes : fournil.py). Après boutiques_plan.py,
blender/marche.py, blender/fournil_blocs.py et blender/fournil_decor.py :  python -I Tools/ville_neuve/lancer_unreal.py poser_fournil

  1. refait la matière mère et ses réglages, pose les huit pièces VN_Fournil_*, les objets et leurs lumières ;
  2. remplace les intérieurs, enseignes et terrasses des Halles sans les trois anciennes échoppes ;
  3. ôte la vitrine du passage, deux panneaux de façade côté cour, et cache le décor de café de DA4.
Verrouille (git lfs lock) les fichiers qu'il réécrit et n'enregistre qu'eux. Relançable."""
import math
import os
import subprocess
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
ICI = R + "Tools/ville_neuve"
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import fournil as F  # noqa: E402
import matieres_fournil as M  # noqa: E402
import objets_fournil as O  # noqa: E402
import plan as P  # noqa: E402

C = {"__name__": "construire_fournil", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

FBX = os.path.join(P.RACINE, "Saved", "Claude", "DA5", "fbx")
DA2 = os.path.join(P.RACINE, "Saved", "Claude", "DA2", "fbx")
# (x, d, z au-dessus du sol, candelas, rayon en cm, couleur, ombre). Image A : une lumière chaude et basse, la suspension du
# milieu (avec ombre), le comptoir, la lueur du four ; puis la réserve et l'atelier. HotPointFournil.cpp reprend les mêmes
# places et les mêmes forces.
CHAUD = (255, 208, 168)
LAMPES = ((*F.salle(0.1, 5.4), 2.74, 12, 800, CHAUD, True), (*F.salle(-2.4, 2.8), 2.74, 5, 550, CHAUD, False),
          (*F.salle(1.75, 6.85), 1.30, 5, 320, (255, 128, 52), False), (*F.salle(-1.6, 11.0), 3.2, 6, 450, CHAUD, False),
          (6.4, 3.6, 3.2, 10, 650, CHAUD, False))
# les deux spots sur les étagères du mur de droite, derrière le vendeur : (x, d, z, candelas)
SPOTS = ((*F.salle(-2.9, 3.3), 2.9, 18), (*F.salle(-2.5, 6.3), 2.9, 18))
E = u.EditorAssetLibrary
ACTEURS = u.get_editor_subsystem(u.EditorActorSubsystem)
a_ecrire = []                                  # les paquets à verrouiller puis enregistrer


def noter(t):
    u.log_warning("FOURNIL " + t)


def verrouiller(nom_paquet):
    fichier = u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_content_directory() + nom_paquet[len("/Game/"):])
    fichier += ".uasset"
    if os.path.exists(fichier):
        relatif = os.path.relpath(fichier, P.RACINE).replace("\\", "/")
        r = subprocess.run(["git", "-C", P.RACINE, "lfs", "lock", relatif], capture_output=True, text=True, errors="replace")
        noter(f"verrou {relatif} : {(r.stdout + r.stderr).strip()[:120]}")
        assert os.access(fichier, os.W_OK), relatif


def importer(dossier, nom, solide):
    verrouiller(f"{C['MAILLAGES']}/SM_{nom}")
    sm = C["importer_fbx"](os.path.join(dossier, nom + ".fbx"), C["MAILLAGES"])
    mats = {}
    for s in sm.get_editor_property("static_materials"):
        case = str(s.get_editor_property("material_slot_name")).split(".")[0]
        if E.does_asset_exist(f"{C['MATIERES']}/MI_{case}"):
            mats[case] = u.load_asset(f"{C['MATIERES']}/MI_{case}")
    manque = C["habiller"](sm, mats, solide)
    assert not manque, (nom, manque)
    if nom == "VN_Boutiques":                  # comme poser_marche.py : des centaines de petits objets, Nanite
        ns = sm.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        sm.set_editor_property("nanite_settings", ns)
    assert E.save_loaded_asset(sm, False), nom
    return sm


def retirer_facades(acteur):
    otees = 0
    for nom, xd in F.RETIRER:
        x, y = F.monde(*xd)
        for c in acteur.get_components_by_class(u.InstancedStaticMeshComponent):
            if not c.static_mesh or c.static_mesh.get_name() != "SM_FAC_" + nom:
                continue
            ids = []
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True).translation
                if t.z < 100 and math.hypot(t.x - 100 * x, t.y - 100 * y) < 12:
                    ids.append(i)
            if ids:
                c.modify()
                assert c.remove_instances(ids), nom
                otees += len(ids)
    return otees


def lumiere(par_nom, nom, classe, place, intensite, rayon, couleur, ombre):
    x, d, z = place
    wx, wy = F.monde(x, d)
    pos = u.Vector(100 * wx, 100 * wy, 100 * (F.Z + z))
    a = par_nom.get(nom) or C["finir"](ACTEURS.spawn_actor_from_class(classe, pos), nom)
    a.modify()
    lampe = a.get_component_by_class(u.PointLightComponent)      # le spot en est un aussi
    lampe.modify()
    lampe.set_mobility(u.ComponentMobility.MOVABLE)
    a.set_actor_location(pos, False, True)
    lampe.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
    lampe.set_editor_property("intensity", intensite)
    lampe.set_editor_property("attenuation_radius", rayon)
    lampe.set_editor_property("source_radius", 12.0)
    lampe.set_editor_property("light_color", u.Color(r=couleur[0], g=couleur[1], b=couleur[2], a=255))
    lampe.set_editor_property("cast_shadows", ombre)
    a_ecrire.append(a.get_package())
    return a


def main():
    C["verifier_ecriture"]()
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    par_nom = {a.get_actor_label(): a for a in ACTEURS.get_all_level_actors()}
    M.reglages(C, C["lineaire"], (100 * F.COIN[0], 100 * F.COIN[1], 100 * (F.Z + 0.02)),
               math.degrees(math.atan2(F.U[1], F.U[0])))

    for nom in ("VN_Fournil_Sol", "VN_Fournil_Murs", "VN_Fournil_Plafond", "VN_Fournil_Blocs", "VN_Fournil_Boiseries",
                "VN_Fournil_Suspensions", "VN_Fournil_Four", "VN_Fournil_Decor",
                "VN_Fournil_Etals", "VN_Fournil_Porte", "VN_Fournil_Angles"):
        # toujours à neuf : réimportée par-dessus, une pièce garde ses anciennes matières et une collision périmée
        chemin = f"{C['MAILLAGES']}/SM_{nom}"
        if E.does_asset_exist(chemin):
            verrouiller(chemin)
            assert E.delete_asset(chemin), chemin
        sm = importer(FBX, nom, True)
        if nom not in par_nom:
            par_nom[nom] = C["poser"](sm, nom, True)
        else:
            par_nom[nom].modify()
            par_nom[nom].static_mesh_component.modify()
            assert par_nom[nom].static_mesh_component.set_static_mesh(sm), nom
        a_ecrire.append(par_nom[nom].get_package())

    O.poser(C, par_nom, verrouiller, a_ecrire, FBX)

    for nom in ("Sol", "Mur", "Plafond", "Bloc", "Fonce"):       # les gris du gabarit, qui ne servent plus
        chemin = f"{C['MATIERES']}/MI_VN_Gris_{nom}"
        if E.does_asset_exist(chemin):
            verrouiller(chemin)
            assert E.delete_asset(chemin), chemin

    for i, (x, d, z, intensite, rayon, couleur, ombre) in enumerate(LAMPES):
        lumiere(par_nom, f"VN_Fournil_Lampe_{i + 1}", u.PointLight, (x, d, z), intensite, rayon, couleur, ombre)
    for i, (x, d, z, intensite) in enumerate(SPOTS):
        a = lumiere(par_nom, f"VN_Fournil_Spot_{i + 1}", u.SpotLight, (x, d, z), intensite, 600, CHAUD, False)
        vers_droite = math.degrees(math.atan2(F.U[1], F.U[0])) + F.ANGLE_SALLE + 180   # vers le mur de droite de la salle
        a.set_actor_rotation(u.Rotator(roll=0, pitch=-55, yaw=vers_droite), False)
        lampe = a.get_component_by_class(u.SpotLightComponent)
        lampe.set_editor_property("inner_cone_angle", 32.0)
        lampe.set_editor_property("outer_cone_angle", 58.0)

    for nom in ("VN_Salles", "VN_Boutiques", "VN_Enseignes", "VN_Terrasses"):
        assert nom in par_nom, nom
        uasset = os.path.join(P.RACINE, "Content", "VilleNeuve", "Maillages", f"SM_{nom}.uasset")
        if os.path.getmtime(os.path.join(DA2, nom + ".fbx")) > os.path.getmtime(uasset):     # sinon rien n'a changé
            importer(DA2, nom, nom != "VN_Boutiques")

    facades = par_nom["VN_Fac_Halles"]
    verrouiller(facades.get_package().get_name())
    facades.modify()
    n = retirer_facades(facades)
    noter(f"pièces de façade ôtées : {n}")
    a_ecrire.append(facades.get_package())

    cafe = par_nom.get("VN_DA4_Cafe")
    if cafe:
        verrouiller(cafe.get_package().get_name())
        cafe.modify()
        cafe.set_actor_hidden_in_game(True)
        cafe.static_mesh_component.modify()
        cafe.static_mesh_component.set_visibility(False)
        a_ecrire.append(cafe.get_package())

    for p in a_ecrire:
        noter("acteur " + p.get_name())
    assert u.EditorLoadingAndSavingUtils.save_packages(a_ecrire, False)
    noter("FOURNIL POSE")


main()
