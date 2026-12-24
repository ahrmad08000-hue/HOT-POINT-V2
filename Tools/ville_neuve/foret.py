"""24/12 : la forêt des montagnes du décor (acteur VN_Foret_Montagnes). Avant : des carrés de forêt aux bords nets, et des pentes nues
au-dessus. Tirage par surface sur les triangles du décor (Saved/Claude/TM6/decor.json) : dense au pied, clairsemée en montant, jamais sur
une pente raide (rochers), des clairières par un bruit doux ; plus serrée près de la ville qu'au loin. Arbres légers (72 à 132
triangles, Nanite), sans ombre ni collision (hors de la zone de jeu).

  python -I -B Tools/ville_neuve/foret.py   puis, dans l'éditeur ouvert : import foret ; foret.appliquer()
"""
import collections
import json
import math
import os
import random

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER = os.path.join(os.path.dirname(os.path.dirname(ICI)), "Saved", "Claude", "TM6")
ACTEUR = "VN_Foret_Montagnes"
CENTRE = (0.0, 140.0)
LISIERE_M, SOMMET_M = 260.0, 620.0          # au-dessus de 260 m la forêt s'éclaircit, plus rien à 620 m
PORTEE_M = 3600.0


def bruit(x, y):
    """Bruit doux dans [0, 1] (somme de sinus déphasés) : clairières de 150 à 400 m, sans grille visible."""
    v = math.sin(x / 71 + 1.7 * math.sin(y / 113)) + math.sin(y / 83 + 1.3 * math.sin(x / 97)) + 0.6 * math.sin((x + y) / 41)
    return 0.5 + v / 5.2


def calculer(decor, obj, graine=2412):
    rng = random.Random(graine)
    pris = collections.Counter()
    for nom, groupes in obj.items():
        if nom.startswith("VN_Arbre_"):
            for p in groupes[0][4]:
                pris[int(p[0] // 2500), int(p[1] // 2500)] += 1
    poses = collections.defaultdict(list)
    for v, t in decor.values():
        for i in range(0, len(t), 3):
            p = [[q / 100 for q in v[k]] for k in t[i:i + 3]]
            a, b = [p[1][k] - p[0][k] for k in range(3)], [p[2][k] - p[0][k] for k in range(3)]
            n = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
            aire = abs(n[2]) / 2
            norme = math.sqrt(sum(q * q for q in n)) or 1.0
            pente = abs(n[2]) / norme
            g = [sum(q[k] for q in p) / 3 for k in range(3)]
            d = math.dist(g[:2], CENTRE)
            if aire < 1 or pente < 0.72 or g[2] < 4 or g[2] > SOMMET_M or d > PORTEE_M:
                continue
            espace = 17.0 + 24.0 * min(1.0, max(0.0, (d - 900) / 2400))
            alt = 1.0 if g[2] < LISIERE_M else 1.0 - (g[2] - LISIERE_M) / (SOMMET_M - LISIERE_M)
            combien = aire / espace ** 2
            for _ in range(int(combien) + (rng.random() < combien % 1)):
                r, s = math.sqrt(rng.random()), rng.random()
                w = (1 - r, r * (1 - s), r * s)
                x, y, z = (sum(w[k] * p[k][c] for k in range(3)) for c in range(3))
                f = min(1.0, max(0.0, (bruit(x, y) - 0.30) / 0.25)) * alt
                if rng.random() > f or pris[int(x // 25), int(y // 25)]:
                    continue
                genre = "Conifere_loin" if rng.random() < 0.25 + 0.6 * min(1.0, g[2] / 300) else "Feuillu_loin"
                e = rng.uniform(1.0, 1.7) * (1.0 + 0.5 * min(1.0, max(0.0, (d - 900) / 2400)))
                poses[genre].append([round(q, 1) for q in (x * 100, y * 100, z * 100 - 30, rng.uniform(0, 360))] + [round(e, 2)] * 3)
    return poses


def appliquer():
    import unreal as u
    import instances
    with open(os.path.join(DOSSIER, "foret.json")) as f:
        poses = json.load(f)
    # le « pin lointain » de la carte (VN_Arbre_Pin_loin) se lisait comme une soucoupe volante (photo 62) : même place, feuillu lointain
    acteurs = {a.get_actor_label(): a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
    (pin,), (feuillu,) = (acteurs["VN_Arbre_" + k].get_components_by_class(u.InstancedStaticMeshComponent) for k in ("Pin_loin", "Feuillu_loin"))
    if pin.static_mesh != feuillu.static_mesh:
        pin.modify()
        pin.set_static_mesh(feuillu.static_mesh)
        for i, m in enumerate(feuillu.get_materials()):
            pin.set_material(i, m)
        assert u.EditorLoadingAndSavingUtils.save_packages([acteurs["VN_Arbre_Pin_loin"].get_package()], True)
    return instances.appliquer(u, ACTEUR, {k: dict(modele="VN_Arbre_" + k, poses=v) for k, v in poses.items()})


if __name__ == "__main__":
    poses = calculer(json.load(open(os.path.join(DOSSIER, "decor.json"))), json.load(open(os.path.join(DOSSIER, "obj.json"))))
    with open(os.path.join(DOSSIER, "foret.json"), "w") as f:
        json.dump(poses, f)
    print({k: len(v) for k, v in poses.items()}, sum(map(len, poses.values())))
