"""Couleurs linéaires de la mer de Ville-Neuve. La matière ajoute ses vagues à ces teintes."""
LARGE = (0.24, 0.30, 0.52)
BORD = (1., 1., 1.)


def couleur(fond, niveau):
    # La côte est à 40 cm sous la surface, puis le fond descend de 6 cm par mètre.
    # Garder le turquoise jusqu'à 8 m du bord et le bleu profond à partir de 118 m.
    t = min(1., max(0., (niveau - fond - .88) / 6.60))
    t = t*t*(3.-2.*t)
    return tuple(1. + (e-1.)*t for e in LARGE)


def couleurs_tuile(tuile):
    """Les triangles adjacents partagent leur sommet, même si leurs centres ont des profondeurs différentes."""
    sortie = [BORD] * len(tuile['liste'])
    for indices, teinte in zip(tuile['faces'], tuile['couleurs'], strict=True):
        for i in indices:
            sortie[i] = teinte
    for i, teinte in tuile.get('mer', {}).items():
        sortie[i] = teinte
    return sortie
