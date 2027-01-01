"""UE 5.9 -EnablePlugins=GeometryScripting, après verifier_mer_da7.py -- --teintes.
DA7_MER=controle simule en mémoire. DA7_MER=relire compare les couleurs déjà enregistrées.
DA7_MER=ecrire exige les verrous des trois tuiles avant de lancer Unreal.
"""
from pathlib import Path
import json
import os
import unreal as u

A = u.GeometryScript_AssetUtils
Q = u.GeometryScript_MeshQueries
L = u.GeometryScript_List
C = u.GeometryScript_VertexColors
ROOT = Path(__file__).resolve().parents[2]


def lire(sm):
    mesh = u.DynamicMesh()
    A.copy_mesh_from_static_mesh_v2(sm, mesh, u.GeometryScriptCopyMeshFromAssetOptions(),
                                    u.GeometryScriptMeshReadLOD(), False)
    pos = Q.get_all_vertex_positions(mesh, False)
    vecteurs = next(x for x in pos if isinstance(x, u.GeometryScriptVectorList))
    points = [(p.x, p.y, p.z) for p in L.convert_vector_list_to_array(vecteurs)]
    couleurs = C.get_mesh_per_vertex_colors(mesh, False)
    source = next(x for x in couleurs if isinstance(x, u.GeometryScriptColorList))
    teintes = list(L.convert_color_list_to_array(source))
    assert len(points) == len(teintes) and len(points) > 1000
    return mesh, points, teintes


def cle(p):
    # Coordonnées en cm, tolérance du FBX exporté par Blender.
    return tuple(round(v, 1) for v in p)


def signature(sm, mesh, points):
    faces = Q.get_all_triangle_indices(mesh, False)
    indices = next(x for x in faces if isinstance(x, u.GeometryScriptTriangleList))
    triangles = sorted(tuple(cle(points[i]) for i in (f.x, f.y, f.z)) for f in L.convert_triangle_list_to_array(indices))
    mats = [(str(m.material_slot_name), m.material_interface.get_path_name()) for m in sm.static_materials]
    lire_uv = getattr(Q, next(n for n in dir(Q) if n.startswith('get_all_split_') and n.endswith('at_vertex') and 'uv' in n.replace('_','')))
    uv = [[sorted((v.x, v.y) for v in lire_uv(mesh, couche, i)[-2])
           for i in range(len(points))] for couche in range(Q.get_num_uv_sets(mesh))]
    return (triangles, uv, mats, sm.get_editor_property('nanite_settings').enabled,
            u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_simple_collision_count(sm))


def main():
    if not __debug__:
        raise RuntimeError("Les contrôles doivent être actifs")
    mode = os.environ.get('DA7_MER', 'controle')
    if mode not in ('controle','ecrire','relire'):
        raise ValueError(mode)
    data = json.loads((ROOT/'Saved/Claude/DA7/teintes_mer.json').read_text(encoding='utf8'))
    assert set(data) == {'VN_Eau_00', 'VN_Eau_01', 'VN_Eau_02'}
    paquets = []
    for nom, lignes in sorted(data.items()):
        fichier = ROOT/'Content/VilleNeuve/Maillages'/('SM_'+nom+'.uasset')
        sm = u.load_asset('/Game/VilleNeuve/Maillages/SM_'+nom)
        mesh, points, couleurs = lire(sm)
        avant = signature(sm, mesh, points)
        valeurs = {cle(p):i for i,p in enumerate(points)}
        assert len(valeurs) == len(points), nom
        existantes = {cle(p):(c.r,c.g,c.b) for p,c in zip(points,couleurs)}
        attendues = {}
        for x,y,z,r,g,b in lignes:
            p = cle((100*x,100*y,100*z))
            if p not in valeurs:
                raise RuntimeError(f'{nom} point absent {p}, premier exemple {points[0]}')
            i = valeurs[p]
            attendues[p] = (r,g,b)
            couleurs[i] = u.LinearColor(r,g,b,1.0)
        assert len(attendues) == len(lignes)
        if mode == 'relire':
            erreur = max(abs(a-b) for p,t in attendues.items() for a,b in zip(t,existantes[p]))
            u.log_warning(f'DA7 MER disque {nom} points={len(attendues)} erreur={erreur}')
            assert erreur < .01
            continue
        C.set_mesh_per_vertex_colors(mesh, L.convert_array_to_color_list(couleurs))
        options = u.GeometryScriptCopyMeshToAssetOptions()
        options.set_editor_property("emit_transaction", False)
        A.copy_mesh_to_static_mesh(mesh, sm, options, u.GeometryScriptMeshWriteLOD(), False)
        relu, apres, rgb = lire(sm)
        assert avant == signature(sm, relu, apres), f'{nom} géométrie ou matières modifiées'
        rendu = {cle(p):(c.r,c.g,c.b) for p,c in zip(apres,rgb)}
        assert all(max(abs(a-b) for a,b in zip(t,rendu[p])) < .00001
                   for p,t in existantes.items() if p not in attendues), f'{nom} hors mer'
        erreur = max(abs(a-b) for p,t in attendues.items() for a,b in zip(t,rendu[p]))
        u.log_warning(f'DA7 MER {nom} points={len(points)} teintes={len(attendues)} triangles={len(avant[0])} erreur={erreur}')
        assert erreur < .01
        if mode == 'ecrire':
            assert os.access(fichier, os.W_OK)
            paquets.append(sm.get_package())
    if paquets:
        if len(paquets) != 3 or not u.EditorLoadingAndSavingUtils.save_packages(paquets,True):
            raise RuntimeError("Échec de la sauvegarde des trois tuiles")
    u.log_warning(f'DA7 MER OK sauvegardes={len(paquets)}')


main()
