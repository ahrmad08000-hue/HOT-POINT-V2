"""04.5 — exécuter dans le MCP de la copie de travail, Ville Neuve ouverte.
Verrouiller les trois BP avant. Verrouiller ensuite les paquets renvoyés par
poser() et appeler enregistrer() dans le même éditeur. Aucun autre paquet sauvé.
"""
import csv
from pathlib import Path
import unreal as u

DOSSIER = "/Game/Lieux/Superette"
CARTE = "/Game/VilleNeuve/L_VilleNeuve"
CODES = ("SUPERETTE_1", "SUPERETTE_2", "SUPERETTE_3")


def creer_bp(nom, parent, **valeurs):
    chemin = DOSSIER + "/" + nom
    if u.EditorAssetLibrary.does_asset_exist(chemin):
        bp = u.load_asset(chemin)
    else:
        fabrique = u.BlueprintFactory()
        fabrique.set_editor_property("parent_class", parent)
        bp = u.AssetToolsHelpers.get_asset_tools().create_asset(nom, DOSSIER, u.Blueprint, fabrique)
    assert bp, chemin
    assert u.BlueprintEditorLibrary.compile_blueprint(bp), chemin
    classe = bp.generated_class()
    defaut = u.get_default_object(classe)
    for propriete, valeur in valeurs.items():
        defaut.set_editor_property(propriete, valeur)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False), chemin
    return classe


def boutiques():
    monde = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert monde.get_path_name().split(".")[0] == CARTE
    return [a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
            if isinstance(a, u.HotPointSuperette) and str(a.get_editor_property("code_lieu")) in CODES]


def poser():
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem)
    poses = {str(a.get_editor_property("code_lieu")): a for a in boutiques()}
    contact = creer_bp("BP_ContactPorte", u.HotPointCapteurMagasin, dispositif="CONTACT_PORTE")
    camera = creer_bp("BP_CameraFixe", u.HotPointCapteurMagasin, dispositif="CAMERA_FIXE")
    classe = creer_bp("BP_Superette", u.HotPointSuperette, contact=contact, camera=camera)
    fichier = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Data/VilleNeuve/Lieux_VilleNeuve.csv"
    with fichier.open(encoding="utf-8-sig", newline="") as entree:
        for ligne in csv.DictReader(entree):
            code = ligne["Name"]
            if code not in CODES:
                continue
            p = u.Vector(*(float(ligne[axe + "_m"]) * 100 for axe in "xyz"))
            r = u.Rotator(yaw=float(ligne["lacet_deg"]))
            a = poses.get(code) or acteurs.spawn_actor_from_class(classe, p, r)
            a.set_actor_location_and_rotation(p, r, False, True)
            a.set_editor_property("code_lieu", code)
            a.set_editor_property("contact", contact)
            a.set_editor_property("camera", camera)
            assert a.get_editor_property("camera") == camera and a.get_editor_property("contact") == contact
            a.set_editor_property("is_spatially_loaded", False)
            a.set_actor_label("Marché Soleil - " + code)
    return [p.get_name() for p in paquets()]


def paquets():
    magasins = boutiques()
    assert len(magasins) == len(CODES)
    paquets_acteurs = [a.get_package() for a in magasins]
    assert all(p.get_name().lower().startswith("/game/__externalactors__/villeneuve/l_villeneuve/") for p in paquets_acteurs)
    return paquets_acteurs


def enregistrer():
    return u.EditorLoadingAndSavingUtils.save_packages(paquets(), False)
