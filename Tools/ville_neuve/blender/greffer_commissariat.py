"""08.2 (fiche 08 (u), reprise du 10/12) : greffe du commissariat creux dans la tuile de bâtiments 12 DE LA CARTE.

La tuile 12 de l'outil de la ville a changé depuis la carte (14/11) : on ne la réimporte pas entière. On part de l'ancienne tuile
(celle de la carte, Saved/Claude/TM3/blender_avant_0822/VN_Batiments_12.fbx), on en retire les faces DANS l'emprise du commissariat,
on y met les faces du nouveau commissariat (Saved/Claude/TM3/blender/fbx/VN_Batiments_12.fbx) dans la même emprise, et on exporte
avec les réglages de l'outil (commun.exporter_fbx). Contrôle : la pièce greffée est relue ; hors emprise, faces identiques à
l'ancienne (centre arrondi au cm + matière) ; dans l'emprise, identiques au nouveau commissariat.

  blender.exe -b --factory-startup --python Tools/ville_neuve/blender/greffer_commissariat.py
Sortie : Saved/Claude/TM3/commissariat/VN_Batiments_12.fbx et greffe.json (comptes).
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import commun as C  # noqa: E402

RACINE = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
ANCIEN = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender_avant_0822", "VN_Batiments_12.fbx")
NEUF = os.path.join(RACINE, "Saved", "Claude", "TM3", "blender", "fbx", "VN_Batiments_12.fbx")
SORTIE = os.path.join(RACINE, "Saved", "Claude", "TM3", "commissariat")
# Emprise du commissariat (fiche 08 (t)) : x -149,4 ... -129,4 ; y du plan 331 ... 361, soit y de Blender -361 ... -331.
# Marge de 0,4 m : ébrasements (0,3 m) et seuils compris ; une face n'est « dedans » que si TOUS ses sommets y sont.
MARGE = 0.4
X0, X1, Y0, Y1 = -149.4 - MARGE, -129.4 + MARGE, -361.0 - MARGE, -331.0 + MARGE


def importer(chemin, nom):
    avant = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=chemin, axis_forward="-Y", axis_up="Z", use_custom_normals=True, colors_type="LINEAR")
    neufs = [o for o in bpy.data.objects if o not in avant and o.type == "MESH"]
    if len(neufs) != 1:
        raise RuntimeError(f"{chemin} : {len(neufs)} maillages, 1 attendu")
    ob = neufs[0]
    ob.name = nom
    return ob


def base(nom):
    return nom.split(".")[0]


def faces(ob):
    """Liste (dedans, croise, cle) par face ; cle = centre arrondi au cm (repère du monde) + matière sans suffixe."""
    me, M = ob.data, ob.matrix_world
    mats = [base(s.material.name) if s.material else "?" for s in ob.material_slots]
    out = []
    for p in me.polygons:
        pts = [M @ me.vertices[i].co for i in p.vertices]
        dans = [X0 <= v.x <= X1 and Y0 <= v.y <= Y1 for v in pts]
        c = M @ p.center
        out.append((all(dans), any(dans) and not all(dans),
                    (round(c.x, 2), round(c.y, 2), round(c.z, 2), mats[p.material_index] if mats else "?")))
    return out


def supprimer(ob, garder):
    """Garde les faces dont garder(dedans) est vrai."""
    import bmesh
    a_ote = {i for i, (dedans, _, _) in enumerate(faces(ob)) if not garder(dedans)}
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in a_ote], context="FACES")
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


def relier_matieres(ob, ref):
    """Les matières de ob prennent celles de ref de même nom de base (pas de « VN_X.001 » en plus)."""
    par_nom = {base(m.name): m for m in bpy.data.materials if m.name == base(m.name)}
    for s in ob.material_slots:
        if s.material and base(s.material.name) in par_nom:
            s.material = par_nom[base(s.material.name)]


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ancien = importer(ANCIEN, "ANCIEN")
    neuf = importer(NEUF, "NEUF")
    fa, fn = faces(ancien), faces(neuf)
    compte = {
        "ancien_faces": len(fa), "ancien_dedans": sum(d for d, _, _ in fa), "ancien_croise": sum(c for _, c, _ in fa),
        "neuf_faces": len(fn), "neuf_dedans": sum(d for d, _, _ in fn), "neuf_croise": sum(c for _, c, _ in fn),
    }
    croise_a = sorted(k for _, c, k in fa if c)
    croise_n = sorted(k for _, c, k in fn if c)
    compte["croise_identiques"] = croise_a == croise_n
    hors_a = sorted(k for d, _, k in fa if not d)
    dedans_n = sorted(k for d, _, k in fn if d)
    supprimer(ancien, lambda dedans: not dedans)
    supprimer(neuf, lambda dedans: dedans)
    relier_matieres(neuf, ancien)
    bpy.ops.object.select_all(action="DESELECT")
    ancien.select_set(True)
    neuf.select_set(True)
    bpy.context.view_layer.objects.active = ancien
    bpy.ops.object.join()
    ancien.name = "VN_Batiments_12"
    ancien.data.name = "VN_Batiments_12"
    chemin = os.path.join(SORTIE, "VN_Batiments_12.fbx")
    C.exporter_fbx([ancien], chemin)
    # relecture de la pièce exportée
    bpy.ops.wm.read_factory_settings(use_empty=True)
    g = faces(importer(chemin, "GREFFE"))
    hors_g = sorted(k for d, _, k in g if not d)
    dedans_g = sorted(k for d, _, k in g if d)
    compte.update(greffe_faces=len(g), hors_identique=hors_g == hors_a, dedans_identique=dedans_g == dedans_n,
                  greffe_dedans=len(dedans_g), matieres=sorted({k[3] for _, _, k in g}))
    from collections import Counter
    ca, cg = Counter(hors_a), Counter(hors_g)
    compte["hors_manquantes"] = [list(k) for k in list((ca - cg).elements())[:6]]
    compte["hors_en_plus"] = [list(k) for k in list((cg - ca).elements())[:6]]
    compte["hors_ecarts"] = sum((ca - cg).values()) + sum((cg - ca).values())
    # écarts d'arrondi seulement ? chaque manquante doit avoir une « en plus » à moins de 2 cm, même matière
    plus = list((cg - ca).elements())
    sans_paire = 0
    for k in (ca - cg).elements():
        j = next((i for i, p in enumerate(plus) if p[3] == k[3] and all(abs(p[n] - k[n]) <= 0.02 for n in range(3))), None)
        if j is None:
            sans_paire += 1
        else:
            plus.pop(j)
    compte["hors_sans_paire"] = sans_paire + len(plus)
    compte["hors_identique"] = compte["hors_sans_paire"] == 0
    compte["vert"] =bool(compte["hors_identique"] and compte["dedans_identique"] and compte["croise_identiques"])
    with open(os.path.join(SORTIE, "greffe.json"), "w", encoding="utf-8") as f:
        json.dump(compte, f, ensure_ascii=False, indent=1)
    print("GREFFE", json.dumps(compte, ensure_ascii=False))


if __name__ == "__main__":
    main()
