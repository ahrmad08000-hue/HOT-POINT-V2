"""25/12 : les petits magasins et les planques où l'on entre vraiment (fiche TASKS/ENTREES-magasins.md).

Avant, leur porte était peinte sur un mur plein (batiments.py). Ici chacun reçoit le bâtiment du kit de façades (Tools/facades/lieux.py,
comme l'armurerie) : porte ouverte sur la rue, porte de derrière pour fuir, vitrines transparentes, sol, murs et plafond.
Python pur (poses, contrôle des portes) ; appliquer() et raser() dans l'éditeur ouvert, par le MCP :
    exec(open(r"D:/Hot Point/HotPoint/Tools/ville_neuve/devantures.py", encoding="utf-8").read(), globals())
    raser()       # une seule fois, ville d'avant le 25/12 : ôte les immeubles peints des maillages SM_VN_Batiments_* (enseignes gardées) ;
                  # éditeur lancé avec -EnablePlugins=GeometryScripting (le projet ne l'active pas)
    degager()     # ôte les conteneurs du port posés dans un lieu
    appliquer()   # l'acteur VN_Fac_Lieux, refait à chaque appel
puis navigation.py (poser, calculer, verifier, enregistrer).
"""
import csv
import math
import os
import sys

if "__file__" in globals():
    ICI = os.path.dirname(os.path.abspath(__file__))
else:                                                       # exec() dans l'éditeur : le projet ouvert
    import unreal
    ICI = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "ville_neuve")
RACINE = os.path.dirname(os.path.dirname(ICI))
for _d in (os.path.join(RACINE, "Tools", "facades"), ICI):
    if _d not in sys.path:
        sys.path.insert(0, _d)

ACTEUR = "VN_Fac_Lieux"
# rue, fond : place de la porte le long du mur (m, repère du lieu : +y à droite en regardant la rue), là où aucun meuble de
# Data/Commerces_Mobilier.csv ne gêne (plan au sol : controle_devantures.py -Plan) ; couleurs (mur, accent)
TYPES = {
    "SUPERETTE": dict(rue=2.8, fond=-4.0, couleurs=("#E9CFA6", "#1F8F86")),
    "TABAC": dict(rue=3.4, fond=3.8, couleurs=("#D3E0E6", "#A8322B")),
    "BAR": dict(rue=0.0, fond=3.0, couleurs=("#F2C866", "#6B4F3C")),
    "PHARMACIE": dict(rue=3.0, fond=3.0, couleurs=("#F3E6CC", "#2E8B57")),
    "BOULANGERIE": dict(rue=-1.0, fond=-3.0, couleurs=("#F3E6CC", "#B8742A")),
    "BIJOUTERIE": dict(rue=1.0, fond=-2.5, couleurs=("#EFE3C8", "#3A3450"), grilles=True),
    "SNACK": dict(rue=1.0, fond=-3.6, couleurs=("#F2C866", "#C8473A"), etages=0, marge=2.6, socle=True),
    "PLANQUE": dict(rue=-2.5, fond=2.4, couleurs=("#D9C4A2", "#4E6657"), etages=0, style="MAISON"),
}
MARGE_M = 0.35                                              # l'ancien immeuble dépasse un peu de son lot (corniche, socle)


def lots():
    with open(os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv"), newline="", encoding="utf-8-sig") as f:
        return [r for r in csv.DictReader(f) if r["lieu"] and r["style"] in TYPES]


def portes(r):
    import lieux as LX
    t, L, P = TYPES[r["style"]], float(r["longueur_m"]), float(r["profondeur_m"])
    devant, derriere = ("maison", "maison") if t.get("style") == "MAISON" else ("commerce", "service")
    liste = [dict(mur="rue", s=LX.abscisse("rue", L, P, y_lot=t["rue"]), type=devant, ouverte=True),
             dict(mur="fond", s=LX.abscisse("fond", L, P, y_lot=t["fond"]), type=derriere, ouverte=True)]
    if t.get("style") == "MAISON":                          # une planque a l'air d'un garage
        liste.append(dict(mur="rue", s=LX.abscisse("rue", L, P, y_lot=1.5), type="garage"))
    return liste


def pieces(r):
    """Les pièces d'un lieu, repère d'Unreal : [(pièce, [x, y, z cm, lacet, ex, ey, ez, 8 nombres de couleur])]."""
    import facades_kit as FK
    import lieux as LX
    t, L, P = TYPES[r["style"]], float(r["longueur_m"]), float(r["profondeur_m"])
    elems = LX.coque(t.get("style", "COMMERCE"), L, P, etages=t.get("etages", 1), portes=portes(r), palette=t["couleurs"],
                     graine=int("".join(c for c in r["Name"] if c.isdigit())), grilles=t.get("grilles", False))
    if t.get("socle"):                                      # le sol descend derrière (plage) : le même mur de pierre, sous le bâtiment
        etroit = ("RDC_Porte_Etroite", "RDC_Service_Etroite")
        elems = elems + [dict(p, piece="RDC_Plein" if p["piece"] != "Angle_RDC" else "Angle_RDC", z=p["z"] - 4.5 * p["ez"],
                              ex=p["ex"] * (1.6 / 3.0 if p["piece"] in etroit else 1.0))
                         for p in elems if p["piece"] in ("RDC_Vitrine", "RDC_Plein", "Angle_RDC") + etroit]
    cx, cy, nx, ny, hp, hl = FK._rect(r)
    ux, uy = -ny, nx
    ox, oy = cx + nx * hp + ux * hl, cy + ny * hp + uy * hl
    lacet0, z0 = math.degrees(math.atan2(-uy, -ux)), float(r["z_m"])
    sortie = []
    for p in elems:
        z = 0.0 if p["piece"] == "Int_Sol" else p["z"]       # le mobilier est posé au niveau de la rue : sol au plus bas
        pos = (ox - ux * p["x"] - nx * p["y"], oy - uy * p["x"] - ny * p["y"], z0 + z)
        graine = math.modf(abs(math.sin(pos[0] * 1.27 + pos[1] * 3.11 + pos[2] * 4.73) * 43758.5453))[0]
        sortie.append((p["piece"], [*(100.0 * v for v in pos), lacet0 - p["lacet"], p["ex"], p["ey"], p["ez"],
                                    *FK.lineaire(p["mur"]), *FK.lineaire(p["accent"]), p["salissure"], graine]))
    return sortie


def poses():
    par_piece = {}
    for r in lots():
        for piece, pose in pieces(r):
            par_piece.setdefault(piece, []).append(pose)
    return par_piece


def seuils(lignes=None):
    """[(lieu, mur, (x, y) cm du milieu de la porte, (dx, dy) vers l'intérieur)] : pour les contrôles à pied."""
    import facades_kit as FK
    import lieux as LX
    sortie = []
    for r in lots() if lignes is None else lignes:
        cx, cy, nx, ny, hp, hl = FK._rect(r)
        ux, uy = -ny, nx
        for mur, (x, y), (dx, dy) in LX.entrees(2 * hl, 2 * hp, portes(r)):
            sortie.append((r["lieu"], mur, (100 * (cx + nx * hp + ux * hl - ux * x - nx * y), 100 * (cy + ny * hp + uy * hl - uy * x - ny * y)),
                           (-ux * dx - nx * dy, -uy * dx - ny * dy)))
    return sortie


def lampes(u):
    """Une ampoule au plafond de chaque planque : les autres lieux ont leurs plafonniers (Data/Commerces_Kit.csv), pas les planques."""
    import facades_kit as FK
    ges = u.get_editor_subsystem(u.EditorActorSubsystem)
    acteurs = {a.get_actor_label(): a for a in ges.get_all_level_actors()}
    for r in lots():
        if r["style"] != "PLANQUE":
            continue
        cx, cy = FK._rect(r)[:2]
        nom, ou = "VN_Lampe_" + r["lieu"], u.Vector(cx * 100, cy * 100, (float(r["z_m"]) + 2.5) * 100)
        a = acteurs.get(nom) or ges.spawn_actor_from_class(u.PointLight, ou)
        a.set_actor_label(nom)
        a.set_actor_location(ou, False, False)
        a.set_editor_property("is_spatially_loaded", False)
        c = a.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        for k, v in dict(intensity_units=u.LightUnits.CANDELAS, intensity=30.0, attenuation_radius=700.0, source_radius=12.0,
                         light_color=u.Color(r=255, g=214, b=160, a=255), cast_shadows=True, max_draw_distance=3500.0,
                         max_distance_fade_range=600.0).items():
            c.set_editor_property(k, v)
        assert u.EditorLoadingAndSavingUtils.save_packages([a.get_package()], False)


def appliquer():
    import unreal as u
    import facades_kit as FK
    import instances
    lampes(u)
    return instances.appliquer(u, ACTEUR, {k: dict(maillage=FK.PIECES + k, collision=k not in FK.SANS_COLLISION + ("Porte_Acier",),
                                                   ombre=k in FK.OMBRE or k in ("RDC_Plein", "Etage_Plein", "Toit_Tuiles"),
                                                   fin=15000 if k in FK.FIN_150M else 0, poses=v) for k, v in poses().items()})


def degager(ecrire=True, marge=2.0):
    """Ôte les conteneurs du port posés dans un lieu (armurerie du port, entrepôt, station, restaurant : 25/12) ou à moins de `marge` m :
    le tirage de batiments.conteneurs() ne connaissait pas les lots des lieux ajoutés ensuite. Rend {acteur: (paquet, nombre ôté, lieux)}."""
    import unreal as u
    import facades_kit as FK
    with open(os.path.join(RACINE, "Data", "VilleNeuve", "Batiments_VilleNeuve.csv"), newline="", encoding="utf-8-sig") as f:
        tous = [(r["lieu"], FK._rect(r)) for r in csv.DictReader(f) if r["lieu"]]
    bilan, paquets, M = {}, [], u.MathLibrary
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if not a.get_actor_label().startswith("VN_Pack_Conteneur"):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            b, ote, ou = c.static_mesh.get_bounds(), [], set()
            for i in range(c.get_instance_count()):
                t = c.get_instance_transform(i, True)
                q, s = M.transform_location(t, b.origin) / 100, t.scale3d
                f, g = M.transform_direction(t, u.Vector(1, 0, 0)), M.transform_direction(t, u.Vector(0, 1, 0))
                dx, dy = b.box_extent.x * s.x / 100, b.box_extent.y * s.y / 100
                for lieu, (cx, cy, nx, ny, hp, hl) in tous:
                    x, y = q.x - cx, q.y - cy
                    if abs(x * nx + y * ny) < hp + marge + abs(f.x * nx + f.y * ny) * dx + abs(g.x * nx + g.y * ny) * dy and \
                            abs(-x * ny + y * nx) < hl + marge + abs(-f.x * ny + f.y * nx) * dx + abs(-g.x * ny + g.y * nx) * dy:
                        ote.append(i)
                        ou.add(lieu)
                        break
            if ote:
                bilan[a.get_actor_label()] = (a.get_package().get_name(), len(ote), sorted(ou))
                if ecrire:
                    a.modify()
                    c.modify()
                    c.remove_instances(ote)
                    paquets.append(a.get_package())
    if paquets:
        assert u.EditorLoadingAndSavingUtils.save_packages(paquets, False), "enregistrement incomplet"
    return bilan


def solidifier(u, sm):
    """La solidité cuite garde son ancienne empreinte quand la forme change (l'ancien mur restait, invisible) : changer la maille de
    collision et revenir la fait recuire (UStaticMesh::PostEditChangeProperty, StaticMesh.cpp:5866)."""
    sm.set_editor_property("complex_collision_mesh", u.load_asset("/Engine/BasicShapes/Cube"))
    sm.set_editor_property("complex_collision_mesh", None)


def raser(ecrire=True):
    """Ôte des maillages de la carte les triangles entièrement dans le lot d'un magasin, sauf ses enseignes, ramenées
    sur le bandeau blanc du kit (3,24 à 3,82 m, 16 cm devant le mur ; kit.devanture_haut)."""
    import unreal as u
    import facades_kit as FK
    Q, A, E, S = u.GeometryScript_MeshQueries, u.GeometryScript_AssetUtils, u.GeometryScript_MeshEdits, u.GeometryScript_List
    tous = [(r["lieu"], FK._rect(r), TYPES[r["style"]].get("marge", MARGE_M)) for r in lots()]
    bilan, a_sauver = {}, []
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        c = a.get_component_by_class(u.StaticMeshComponent)
        sm = c.static_mesh if c else None
        if not sm or not sm.get_name().startswith("SM_VN_Batiments_"):
            continue
        t = c.get_world_transform()
        assert t.rotation.is_identity() if hasattr(t.rotation, "is_identity") else True
        d = t.translation
        dm = u.DynamicMesh()
        r = A.copy_mesh_from_static_mesh_v2(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD(), False)
        noms = [str(m.material_slot_name) + " " + (m.material_interface.get_name() if m.material_interface else "") for m in sm.static_materials]
        garde = {i for i, n in enumerate(noms) if "nseigne" in n}
        ote, compte, matieres, panneaux, k = [], {}, {}, {}, Q.get_num_triangle_i_ds(dm)
        for i in range(k):
            v = Q.get_triangle_positions(dm, i)
            if not v or not v[0] if isinstance(v[0], bool) else False:
                continue
            q = [(p.x / 100 + d.x / 100, p.y / 100 + d.y / 100, p.z / 100 + d.z / 100) for p in v if isinstance(p, u.Vector)]
            for lieu, (cx, cy, nx, ny, hp, hl), marge in tous:
                if abs(q[0][0] - cx) + abs(q[0][1] - cy) > 25:
                    continue
                if all(abs((x - cx) * nx + (y - cy) * ny) < hp + marge and abs(-(x - cx) * ny + (y - cy) * nx) < hl + marge and z < 12
                       for x, y, z in q):
                    m = u.GeometryScript_Materials.get_triangle_material_id(dm, i)
                    m = m[0] if isinstance(m, tuple) else m
                    if noms[m].startswith("VN_Mat "):       # la potence de la croix de pharmacie
                        break
                    if m in garde:
                        panneaux.setdefault((lieu, cx, cy, nx, ny, hp, 0.70 if marge > 2 else 0.54), []).append(i)
                    else:
                        ote.append(i)
                        compte[lieu] = compte.get(lieu, 0) + 1
                        matieres.setdefault(lieu, {})[noms[m].split()[0]] = matieres.get(lieu, {}).get(noms[m].split()[0], 0) + 1
                    break
        bilan[sm.get_name()] = (k, len(ote), compte, matieres, {p[0]: len(t) for p, t in panneaux.items()})
        if ote and ecrire:
            for (lieu, cx, cy, nx, ny, hp, e), tris in panneaux.items():
                som = {}
                for i in tris:
                    ids = Q.get_triangle_indices(dm, i)
                    ids = next(x for x in (ids if isinstance(ids, tuple) else (ids,)) if isinstance(x, u.IntVector))
                    for n, p in zip((ids.x, ids.y, ids.z), [p for p in Q.get_triangle_positions(dm, i) if isinstance(p, u.Vector)]):
                        som[n] = (p.x / 100 + d.x / 100 - cx, p.y / 100 + d.y / 100 - cy, p.z / 100 + d.z / 100)
                bas, haut = min(p[2] for p in som.values()), max(p[2] for p in som.values())
                z0 = float(next(r["z_m"] for r in lots() if r["lieu"] == lieu))
                for n, (x, y, z) in som.items():
                    a, s = x * nx + y * ny + 0.055, (-x * ny + y * nx) * e
                    z = z0 + 3.53 + (z - (bas + haut) / 2) * e
                    E.set_vertex_position(dm, n, u.Vector(100 * (cx + a * nx - s * ny) - d.x, 100 * (cy + a * ny + s * nx) - d.y, 100 * z - d.z))
            liste = S.convert_array_to_index_list(ote, u.GeometryScriptIndexType.TRIANGLE)
            E.delete_triangles_from_mesh(dm, liste)
            o = u.GeometryScriptCopyMeshToAssetOptions()
            o.set_editor_property("emit_transaction", False)
            A.copy_mesh_to_static_mesh(dm, sm, o, u.GeometryScriptMeshWriteLOD(), False)
            solidifier(u, sm)
            a_sauver.append(sm.get_package())
    if a_sauver:
        assert u.EditorLoadingAndSavingUtils.save_packages(a_sauver, True), "enregistrement incomplet"
    return bilan


if __name__ == "__main__":
    p = poses()
    print(len(lots()), "lieux,", sum(map(len, p.values())), "pièces :", {k: len(v) for k, v in sorted(p.items())})
    for s in seuils():
        print(s[0], s[1], [round(v) for v in s[2]], [round(v, 2) for v in s[3]])
