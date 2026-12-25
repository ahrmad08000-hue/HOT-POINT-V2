"""TG1F : contrôle dans l'éditeur ouvert (après navigation.py) : chaque pièce de la cathédrale se rejoint à pied depuis la route, et l'inverse
(aucun cul-de-sac sans retour) ; la salle du trésor est comptée porte ouverte (la porte est posée par le jeu)."""
import math

import unreal as u

S = 5.4
PIECES = dict(route=(139, 2, None), parvis=(65, 8, 3.0), rampe=(90, -25.8, None), narthex=(26, 2.0, S), nef=(4, 0, S), bas_cote_n=(4, 9, S), bas_cote_s=(4, -9, S), bras_n=(-7.3, 17.5, S), bras_s=(-7.3, -17.5, S),
              choeur=(-24, 2.4, S + 0.51), deambulatoire=(-39.5, 0, S), sacristie=(-25, 17, S), bureau=(-21.4, 17, S), derriere=(-36, 20, S), clocher_n=(27, 12, S), clocher_s=(27, -12, S), tribune=(24, 3, S + 9.5),
              galerie_n=(0, 9.5, S + 9.5), galerie_s=(0, -9.5, S + 9.5), ronde_n=(5, 7.8, S + 19), ronde_s=(5, -7.8, S + 19), cloches_n=(27, 9.5, S + 28.5), cloches_s=(27, -9.5, S + 28.5), gisants=(-8.5, 0, 0), gardes=(-22, -5.5, 0),
              couloir=(-23, 0, 0), tresor=(-33, 3.5, 0), passage=(-35, 9.6, 0), porte_crypte=(-52.5, 9.6, None))
A, X, Y, Z = math.radians(121.5), 175.0, -575.0, 26.3
W = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
N = u.NavigationSystemV1


def monde(p):
    x, y = X + math.cos(A) * p[0] - math.sin(A) * p[1], Y + math.sin(A) * p[0] + math.cos(A) * p[1]
    if p[2] is not None:
        return u.Vector(x * 100, y * 100, (Z + p[2]) * 100 + 20), 60.0
    return u.Vector(x * 100, y * 100, 2000), 1500.0


sur = {}
for n, p in PIECES.items():
    v, h = monde(p)
    q = N.project_point_to_navigation(W, v, None, None, u.Vector(120, 120, h))
    if q is None:
        u.log_warning("TG1 HORS DES CHEMINS : " + n)
    else:
        sur[n] = q


def relie(a, b):
    c = N.find_path_to_location_synchronously(W, a, b)
    return (c is not None and c.is_valid() and not c.is_partial()), (c.get_path_length() / 100 if c else 0)


coupes = 0
if "nef" in sur:
    for n, q in sur.items():
        if n == "nef":
            continue
        (ok, l), (ok2, _) = relie(sur["nef"], q), relie(q, sur["nef"])
        coupes += not (ok and ok2)
        u.log_warning(f"TG1 {n} : {'%.0f m' % l if ok and ok2 else 'COUPÉ (aller %s, retour %s)' % (ok, ok2)}")
u.log_warning(f"TG1 cathédrale : {len(sur)} pièces sur {len(PIECES)} sur les chemins, {coupes} coupées")
