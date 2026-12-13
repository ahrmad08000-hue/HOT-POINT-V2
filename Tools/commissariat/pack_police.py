"""Pack du poste de police (QAPoliceStation) dans Unreal 5.8 : fiche TASKS/T08c-commissariat.md, élément E18.

Lancé dans Unreal par Tools/commissariat/lancer.py (jamais à la main) ; la commande est dans sys.argv[1] :
  reparer     matières de base dont la texture par défaut manque : texture d'une de leurs instances
  verifier    chaque asset de /Game/QAPoliceStation se charge ; chaque dépendance existe
  tailles     MaxTextureSize de chaque texture = densité d'UV mesurée par le moteur x 10,24 px/cm (première personne),
              puissance de 2 supérieure, au moins 256, au plus la taille actuelle ; relancer ne change plus rien
  vignettes   exporte en .tga les textures à regarder qui n'ont pas d'image source lisible (liste A_VOIR)
  repeindre   réimporte les images de Saved/Claude/Commissariat/repeint/<Texture>.png à la place des textures d'origine,
              et renomme SM_Rubik_sCube en SM_CubeCasseTete
Règle du créateur pour ce pack : aucun .rar, aucun fichier texte du pack lu, aucune recherche de provenance.
Rapports : Saved/Claude/Commissariat/pack_<commande>.json ; lignes « COMMISSARIAT » dans le journal d'Unreal.
"""
import json
import math
import os
import sys

import unreal

RACINE_PACK = "/Game/QAPoliceStation"
PX_PAR_CM = 10.24          # première personne : Maxon, Cinema 4D, « Texel Density » (étude du commissariat [90]) ; GD l.29
TAILLE_MIN = 256
PROJET = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SORTIE = os.path.join(PROJET, "Saved", "Claude", "Commissariat")
REPEINT = os.path.join(SORTIE, "repeint")
A_VOIR = ["T_Banner_bc", "T_CapSheriff_bc", "T_CapSheriffA_bc", "T_Rubik_sCube_bc", "T_BottleWater_bc", "T_CoffeeToGo_bc",
          "T_CaseFile_bc", "T_Decal_bc", "T_Frame_bc"]
RENOMMER = {"SM_Rubik_sCube": "SM_CubeCasseTete"}

ACTIFS = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
REGISTRE = unreal.AssetRegistryHelpers.get_asset_registry()


def note(texte):
    unreal.log("COMMISSARIAT " + texte)


def ecrire(nom, donnees):
    os.makedirs(SORTIE, exist_ok=True)
    with open(os.path.join(SORTIE, f"pack_{nom}.json"), "w", encoding="utf-8") as f:
        json.dump(donnees, f, ensure_ascii=False, indent=1)


def paquet(chemin_objet):
    return chemin_objet.split(".")[0]


def tous():
    return [paquet(c) for c in ACTIFS.list_assets(RACINE_PACK, True, False)]


def options_dures():
    o = unreal.AssetRegistryDependencyOptions()
    o.set_editor_property("include_hard_package_references", True)
    o.set_editor_property("include_soft_package_references", False)
    o.set_editor_property("include_searchable_names", False)
    o.set_editor_property("include_soft_management_references", False)
    o.set_editor_property("include_hard_management_references", False)
    return o


def dependances(pq):
    r = REGISTRE.get_dependencies(pq, options_dures())
    if isinstance(r, tuple):                          # (succès, liste) selon la version de l'enveloppe Python
        r = next((x for x in r if not isinstance(x, bool)), [])
    return [str(d) for d in (r or [])]


def existe(pq):
    if pq.startswith("/Script/"):
        return True                                   # classe du moteur ou du projet
    return len(REGISTRE.get_assets_by_package_name(pq) or []) > 0


def objets(pq):
    """Les objets que le registre connaît dans le paquet (leur nom n'est pas toujours celui du fichier)."""
    return [str(a.asset_name) for a in (REGISTRE.get_assets_by_package_name(pq) or [])]


def charger(pq):
    noms = objets(pq) or [pq.rsplit("/", 1)[1]]
    return ACTIFS.load_asset(pq + "." + noms[0])


def classe(pq):
    a = REGISTRE.get_assets_by_package_name(pq) or []
    return str(a[0].asset_class_path.asset_name) if a else ""


def referents(pq):
    o = options_dures()
    r = REGISTRE.get_referencers(pq, o)
    if isinstance(r, tuple):
        r = next((x for x in r if not isinstance(x, bool)), [])
    return [str(x) for x in (r or [])]


def verifier():
    paquets = tous()
    refuses, manquants, classes = [], [], {}
    for pq in paquets:
        obj = charger(pq)
        if obj is None:
            refuses.append({"paquet": pq, "objets_du_registre": objets(pq), "utilise_par": referents(pq)})
            continue
        c = obj.get_class().get_name()
        classes[c] = classes.get(c, 0) + 1
        for d in dependances(pq):
            if not existe(d):
                manquants.append([pq, d])
    ecrire("verifier", {"assets": len(paquets), "refuses": refuses, "dependances_manquantes": manquants, "classes": classes})
    note(f"verifier : {len(paquets)} assets, {len(refuses)} refusés, {len(manquants)} dépendances manquantes")
    # un objet refusé que rien n'utilise ne bloque pas la suite (il est seulement listé) ; une dépendance manquante, si
    return not manquants and all(not r["utilise_par"] for r in refuses)


DEFAUTS = {"Normal": "/Engine/EngineMaterials/DefaultNormal.DefaultNormal",
           "Color": "/Engine/EngineResources/DefaultTexture.DefaultTexture"}


def reparer():
    """Matières de base du pack dont la texture par défaut vient d'un autre pack absent (/Game/QA_Office) : on y met la
    texture qu'une de leurs instances utilise pour le même paramètre (même type d'échantillonnage), sinon celle du moteur."""
    bib = unreal.MaterialEditingLibrary
    corriges, erreurs = [], {}
    for pq in tous():
        if classe(pq) != "Material":
            continue
        if all(existe(d) for d in dependances(pq)):
            continue
        mat = charger(pq)
        enfants = [r for r in referents(pq) if classe(r) == "MaterialInstanceConstant"]
        for ex in bib.get_material_expressions(mat):
            try:
                tex = ex.get_editor_property("texture")
            except Exception:
                continue
            if tex is not None:
                continue
            try:
                param = ex.get_editor_property("parameter_name")
            except Exception:
                param = None
            remplacant = None
            for e in enfants if param else []:
                v = bib.get_material_instance_texture_parameter_value(charger(e), param)
                if v is not None:
                    remplacant = v
                    break
            if remplacant is None:
                genre = str(ex.get_editor_property("sampler_type")).split(".")[-1].split(":")[0].upper()
                remplacant = ACTIFS.load_asset(DEFAUTS["Normal" if "NORMAL" in genre else "Color"])
            ex.set_editor_property("texture", remplacant)
            corriges.append([pq.rsplit("/", 1)[1], str(param), remplacant.get_path_name()])
        e = bib.recompile_material(mat)
        if e:
            erreurs[pq] = [str(x) for x in e]
        ACTIFS.save_loaded_asset(mat, False)
    ecrire("reparer", {"textures_remplacees": corriges, "erreurs_de_compilation": erreurs})
    note(f"reparer : {len(corriges)} textures par défaut remplacées, {len(erreurs)} matières en erreur")
    return not erreurs


def textures_de(pq, vus=None):
    """Les textures (paquets) qu'utilise une matière, en suivant ses parents (dépendances dures du registre)."""
    vus = set() if vus is None else vus
    if pq in vus:
        return set()
    vus.add(pq)
    trouve = set()
    for d in dependances(pq):
        donnees = REGISTRE.get_assets_by_package_name(d) or []
        for a in donnees:
            classe = str(a.asset_class_path.asset_name)
            if classe in ("Texture2D", "TextureCube"):
                trouve.add(d)
            elif classe.startswith("Material"):
                trouve |= textures_de(d, vus)
    return trouve


def puissance2(x):
    return 1 << max(0, math.ceil(math.log2(max(1.0, x))))


def tailles():
    besoin, inconnus = {}, set()
    for pq in tous():
        donnees = REGISTRE.get_assets_by_package_name(pq) or []
        if not any(str(a.asset_class_path.asset_name) == "StaticMesh" for a in donnees):
            continue
        sm = charger(pq)
        if sm is None:
            continue
        for emplacement in sm.get_editor_property("static_materials"):
            mi = emplacement.get_editor_property("material_interface")
            if mi is None:
                continue
            uv = emplacement.get_editor_property("uv_channel_data")
            densites = list(uv.get_editor_property("local_uv_densities"))
            d0 = densites[0] if densites else 0.0     # 0 : densité jamais calculée (MeshUVChannelInfo.h l.47)
            for t in textures_de(paquet(mi.get_path_name())):
                if not t.startswith(RACINE_PACK):
                    continue
                if d0 <= 0:
                    inconnus.add(t)
                else:
                    besoin[t] = max(besoin.get(t, 0.0), d0 * PX_PAR_CM)
    changes, gardes, avant, apres = [], [], 0, 0
    for pq in sorted(set(besoin) | inconnus):
        nom = pq.rsplit("/", 1)[1]
        tex = charger(pq)
        if not isinstance(tex, unreal.Texture2D):
            continue
        cote = max(tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
        actuel = tex.get_editor_property("max_texture_size") or cote
        actuel = min(actuel, cote)
        if pq in inconnus or pq not in besoin:
            cible = actuel
            gardes.append([nom, cote, "densité inconnue"])
        else:
            cible = min(cote, max(TAILLE_MIN, puissance2(besoin[pq])))
        avant += actuel * actuel
        apres += min(actuel, cible) * min(actuel, cible)
        if cible < actuel:
            tex.set_editor_property("max_texture_size", cible)
            ACTIFS.save_loaded_asset(tex, True)
            changes.append([nom, actuel, cible, round(besoin[pq])])
    # mémoire : 1 octet par pixel au plus (BC3, BC5, BC7) et un tiers de plus pour les niveaux de détail
    mo = lambda px: round(px * 4 / 3 / 1048576)
    ecrire("tailles", {"px_par_cm": PX_PAR_CM, "changees": changes, "gardees": gardes,
                       "memoire_mo_avant": mo(avant), "memoire_mo_apres": mo(apres)})
    note(f"tailles : {len(changes)} textures réduites, {len(gardes)} gardées ; mémoire au plus {mo(avant)} -> {mo(apres)} Mo")
    return True


def chemin_texture(nom):
    for pq in tous():
        if pq.rsplit("/", 1)[1] == nom:
            return pq
    return None


def vignettes():
    dossier = os.path.join(SORTIE, "vignettes")
    os.makedirs(dossier, exist_ok=True)
    faites = []
    for nom in A_VOIR:
        pq = chemin_texture(nom)
        if pq is None:
            note(f"vignettes : {nom} absente")
            continue
        tache = unreal.AssetExportTask()
        tache.set_editor_property("object", ACTIFS.load_asset(pq + "." + nom))
        tache.set_editor_property("filename", os.path.join(dossier, nom + ".tga"))
        tache.set_editor_property("automated", True)
        tache.set_editor_property("prompt", False)
        tache.set_editor_property("replace_identical", True)
        if unreal.Exporter.run_asset_export_task(tache):
            faites.append(nom)
    ecrire("vignettes", {"exportees": faites})
    note(f"vignettes : {len(faites)} sur {len(A_VOIR)}")
    return True


def repeindre():
    faites, absentes = [], []
    if os.path.isdir(REPEINT):
        taches = []
        for f in sorted(os.listdir(REPEINT)):
            if not f.lower().endswith(".png"):
                continue
            nom = f[:-4]
            pq = chemin_texture(nom)
            if pq is None:
                absentes.append(nom)
                continue
            t = unreal.AssetImportTask()
            t.set_editor_property("filename", os.path.join(REPEINT, f))
            t.set_editor_property("destination_path", pq.rsplit("/", 1)[0])
            t.set_editor_property("destination_name", nom)
            t.set_editor_property("replace_existing", True)
            t.set_editor_property("replace_existing_settings", False)   # garde sRGB, compression et MaxTextureSize
            t.set_editor_property("automated", True)
            t.set_editor_property("save", True)
            taches.append(t)
            faites.append(nom)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)
    renommes = []
    for ancien, nouveau in RENOMMER.items():
        pq = chemin_texture(ancien)
        if pq is not None:
            dest = pq.rsplit("/", 1)[0] + "/" + nouveau
            if ACTIFS.rename_asset(pq, dest):
                renommes.append([ancien, nouveau])
    ecrire("repeindre", {"reimportees": faites, "sans_texture": absentes, "renommes": renommes})
    note(f"repeindre : {len(faites)} réimportées, {len(absentes)} sans texture, {len(renommes)} renommés")
    return not absentes


COMMANDES = {"reparer": reparer, "verifier": verifier, "tailles": tailles, "vignettes": vignettes, "repeindre": repeindre}

for _c in (sys.argv[1:] or ["verifier"]):
    if not COMMANDES[_c]():
        unreal.log_error(f"COMMISSARIAT ERREUR {_c} : voir Saved/Claude/Commissariat/pack_{_c}.json")
        break
