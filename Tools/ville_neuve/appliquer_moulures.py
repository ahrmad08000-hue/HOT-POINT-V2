"""24/12 : ôte de la carte OUVERTE les moulures sans mur derrière elles (règle : reliefs.avec_mur, la même que construire.reliefs).

Lancé dans l'éditeur par le MCP (PythonScriptingTools). APPLIQUER = False : relevé et chemins des fichiers à verrouiller seulement.
"""
import os
import sys

import unreal as u

sys.path.insert(0, os.path.join(os.path.abspath(u.Paths.project_dir()), "Tools", "ville_neuve"))
import reliefs as R  # noqa: E402


def murs(acteurs):
    """Comme construire.murs_des_batiments (construire.py ne s'importe pas : il lance la construction)."""
    sortie = set()
    for a in acteurs:
        if not a.get_actor_label().startswith("VN_Batiments_"):
            continue
        for c in a.get_components_by_class(u.StaticMeshComponent):
            sm, t = c.static_mesh, c.get_world_transform()
            for i in range(sm.get_num_sections(0)):
                v, tri, *_ = u.ProceduralMeshLibrary.get_section_from_static_mesh(sm, 0, i)
                pts, tri = [u.MathLibrary.transform_location(t, p).to_tuple() for p in v], list(tri)
                for k in range(0, len(tri), 3):
                    q = [pts[n] for n in tri[k:k + 3]]
                    xy = sorted({(round(p[0], 1), round(p[1], 1)) for p in q})
                    if len(xy) == 2:
                        sortie.add((xy[0][0] / 100, xy[0][1] / 100, xy[1][0] / 100, xy[1][1] / 100,
                                    min(p[2] for p in q) / 100, max(p[2] for p in q) / 100))
    return sortie


def lancer(appliquer=False):
    acteurs = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    m, bilan, paquets = murs(acteurs), {"murs": 0}, []
    bilan["murs"] = len(m)
    for a in acteurs:
        nom = a.get_actor_label()[len("VN_Relief_"):] if a.get_actor_label().startswith("VN_Relief_") else ""
        if nom not in R.MODULES or nom == "corniche_plate":
            continue
        (c,) = a.get_components_by_class(u.InstancedStaticMeshComponent)
        poses = []
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, True)
            poses.append((*t.translation.to_tuple(), t.rotation.rotator().yaw, t.scale3d.to_tuple(), i))
        gardees, otees = R.avec_mur(poses, m, nom)
        bilan[nom] = dict(gardees=len(gardees), otees=len(otees), fichier=a.get_package().get_name())
        if appliquer and otees:
            a.modify()
            c.modify()
            c.remove_instances([p[5] for p in otees])
            assert c.get_instance_count() == len(gardees), (nom, c.get_instance_count())
            paquets.append(a.get_package())
    if paquets:
        assert u.EditorLoadingAndSavingUtils.save_packages(paquets, True), "enregistrement incomplet"
        bilan["enregistres"] = len(paquets)
    return bilan
