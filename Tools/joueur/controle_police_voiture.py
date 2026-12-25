# 08.15 : la police IA en voiture dans la vraie ville. Le joueur, voleur recherche, fuit tout seul au volant puis s'arrete ; captures.
#   .\Tools\joueur\controle.ps1 -Script controle_police_voiture -Dossier t0815 -LigneEnPlus "-Lobby -T15Palier=3 -T15Kmh=85 -T15Duree=70 -T15Graine=1"
import re
import unreal

LIGNE = unreal.SystemLibrary.get_command_line()


def option(nom, defaut):
    m = re.search(r"-%s=([\d.]+)" % nom, LIGNE)
    return float(m.group(1)) if m else defaut


PALIER, KMH, DUREE, GRAINE, VITESSE = option("T15Palier", 3), option("T15Kmh", 85), option("T15Duree", 70), option("T15Graine", 1), option("T15Images", 0)
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS = unreal.GameplayStatics
e = {"reel": 0.0, "pas": 0, "ville": None, "photo": 0.0, "n": 0, "h": None, "lance": False, "dts": []}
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
            unreal.log_warning("T0815 VILLE : en ville")
        if e["reel"] > 120:
            cmd(monde, "quit")
        return
    t = e["reel"] - e["ville"]
    if t > 23 and not e["lance"]:
        e["lance"] = True
        cmd(monde, "HotPoint.Police.EssaiVoiture %d %g %g %d" % (PALIER, KMH, DUREE, GRAINE))
    if e["lance"]:
        e["dts"].append(dt)
        if VITESSE and t - 23 > e["photo"] and e["n"] < 24:
            e["photo"] += VITESSE
            e["n"] += 1
            cmd(monde, "shot showui")
    if t > 23 + DUREE + 35:
        d = sorted(e["dts"])
        unreal.log_warning("T0815 VILLE : FINI, %.0f images/s, pire image %.0f ms" % (len(d) / max(sum(d), 1e-3), d[-1] * 1000))
        unreal.unregister_slate_post_tick_callback(e["h"])
        cmd(monde, "quit")


e["h"] = unreal.register_slate_post_tick_callback(tic)
