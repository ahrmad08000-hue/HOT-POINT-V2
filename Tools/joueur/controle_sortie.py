# T79 : le fourgon du passeur dans la vraie ville. Le joueur appelle, monte, fuit ; captures.
#   .\Tools\joueur\controle.ps1 -Script controle_sortie -Dossier t79 -LigneEnPlus "-Lobby -T79Palier=0 -T79Graine=1 -T79Images=4"
import re
import unreal

LIGNE = unreal.SystemLibrary.get_command_line()


def option(nom, defaut):
    m = re.search(r"-%s=([\d.]+)" % nom, LIGNE)
    return float(m.group(1)) if m else defaut


PALIER, GRAINE, IMAGES, MAX = option("T79Palier", 0), option("T79Graine", 1), option("T79Images", 0), option("T79Max", 150)
NAVETTES, CARTE = option("T79Navettes", 0), option("T79Carte", 0)
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS = unreal.GameplayStatics
e = {"reel": 0.0, "pas": 0, "ville": None, "photo": 0.0, "n": 0, "h": None, "lance": False, "dts": [], "carte": False, "nav": 0}
SALON = [(6.0, "HotPoint.Lobby.ArmesOuvertes 0"), (6.5, "HotPoint.Lobby.Demander camp 1"), (8.0, "HotPoint.Lobby.Demander pret 1")]


def cmd(monde, c):
    unreal.SystemLibrary.execute_console_command(monde, c)


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    if monde is None or GS.get_player_controller(monde, 0) is None:
        return
    e["reel"] += dt
    if e["ville"] is None:
        if e["pas"] < len(SALON) and e["reel"] >= SALON[e["pas"]][0]:
            cmd(monde, SALON[e["pas"]][1])
            e["pas"] += 1
        pion = GS.get_player_pawn(monde, 0)
        if e["pas"] == len(SALON) and pion and pion.get_class().get_name().startswith("BP_BaseCharacter"):
            e["ville"] = e["reel"]
            unreal.log_warning("T79 VILLE : en ville")
        if e["reel"] > 120:
            cmd(monde, "quit")
        return
    t = e["reel"] - e["ville"]
    if t > 23 and not e["lance"]:
        e["lance"] = True
        if not NAVETTES:
            cmd(monde, "HotPoint.Sortie.Essai %d %d" % (PALIER, GRAINE))
    # -T79Navettes=1 : pas d'appel ; l'horloge va juste avant chaque navette (5:00, 8:00, 11:00), et la carte est photographiee
    if NAVETTES and e["lance"] and e["nav"] < 3 and t > 23 + 45 * e["nav"]:
        cmd(monde, "HotPoint.Partie.AllerA %d" % (258 + 180 * e["nav"]))
        e["nav"] += 1
    if CARTE and e["lance"] and not e["carte"] and t > (33 if NAVETTES else 36):
        e["carte"] = True
        cmd(monde, "HotPoint.UI.Carte 1")
        e["ferme"] = t + 5
    if e["carte"] and e.get("ferme") and t > e["ferme"]:
        e["ferme"] = None
        cmd(monde, "HotPoint.UI.Carte 0")
    if e["lance"]:
        e["dts"].append(dt)
        if IMAGES and t - 23 > e["photo"] and e["n"] < 45:
            e["photo"] += IMAGES
            e["n"] += 1
            cmd(monde, "shot showui")
    if t > 23 + MAX:
        d = sorted(e["dts"])
        unreal.log_warning("T79 VILLE : FINI, %.0f images/s, pire image %.0f ms" % (len(d) / max(sum(d), 1e-3), d[-1] * 1000))
        unreal.unregister_slate_post_tick_callback(e["h"])
        cmd(monde, "quit")


e["h"] = unreal.register_slate_post_tick_callback(tic)
