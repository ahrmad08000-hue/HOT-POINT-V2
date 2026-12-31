"""31/12 (T38) : quel geste de mêlée ou de spray cache le moins la vue par les yeux ? Lancé DANS le jeu, depuis une séance
(Tools/joueur/seance_photos.py) : ["cmd", "py \"D:/Hot Point/HotPoint/Tools/joueur/mesurer_gestes_melee.py\""].

Pour chaque animation candidate (et chaque instant de départ), on la joue dans la couche du geste, et à chaque image on projette les bras
(épaule-coude-main, des deux côtés) sur l'écran, comme des cylindres de 6 cm de rayon. On note la part de l'écran qu'ils couvrent au
plus fort, et de combien la main droite se déplace à l'écran (un geste doit se voir). Le résultat : Saved/Claude/seances/gestes_melee.txt
(la dernière ligne est FIN ou ERR)."""
import math
import os
import sys

import unreal

RACINE = os.path.abspath(unreal.Paths.project_dir())
SORTIE = os.path.join(RACINE, "Saved", "Claude", "seances", "gestes_melee.txt")
B = "/Game/MultiplayerFPSKIT/Character/Animations/"
CANDIDATS = ["WeaponAnims/Knife/Anim_Character_Knife_AttackLeft", "WeaponAnims/Knife/Anim_Character_Knife_AttackRight",
             "FistAnims/Anim_Character_AttackR", "FistAnims/Anim_Character_AttackL", "WeaponAnims/Pistol/Anim_Arms_Pistol_Melee",
             "WeaponAnims/Rifle/Anim_Arms_AmericanRifle_Melee", "WeaponAnims/Pistol/Anim_Arms_Pistol_Idle",
             "WeaponAnims/Pistol/Anim_Arms_Pistol_Fire", "WeaponAnims/Granade/Anim_Arms_Granade_Throw"]
DEPARTS = (0.0, 0.15, 0.3)
RAYON_CM = 6.0
W, H = 96, 54                                     # l'écran en cases (16:9)

monde = unreal.find_object(None, "/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve")
pc = unreal.GameplayStatics.get_player_controller(monde, 0)
pion = pc.get_controlled_pawn()
mesh = next(c for c in pion.get_components_by_class(unreal.SkeletalMeshComponent) if c.get_name() == "CharacterMesh0")
anim = mesh.get_anim_instance()
# la couche du geste, comme UHotPointContact::JouerGeste : à mains nues « UpperBody », arme en main « DefaultSlot » (1er argument) ;
# 2e argument : suffixe du fichier de résultat (une mesure mains nues, une arme en main, dans la même séance)
COUCHE = sys.argv[1] if len(sys.argv) > 1 else "UpperBody"
essais = [(c, d) for c in CANDIDATS for d in DEPARTS]
VIDE = {"max": 0.0, "moy": 0.0, "n": 0, "vue": 0, "milieu": 0.0, "course": 0.0, "depart_main": None}
etat = dict(VIDE, i=-1, reste=0.0, len=0.0)
f = open(SORTIE.replace(".txt", (sys.argv[2] if len(sys.argv) > 2 else "") + ".txt"), "w", encoding="utf-8")


def bras():
    """Les points le long des deux bras, en coordonnées de caméra (profondeur, droite, haut)."""
    camera = pc.player_camera_manager
    oeil, tour = camera.get_camera_location(), camera.get_camera_rotation()
    av, dr, ht = unreal.MathLibrary.get_forward_vector(tour), unreal.MathLibrary.get_right_vector(tour), unreal.MathLibrary.get_up_vector(tour)
    pts = []
    for cote in ("r", "l"):
        os_ = [mesh.get_socket_location("%s_%s" % (n, cote)) for n in ("upperarm", "lowerarm", "hand")]
        for a, b in ((os_[0], os_[1]), (os_[1], os_[2])):
            for k in range(9):
                p = a + (b - a) * (k / 8.0)
                v = p - oeil
                pts.append((v.dot(av), v.dot(dr), v.dot(ht)))
        d = mesh.get_socket_location("hand_%s" % cote) - mesh.get_socket_location("lowerarm_%s" % cote)
        fin = mesh.get_socket_location("hand_%s" % cote) + d * 0.35        # les doigts
        v = fin - oeil
        pts.append((v.dot(av), v.dot(dr), v.dot(ht)))
    mains = []
    for cote in ("r", "l"):
        v = mesh.get_socket_location("hand_%s" % cote) - oeil
        mains.append((v.dot(av), v.dot(dr), v.dot(ht)))
    return pts, mains


def ecran(p, demi):
    prof, x, y = p
    k = (W / 2.0) / math.tan(math.radians(demi))
    return W / 2.0 + x / prof * k, H / 2.0 - y / prof * k, RAYON_CM / prof * k


def couverture():
    demi = pc.player_camera_manager.get_fov_angle() / 2.0
    pts, mains = bras()
    pris = bytearray(W * H)
    for p in pts:
        if p[0] < 5.0:                              # derrière l'œil, ou coupé par le plan proche
            continue
        cx, cy, r = ecran(p, demi)
        for j in range(max(0, int(cy - r)), min(H, int(cy + r) + 1)):
            for i in range(max(0, int(cx - r)), min(W, int(cx + r) + 1)):
                if (i + 0.5 - cx) ** 2 + (j + 0.5 - cy) ** 2 <= r * r:
                    pris[j * W + i] = 1
    # une main est « vue » si elle tombe dans l'écran, devant l'œil
    vue = any(p[0] > 5.0 and 0 <= ecran(p, demi)[0] < W and 0 <= ecran(p, demi)[1] < H for p in mains)
    # le milieu de l'écran (le viseur), un carré d'un cinquième de la largeur : un geste ne doit pas le boucher
    milieu = sum(pris[j * W + i] for j in range(H // 2 - 10, H // 2 + 10) for i in range(W // 2 - 10, W // 2 + 10)) / 400.0
    return sum(pris) / float(W * H), mains, vue, milieu


def finir(texte):
    f.write(texte + "\n")
    f.close()
    unreal.unregister_slate_post_tick_callback(etat["h"])


def tic(dt):
    try:
        etat["reste"] -= dt
        part, mains, vue, milieu = couverture()
        if etat["i"] >= 0:
            etat["max"] = max(etat["max"], part)
            etat["moy"] += part
            etat["n"] += 1
            etat["vue"] += 1 if vue else 0
            etat["milieu"] = max(etat["milieu"], milieu)
            if etat["depart_main"] is None:
                etat["depart_main"] = mains
            etat["course"] = max([etat["course"]] + [math.dist(m, m0) for m, m0 in zip(mains, etat["depart_main"])])
        if etat["reste"] > 0:
            return
        if etat["i"] >= 0:
            c, d = essais[etat["i"]]
            f.write("%-52s depart %.2f duree %.2f | couvre au plus %4.1f %% moyen %4.1f %% milieu %3.0f %% | main vue %3.0f %% du temps, bouge de %3.0f cm\n"
                    % (c, d, etat["len"], etat["max"] * 100, etat["moy"] * 100 / max(1, etat["n"]), etat["milieu"] * 100,
                       etat["vue"] * 100.0 / max(1, etat["n"]), etat["course"]))
            f.flush()
        else:
            f.write("repos : couvre %.1f %% (couche %s, %s)\n" % (part * 100, COUCHE, anim.get_class().get_name()))
        etat["i"] += 1
        if etat["i"] >= len(essais):
            finir("FIN")
            return
        c, d = essais[etat["i"]]
        seq = unreal.load_asset(B + c)
        if not seq or d >= seq.get_play_length() - 0.1:
            etat.update(VIDE, reste=0.0, len=0.0)
            return
        etat.update(VIDE, reste=seq.get_play_length() - d + 0.35, len=seq.get_play_length())
        anim.play_slot_animation_as_dynamic_montage(seq, COUCHE, 0.04, 0.1, 1.0, 1, -1.0, d)
    except Exception as e:
        finir("ERR %s" % e)


etat["h"] = unreal.register_slate_post_tick_callback(tic)
