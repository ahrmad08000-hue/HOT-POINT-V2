# TJ1 (14/11) : reglage n° 8 : l'equipement de depart du joueur du pack RPG_Engine. Ce n'est pas un defaut du pack : son joueur demarre
# sans arme parce que l'equipement se choisit d'habitude dans son menu de depart, que notre lancement direct saute.
# Dans BP_RPG_Character (notre copie), composant principal :
#   - StartupWeapon = pistolet + fusil du pack, chacun DEJA CHARGE (champs « munition » et « quantite » de la structure d'arme de depart :
#     sans eux l'arme arrive vide et sans type de munition : compteur 0 / 0, tir impossible, constat du 14/11 a 15 h 50) ;
#   - chaque arme porte son ACCESSOIRE « chargeur » (champ « modifications ») : sans lui le pack refuse de recharger (fonction
#     « AC Reload » : il cherche une modification de type chargeur sur l'arme ; seule exception, le lance-roquettes). Constat du
#     createur a son essai du 14/11 (« recharger ne marche pas »), reproduit sans fenetre : 3 tirs, R, chargeur reste a 9 sur 12 ;
#   - chaque arme porte aussi son VISEUR (accessoire « collimateur » du pack, le point rouge) : dans le pack, le clic droit n'amene
#     l'oeil dans le viseur que si l'arme porte un accessoire de visee ; sans lui on vise seulement par-dessus l'epaule. Demande du
#     createur a son 3e essai (14/11, 15/20) : « lorsqu'on vise on doit pouvoir regarder dans notre reticule, et chaque arme doit
#     avoir son reticule » ;
#   - WeaponInHandsStartup = vrai ; munitions des deux armes ajoutees a StartupInventory (les 4 grenades du pack y restent).
# Revenir en arriere : vider StartupWeapon, WeaponInHandsStartup = faux, retirer les munitions de StartupInventory.
# Sans ecran (Tools/joueur/lancer_script.ps1 -Nom regler_pack_08_kit_depart). Journal : « TJ1 KIT ».
import json
import re

import unreal

from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/RPG_Engine/"
T = R + "World/Blueprints/Data/Assets/Total/"
CLE = "ItemData_2_1B08EA1C498D2D2F82A175B6269A8951"
QTE = "Quantity_5_1F2C83CE4583E150CF755D97E0EFD431"
MUN = "Ammo_19_85BD67344C16564A216E58830227EE8C"
NB = "AmmoQuantity_22_33E56EA74B9CA130658DB7BAED88D9E4"
MOD = "Modifications_24_2EEC656542D9D24EED01DAA100CB7F7B"
# (arme, munition chargee au depart, ligne de Data/Armes.csv qui donne la taille du chargeur : notre regle de jeu)
# Le chargeur est lu dans la fiche de l'arme : celui dont la taille est la plus proche de notre regle, puis regle a cette taille.
# Ordre : l'arme longue d'abord (case 1 de notre interface), l'arme de poing ensuite (case 2).
ARMES = [(T + "Weapons/DA_Rifle_1", T + "Ammo/7mm/DA_Ammo_7mm_Casual", "FUSIL_ASSAUT"), (T + "Weapons/DA_Pistol_1", T + "Ammo/9mm/DA_Ammo_9mm_Casual", "PISTOLET")]
MUNITIONS = [(T + "Ammo/9mm/DA_Ammo_9mm_Casual", 60), (T + "Ammo/7mm/DA_Ammo_7mm_Casual", 120)]


def log(t):
    unreal.log_warning("TJ1 KIT : " + t)


def objet(c):
    return c + "." + c.split("/")[-1]


def lire(o):
    return json.loads(OT.get_properties(o, list(json.loads(OT.list_properties(o)).keys())))


def regle_chargeur(ligne):
    """La taille du chargeur de notre regle de jeu (Data/Armes.csv, colonne « chargeur »)."""
    import csv
    chemin = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Data/Armes.csv"
    with open(chemin, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f):
            if l["Name"] == ligne:
                return int(float(l["chargeur"]))
    raise RuntimeError("ligne %s absente de Data/Armes.csv" % ligne)


def viseur(arme):
    """Le viseur que l'arme accepte : le collimateur (point rouge) d'abord, sinon une lunette ; au format du pack, ou None."""
    clar = unreal.load_asset(lire(unreal.load_asset(arme))["clarification Info"]["refPath"])
    trouves = {}
    for e in lire(clar).get("modification And Sockets", []):
        d = lire(unreal.load_asset(e["modification Data"]["refPath"]))
        prises = lire(unreal.load_asset(e["sockets Container"]["refPath"])).get("sockets Data", [])
        t = str(d.get("type"))
        if prises and t not in trouves:
            trouves[t] = {"modification Data": e["modification Data"], "socket Container": e["sockets Container"], "socket Data": prises[0],
                          "additional Transform": {"location": {"x": 0, "y": 0, "z": 0}, "rotation": {"pitch": 0, "yaw": 0, "roll": 0}, "scale": {"x": 1, "y": 1, "z": 1}}}
    log("%s : accessoires acceptes : %s" % (arme.split("/")[-1], ", ".join(sorted(trouves))))
    return trouves.get("Collimator") or trouves.get("Scope")


def chargeur(arme, cible):
    """Le chargeur que l'arme accepte, le plus proche de `cible` balles, regle a `cible` : (accessoire au format du pack, balles)."""
    clar = unreal.load_asset(lire(unreal.load_asset(arme))["clarification Info"]["refPath"])
    meilleur = (None, 0, None)
    for e in lire(clar).get("modification And Sockets", []):
        donnee = unreal.load_asset(e["modification Data"]["refPath"])
        d = lire(donnee)
        if str(d.get("type")) != "Clip":
            continue
        balles = int(d.get("affected Stat Types And Values", {}).get("Number of Bullets", 0))
        prises = lire(unreal.load_asset(e["sockets Container"]["refPath"])).get("sockets Data", [])
        if prises and (meilleur[0] is None or abs(balles - cible) < abs(meilleur[1] - cible)):
            meilleur = ({"modification Data": e["modification Data"], "socket Container": e["sockets Container"], "socket Data": prises[0],
                         "additional Transform": {"location": {"x": 0, "y": 0, "z": 0}, "rotation": {"pitch": 0, "yaw": 0, "roll": 0}, "scale": {"x": 1, "y": 1, "z": 1}}}, balles, donnee)
    acc, balles, donnee = meilleur
    if acc and balles != cible:
        # la table « statistique -> valeur » du chargeur : la ligne qui vaut `balles` est le nombre de balles (l'autre est la cadence)
        table = donnee.get_editor_property("Affected Stat Types And Values")
        cles = [k for k in table.keys() if int(round(table[k])) == balles]
        if len(cles) != 1:
            raise RuntimeError("%s : ligne du nombre de balles introuvable (%s)" % (donnee.get_name(), str(table)[:200]))
        table[cles[0]] = float(cible)
        donnee.modify()
        donnee.set_editor_property("Affected Stat Types And Values", table)
        relu = lire(donnee)["affected Stat Types And Values"]["Number of Bullets"]
        unreal.EditorAssetLibrary.save_loaded_asset(donnee, False)
        log("%s : %d balles -> %d (notre regle) ; relu : %s" % (donnee.get_name(), balles, cible, relu))
    return acc, cible


sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
lib = unreal.SubobjectDataBlueprintFunctionLibrary
main = unreal.EditorAssetLibrary.load_asset(R + "Character/Blueprints/Components/BP_MainComponent").generated_class()
perso = unreal.EditorAssetLibrary.load_asset(R + "Character/Blueprints/BP_RPG_Character")
vert = False
for c in [a[0] for a in ARMES] + [a[1] for a in ARMES] + [m[0] for m in MUNITIONS]:
    if not unreal.EditorAssetLibrary.does_asset_exist(c):
        log("asset introuvable : " + c)
        perso = None


def composant():
    for h in sub.k2_gather_subobject_data_for_blueprint(perso):
        comp = lib.get_object(sub.k2_find_subobject_data_from_handle(h))
        if comp and unreal.MathLibrary.class_is_child_of(comp.get_class(), main):
            return comp
    return None


if perso:
    comp = composant()
    depart = []
    for arme, munition, ligne in ARMES:
        acc, balles = chargeur(arme, regle_chargeur(ligne))
        if not acc:
            log("aucun chargeur trouve pour " + arme.split("/")[-1])
            continue
        log("%s : chargeur %s, %d balles" % (arme.split("/")[-1], acc["modification Data"]["refPath"].split(".")[-1], balles))
        # le pistolet n a pas de viseur monte : on vise par sa hausse et son guidon (15/11, « chaque arme doit avoir son reticule »)
        mire = viseur(arme) if ligne != "PISTOLET" else None
        if mire:
            log("%s : viseur %s" % (arme.split("/")[-1], mire["modification Data"]["refPath"].split(".")[-1]))
        depart.append({"item Data": {"refPath": objet(arme)}, "modifications": [acc] + ([mire] if mire else []), "ammo": {"refPath": objet(munition)}, "ammo Quantity": balles})
    OT.set_properties(comp, json.dumps({"startupWeapon": depart}))
    comp.set_editor_property("WeaponInHandsStartup", True)
    objets = comp.get_editor_property("StartupInventory")
    deja = [x.export_text() for x in objets]
    for c, q in MUNITIONS:
        if any(c.split("/")[-1] in d for d in deja):
            continue
        n = len(objets)
        objets.resize(n + 1)
        e = objets[n]
        e.import_text('(%s="%s",%s=%d)' % (CLE, objet(c), QTE, q))
        objets[n] = e
    comp.set_editor_property("StartupInventory", objets)
    unreal.BlueprintEditorLibrary.compile_blueprint(perso)
    comp = composant()
    a = [x.export_text() for x in comp.get_editor_property("StartupWeapon")]
    o = [x.export_text() for x in comp.get_editor_property("StartupInventory")]
    for x in a:
        log("arme de depart : " + re.sub(r"/Game/RPG_Engine/World/Blueprints/[\w/]+/", "", x)[:330])
    log("sac de depart : %d lignes ; arme en main au depart = %s" % (len(o), comp.get_editor_property("WeaponInHandsStartup")))
    for x in a:
        log("arme de depart : " + ", ".join(y.split(".")[-1].strip("'\"") for y in re.findall(r"DA_[A-Za-z0-9_]+\.DA_[A-Za-z0-9_]+", x)))
    vert = len(a) == len(ARMES) and all("DA_Ammo_" in x and "DA_CL_Clip" in x and "DA_SD_Clip" in x for x in a)
    if vert:
        unreal.EditorAssetLibrary.save_loaded_asset(perso, False)
        log("BP_RPG_Character enregistre")
log("FINI " + ("vert" if vert else "ROUGE"))
