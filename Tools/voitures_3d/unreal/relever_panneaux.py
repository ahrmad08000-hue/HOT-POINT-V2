import unreal as u, json, csv
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out=root/'Saved/Claude/Reliefs'
out.mkdir(parents=True,exist_ok=True)
lib=getattr(u,'ProceduralMeshLibrary',None) or u.KismetProceduralMeshLibrary
for v in csv.DictReader((root/'Data/VoituresJouables.csv').read_text(encoding="utf-8-sig").splitlines()):
    car=v['nom']
    da=u.load_asset('/Game/Vehicules/Modeles3D/'+car+'/DA_'+car)
    parts={'pivots':{str(n.name):list(n.pivot_cm.to_tuple()) for n in da.nodes}}
    for fn in (root/'Content/Vehicules/Modeles3D'/car/(car+'_UE')/'StaticMeshes').glob('*.uasset'):
        if fn.stem not in ['CAPOT','COFFRE','PORTE_G','PORTE_D','CAISSE','KIT_CAPOT','PARECHOC_AV','KIT_PARECHOC_AV','ROUE_AVD','ROUE_AVG','INSCRIPTION_G','INSCRIPTION_D','KIT_BAS_DE_CAISSE','BAS_DE_CAISSE','KIT_AILERON','AILERON','PARECHOC_AR','KIT_PARECHOC_AR']: continue
        mesh=u.load_asset('/Game/'+fn.relative_to(root/'Content').with_suffix('').as_posix())
        secs=[]
        for i in range(mesh.get_num_sections(0)):
            pts,idx,norm,uv,tg=lib.get_section_from_static_mesh(mesh,0,i)
            mat=mesh.get_material(i)
            secs.append([mat.get_name() if mat else '',[[round(p.x,3),round(p.y,3),round(p.z,3)] for p in pts],list(idx), [[round(t.x,4),round(t.y,4),round(t.z,4)] for t in norm] if mat and mat.get_name()=="M_PeintureVoiture" else []])
        parts[fn.stem]=secs
    (out/(car+'.json')).write_text(json.dumps(parts,separators=(',',':')))
