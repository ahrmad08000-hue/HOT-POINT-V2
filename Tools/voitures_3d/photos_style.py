"""Comparaison des finitions sur les voitures de Ville-Neuve en partie."""
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ville_neuve"))
import photos_jeu as pj


def vues(plan):
    t = plan.par_nom["AV_CENTRE_NORD"]
    i = len(t.points) // 3
    a, b = t.points[i], t.points[i + 2]
    angle = math.atan2(b[1] - a[1], b[0] - a[0])
    c, s = math.cos(angle), math.sin(angle)

    def depart(numero, avant, lateral, haut):
        d = 12 + 9 * (numero - 1)
        e = t.type.chaussee / 2 - 2.2
        x, y = a[0] + d*c + e*s, a[1] + d*s - e*c
        z = plan.relief.hauteur((x, y))
        return pj.vise((x + avant*c - lateral*s, y + avant*s + lateral*c, z + haut + .7), (x, y, z + 1.53))

    def stationnement(y):
        x = -299.2
        z = plan.relief.hauteur((x, y))
        return pj.vise((x - 3.85, y - 4.1, z + 2.45), (x, y, z + 1.53))

    return [("70_calandre",) + depart(1, 4.25, 3.9, 1.23),
            ("71_arriere",) + depart(1, -4.1, 4.25, 1.82),
            ("72_berline",) + stationnement(19.0),
            ("73_citadine",) + stationnement(74.8),
            ("74_avenue",) + depart(4, 5.2, 3.9, 1.55),
            ("75_break",) + stationnement(87.2)]


# Banc optique facultatif. On envoie les mêmes signaux que la circulation au
# fourgon stationné, pour la durée de la partie de test uniquement.
ESSAI_FEUX = """
        classe = unreal.load_class(None, "/Script/HotPoint.HotPointVoiture")
        for acteur in unreal.GameplayStatics.get_all_actors_of_class(monde, classe):
            for composant in acteur.get_components_by_class(unreal.StaticMeshComponent):
                sm = composant.static_mesh
                if sm and sm.get_name() == "SM_Embrun_Boitier_Caisse":
                    composant.set_custom_primitive_data_float(4, 1.0)
                    composant.set_custom_primitive_data_float(6, 1.0)
                    composant.set_custom_primitive_data_float(7, 1.0)
                    unreal.log("TC2 banc optique " + acteur.get_name())
"""


if __name__ == "__main__":
    if os.environ.get("TC2_BANC_FEUX") == "1":
        pj.SCRIPT = pj.SCRIPT.replace("        for c in cmds:", ESSAI_FEUX + "        for c in cmds:")
    pj.vues = vues
    sys.exit(pj.main())
