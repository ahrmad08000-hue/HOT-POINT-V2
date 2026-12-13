"""Relevé de la carte de la ville neuve par tirs de rayon (fiche TM3, TM3b tâche 3 ; TM3d : avec le relief). Script d'Unreal :

  python -I Tools/ville_neuve/lancer_unreal.py verifier

Charge /Game/VilleNeuve/L_VilleNeuve et tire des rayons de haut en bas :
  - le long de tous les tronçons du plan (donc de toutes les arêtes de Graphe_VilleNeuve.json), tous les 2 m, au milieu de chaque
    chaussée (de chaque sens quand il y a un terre-plein) et à ± 40 % de la chaussée : un sol est trouvé ; hors des carrefours,
    la chaussée est à la hauteur du plan (± 3 cm : le relief, ou le profil des tunnels) et ne fait aucune marche de plus de 3 cm
    d'un tir au suivant (chaque tir part de 2,5 m au-dessus de la chaussée attendue : un pont au-dessus ne le gêne pas) ;
  - sur une grille de 10 m qui couvre toute la carte : jamais de trou.
Écrit Saved/Claude/TM3/releve.txt, qui finit par « RÉSULTAT : VERT » ou « RÉSULTAT : ROUGE ».
"""
import math
import os

import unreal

import formes
import plan as P

CARTE = "/Game/VilleNeuve/L_VilleNeuve"
RAPPORT = os.path.join(P.SORTIE, "releve.txt")
PAS_RELEVE_M = 2.0
GRILLE_M = 10.0
TOLERANCE_Z_M = 0.03
MARCHE_MAX_M = 0.03
BOUT_IMPASSE_M = 3.0
PAS_BORD_M = 4.0
ECART_TROTTOIR_M = 1.2       # au-delà de la glissière du périphérique (posée à 0,3-0,7 m du bord)
HAUT_TROTTOIR_M = 0.12
RAYON_BORDURE_M = 30.0       # TM3d : coins arrondis de sol.py (tangente jusqu'à 40 m aux carrefours en pointe)
RACCORD_M = 20.0
OBSTACLE_MAX_M = 0.13
ASPHALTE_MAX_M = 0.03
PLAT = False    # TM3d : la chaussée suit le relief (SOL, PONT) ou le profil du tronçon (TUNNEL)
ROUTES_DE_CAMPAGNE = {"AUTOROUTE", "ROUTE", "LACET", "PISTE"}   # accotements à niveau : pas de trottoir à relever
AU_DESSUS_M = 2.5


IGNORES = []      # les voitures garées : ce ne sont pas des défauts de la carte


def tir(monde, x, y, haut=200.0, bas=-30.0, decale=False):
    """Hauteur (m) du premier obstacle sous (x, y), ou None."""
    debut = unreal.Vector(x * 100, y * 100, haut * 100)
    fin = unreal.Vector(x * 100, y * 100, bas * 100)
    # collision SIMPLE, comme les roues (DVKVehicleComponent.cpp l. 479) : « complexe = simple » est ainsi prouvé
    r = unreal.SystemLibrary.line_trace_single(monde, debut, fin, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, IGNORES,
                                               unreal.DrawDebugTrace.NONE, True)
    coup = r[1] if isinstance(r, tuple) else r
    t = coup.to_tuple() if coup is not None else (False,)
    if not t[0]:            # blocking_hit
        if not decale:
            # un tir pile sur l'arête commune de deux maillages voisins peut passer entre eux : on retire 5 cm à côté
            return tir(monde, x + 0.05, y + 0.05, haut, bas, decale=True)
        return None
    return coup.impact_point.z / 100.0 if hasattr(coup, "impact_point") else t[5].z / 100.0


def z_le_long(t, ligne):
    """La hauteur du profil du tronçon t aux points d'une ligne densifiée de son axe (même début)."""
    s = P.longueurs(ligne)
    sortie, j = [], 0
    for d in s:
        while j < len(t.s) - 2 and t.s[j + 1] < d:
            j += 1
        u = (d - t.s[j]) / ((t.s[j + 1] - t.s[j]) or 1.0)
        sortie.append(t.z[j] + (t.z[j + 1] - t.z[j]) * max(0.0, min(1.0, u)))
    return sortie


def main():
    lignes, erreurs = [], []
    if not unreal.EditorAssetLibrary.does_asset_exist(CARTE):
        erreurs.append(f"carte absente : {CARTE}")
    else:
        # les maillages chargés se préparent en arrière-plan (leur collision n'existe qu'à la fin) : on les prépare tout de suite
        unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(CARTE)
        monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        IGNORES.extend(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
                       if str(a.get_actor_label()).startswith("VN_Voiture"))
        plan = P.Plan()
        plan.analyser()
        zones = formes.zones_carrefours(plan, formes.MARGE_MARQUAGE_M, formes.LOIN_CARREFOUR_MARQUAGE_M, plat=PLAT)
        tirs = 0
        for t in plan.troncons:
            ty = t.type
            if ty.terre_plein > 0:
                decalages = [d * (ty.terre_plein / 2 + ty.voies * ty.largeur_voie / 2) for d in (-1, 1)]
            else:
                decalages = [0.0]
            decalages += [-0.4 * ty.chaussee, 0.4 * ty.chaussee]
            ligne_m = P.densifier(t.points, PAS_RELEVE_M)
            z_axe = z_le_long(t, ligne_m)
            for d in decalages:
                points = P.decaler(ligne_m, d)
                precedent = None
                for k, p in enumerate(points):
                    if t.sortie and (k * PAS_RELEVE_M > P.longueurs(points)[-1] - BOUT_IMPASSE_M):
                        continue    # le bout d'une impasse (belvédère) : la bordure de fin
                    attendu = t.z_au_point(p, plan.relief)
                    z = tir(monde, p[0], p[1], attendu + AU_DESSUS_M)
                    tirs += 1
                    if z is None:
                        erreurs.append(f"{t.nom} : pas de sol en ({p[0]:.1f}, {p[1]:.1f})")
                        precedent = None
                        continue
                    if any(P.dist(p, c) < r for c, r in zones):
                        precedent = None
                        continue
                    if abs(z - attendu) > TOLERANCE_Z_M:
                        erreurs.append(f"{t.nom} : chaussée à {z:+.3f} m en ({p[0]:.1f}, {p[1]:.1f}) (décalage {d:+.1f} m)")
                    # une marche : l'écart à la hauteur attendue change brusquement d'un tir au suivant (la pente, elle, est permise)
                    if precedent is not None and abs((z - attendu) - precedent) > MARCHE_MAX_M:
                        erreurs.append(f"{t.nom} : marche de {abs((z - attendu) - precedent) * 100:.0f} cm en ({p[0]:.1f}, {p[1]:.1f})")
                    precedent = z - attendu
        # relecture finale du 04/11 : (1) le trottoir est là entre deux routes proches (aucune soudure) ; (2) rien de plus de
        # OBSTACLE_MAX_M sur la chaussée, carrefours compris (glissière ou immeuble sur l'asphalte)
        rubans = [(t.nom, r, (min(p[0] for p in r), min(p[1] for p in r), max(p[0] for p in r), max(p[1] for p in r)))
                  for t in plan.troncons for r in formes.rubans_troncon(t, t.type.chaussee)]

        def sur_une_chaussee(p, sauf):
            return any(nom != sauf and b[0] <= p[0] <= b[2] and b[1] <= p[1] <= b[3] and P.dans_polygone(p, r) for nom, r, b in rubans)

        # là où le constructeur arrondit les bordures (disques des carrefours) et aux raccords bout à bout de deux routes, le
        # trottoir peut manquer : c'est voulu
        disques = [(d, (min(p[0] for p in d), min(p[1] for p in d), max(p[0] for p in d), max(p[1] for p in d)))
                   for d in formes.disques_carrefours(plan, RAYON_BORDURE_M + 2, plat=PLAT)]
        raccords = [p for p, a, _, b, _ in plan.liaisons if plan.par_nom[a].route != plan.par_nom[b].route]

        def arrondi_voulu(p):
            return (any(b[0] <= p[0] <= b[2] and b[1] <= p[1] <= b[3] and P.dans_polygone(p, d) for d, b in disques)
                    or any(P.dist(p, q) < RACCORD_M for q in raccords))

        for t in plan.troncons:
            ty = t.type
            ligne_m = P.densifier(t.points, PAS_BORD_M)
            longueur = P.longueurs(ligne_m)[-1]
            z_axe = z_le_long(t, ligne_m)
            trottoir = ty.chaussee / 2 + max(ty.bord / 2, ECART_TROTTOIR_M)
            avec_trottoir = ty.nom not in ROUTES_DE_CAMPAGNE and t.niveau in ("SOL", "PONT")
            for d in ((-trottoir, trottoir) if avec_trottoir else ()):
                for k, p in enumerate(P.decaler(ligne_m, d)):
                    if t.sortie and k * PAS_BORD_M > longueur - BOUT_IMPASSE_M:
                        continue
                    if arrondi_voulu(p) or sur_une_chaussee(p, t.nom):
                        continue
                    sol_ici = plan.relief.hauteur(p)
                    z = tir(monde, p[0], p[1], sol_ici + AU_DESSUS_M)
                    tirs += 1
                    # de l'asphalte là où il faut un trottoir (la première marche de la bordure, à 6 cm, compte comme trottoir)
                    if z is not None and z - sol_ici < ASPHALTE_MAX_M:
                        erreurs.append(f"{t.nom} : de l'asphalte au lieu du trottoir en ({p[0]:.1f}, {p[1]:.1f}) (routes soudées ?)")
            for d in [x * ty.chaussee for x in (-0.48, 0.48)] + ([0.0] if ty.terre_plein <= 0 else []):
                for k, p in enumerate(P.decaler(ligne_m, d)):
                    if t.sortie and k * PAS_BORD_M > longueur - BOUT_IMPASSE_M:
                        continue
                    attendu = t.z_au_point(p, plan.relief)
                    z = tir(monde, p[0], p[1], attendu + AU_DESSUS_M)
                    tirs += 1
                    if z is not None and z - attendu > OBSTACLE_MAX_M:
                        erreurs.append(f"{t.nom} : obstacle de {z - attendu:.2f} m sur la chaussée en ({p[0]:.1f}, {p[1]:.1f})")
        pm = unreal.EditorAssetLibrary.load_asset("/Game/VilleNeuve/Physique/PM_VN_Glissiere")
        if pm and not (pm.get_editor_property("override_friction_combine_mode")
                       and pm.get_editor_property("friction_combine_mode") == unreal.FrictionCombineMode.MIN):
            erreurs.append("glissière : le frottement se combine par la moyenne (il faut « Min » pour glisser le long)")
        trous = 0
        for i in range(int((P.X_MAX - P.X_MIN) / GRILLE_M) + 1):
            for j in range(int((P.Y_MAX - P.Y_MIN) / GRILLE_M) + 1):
                x = P.X_MIN + 5 + i * GRILLE_M
                y = P.Y_MIN + 5 + j * GRILLE_M
                if P.bord_sol(x, y) < 1:
                    continue
                if tir(monde, x, y) is None:
                    trous += 1
                    if trous <= 30:
                        erreurs.append(f"trou dans le sol en ({x:.0f}, {y:.0f})")
                tirs += 1
        lignes.append(f"{tirs} tirs ; {trous} trou(s) sur la grille de {GRILLE_M:.0f} m")
    lignes.append(f"{len(erreurs)} erreur(s)")
    lignes += erreurs[:200]
    lignes.append("RÉSULTAT : " + ("VERT" if not erreurs else "ROUGE"))
    os.makedirs(P.SORTIE, exist_ok=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    unreal.log("TM3 relevé : " + lignes[-1])


try:
    main()
finally:
    unreal.SystemLibrary.quit_editor()   # lancé avec écran (-ExecCmds), l'éditeur ne se ferme pas seul
