"""TM7. Import sélectif des FBX et création du matériau des étalages, sous Unreal 5.9 avec --rendu."""
from pathlib import Path
import os
import plan
import unreal as u

E = u.EditorAssetLibrary
M = u.MaterialEditingLibrary
A = u.AssetToolsHelpers.get_asset_tools()
DOSSIER = '/Game/VilleNeuve/Facades/Vitrines'
SORTIE = Path(plan.SORTIE).parent / 'TM7'
CODE = """
// Les sommets contiennent l'occlusion cuite et les teintes d'écran du kit.
float3 albedo = pow(saturate(Couleur.rgb),2.2);
float3 variation = lerp(float3(0.94,1.03,1.13),float3(1.09,1.01,0.87),Accord);
float3 c = albedo*variation;
float2 uv = Plan.xy;
float zone = Zones.x;
float lampe = step(0.85,zone);
float disque = step(0.45,zone)*(1.0-step(0.55,zone));
float nuit = saturate(Soir);
float haut = smoothstep(0.23,1.65,uv.y);
float coin = min(uv.x,2.452-uv.x);
float chute = saturate(1.0-abs(coin-0.244)*1.6);
float halo = chute*chute * smoothstep(0.20,1.56,uv.y)*(1.0-smoothstep(1.61,1.85,uv.y));
float3 ambre = float3(1,0.61,0.27);
float3 reflet = 0.0;
if (disque>0.0) {
    float2 q = frac((uv-float2(.10,.317))/float2(.56,.57))-.5;
    float2 axe = float2(cos(Temps*1.35),sin(Temps*1.35));
    float spec = pow(saturate(abs(dot(q,axe))/max(0.001,length(q))),18.0);
    float sillon = 0.77+0.23*cos(length(q)*205.0);
    reflet = float3(.19,.235,.355)*spec*sillon;
}
// Volutes de vapeur sur le métal sombre de la machine, au-dessus de chaque tasse.
if (abs(zone-.75)<.02) {
    float h = saturate((uv.y-.59)*6.7);
    float t = Temps*2.7 + Accord*6.28 + floor(uv.x/.375);
    float x = frac((uv.x-.6625)/.375)-.5 + .052*sin(h*7.0-t);
    float vapeur = saturate(1.0-abs(x)*lerp(36.0,8.0,h));
    reflet += float3(.28,.225,.19)*vapeur*vapeur*sin(3.14159*h)*(.75+.25*cos(8*h-t));
}
float3 indirect = lerp(float3(.65,.59,.56),float3(.88,.52,.245),nuit);
float3 bain = indirect * (.54+.24*haut) + halo*ambre*(.38+.26*nuit);
// Pénombre sous le rebord et occlusion aux angles du caisson.
float niveau = Zones.y;
float ecart = min(abs(uv.y-niveau+.042),abs(uv.y-.307));
if (niveau<.74) ecart = min(ecart,abs(uv.y-1.058));
float occlusion = (.59+.41*smoothstep(0,.29,coin))*(.60+.40*smoothstep(0,.124,ecart));
float3 diffuse = c * occlusion;
Lueur = diffuse*bain + reflet + c*lampe*ambre*(2.5+1.25*nuit);
return saturate(diffuse*.82);
"""


def materiau():
    n = "M_Vitrine_TM7"
    chemin = DOSSIER + "/" + n
    m = E.load_asset(chemin) if E.does_asset_exist(chemin) else A.create_asset(n,DOSSIER,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    def expression(cls, y, **props):
        s = M.create_material_expression(m,cls,-720,y)
        for k,v in props.items():
            s.set_editor_property(k,v)
        return s
    mpc = E.load_asset('/Game/VilleNeuve/Materiaux/MPC_VN_Meteo')
    assert mpc
    sources = {
        'Couleur':expression(u.MaterialExpressionVertexColor,-350),
        'Plan':expression(u.MaterialExpressionTextureCoordinate,-150,coordinate_index=2),
        'Zones':expression(u.MaterialExpressionTextureCoordinate,0,coordinate_index=1),
        'Accord':expression(u.MaterialExpressionPerInstanceRandom,150),
        'Soir':expression(u.MaterialExpressionCollectionParameter,300,collection=mpc,parameter_name='Nuit'),
        'Temps':expression(u.MaterialExpressionTime,450),
    }
    inputs = []
    for nom in sources:
        e = u.CustomInput()
        e.set_editor_property('input_name',nom)
        inputs.append(e)
    lum = u.CustomOutput()
    lum.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    lum.set_editor_property('output_name','Lueur')
    c = M.create_material_expression(m,u.MaterialExpressionCustom,-320,0)
    for k,v in dict(description='Vitrine et lampes',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                    inputs=inputs,additional_outputs=[lum],code=CODE).items():
        c.set_editor_property(k,v)
    for nom,s in sources.items():
        assert M.connect_material_expressions(s,'',c,nom),nom
    assert M.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(c,'Lueur',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert M.connect_material_property(sources['Couleur'],'A',u.MaterialProperty.MP_ROUGHNESS)
    M.layout_material_expressions(m)
    erreurs = M.recompile_material(m)
    if erreurs:
        raise RuntimeError(list(erreurs))
    assert E.save_loaded_asset(m,False)
    return m


def importer(path, mat):
    t = u.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = str(path), DOSSIER, path.stem
    t.replace_existing, t.automated, t.save = True, True, False
    ui = u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,
                    import_animations=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        ui.set_editor_property(k,v)
    data = ui.get_editor_property('static_mesh_import_data')
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
                    import_uniform_scale=1.0,vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                    normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        data.set_editor_property(k,v)
    # La réimportation FBX atomique réutilise les réglages enregistrés sur le mesh.
    # Sans remplacement, les sommets déplacés peuvent perdre leurs couleurs.
    if E.does_asset_exist(DOSSIER+'/'+path.stem):
        ancien = E.load_asset(DOSSIER+'/'+path.stem)
        donnees = ancien.get_editor_property('asset_import_data')
        donnees.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
    t.replace_existing_settings = True
    t.options = ui
    t.factory = u.FbxFactory()
    A.import_asset_tasks([t])
    sm = E.load_asset(DOSSIER+'/'+path.stem)
    assert sm and t.get_editor_property('imported_object_paths'),path
    sm.set_material(0,mat)
    box = sm.get_bounding_box()
    u.log(f'TM7 {path.stem} {box.min} {box.max}')
    assert abs(box.min.y+55.75)<.15 and abs(box.max.x-245.25)<.15 and abs(box.max.z-244)<.15
    assert E.save_loaded_asset(sm,False)


from implantation_vitrines import NOMS
seul = os.getenv('TM7_MODELE')
if seul and (seul not in NOMS or os.getenv('TM7_MATERIAU_SEUL')=='1'):
    raise ValueError(f'Sélection de modèle incompatible ou inconnue {seul}')
mat = E.load_asset(DOSSIER+'/M_Vitrine_TM7') if seul else materiau()
assert mat
if os.getenv('TM7_MATERIAU_SEUL') != '1':
    for nom in NOMS:
        if seul and nom != seul:
            continue
        importer(SORTIE/f'SM_FAC_Etal_{nom}.fbx', mat)
u.log('TM7 import terminé')
