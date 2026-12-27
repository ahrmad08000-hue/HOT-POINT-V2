# DA1, lot 0 (28/12) : ce qui coute cher en vraie partie (mode du createur, circulation, interface, meteo de depart), au point de depart puis vue 70.
#   .\Tools\joueur\controle.ps1 -Script controle_vitesse_partie -Dossier vitesse_partie -Lanceur Saved\Claude\UI1\Jouer_essai.bat -Ecran 3440x1440 -Images 0
# Un releve = 3 s ; les temps processeur / carte graphique viennent du CSV du moteur (Saved/Profiling/CSV), decoupe par les evenements.
import unreal

VILLE = "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve"
etat = {"t": None, "i": 0, "h": None, "images": []}
GS = unreal.GameplayStatics


def log(t):
    unreal.log_warning("VITESSE PARTIE : " + t)


def c(*textes):
    def f(monde):
        for t in textes:
            unreal.SystemLibrary.execute_console_command(monde, t)
        etat["images"] = []
    return f


def releve(nom):
    def f(monde):
        im = sorted(etat["images"])
        log("%s | %.2f ms | %.0f images/s | p99 %.1f ms" % (nom, 1000 * sum(im) / len(im), len(im) / sum(im), im[(99 * len(im) - 1) // 100] * 1000))
        unreal.SystemLibrary.execute_console_command(monde, "CsvEvent " + nom.replace(" ", "_"))
    return f


def essai(nom, couper=(), remettre=()):
    return [(0.1, c(*couper)), (1.5, c()), (3.0, releve(nom)), (0.1, c(*remettre))]


def aller(x, y, z, lacet):
    def f(monde):
        pc = GS.get_player_controller(monde, 0)
        pc.get_controlled_pawn().set_actor_location(unreal.Vector(x * 100, y * 100, z * 100), False, True)
        pc.set_control_rotation(unreal.Rotator(roll=0, pitch=0, yaw=lacet))
        etat["images"] = []
    return f


TITRE = "-Titre" in unreal.SystemLibrary.get_command_line()   # avec le titre et le lobby, comme le createur
PLAN = [(0.5, c("HotPoint.Lanceur.Touche")), (1.5, c("HotPoint.Lanceur.Touche entree")), (4.0, c("HotPoint.Lobby.Demander pret 1"))] if TITRE else []
PLAN += [(14.0, c("r.GPUCsvStatsEnabled 1", "csvprofile start"))]
PLAN += essai("depart tel quel 1") + essai("depart tel quel 2")
PLAN += essai("depart pluie", ["HotPoint.Meteo PLUIE 0"]) + essai("depart soleil", ["HotPoint.Meteo SOLEIL 0"])
PLAN += essai("depart soleil sans personnages", ["ShowFlag.SkeletalMeshes 0"], ["ShowFlag.SkeletalMeshes 2"])
PLAN += essai("depart soleil fin")
PLAN += [(0.1, c("csvprofile stop")), (3.0, c("quit"))]


def tic(dt):
    monde = unreal.find_object(None, VILLE)
    pc = GS.get_player_controller(monde, 0) if monde else None
    if pc is None or (not TITRE and pc.get_controlled_pawn() is None):
        return
    if etat["t"] is None:
        etat["t"] = 0.0
        log("DEPART")
        return
    etat["t"] += dt
    etat["images"].append(dt)
    if etat["i"] < len(PLAN) and etat["t"] >= PLAN[etat["i"]][0]:
        action = PLAN[etat["i"]][1]
        etat["t"] = 0.0
        etat["i"] += 1
        try:
            action(monde)
        except Exception as e:
            log("ERREUR etape %d : %s" % (etat["i"], e))


etat["h"] = unreal.register_slate_post_tick_callback(tic)
log("script charge")
