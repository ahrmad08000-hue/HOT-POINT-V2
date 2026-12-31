"""DA5 : on passe à pied dans la grande boutique témoin (balayage de la capsule du joueur dans la carte, sans fenêtre) :
chaque porte, le tour du comptoir, l'arrière-boutique, la cour et le passage.
  python -I Tools/ville_neuve/lancer_unreal.py controler_fournil"""
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
ICI = R + "Tools/ville_neuve"
sys.path.insert(0, ICI)
sys.dont_write_bytecode = True
import fournil as F  # noqa: E402

RAYON, DEMI, BAS = 34.0, 75.0, 25.0        # la capsule ; 25 cm sous elle : les bordures qu'on enjambe

S = F.salle                                  # (g, s) de la salle -> (x, d)
# les trajets, en (x, d) de la boutique
TRAJETS = {
    "porte de la petite rue": [(7.97, -1.5), (7.97, 1.4)],
    "porte du pan coupé": [(-2.07, -0.1), (-0.77, 1.9)],
    "porte de gauche": [(-8.73, 7.27), (-6.55, 8.28)],
    "de la porte au fond de la salle": [S(0.0, 0.6), S(0.6, 3.0), S(0.3, 6.5)],
    "derrière le comptoir, jusqu'à la réserve": [S(0.3, 1.55), S(-3.6, 1.55), S(-3.3, 4.2), S(-2.6, 7.6), S(-1.8, 9.0), S(-1.8, 10.3)],
    "salle -> atelier -> petite rue": [S(0.0, 0.6), (2.6, 1.55), (3.9, 1.55), (7.97, 1.4)],
    "atelier -> réserve": [(7.97, 1.4), (8.2, 5.0), S(3.9, 11.1), S(2.0, 11.1)],
    "réserve vers la cour": [S(2.0, 11.1), (5.9, 11.9), (5.9, 14.5)],
    "porte de gauche -> réserve": [(-6.55, 8.28), (-2.0, 11.8), (1.2, 12.0), S(-1.8, 10.3)],
    "cour, passage, rue": [(5.9, 14.5), (12.2, 14.3), (12.2, 12.9), (11.2, 0.1), (11.2, -1.8)],
}
# des murs qui DOIVENT arrêter
MURS = {
    "mur de gauche de la salle": [S(2.3, 5.5), S(3.8, 5.5)],
    "mur de droite de la salle": [S(-3.4, 3.0), S(-5.3, 3.0)],
    "mur du fond de la salle": [S(-0.4, 8.8), S(-0.4, 10.4)],
    "mur de la cour": [(1.0, 11.6), (1.0, 14.6)],
    "mur du passage": [(8.75, 3.2), (11.0, 3.2)],
    "comptoir": [S(-0.9, 3.4), S(-3.3, 3.4)],
}


def point(x, d):
    wx, wy = F.monde(x, d)
    return u.Vector(100 * wx, 100 * wy, 100 * (F.Z + 0.02) + BAS + DEMI)


def balayer(monde, a, b):
    """Ce qui arrête la capsule de a à b (nom de l'acteur) ; None si la voie est libre."""
    h = u.SystemLibrary.capsule_trace_single(monde, point(*a), point(*b), RAYON, DEMI, u.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                             False, [], u.DrawDebugTrace.NONE, True)
    if h is None:
        return None
    t = h.to_tuple()
    if not t[0]:
        return None
    acteur = next((v for v in t if isinstance(v, u.Actor)), None)
    impact = next((v for v in t if isinstance(v, u.Vector)), None)
    x, d = F.local(impact.x / 100, impact.y / 100) if impact else (0, 0)
    return f"{acteur.get_actor_label() if acteur else '?'} vers x={x:.1f} d={d:.1f}"


def main():
    niveau = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert niveau.load_level("/Game/VilleNeuve/L_VilleNeuve")
    monde = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    echecs = []
    # les maillages se préparent en arrière-plan : on les attend (sans quoi la capsule traverse ceux qui ne sont pas prêts)
    outils = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if a.get_actor_label().startswith(("VN_Fournil_", "VN_Salles", "VN_Fac_")):
            for c in a.get_components_by_class(u.StaticMeshComponent):
                if c.static_mesh:
                    outils.get_simple_collision_count(c.static_mesh)
    for nom, pts in TRAJETS.items():
        arrets = [r for r in (balayer(monde, a, b) for a, b in zip(pts, pts[1:])) if r]
        u.log_warning(f"FOURNIL trajet {nom} : {'libre' if not arrets else 'ARRÊTÉ par ' + ' ; '.join(arrets)}")
        echecs += [nom] if arrets else []
    for nom, pts in MURS.items():
        r = balayer(monde, *pts)
        u.log_warning(f"FOURNIL {nom} : {'arrête bien (' + r + ')' if r else 'TRAVERSÉ'}")
        echecs += [] if r else [nom]
    # on voit le vendeur depuis la place des clients (sans quoi on ne peut pas le braquer)
    def oeil(x, d, z):
        wx, wy = F.monde(x, d)
        return u.Vector(100 * wx, 100 * wy, 100 * (F.Z + z))

    h = u.SystemLibrary.line_trace_single(monde, oeil(*F.salle(*F.CLIENTS[0]), 1.65), oeil(*F.salle(*F.VENDEUR), 1.35), u.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                          False, [], u.DrawDebugTrace.NONE, True)
    masque = h is not None and h.to_tuple()[0]
    u.log_warning(f"FOURNIL vue du vendeur depuis la place des clients : {'MASQUÉE' if masque else 'libre'}")
    echecs += ["vue du vendeur"] if masque else []
    u.log_warning(f"FOURNIL CONTROLE {'OK' if not echecs else 'ECHECS ' + str(echecs)}")


main()
