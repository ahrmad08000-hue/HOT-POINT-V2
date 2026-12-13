"""Relevé du chemin à pied jusqu'au yacht du milliardaire (fiche TM3, tour 17 ; carte vivante, TASKS/TM3-fonctions-elements.md §3) :
des tirs de haut en bas sur la racine de la jetée, la rampe, le quai, l'escalier, le ponton, la passerelle et le pont du yacht ;
chaque tir doit trouver un sol solide à la hauteur prévue (collision simple, comme le personnage et les roues) ; le passage entre
les deux barrières Vauban doit rester libre. Écrit Saved/Claude/TM3/releve_yacht.txt (« RÉSULTAT : VERT » ou « ROUGE »).
Lancé par `python -I Tools/ville_neuve/lancer_unreal.py verifier_yacht` (sans fenêtre). Rien n'est modifié.
Les cotes viennent de Tools/ville_neuve/blender/marine.py (JETEE, Z_QUAI_JETEE, PONTON, Z_PONTON, YACHT_QUAI, PASSERELLE_D).
"""
import math
import os

import unreal

CARTE = "/Game/VilleNeuve/L_VilleNeuve"
RAPPORT = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Saved", "Claude", "TM3", "releve_yacht.txt")
JETEE = ((-728.0, -42.0), (-885.0, -62.0))
Z_EAU = -6.0
ZQ, ZP = Z_EAU + 3.0, Z_EAU + 1.5          # dessus du quai de la jetée, du ponton
RAMPE = 26.0


def point(d, c):
    (ax, ay), (bx, by) = JETEE
    L = math.hypot(bx - ax, by - ay)
    u = ((bx - ax) / L, (by - ay) / L)
    n = (-u[1], u[0])
    return ax + u[0] * d + n[0] * c, ay + u[1] * d + n[1] * c


def tir(monde, x, y):
    debut = unreal.Vector(x * 100, y * 100, 4000.0)
    fin = unreal.Vector(x * 100, y * 100, -1500.0)
    r = unreal.SystemLibrary.line_trace_single(monde, debut, fin, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                               unreal.DrawDebugTrace.NONE, True)
    coup = r[1] if isinstance(r, tuple) else r
    t = coup.to_tuple() if coup is not None else (False,)
    if not t[0]:
        return None, ""
    acteur = coup.hit_actor if hasattr(coup, "hit_actor") else None
    nom = str(acteur.get_actor_label()) if acteur else ""
    return (coup.impact_point.z / 100.0 if hasattr(coup, "impact_point") else t[5].z / 100.0), nom


# (nom, d, c, z attendu ou None (pont du yacht : entre z_min et z_max), tolérance ou (z_min, z_max))
POINTS = [("racine (herbe)", -6.0, 0.0, 0.04, 0.12),
          ("rampe, milieu", 13.0, 0.0, 0.04 + (ZQ - 0.04) * 13.0 / RAMPE, 0.2),
          ("quai", 40.0, 0.0, ZQ, 0.1), ("quai", 100.0, 1.5, ZQ, 0.1), ("quai, près du phare", 150.0, -1.0, ZQ, 0.1),
          ("ponton", 80.0, 12.0, ZP, 0.1), ("ponton, bout", 105.0, 12.0, ZP, 0.1),
          ("passerelle, milieu", 76.0, 15.5, ZP + (Z_EAU + 2.25 - ZP) * 0.5, 0.15),
          ("pont latéral du yacht", 76.0, 16.85, None, (Z_EAU + 1.6, Z_EAU + 3.2)),
          ("yacht, milieu", 80.0, 19.9, None, (Z_EAU + 1.6, Z_EAU + 10.5)),
          ("passage entre les barrières Vauban", -3.0, 0.0, 0.04, 0.12),
          ("barrière Vauban (solide)", -3.0, 2.0, None, (0.6, 1.4))]
for k in range(6):                         # marches de l'escalier, du quai au ponton (au milieu de chaque marche)
    c = 3.0 + (8.5 - 3.0) * (k + 0.5) / 6
    POINTS.append((f"marche {k + 1}", 80.0, c, ZQ - (k + 1) * (ZQ - ZP) / 6, 0.08))


def main():
    lignes, erreurs = [], 0
    unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(CARTE)
    monde = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for nom, d, c, attendu, tol in POINTS:
        x, y = point(d, c)
        z, acteur = tir(monde, x, y)
        if attendu is not None:
            bon = z is not None and abs(z - attendu) <= tol
            visee = f"{attendu:+.2f} ± {tol}"
        else:
            bon = z is not None and tol[0] <= z <= tol[1]
            visee = f"entre {tol[0]:+.1f} et {tol[1]:+.1f}"
        erreurs += 0 if bon else 1
        lignes.append(f"{'ok ' if bon else 'NON'} {nom:38s} (d {d:6.1f}, c {c:5.1f}) : z = "
                      f"{('%+.2f' % z) if z is not None else 'aucun sol'} (attendu {visee}) {acteur}")
    lignes.append(f"{erreurs} erreur(s)")
    lignes.append("RÉSULTAT : " + ("VERT" if erreurs == 0 else "ROUGE"))
    os.makedirs(os.path.dirname(RAPPORT), exist_ok=True)
    with open(RAPPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lignes) + "\n")
    unreal.log("TM3 verifier_yacht : " + lignes[-1])


main()
