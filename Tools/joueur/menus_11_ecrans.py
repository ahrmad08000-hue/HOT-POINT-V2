# Session Joueur (TJ1), pack de menus du createur (Content/UltimateMenu, copie hors Git), correction n° 11 : SES ECRANS DE PAUSE ET DE
# REGLAGES DEVIENNENT LES NOTRES (decision du createur, 14/11, 22 h 35 : son pack de menus pour les reglages).
# Le pack livre des ecrans d'exemple (faux defis du jour, reglages de demonstration qui n'agissent sur rien). On garde ses ecrans, ses
# boutons et ses barres de reglage, tels qu'il les dessine, et on y met NOTRE contenu, en francais :
#   - pause  : Reprendre, Reglages, Quitter le jeu (les faux defis, « Save Game », « World Map », « Inventory » et les boutons de
#              demonstration sont retires) ;
#   - reglages : Jeu, Touches, Son, Image, Retour ;
#   - page Touches : 18 fonctions du joueur (Player/HotPointTouches.h), un bouton par fonction qui porte le nom de sa touche ; un clic,
#                puis la nouvelle touche ; un bouton pour remettre les touches d'origine. Le pack reglait les anciennes touches du
#                moteur (que le joueur n'utilise pas) : ses barres de touche sont remplacees par des barres a un bouton ;
#   - page Image : mode de fenetre, resolution, echelle, limite d'images, synchro verticale ; qualite generale et huit qualites ;
#   - page Jeu : Vue (3e / 1re personne), Champ de vision, Sensibilite de la souris, Inverser la vue verticale ;
#   - page Son : Volume general (pas de volume « effets » tant que les sons n'ont pas de familles : voir plus bas).
# Chaque barre nommee « HP_<Cle> » est reliee a notre reglage <Cle> par notre code (UHotPointMenusPack::BrancherPanneau, appele a la
# construction du panneau) : une seule source pour les valeurs. Sauvegardes : Saved/Claude/TJ1/avant/menus/. Sans danger si rejoue.
import json
import os
import re
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT
from editor_toolset.toolsets.object import ObjectTools as OT

R = "/Game/UltimateMenu/UserInterface/Examples/"
PAUSE = R + "InGame/WB_PauseMenu"
REGLAGES = R + "InGame/WB_PausedSettingsPanel"
JEU = R + "InGame/WB_PausedGameplaySettings"
SON = R + "InGame/WB_PausedAudioSettings"
IMAGE = R + "InGame/WB_PausedVideoSettings"
AFFICHAGE = R + "Settings/WB_Video_VideoSettings"
QUALITE = R + "Settings/WB_Video_GraphicSettings"
TOUCHES = R + "Settings/WB_PausedKeybindingsPanel"
DEPLACEMENT = R + "Settings/WB_KeyboardSoldierBindings"
ACTIONS = R + "Settings/WB_KeyboardCommonBindings"
ENTREE = unreal.EdGraphPinDirection.EGPD_INPUT
SORTIE = unreal.EdGraphPinDirection.EGPD_OUTPUT
outil = unreal.get_default_object(unreal.UMGToolSet)
vert = True


def log(m):
    unreal.log_warning("TJ1 MENUS 11 : " + m)


def titre(n):
    return str(n.get_node_title()).replace(chr(10), " / ")


def sauvegarder(chemin):
    racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    source = racine + "Content" + chemin[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/menus/" + chemin.split("/")[-1] + ".uasset"
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)


def element(chemin, nom):
    return unreal.find_object(None, "%s.%s:WidgetTree.%s" % (chemin, chemin.split("/")[-1], nom))


def elements(wbp):
    d = str(outil.call_method("GetWidgetDescription", (wbp, None, -1)))
    return [(m.group(1), m.group(2)) for m in re.finditer(r"\[\d+\] (\S+) (\S+)", d)]


def lire(o, noms=None):
    noms = noms or list(json.loads(OT.list_properties(o)).keys())
    return json.loads(OT.get_properties(o, noms))


def texte_de(chemin, nom):
    w = element(chemin, nom)
    return lire(w, ["text"]).get("text") if w is not None else None


def regler(chemin, nom, valeurs):
    """Regle des proprietes d'un element ; un dictionnaire est fondu dans la structure deja la, une liste remplace champ par champ."""
    w = element(chemin, nom)
    if w is None:
        raise RuntimeError("element %s absent de %s" % (nom, chemin.split("/")[-1]))
    avant = lire(w, list(valeurs.keys()))

    def fondre(a, b):
        if isinstance(a, dict) and isinstance(b, dict):
            for k, v in b.items():
                a[k] = fondre(a.get(k), v)
            return a
        if isinstance(a, list) and isinstance(b, list):
            return [fondre(a[i] if i < len(a) else (dict(a[-1]) if a else None), b[i]) for i in range(len(b))]
        return b
    apres = {k: fondre(avant.get(k), v) for k, v in valeurs.items()}
    # une liste qui doit RACCOURCIR : l'outil d'ecriture ne sait qu'allonger ; on la coupe d'abord par l'acces direct de Python
    for k, v in valeurs.items():
        if isinstance(v, list) and isinstance(avant.get(k), list) and len(v) < len(avant[k]):
            nom = k[0].upper() + k[1:]
            liste = w.get_editor_property(nom)
            while len(liste) > len(v):
                liste.pop()
            w.set_editor_property(nom, liste)
    OT.set_properties(w, json.dumps(apres))
    relu = lire(w, list(valeurs.keys()))
    def pareil(a, b):
        if isinstance(a, dict) and isinstance(b, dict):
            return all(pareil(a.get(k), v) for k, v in b.items())
        if isinstance(a, list) and isinstance(b, list):
            return len(a) == len(b) and all(pareil(x, y) for x, y in zip(a, b))
        if isinstance(a, (int, float)) and isinstance(b, (int, float)) and not isinstance(a, bool) and not isinstance(b, bool):
            return abs(float(a) - float(b)) < 1e-4
        return a == b
    for k in valeurs:
        if not pareil(relu.get(k), apres.get(k)):
            log("ATTENTION : %s.%s relu different de ce qui est ecrit : %s" % (nom, k, json.dumps(relu.get(k), ensure_ascii=False)[:120]))


def traduire(chemin, wbp, dico):
    """Remplace, dans toutes les proprietes de tous les elements de l'ecran, les textes anglais du dictionnaire."""
    faits = 0
    for classe, nom in elements(wbp):
        w = element(chemin, nom)
        if w is None:
            continue
        try:
            tout = lire(w)
        except Exception:
            continue
        change = {}

        def passer(v):
            nonlocal_trouve = [False]

            def aller(x):
                if isinstance(x, dict):
                    return {k: aller(y) for k, y in x.items()}
                if isinstance(x, list):
                    return [aller(y) for y in x]
                if isinstance(x, str) and x in dico:
                    nonlocal_trouve[0] = True
                    return dico[x]
                return x
            r = aller(v)
            return r, nonlocal_trouve[0]
        for k, v in tout.items():
            r, trouve = passer(v)
            if trouve:
                change[k] = r
        if change:
            OT.set_properties(w, json.dumps(change))
            faits += len(change)
    return faits


def retirer(chemin, wbp, noms):
    n = 0
    for nom in noms:
        w = element(chemin, nom)
        if w is not None and outil.call_method("RemoveWidget", (wbp, w)):
            n += 1
    return n


def renommer(chemin, wbp, ancien, nouveau):
    w = element(chemin, ancien)
    if w is None:
        raise RuntimeError("element %s absent de %s" % (ancien, chemin.split("/")[-1]))
    outil.call_method("RenameWidget", (wbp, w, nouveau))
    if element(chemin, nouveau) is None:
        raise RuntimeError("renommage %s -> %s sans effet" % (ancien, nouveau))


def ranger(chemin, wbp, parent, noms):
    p = element(chemin, parent)
    for i, nom in enumerate(noms):
        outil.call_method("MoveWidget", (wbp, element(chemin, nom), p, i))


def broche(n, nom, sens):
    for p in n.list_all_pins():
        if p.get_pin_direction() == sens and str(p.get_pin_name()) == nom:
            return p
    return None


def depouiller(bp, graphe, entiers, seuls):
    """Dans le graphe d'evenements : garde en entier les chaines des evenements « entiers », garde seulement le noeud des evenements
    « seuls » (leur suite est debranchee), supprime tout le reste. Rend {titre: noeud} des evenements « seuls »."""
    ed = unreal.BlueprintGraphEditor.get_graph_editor_by_name(bp, graphe)
    noeuds = list(ed.list_all_nodes())
    par_nom = {n.get_name(): n for n in noeuds}

    def est(n, mots):
        t = titre(n)
        return isinstance(n, (unreal.K2Node_Event, unreal.K2Node_CustomEvent, unreal.K2Node_ComponentBoundEvent)) and any(m in t for m in mots)
    garde = set()
    file = [n for n in noeuds if est(n, entiers)]
    while file:
        n = file.pop()
        if n.get_name() in garde:
            continue
        garde.add(n.get_name())
        for p in n.list_all_pins():
            for c in p.list_connected_pins():
                v = c.get_owning_node()
                if v.get_name() not in garde:
                    file.append(v)
    rendus = {}
    for n in noeuds:
        if est(n, seuls) and n.get_name() not in garde:
            for p in n.list_all_pins():
                if p.get_pin_direction() == SORTIE:
                    for c in list(p.list_connected_pins()):
                        p.break_single_pin_link(c)
            garde.add(n.get_name())
            rendus[next(m for m in seuls if m in titre(n))] = n
    a_retirer = [n for n in noeuds if n.get_name() not in garde]
    if a_retirer:
        ed.remove_nodes(a_retirer)
    log("%s, graphe « %s » : %d noeuds gardes, %d retires" % (bp.get_name(), graphe, len(garde), len(a_retirer)))
    return ed, rendus


def appeler_apres(ed, evenement, fonction):
    n = ed.add_call_function_node(fonction)
    if not n or not broche(evenement, "then", SORTIE).try_create_connection(broche(n, "execute", ENTREE)):
        raise RuntimeError("raccord de %s impossible" % fonction)


def erreurs(bp):
    r = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            r += ["%s :: %s" % (g.get_name(), titre(x)) for x in ed.list_nodes_with_errors()]
    return r


def finir(wbp, nom):
    global vert
    outil.call_method("CompileWidgetBlueprint", (wbp,))
    e = erreurs(wbp)
    log("%s : compile ; noeuds en erreur : %d %s" % (nom, len(e), e[:4]))
    if e:
        vert = False
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(wbp, False)
        log(nom + " enregistre")


def barre_choix(chemin, nom, texte, choix):
    regler(chemin, nom, {"barType": "Switcher", "settingBar": {"label Settings": {"text": texte}},
                         "switcherButtons": [{"button Name": str(i), "label Text": c, "selected?": i == 0, "isEnabled?": True} for i, c in enumerate(choix)]})


def barre_glissiere(chemin, nom, texte, mini, maxi, defaut, decimales):
    regler(chemin, nom, {"barType": "Slider", "settingBar": {"label Settings": {"text": texte}}, "minSliderRange": mini, "maxSliderRange": maxi,
                         "defaultValue": defaut, "fractionalDigits": decimales})


def barre_touche(chemin, nom, texte):
    # un seul bouton : notre code y ecrit le nom de la touche en jeu
    regler(chemin, nom, {"barType": "Switcher", "settingBar": {"label Settings": {"text": texte}},
                         "switcherButtons": [{"button Name": "0", "label Text": "...", "selected?": False, "isEnabled?": True,
                                              # le nom de la touche doit se lire sans survol : texte clair (le pack le mettait en gris sombre)
                                              "text Color": {"r": 0.82, "g": 0.82, "b": 0.82, "a": 1}}]})


def barre_titre(chemin, nom, texte):
    regler(chemin, nom, {"barType": "Title", "settingBar": {"label Settings": {"text": texte}}, "title": texte})


BAS = {"Select": "Choisir", "Continue": "Retour", "Back": "Retour", "Return Back": "Retour", "Navigate": "Naviguer", "Change": "Changer"}

# ---------------------------------------------------------------- 1. la pause
try:
    sauvegarder(PAUSE)
    wbp = unreal.EditorAssetLibrary.load_asset(PAUSE)
    if element(PAUSE, "SaveGame") is None:
        log("WB_PauseMenu : deja fait")
    else:
        ed, seuls = depouiller(wbp, "EventGraph", ["Tick", "On Clicked (Continue)", "On Clicked (Settings)"], ["On Clicked (ReturnMainMenu)"])
        appeler_apres(ed, seuls["On Clicked (ReturnMainMenu)"], "/Script/HotPoint.HotPointMenusPack:QuitterLeJeu")
        n = retirer(PAUSE, wbp, ["Overlay_4", "SaveGame", "WB_SingleButton_1", "WB_SingleButton_2"])
        log("WB_PauseMenu : %d elements de demonstration retires (faux defis, boutons d'exemple, Save Game, World Map, Inventory)" % n)
        t = traduire(PAUSE, wbp, dict(BAS, **{"G A M E  M E N U": "P A U S E", "D E F A U L T  M A P  |  G A M E  M O D E": "P O I N T  C H A U D",
                                              "Continue": "Reprendre", "Settings": "Réglages", "Return Back To Main Menu": "Quitter le jeu"}))
        regler(PAUSE, "WB_BottomInfoConstructor", {"keys": [{"label": "Choisir"}, {"label": "Retour"}]})
        log("WB_PauseMenu : %d textes en francais" % t)
        finir(wbp, "WB_PauseMenu")
except Exception as e:
    vert = False
    log("WB_PauseMenu : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 2. la liste des reglages
try:
    sauvegarder(REGLAGES)
    wbp = unreal.EditorAssetLibrary.load_asset(REGLAGES)
    if element(REGLAGES, "Keybindings") is None:
        raise RuntimeError("etat d'avant (bouton Touches retire) : recopier l'original de cet ecran (menus_repartir.ps1) puis relancer")
    if texte_de(REGLAGES, "TextBlock_129") == "R É G L A G E S":
        log("WB_PausedSettingsPanel : deja fait")
    else:
        t = traduire(REGLAGES, wbp, dict(BAS, **{"S E T T I N G S": "R É G L A G E S", "Gameplay": "Jeu", "Keybindings": "Touches", "Audio": "Son", "Display": "Image", "Video": "Image",
                                                 "Return Back": "Retour"}))
        log("WB_PausedSettingsPanel : quatre pages (Jeu, Touches, Son, Image), %d textes en francais" % t)
        finir(wbp, "WB_PausedSettingsPanel")
except Exception as e:
    vert = False
    log("WB_PausedSettingsPanel : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 3. la page Jeu
try:
    sauvegarder(JEU)
    wbp = unreal.EditorAssetLibrary.load_asset(JEU)
    if element(JEU, "HP_Vue") is not None:
        log("WB_PausedGameplaySettings : deja fait")
    else:
        ed, seuls = depouiller(wbp, "EventGraph", ["Tick"], ["On_WidgetConstructed"])
        appeler_apres(ed, seuls["On_WidgetConstructed"], "/Script/HotPoint.HotPointMenusPack:BrancherPanneau")
        n = retirer(JEU, wbp, ["Chatlog", "Awards", "CrosshairColor", "KillLog", "KillLogFilter", "KillLogWeapon"])
        for ancien, nouveau in (("ShowHud", "HP_Vue"), ("CrosshairOpacity", "HP_ChampDeVision"), ("Minimap", "HP_Sensibilite"), ("VehicleSeatInfo", "HP_Inverser"),
                                ("WB_SingleSettingBar_5", "TitreVue"), ("WB_SingleSettingBar_4", "TitreSouris")):
            renommer(JEU, wbp, ancien, nouveau)
        ranger(JEU, wbp, "SettingsList", ["TitreVue", "HP_Vue", "HP_ChampDeVision", "TitreSouris", "HP_Sensibilite", "HP_Inverser"])
        barre_titre(JEU, "TitreVue", "Vue")
        barre_choix(JEU, "HP_Vue", "Vue du joueur", ["3e PERSONNE", "1re PERSONNE"])
        barre_glissiere(JEU, "HP_ChampDeVision", "Champ de vision (degrés)", 70.0, 110.0, 90.0, 0)
        barre_titre(JEU, "TitreSouris", "Souris")
        barre_glissiere(JEU, "HP_Sensibilite", "Sensibilité de la souris", 0.1, 3.0, 1.0, 1)
        barre_choix(JEU, "HP_Inverser", "Inverser la vue verticale", ["NON", "OUI"])
        t = traduire(JEU, wbp, dict(BAS, **{"G A M E P L A Y  S E T T I N G S": "J E U"}))
        regler(JEU, "WB_BottomInfoConstructor", {"keys": [{"label": "Choisir"}, {"label": "Retour"}]})
        log("WB_PausedGameplaySettings : %d barres de demonstration retirees, 4 barres a nous, %d textes en francais" % (n, t))
        finir(wbp, "WB_PausedGameplaySettings")
except Exception as e:
    vert = False
    log("WB_PausedGameplaySettings : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 4. la page Son
try:
    sauvegarder(SON)
    wbp = unreal.EditorAssetLibrary.load_asset(SON)
    if element(SON, "HP_VolumeGeneral") is not None:
        # 15/11 : la barre « Effets » est retiree. 1 215 des 1 364 sons du joueur et du jeu n'ont aucune famille de son (releve
        # lire_classes_de_son.py) : un volume « effets » ne reglerait presque rien. Il reviendra avec les familles de son.
        if retirer(SON, wbp, ["HP_VolumeEffets"]):
            log("WB_PausedAudioSettings : barre « Effets » retiree (aucune famille de son a regler)")
            finir(wbp, "WB_PausedAudioSettings")
        else:
            log("WB_PausedAudioSettings : deja fait")
    else:
        ed, seuls = depouiller(wbp, "EventGraph", ["Tick"], ["On_WidgetConstructed"])
        appeler_apres(ed, seuls["On_WidgetConstructed"], "/Script/HotPoint.HotPointMenusPack:BrancherPanneau")
        for f in ("Get_Saved_UI_Defaults", "Get_Saved_SFX_Defaults", "Get_Saved_Music_Defaults", "Get_Saved_Master_Defaults"):
            try:
                BT.remove_function_graph(wbp, f)
            except Exception as x:
                log("fonction %s : %s" % (f, str(x)[:120]))
        n = retirer(SON, wbp, ["EnableSounds", "EnableMusic", "MusicVolume", "EnableSFX", "EnableUI", "UIVolume", "TextBlock", "WB_SingleSettingBar_8", "WB_SingleSettingBar_9",
                               "WB_SingleSettingBar_11", "WB_SingleSettingBar_13"])
        renommer(SON, wbp, "MasterVolume", "HP_VolumeGeneral")
        n += retirer(SON, wbp, ["SFXVolume"])
        barre_glissiere(SON, "HP_VolumeGeneral", "Volume général", 0.0, 100.0, 100.0, 0)
        t = traduire(SON, wbp, dict(BAS, **{"A U D I O  S E T T I N G S": "S O N"}))
        regler(SON, "WB_BottomInfoConstructor", {"keys": [{"label": "Choisir"}, {"label": "Retour"}]})
        log("WB_PausedAudioSettings : %d barres de demonstration retirees, 1 barre a nous, %d textes en francais" % (n, t))
        finir(wbp, "WB_PausedAudioSettings")
except Exception as e:
    vert = False
    log("WB_PausedAudioSettings : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 5. la page Image : le panneau a deux onglets
NIVEAUX = ["BASSE", "MOYENNE", "HAUTE", "ÉPIQUE"]
try:
    sauvegarder(IMAGE)
    wbp = unreal.EditorAssetLibrary.load_asset(IMAGE)
    if element(IMAGE, "ResetToDefaults") is None and element(IMAGE, "WB_SettingInfo") is None:
        log("WB_PausedVideoSettings : deja fait")
    elif element(IMAGE, "ResetToDefaults") is None:
        # 15/11 : l'encart d'explication du pack montrait, au survol d'une barre, une image de demonstration (un guerrier) et un texte
        # anglais (« Change Window Mode ») : retire avec la suite d'evenements qui le remplissait
        depouiller(wbp, "EventGraph", ["Tick"], [])
        n = retirer(IMAGE, wbp, ["WB_SettingInfo"])
        log("WB_PausedVideoSettings : encart de demonstration retire (%d)" % n)
        finir(wbp, "WB_PausedVideoSettings")
    else:
        depouiller(wbp, "EventGraph", ["Tick"], [])
        retirer(IMAGE, wbp, ["WB_SettingInfo"])
        # le bouton « valeurs par defaut » du pack remettait SES valeurs de demonstration : retire
        n = retirer(IMAGE, wbp, ["ResetToDefaults"])
        t = traduire(IMAGE, wbp, dict(BAS, **{"D I S P L A Y  S E T T I N G S": "I M A G E", "Video": "Affichage", "VIDEO": "AFFICHAGE", "Display": "Affichage", "DISPLAY": "AFFICHAGE",
                                              "Graphics": "Qualité", "GRAPHICS": "QUALITÉ", "Graphic": "Qualité", "GRAPHIC": "QUALITÉ"}))
        regler(IMAGE, "WB_BottomInfoConstructor", {"keys": [{"label": "Choisir"}, {"label": "Retour"}]})
        log("WB_PausedVideoSettings : bouton de remise aux valeurs de demonstration retire (%d), %d textes en francais" % (n, t))
        finir(wbp, "WB_PausedVideoSettings")
except Exception as e:
    vert = False
    log("WB_PausedVideoSettings : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 6. onglet Affichage
try:
    sauvegarder(AFFICHAGE)
    wbp = unreal.EditorAssetLibrary.load_asset(AFFICHAGE)
    if element(AFFICHAGE, "HP_ModeFenetre") is not None:
        log("WB_Video_VideoSettings : deja fait")
    else:
        ed, seuls = depouiller(wbp, "EventGraph", ["Tick"], ["On_WidgetConstructed"])
        appeler_apres(ed, seuls["On_WidgetConstructed"], "/Script/HotPoint.HotPointMenusPack:BrancherPanneau")
        for f in ("Find_SelectedResolutionIndex", "Set Default Resolution And Window Mode", "Set Default FPS Limit", "Set Default Video Settings", "Set Default Vsync"):
            try:
                BT.remove_function_graph(wbp, f)
            except Exception as x:
                log("fonction %s : %s" % (f, str(x)[:120]))
        n = retirer(AFFICHAGE, wbp, ["MotionBlur", "Gamma"])
        for ancien, nouveau in (("WindowMode", "HP_ModeFenetre"), ("Resolution", "HP_Resolution"), ("ResolutionScale", "HP_EchelleResolution"), ("FPSLimit", "HP_LimiteImages"),
                                ("Vsync", "HP_SynchroVerticale"), ("WB_SingleSettingBar_1", "TitreAffichage"), ("WB_SingleSettingBar", "TitreImages")):
            renommer(AFFICHAGE, wbp, ancien, nouveau)
        barre_titre(AFFICHAGE, "TitreAffichage", "Affichage")
        barre_choix(AFFICHAGE, "HP_ModeFenetre", "Mode de fenêtre", ["PLEIN ÉCRAN", "SANS BORD", "FENÊTRE"])
        regler(AFFICHAGE, "HP_Resolution", {"barType": "Selector", "settingBar": {"label Settings": {"text": "Résolution"}}, "selectionArray": ["1920 x 1080"], "currentSelectionIndex": 0})
        barre_glissiere(AFFICHAGE, "HP_EchelleResolution", "Échelle de résolution (%)", 50.0, 100.0, 100.0, 0)
        barre_titre(AFFICHAGE, "TitreImages", "Images par seconde")
        barre_choix(AFFICHAGE, "HP_LimiteImages", "Limite d'images par seconde", ["30", "60", "120", "SANS"])
        barre_choix(AFFICHAGE, "HP_SynchroVerticale", "Synchronisation verticale", ["NON", "OUI"])
        log("WB_Video_VideoSettings : %d barres retirees (flou de mouvement, gamma : rangees dans la sauvegarde du pack), 5 barres a nous" % n)
        finir(wbp, "WB_Video_VideoSettings")
except Exception as e:
    vert = False
    log("WB_Video_VideoSettings : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 7. onglet Qualite
try:
    sauvegarder(QUALITE)
    wbp = unreal.EditorAssetLibrary.load_asset(QUALITE)
    if element(QUALITE, "HP_QualiteGenerale") is not None:
        log("WB_Video_GraphicSettings : deja fait")
    else:
        ed, seuls = depouiller(wbp, "EventGraph", ["Tick"], ["On_WidgetConstructed"])
        appeler_apres(ed, seuls["On_WidgetConstructed"], "/Script/HotPoint.HotPointMenusPack:BrancherPanneau")
        for f in ("Set_OverallQuality", "Set_OverallQualityToCustom", "ApplyAndSaveCustomSettings", "Set_Defaults"):
            try:
                BT.remove_function_graph(wbp, f)
            except Exception as x:
                log("fonction %s : %s" % (f, str(x)[:120]))
        barres = (("OverallQuality", "HP_QualiteGenerale", "Qualité générale", NIVEAUX), ("TextureQuality", "HP_QualiteTextures", "Textures", NIVEAUX),
                  ("Shadows", "HP_QualiteOmbres", "Ombres", NIVEAUX), ("VisualEffects", "HP_QualiteEffets", "Effets visuels", NIVEAUX),
                  ("PostProcess", "HP_QualitePostTraitement", "Post-traitement", NIVEAUX), ("AntiAliasign", "HP_QualiteAntiCrenelage", "Anti-crénelage", NIVEAUX),
                  ("Foliage", "HP_QualiteFeuillage", "Végétation", NIVEAUX), ("ViewDistance", "HP_DistanceAffichage", "Distance d'affichage", ["COURTE", "MOYENNE", "LONGUE", "TRÈS LONGUE"]),
                  ("Shading", "HP_QualiteMatieres", "Matières", NIVEAUX))
        for ancien, nouveau, texte, choix in barres:
            renommer(QUALITE, wbp, ancien, nouveau)
            barre_choix(QUALITE, nouveau, texte, choix)
        renommer(QUALITE, wbp, "WB_SingleSettingBar_2", "TitreQualite")
        barre_titre(QUALITE, "TitreQualite", "Qualité")
        log("WB_Video_GraphicSettings : 9 barres a nous (niveaux du moteur : basse, moyenne, haute, epique)")
        finir(wbp, "WB_Video_GraphicSettings")
except Exception as e:
    vert = False
    log("WB_Video_GraphicSettings : ECHEC : %s" % str(e)[:300])

# ---------------------------------------------------------------- 8. la page Touches : le panneau a deux onglets et son bouton
try:
    sauvegarder(TOUCHES)
    wbp = unreal.EditorAssetLibrary.load_asset(TOUCHES)
    if element(TOUCHES, "HP_Bouton_ReinitialiserTouches") is not None:
        log("WB_PausedKeybindingsPanel : deja fait")
    else:
        renommer(TOUCHES, wbp, "WB_SingleButton", "HP_Bouton_ReinitialiserTouches")
        regler(TOUCHES, "HP_Bouton_ReinitialiserTouches", {"buttonSettings": {"button Text Settings": {"text": "Remettre les touches d'origine"}}})
        # trois onglets du pack (souris, clavier, manette) -> nos deux onglets
        regler(TOUCHES, "WB_TabMenuConstructor", {"panelsPerButtons": [{"refPath": DEPLACEMENT + "." + DEPLACEMENT.split("/")[-1] + "_C"}, {"refPath": ACTIONS + "." + ACTIONS.split("/")[-1] + "_C"}],
                                                  "buttons": [{"button Text Settings": {"text": "Déplacement"}}, {"button Text Settings": {"text": "Actions"}}]})
        t = traduire(TOUCHES, wbp, dict(BAS, **{"K E Y B I N D I N G S": "T O U C H E S"}))
        regler(TOUCHES, "WB_BottomInfoConstructor", {"keys": [{"label": "Choisir"}, {"label": "Retour"}]})
        log("WB_PausedKeybindingsPanel : deux onglets (Deplacement, Actions), bouton de remise aux touches d'origine, %d textes en francais" % t)
        finir(wbp, "WB_PausedKeybindingsPanel")
except Exception as e:
    vert = False
    log("WB_PausedKeybindingsPanel : ECHEC : %s" % str(e)[:300])


def page_de_touches(chemin, barres, titres, ordre):
    global vert
    nom = chemin.split("/")[-1]
    try:
        sauvegarder(chemin)
        wbp = unreal.EditorAssetLibrary.load_asset(chemin)
        if element(chemin, barres[0][1]) is not None:
            log(nom + " : deja fait")
            return
        # les barres du pack reglaient les anciennes touches du moteur : toute leur suite d'evenements est retiree
        depouiller(wbp, "EventGraph", ["Tick"], [])
        for ancien, nouveau, texte in barres:
            renommer(chemin, wbp, ancien, nouveau)
            barre_touche(chemin, nouveau, texte)
        for ancien, nouveau, texte in titres:
            renommer(chemin, wbp, ancien, nouveau)
            barre_titre(chemin, nouveau, texte)
        if ordre:
            ranger(chemin, wbp, "SettingsContainer", ordre)
        log("%s : %d fonctions, %d titres" % (nom, len(barres), len(titres)))
        finir(wbp, nom)
    except Exception as e:
        vert = False
        log("%s : ECHEC : %s" % (nom, str(e)[:300]))


# ---------------------------------------------------------------- 9. onglet Deplacement
page_de_touches(DEPLACEMENT, [("WindowMode", "HP_Touche_Avancer", "Avancer"), ("WB_SingleSettingBar_6", "HP_Touche_Reculer", "Reculer"),
                              ("ResolutionWidget", "HP_Touche_Gauche", "Aller à gauche"), ("WB_SingleSettingBar_2", "HP_Touche_Droite", "Aller à droite"),
                              ("WB_SingleSettingBar_1", "HP_Touche_Sauter", "Sauter (deux fois : double saut)"), ("WB_SingleSettingBar", "HP_Touche_Accroupir", "S'accroupir"),
                              ("WB_SingleSettingBar_4", "HP_Touche_Courir", "Courir et élan")], [],
                ["HP_Touche_Avancer", "HP_Touche_Reculer", "HP_Touche_Gauche", "HP_Touche_Droite", "HP_Touche_Sauter", "HP_Touche_Accroupir", "HP_Touche_Courir"])

# ---------------------------------------------------------------- 10. onglet Actions
page_de_touches(ACTIONS, [("WorldMap_1", "HP_Touche_Tirer", "Tirer"), ("ToggleChat_1", "HP_Touche_Viser", "Viser dans le viseur"), ("QuestLog", "HP_Touche_Recharger", "Recharger"),
                          ("ToggleChat", "HP_Touche_Ecart", "Faire un écart"), ("WB_SingleSettingBar_2", "HP_Touche_Epaule", "Viser de l'autre épaule"),
                          ("ToggleChat_2", "HP_Touche_Agir", "Agir, ramasser"), ("WB_SingleSettingBar_6", "HP_Touche_Sac", "Ouvrir le sac"), ("OpenChatWindow", "HP_Touche_Carte", "Ouvrir la carte"),
                          ("WB_SingleSettingBar", "HP_Touche_Vue", "Changer de vue (3e / 1re personne)"), ("WB_SingleSettingBar_1", "HP_Touche_Arme1", "Arme 1 (fusil)"),
                          ("WB_SingleSettingBar_4", "HP_Touche_Arme2", "Arme 2 (pistolet)")],
                [("GameplayTitle", "TitreCombat", "Combat"), ("ChatTitle", "TitreObjets", "Objets et carte"), ("OtherTitle", "TitreArmes", "Armes et vue")],
                ["TitreCombat", "HP_Touche_Tirer", "HP_Touche_Viser", "HP_Touche_Recharger", "HP_Touche_Ecart", "HP_Touche_Epaule", "TitreObjets", "HP_Touche_Agir", "HP_Touche_Sac",
                 "HP_Touche_Carte", "TitreArmes", "HP_Touche_Arme1", "HP_Touche_Arme2", "HP_Touche_Vue"])
log("FINI " + ("vert" if vert else "ROUGE"))
