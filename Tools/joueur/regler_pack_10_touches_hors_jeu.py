# Session Joueur (TJ1), reglage n° 10 : les pouvoirs et outils du pack qui ne sont pas notre jeu n'ont plus de touche.
# Demande du chef (revue du 14/11 au soir) : pour l'essai du createur, cacher ce qui n'est pas notre jeu (« odorat »...).
# Le pack RPG_Engine est un jeu de role : odorat, telekinesie, teleportation, visions nocturne et thermique, scanner, soin de groupe,
# appat, ordres d'escouade, danse, sauvegarde. POINT CHAUD est un jeu de braquage en parties de 40 minutes : ces actions n'y existent
# pas, et plusieurs partagent une touche utile (V = type de munition ET odorat ; B = epaule ET appat ; clic = tir ET teleportation).
# On retire seulement leurs TOUCHES dans le contexte d'entrees du pack (IMC_RPG_Engine) : rien n'est supprime, les graphes restent,
# et une touche se remet en une ligne. Les actions gardees ne changent pas. Sans danger si rejoue.
import unreal

CONTEXTE = "/Game/RPG_Engine/Inputs/IMC_RPG_Engine"
HORS_JEU = ["IA_Smell", "IA_Telekinesis", "IA_Telekinesis_FastPush", "IA_Telekinesis_ThrowableScanProps",
            "IA_Teleport_Close", "IA_Teleport_Open_1", "IA_Teleport_Open_2", "IA_NightVision", "IA_ThermalVision",
            "IA_ScanCustom", "IA_ScanEverything", "IA_HealAround", "IA_ThrowBaiter", "IA_Squad", "IA_Dance", "IA_Save",
            # TAB = camera des voitures du pack (sans effet a pied) : hors jeu (14/11, 3e essai) ; le panneau de developpement
            # que TAB ouvrait aussi est debranche par corriger_pack_14_panneau_tab.py
            "IA_ToggleCamera"]


def log(m):
    unreal.log_warning("TJ1 REGLAGE 10 : " + m)


def liaisons(imc):
    return list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings"))


imc = unreal.EditorAssetLibrary.load_asset(CONTEXTE)
vert = False
if not imc:
    log("contexte d'entrees introuvable")
else:
    avant = liaisons(imc)
    actions = {}
    for m in avant:
        a = m.get_editor_property("action")
        if a:
            actions[a.get_name()] = a
    retirees = []
    for nom in HORS_JEU:
        if nom in actions:
            imc.unmap_all_keys_from_action(actions[nom])
            retirees.append(nom)
    apres = liaisons(imc)
    restantes = sorted(set(m.get_editor_property("action").get_name() for m in apres if m.get_editor_property("action")) & set(HORS_JEU))
    log("liaisons : %d avant, %d apres ; touches retirees a %d actions : %s" % (len(avant), len(apres), len(retirees), ", ".join(retirees) or "aucune (deja fait)"))
    if restantes:
        log("encore liees : %s" % ", ".join(restantes))
    else:
        if retirees:
            unreal.EditorAssetLibrary.save_loaded_asset(imc, False)
            log("IMC_RPG_Engine enregistre")
        vert = True
log("FINI " + ("vert" if vert else "ROUGE"))
