# -*- coding: utf-8 -*-
"""Reconstruit tout le kit de bijoux : modeles, FBX, liste.csv, planche.png, gros_plan.png.
Lancer :
  blender.exe --background --python fabriquer_bijoux.py [-- --rapide] [-- --sans-rendu]
"""
import os
import sys
import csv
import bpy

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import formes
import pieces
import rendu

SORTIE = r'D:\Hot Point\HotPoint\Saved\Claude\Bijoux'
FBX = os.path.join(SORTIE, 'fbx')
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
RAPIDE = '--rapide' in args
SANS_RENDU = '--sans-rendu' in args

os.makedirs(FBX, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
# 1 unite Blender = 1 cm ; l'export applique l'echelle d'unite -> 1 cm dans Unreal
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = 0.01
sc.unit_settings.length_unit = 'CENTIMETERS'
formes.creer_materiaux()

objets, lignes = {}, []
for court, fonc, cat, palier in pieces.CATALOGUE:
    ob = fonc()
    nom = ob.name
    assert nom == 'SM_Bijou_' + court, nom
    sc.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    chemin = os.path.join(FBX, nom + '.fbx')
    bpy.ops.export_scene.fbx(
        filepath=chemin, use_selection=True, object_types={'MESH'},
        global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_ALL',
        axis_forward='-Y', axis_up='Z', use_mesh_modifiers=True,
        mesh_smooth_type='EDGE', add_leaf_bones=False, bake_anim=False, path_mode='AUTO')
    tris, dim = formes.mesures(ob)
    limite = 3000 if court in ('Diademe', 'Buste') else 1500
    mats = ['M_Bijou_' + m for m in ob.data.materials.keys()] if False else [m.name for m in ob.data.materials]
    lignes.append([nom, cat, tris, round(dim[0], 2), round(dim[1], 2), round(dim[2], 2),
                   ' '.join(mats), palier])
    print('%-28s tris=%5d (max %d) dim=%.2f x %.2f x %.2f cm  %s' %
          (nom, tris, limite, dim[0], dim[1], dim[2], 'OK' if tris <= limite else 'TROP'))
    sc.collection.objects.unlink(ob)
    objets[court] = ob

with open(os.path.join(SORTIE, 'liste.csv'), 'w', newline='', encoding='utf-8-sig') as f:
    w = csv.writer(f, delimiter=';')
    w.writerow(['nom', 'categorie', 'triangles', 'largeur_cm', 'profondeur_cm', 'hauteur_cm',
                'matieres', 'palier_valeur'])
    w.writerows(lignes)

if not SANS_RENDU:
    rendu.planche(objets, os.path.join(SORTIE, 'planche.png'), RAPIDE)
    rendu.gros_plan(objets, ['Solitaire', 'BagueRubis', 'MontreAcier', 'GrosDiamant'],
                    os.path.join(SORTIE, 'gros_plan.png'), RAPIDE)
    for i in range(4):
        p = os.path.join(SORTIE, 'gros_plan_tmp%d.png' % i)
        if os.path.exists(p):
            os.remove(p)
print('TERMINE')
