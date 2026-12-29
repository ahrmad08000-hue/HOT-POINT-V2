"""DA5 : pose dans la carte le gabarit de la grande boutique témoin (cotes : fournil.py). Après boutiques_plan.py,
blender/marche.py et blender/fournil_blocs.py :  python -I Tools/ville_neuve/lancer_unreal.py poser_fournil

  1. pose VN_Fournil_Sol, _Murs, _Plafond, _Blocs (matières grises) et leurs lampes ;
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
import plan as P  # noqa: E402

C = {"__name__": "construire_fournil", "__file__": ICI + "/construire.py"}
exec(compile(open(ICI + "/construire.py", encoding="utf-8").read().split("\ntry:\n    main()")[0], ICI + "/construire.py", "exec"), C)

FBX = os.path.join(P.RACINE, "Saved", "Claude", "DA5", "fbx")
DA2 = os.path.join(P.RACINE, "Saved", "Claude", "DA2", "fbx")
GRIS = {"Gris_Sol": 0.13, "Gris_Mur": 0.42, "Gris_Plafond": 0.55, "Gris_Bloc": 0.24, "Gris_Fonce": 0.06}
# (x, d, z au-dessus du sol, candelas, rayon en cm) : la salle, l'arrière-boutique et le passage
LAMPES = ((2.5, 3.0, 3.4, 90, 800), (-2.5, 7.0, 3.4, 90, 800), (5.0, 7.5, 3.4, 90, 800), (7.5, 11.7, 3.2, 40, 500),
          (11.7, 6.5, 3.4, 40, 700))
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


def matieres():
    ML = u.MaterialEditingLibrary
    base = u.load_asset(f"{C['MATIERES']}/M_VN_Base")
    for nom, v in GRIS.items():
        mi = C["charger_ou_creer"](f"MI_VN_{nom}", C["MATIERES"], u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ML.set_material_instance_parent(mi, base)
        ML.set_material_instance_vector_parameter_value(mi, "Couleur", u.LinearColor(v, v, v, 1))
        ML.set_material_instance_scalar_parameter_value(mi, "Lumiere", 0.04)
        ML.set_material_instance_scalar_parameter_value(mi, "Rugosite", 0.8)
        assert E.save_loaded_asset(mi, False), nom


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


def main():
    C["verifier_ecriture"]()
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(C["CARTE"])
    par_nom = {a.get_actor_label(): a for a in ACTEURS.get_all_level_actors()}
    matieres()

    for nom in ("VN_Fournil_Sol", "VN_Fournil_Murs", "VN_Fournil_Plafond", "VN_Fournil_Blocs"):
        sm = importer(FBX, nom, True)
        if nom not in par_nom:
            par_nom[nom] = C["poser"](sm, nom, True)
            a_ecrire.append(par_nom[nom].get_package())

    for i, (x, d, z, intensite, rayon) in enumerate(LAMPES):
        nom = f"VN_Fournil_Lampe_{i + 1}"
        wx, wy = F.monde(x, d)
        pos = u.Vector(100 * wx, 100 * wy, 100 * (F.Z + z))
        a = par_nom.get(nom) or C["finir"](ACTEURS.spawn_actor_from_class(u.PointLight, pos), nom)
        a.modify()
        lampe = a.get_component_by_class(u.PointLightComponent)
        lampe.modify()
        lampe.set_mobility(u.ComponentMobility.MOVABLE)
        a.set_actor_location(pos, False, True)
        lampe.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        lampe.set_editor_property("intensity", intensite)
        lampe.set_editor_property("attenuation_radius", rayon)
        lampe.set_editor_property("source_radius", 30.0)
        lampe.set_editor_property("light_color", u.Color(r=255, g=232, b=202, a=255))
        lampe.set_editor_property("cast_shadows", False)
        a_ecrire.append(a.get_package())

    for nom in ("VN_Salles", "VN_Boutiques", "VN_Enseignes", "VN_Terrasses"):
        assert nom in par_nom, nom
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
