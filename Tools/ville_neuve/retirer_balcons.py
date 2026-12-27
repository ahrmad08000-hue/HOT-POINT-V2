"""TG7 (27/12) : retire de nos anciens immeubles cuits (SM_VN_Batiments_*) les balcons filants du centre : 85 cm de saillie, cachés à 90 % par
les façades du kit (90 cm devant), ils les traversaient aux angles en longues dalles brunes. Rien d'autre n'est touché : un triangle n'est ôté
que s'il est tout entier dans la bande de 85 cm devant une façade du centre, au-dessus du premier étage, et touche son bord extérieur.
Éditeur ouvert sur /Engine/Maps/Entry, lancé avec -EnablePlugins=GeometryScripting. Relançable (0 triangle la deuxième fois)."""
import collections
import math
import sys

import unreal as u

R = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
sys.path[:0] = [R + "Tools/ville_neuve", R + "Tools/facades"]
import facades_kit as FK  # noqa: E402

G = collections.defaultdict(list)
for r in FK.lire():
    if r["style"] in FK.STYLES and not r.get("lieu"):
        q = FK._rect(r)
        m = math.hypot(q[4], q[5]) + 10
        for i in range(int((q[0] - m) // 20), int((q[0] + m) // 20) + 1):
            for j in range(int((q[1] - m) // 20), int((q[1] + m) // 20) + 1):
                G[i, j].append((q, float(r["z_m"])))


def balcon(p):
    for (cx, cy, nx, ny, hp, hl), z in G.get((int(p[0][0] // 20), int(p[0][1] // 20)), ()):
        d = [(a[0] - cx) * nx + (a[1] - cy) * ny - hp for a in p]
        if 0.78 < max(d) < 0.92 and min(d) > -0.1 and all(a[2] > z + 5.5 for a in p) and all(abs(-(a[0] - cx) * ny + (a[1] - cy) * nx) < hl + 9.0 for a in p):      # aux angles, l'immeuble dépasse son rectangle
            return True
    return False


AU, QU, ED, LI = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits, u.GeometryScript_List
SME = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
total = 0
for n in ("00", "01", "02", "10", "11", "12"):
    sm = u.load_asset("/Game/VilleNeuve/Maillages/SM_VN_Batiments_" + n)
    nanite, dm = sm.get_editor_property("nanite_settings"), u.DynamicMesh()
    avant = sm.get_bounding_box()
    AU.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
    nb = dm.get_triangle_count()
    ids = []
    for t in range(QU.get_num_triangle_i_ds(dm)):
        ok = QU.get_triangle_positions(dm, t)
        if isinstance(ok, tuple):
            v = [e for e in ok if isinstance(e, u.Vector)]
            if len(v) == 3 and balcon([(a.x / 100, a.y / 100, a.z / 100) for a in v]):
                ids.append(t)
    if not ids:
        u.log_warning(f"TG7 {n} : {nb} triangles, rien a retirer")
        continue
    assert len(ids) < 0.25 * nb, (n, len(ids), nb)
    li = LI.convert_array_to_index_list(ids, u.GeometryScriptIndexType.TRIANGLE)
    ED.delete_triangles_from_mesh(dm, li if not isinstance(li, tuple) else li[0])
    o = u.GeometryScriptCopyMeshToAssetOptions()
    for k, v in (("enable_recompute_normals", False), ("enable_recompute_tangents", False), ("replace_materials", False)):
        o.set_editor_property(k, v)
    AU.copy_mesh_to_static_mesh(dm, sm, o, u.GeometryScriptMeshWriteLOD())
    SME.set_nanite_settings(sm, nanite, True)
    b = sm.get_bounding_box()
    total += len(ids)
    u.log_warning(f"TG7 {n} : {nb} -> {dm.get_triangle_count()} triangles, bornes gardees {abs(b.max.x - avant.max.x) < 100 and abs(b.min.x - avant.min.x) < 100}, enregistre {u.EditorAssetLibrary.save_loaded_asset(sm, False)}")
u.log_warning(f"TG7 BALCONS RETIRES {total}")
