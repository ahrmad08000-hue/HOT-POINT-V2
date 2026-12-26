# TG1F (26/12) : les 29 pieces de la cathedrale (Tools/cathedrale/chemins.py) se rejoignent-elles a pied DANS LE JEU, chemins calcules au depart ?
# Et chaque vigile, depuis le parvis.  .\Tools\joueur\controle.ps1 -Script controle_cathedrale -Dossier cat -LimiteMin 4 -LigneEnPlus "-Lobby"
import unreal

R = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
GS, S = unreal.GameplayStatics, unreal.SystemLibrary
etat = {"t": 0.0, "i": 0}


def verifier(m):
    texte = open(R + "Tools/cathedrale/chemins.py", encoding="utf-8").read()
    ligne = "W = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()"
    assert ligne in texte
    d = {"__name__": "jeu", "MONDE": m}
    exec(texte.replace(ligne, "W = MONDE"), d)
    N, depart = unreal.NavigationSystemV1, d["sur"]["parvis"]
    for a in GS.get_all_actors_of_class(m, unreal.HotPointEmploye):
        l = a.get_actor_location()
        if (l - unreal.Vector(17500, -57500, 3000)).length() > 9000:
            continue
        p = N.project_point_to_navigation(m, l, None, None, unreal.Vector(160, 160, 100))
        c = N.find_path_to_location_synchronously(m, depart, p) if p else None
        ok = c is not None and c.is_valid() and not c.is_partial()
        unreal.log_warning("TG1 vigile %s z %.1f : %s" % (a.get_name(), l.z / 100, "%.0f m" % (c.get_path_length() / 100) if ok else "NON (%s)" % ("hors chemins" if p is None else "coupe")))


def cmd(t):
    return lambda m: S.execute_console_command(m, t)


PLAN = [(6.0, cmd("HotPoint.Lobby.ArmesOuvertes 0")), (0.3, cmd("HotPoint.Lobby.Demander camp 1")), (1.5, cmd("HotPoint.Lobby.Demander pret 1")), (30.0, verifier), (0.5, cmd("quit"))]


def tic(dt):
    m = unreal.find_object(None, VILLE)
    if m is None or GS.get_player_pawn(m, 0) is None or etat["i"] >= len(PLAN):
        return
    etat["t"] += min(dt, 0.2)
    if etat["t"] >= PLAN[etat["i"]][0]:
        etat["t"] = 0.0
        etat["i"] += 1
        try:
            PLAN[etat["i"] - 1][1](m)
        except Exception as e:
            unreal.log_warning("TG1 RATE %s" % e)


unreal.register_slate_post_tick_callback(tic)
