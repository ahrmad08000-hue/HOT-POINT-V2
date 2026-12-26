"""Poser les UV de la chaussée de TG1 et activer les traces sur le bitume seul.
Contrôler d'abord avec Tools/graphismes/controler_geometrie_sol.py dans Blender.
Puis lancer_unreal.py poser_chaussee --rendu avec les huit maillages, M_HP_Sol et MI_HP_Sol_Bitume verrouillés.
"""
import hashlib
import json
from pathlib import Path
import re
import sys
import plan
import unreal as u

ROOT=Path(plan.SORTIE).parents[2]
SRC=Path(plan.SORTIE)/'blender/sol'
SORTIE=Path(plan.SORTIE).parent/'TJ8'
sys.path.insert(0,str(ROOT/'Tools/facades'))


def definitions(path,fin):
    # Comme les outils TG1, charger uniquement les définitions sans exécuter
    # la reconstruction de la carte ou la réimportation des textures.
    source=path.read_text(encoding='utf-8-sig')
    contexte={'__file__':str(path),'__name__':'chaussee'}
    exec(compile(source[:source.rindex(fin)],str(path),'exec'),contexte)
    return contexte


def poser():
    u.SystemLibrary.execute_console_command(None,'Editor.AsyncStaticMeshCompilation 0')
    lots=json.loads((SORTIE/'sol.json').read_text())
    assert len(lots)==8
    for fichier,empreinte in lots.items():
        assert hashlib.sha256((SRC/fichier).read_bytes()).hexdigest()==empreinte
    sols=definitions(ROOT/'Tools/graphismes/sols_textures.py','\nif "SANS_IMPORT" not in globals():')
    kit=definitions(ROOT/'Tools/ville_neuve/construire.py','\ntry:\n    main()')
    outil=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    mats=kit['matieres_existantes']()
    sauver=[]
    for fichier in lots:
        path=SRC/fichier
        noms=sorted(set(x.decode() for x in re.findall(rb'(VN_[A-Za-z0-9_]+)\x00\x01Material',path.read_bytes())))
        ancien=u.load_asset(kit['MAILLAGES']+'/SM_'+path.stem)
        avant=ancien.get_num_triangles(0)
        sm=kit['importer_fbx'](str(path),kit['MAILLAGES'])
        oublis=kit['habiller'](sm,mats,True)
        assert not oublis,oublis
        assert sm==ancien and sm.get_num_triangles(0)==avant,(path,avant,sm.get_num_triangles(0))
        assert sm.get_num_sections(0)==len(noms),(path,noms,sm.get_num_sections(0))
        for i,nom in enumerate(noms):
            slots=[str(x.material_slot_name) for x in sm.static_materials]
            if nom not in slots:
                slot=sm.add_material(mats[nom])
                l=list(sm.static_materials)
                l[slot].set_editor_property('material_slot_name',nom)
                sm.set_editor_property('static_materials',l)
            else:
                slot=slots.index(nom)
            if outil.get_lod_material_slot(sm,0,i)!=slot:
                outil.set_lod_material_slot(sm,slot,0,i)
            assert outil.get_lod_material_slot(sm,0,i)==slot and sm.get_material(slot)==mats[nom]
        u.log(f'TJ8 {fichier} {avant} triangles, {len(noms)} sections')
        sauver.append(sm)
    m,rates,erreurs=sols['matiere']()
    assert not rates and not erreurs,(rates,erreurs)
    mi=u.load_asset(sols['STYLE']+'/MI_HP_Sol_Bitume')
    assert mi.get_editor_property('parent')==m
    mel=u.MaterialEditingLibrary
    for cle,val in [('Traces',1.),('Rugosite',.74)]:
        assert mel.set_material_instance_scalar_parameter_value(mi,cle,val),cle
    mel.update_material_instance(mi)
    for objet in sauver+[m,mi]:
        assert u.EditorAssetLibrary.save_loaded_asset(objet,False)
    u.log('TJ8 chaussée installée')


poser()
