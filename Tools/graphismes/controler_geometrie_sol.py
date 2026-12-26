"""Blender 5.2. Comparer les faces et hauteurs des deux exports, indépendamment des UV."""
import bpy
import hashlib
from pathlib import Path
import json

root=Path(__file__).resolve().parents[2]/'Saved/Claude'

def geometrie(f):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(f))
    faces=[]
    for o in bpy.context.scene.objects:
        if o.type!='MESH':continue
        pos=[tuple(round(v*10000) for v in (o.matrix_world@p.co)) for p in o.data.vertices]
        for poly in o.data.polygons:
            faces.append((o.data.materials[poly.material_index].name,tuple(sorted(pos[i] for i in poly.vertices))))
    return len(faces),hashlib.sha256(str(sorted(faces)).encode()).hexdigest()

result={}
for fichier in sorted((root/'TM3/blender/sol').glob('VN_*.fbx')):
    if not fichier.name.startswith(('VN_Sol_','VN_Tablier_')):continue
    a=geometrie(root/'TG1/sol_avant'/fichier.name)
    b=geometrie(fichier)
    print('TJ8',fichier.name,a[0],b[0],a==b,flush=True)
    assert a==b
    result[fichier.name]=hashlib.sha256(fichier.read_bytes()).hexdigest()
assert len(result)==8
(root/'TJ8/sol.json').write_text(json.dumps(result))
