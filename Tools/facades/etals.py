"""Blender 5.2 en mode arrière-plan. Six étalages d'un seul matériau pour les fenêtres fermées de Ville-Neuve."""
import math
import random
import sys
from pathlib import Path

import bpy
import bmesh
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'Tools/facades'))
sys.dont_write_bytecode = True
from kit import Piece, hexa

SORTIE = ROOT / 'Saved/Claude/TM7'
SORTIE.mkdir(exist_ok=True, parents=True)
BOIS, NOIX, DORE, CREME, ANCRE = 'ad6136', '502938', 'f4b558', 'fff1cd', '182032'
BLEU, MENTHE, FRAISE = '28567b', '61c2a8', 'dc4758'
FRUITS = ['f88350', 'fbc244', 'd93c50', '83b094', '72bcd0', 'b94566', 'fac78c']
W = 2.452
R = random.Random(72)


def bloc(x, y, z, w, d, h, col, ch=0, zone=0):
    p.boite(x-w/2, y-d/2, z, x+w/2, y+d/2, z+h, hexa(col), ch=ch, seg=1, teinte=zone)


def rond(x, y, z, r, h, col, fin=None, zone=0, n=12, axe='z'):
    p.cylindre((x, y, z), r, h, hexa(col), rayon2=fin, teinte=zone, n=n, axe=axe, ao=zone!=2)


def fruit(x, y, z, a, b, c, col, rot=0, zone=0):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=1, radius=1)
    mat = Matrix.Translation((x, y, z)) @ Matrix.Rotation(rot, 4, 'Y') @ Matrix.Diagonal((a, b, c, 1))
    bmesh.ops.transform(bm, verts=bm.verts, matrix=mat)
    p._du_bmesh(bm, dict(c=hexa(col), rug=.52, metal=0, teinte=zone, lisse=True, ao=False))


def lettres(mot, x, y, z, largeur, couleur, hauteur=1):
    i = len(p.v)
    p.texte(mot, .25, hexa(couleur), epaisseur=.006)
    ratio = min(1.05, largeur / (2 * max(abs(v[0]) for v in p.v[i:])))
    p.v[i:] = [(x+vx*ratio, y+vy, z+vz*ratio*hauteur) for vx, vy, vz in p.v[i:]]


def bois(z, x=1.226, w=2.40):
    bloc(x,.323,z-.050,w,.412,.050,BOIS,.010)
    bloc(x,.112,z-.040,w,.014,.012,DORE)
    bloc(x,.182,z-.060,w-.12,.042,.011,'ffda85',zone=2)


def fond(titre, couleur, fond, carreaux=False):
    # La boîte est refermée sur les côtés, y compris pour la vision rasante.
    bloc(W/2,.545,0,W,.025,2.44,fond)
    if carreaux:
        for i in range(13):
            for j in range(8):
                bloc(.10+i*.188,.526,.43+j*.181,.180,.01,.174,R.choice([couleur,couleur,fond]))
    else:
        for j in range(15):
            bloc(.055+j*.167,.522,.04,.019,.02,2.39,couleur)
    for x in [.032, W-.032]:
        bloc(x,.28,0,.065,.55,2.44,NOIX)
        bloc(x,.012,0,.025,.02,2.44,DORE)
    bloc(W/2,.30,0,W,.50,.31,couleur)
    for j in range(4):
        x=.319+j*.604
        bloc(x,.044,.024,.565,.02,.254,NOIX,.008)
        bloc(x,.026,.046,.528,.02,.21,couleur,.006)
        rond(x,.013,.162,.024,.016,DORE,axe='y')
    bois(.35)
    bloc(W/2,.277,2.395,W,.54,.04,NOIX)
    # Cartouche de la marque et suspensions.
    bloc(W/2,.428,1.497,1.58,.075,.335,DORE,.023)
    bloc(W/2,.377,1.519,1.54,.04,.291,couleur,.014)
    # Les montants existants passent à 71,6 ou 173,6 cm du bord du verre.
    lettres(titre,W/2,.345,1.587,.864,CREME,1.20 if len(titre)>6 else 1.0)
    for x in [.563,1.889]:
        rond(x,.348,1.664,.052,.012,DORE,axe='y',n=8)
        rond(x,.335,1.664,.034,.012,CREME,axe='y',n=8)
        for z in [1.564,1.761]:
            bloc(x,.343,z,.115,.016,.009,DORE)
    for x in [.244,W-.244]:
        rond(x,.203,2.07,.009,.68,ANCRE,n=6)
        rond(x,.203,1.744,.044,.115,DORE)
        rond(x,.203,1.635,.174,.134,couleur,.060,n=16)
        rond(x,.203,1.565,.178,.018,DORE,n=16)
        rond(x,.203,1.551,.15,.016,'ffe4a0',zone=2,n=16)
        fruit(x,.203,1.524,.06,.058,.052,'fff2c4',zone=2)
    for x in [.31,.90,1.56,2.14]:
        rond(x,.31,2.16,.009,.45,DORE,n=6)
        fruit(x,.31,1.977,.039,.037,.045,'ffdf84',zone=2)


def livres():
    fond("LES PAGES", '154c53', '472338')
    for j,z in enumerate([.35,.72,1.10]):
        if j: bois(z)
        x=.088
        while x<2.27:
            h, w = R.uniform(.237,.337),R.uniform(.058,.136)
            y=R.uniform(.25,.32)
            bloc(x+w/2,y,z,w,.223,h,R.choice(FRUITS+[BLEU,CREME,MENTHE]))
            for H in [.032,h-.051]:
                bloc(x+w/2,y-.114,z+H,w*.82,.008,.012,DORE)
            x+=w+.006
    # Livre de face sur le pupitre.
    bloc(1.233,.088,.35,.425,.073,.50,NOIX,.012)
    bloc(1.233,.045,.36,.404,.018,.476,'227b8c')
    rond(1.233,.027,.655,.104,.01,DORE,n=18,axe='y')
    lettres("ATLAS",1.233,.023,.445,.316,CREME)


def gateau(x,y,z,r,h,c):
    rond(x,y,z+.014,r+.022,.028,CREME,n=18)
    rond(x,y,z+h*.5+.03,r,h,c,n=18)
    rond(x,y,z+h+.014,r+.003,.018,DORE,n=18)
    rond(x,y,z+h+.056,r+.007,.056,CREME,n=18)
    for k in range(6):
        a=k*math.pi/3
        fruit(x+.68*r*math.cos(a),y+.68*r*math.sin(a),z+h+.112,.038,.038,.054,FRAISE,zone=.25)


def patisserie():
    fond("SUCRE D’OR", '913749', 'c97661', True)
    for i in range(5):
        gateau(.303+.462*i,.316,.35,.184,.131+.068*(i%2),['874536','f8bb57','ef8190'][i%3])
    bois(.83)
    for i in range(10):
        x=.224+i*.225
        for k in range(3+i%3):
            c=[MENTHE,'ffa49e','ffe98a','c58bdb'][(i+k)%4]
            h=.866+k*.098
            rond(x,.294,h,.095,.044,c,.094)
            rond(x,.294,h+.026,.091,.022,CREME)
            rond(x,.294,h+.056,.095,.041,c,.075)
    for i in range(3):
        x=.465+i*.76
        bloc(x,.058,.372,.226,.025,.104,CREME,.012)
        lettres(["MOKA","FRAISE","CITRON"][i],x,.032,.401,.186,NOIX)


def disques():
    fond("SILLON", '433667', '162742')
    for j,z in enumerate([.35,.92]):
        if j: bois(z)
        for i in range(4):
            x=.38+.56*i
            bloc(x,.328,z,.515,.251,.51,FRUITS[(i+2*j)%7],.015)
            rond(x,.183,z+.252,.221,.022,'151627',zone=1,n=32,axe='y')
            rond(x,.167,z+.252,.082,.021,FRUITS[(i+2*j+2)%7],n=20,axe='y')
            rond(x,.152,z+.252,.013,.012,CREME,axe='y')
            bloc(x,.095,z,.52,.064,.029,DORE,.005)


def tasse(x,y,z,c):
    rond(x,y,z+.013,.105,.024,CREME)
    rond(x,y,z+.095,.064,.145,c,.088)
    rond(x,y,z+.169,.078,.008,NOIX)
    rond(x+.088,y,z+.110,.049,.027,c,axe='y')
    rond(x+.094,y-.013,z+.111,.026,.012,NOIX,axe='y')


def cafe():
    fond("TORRÉFACTION", '165962', '274455', True)
    bois(1.148)
    for i in range(9): tasse(.214+i*.254,.295,1.148,FRUITS[(i*3)%7])
    bloc(1.225,.347,.35,1.28,.302,.68,'a52d32',.048)
    bloc(1.225,.172,.41,1.16,.06,.43,ANCRE,.015,zone=1.5)
    bloc(1.225,.155,.808,1.265,.136,.217,'ee483a',.040)
    bloc(1.225,.18,.365,1.19,.25,.056,DORE,.011)
    for x in [.85,1.225,1.60]:
        rond(x,.077,.904,.069,.032,DORE,n=18,axe='y')
        rond(x,.056,.904,.052,.017,CREME,axe='y')
        rond(x,.039,.904,.012,.014,NOIX,axe='y')
        bloc(x,.043,.903,.007,.01,.039,NOIX)
        rond(x,.166,.762,.058,.102,'bbbcb5')
        tasse(x,.192,.420,CREME)
    for x in [.30,2.15]:
        rond(x,.305,.592,.162,.476,NOIX)
        rond(x,.305,.816,.172,.05,DORE)
        rond(x,.305,.931,.138,.176,'c77743',.181)
        rond(x,.305,1.034,.177,.039,ANCRE)
        rond(x,.143,.62,.082,.021,CREME,axe='y')


def bouquet(x,y,z,s,c):
    rond(x,y,z+.14*s,.106*s,.28*s,c,.147*s)
    rond(x,y,z+.264*s,.153*s,.046*s,CREME)
    # Couronne à cinq pétales. Les tiges sont prises dans le pot et la
    # rangée basse reste entièrement sous le bois, même sur la fleur la plus haute.
    for i in range(6):
        a=i*math.pi/3+.21
        dx=.162*math.cos(a)*s
        yy=y+.114*math.sin(a)*s
        h=z+(.45+.088*R.random())*s
        feuille=R.choice(['4c9450','1a694a','84ba5b'])
        fruit(x+dx*.61,yy,z+.36*s,.066*s,.042*s,.161*s,feuille,dx*3.6)
        fruit(x+dx*.78,yy,h-.067*s,.058*s,.041*s,.11*s,feuille,dx*2.7)
        couleur=R.choice(['ffa2b0','ffd44c','f74360','fceccb','fe825c'])
        for k in range(5):
            angle=k*math.tau/5+a
            fruit(x+dx+.046*s*math.sin(angle),yy,h+.046*s*math.cos(angle),
                  .039*s,.037*s,.054*s,couleur,angle)
        fruit(x+dx,yy-.038*s,h,.039*s,.035*s,.039*s,'ffab27')


def fleurs():
    fond("PIVOINE", '275642', '96bda1')
    for x in [.36,.943,1.52,2.085]:
        bas=len(p.v)
        bouquet(x,.298,.35,.89,R.choice([BLEU,'e9794e',NOIX]))
        assert max(v[2] for v in p.v[bas:]) < .947
    bois(1.007)
    for x in [.58,1.226,1.857]:
        bas=len(p.v)
        bouquet(x,.298,1.007,.72,'db7341')
        assert max(v[2] for v in p.v[bas:]) < 1.497


def ceramique():
    fond("ARGILE", '215478', '70aeb7', True)
    for j,z in enumerate([.35,.956]):
        if j: bois(z)
        for i in range(5):
            x=.31+i*.454
            h=.31+(.10 if i%2==0 else .015)
            c=[CREME,'eb8443','3284a0'][((i+j)%3)]
            rond(x,.302,z+h*.25,.105,h*.50,c,.173,n=16)
            rond(x,.302,z+h*.5,.176,.034,DORE,n=16)
            rond(x,.302,z+h*.74,.173,h*.48,c,.069,n=16)
            rond(x,.302,z+h+.028,.075,.085,c,.103,n=16)
            rond(x,.302,z+h+.071,.108,.022,NOIX,n=16)
            for k in range(3):
                rond(x,.302,z+.063+.026*k,.131+.009*k,.011,[BLEU,CREME,NOIX][i%3],n=16)


bpy.ops.wm.read_factory_settings(use_empty=True)
mat = bpy.data.materials.new('Etal')
for nom, dessiner in zip(['Librairie','Patisserie','Disques','Cafe','Fleuriste','Ceramique'],
                        [livres,patisserie,disques,cafe,fleurs,ceramique]):
    p = Piece('Etal_'+nom)
    dessiner()
    # UV2 est le plan de face en mètres sur toutes les faces. UV1.y indique
    # la hauteur de l'étagère, y compris sur les côtés des objets arrondis.
    hauteur = dict(Librairie=.72,Patisserie=.83,Disques=.92,Cafe=1.148,Fleuriste=1.007,Ceramique=.956)[nom]
    for face, attr in zip(p.f,p.a):
        attr['baie'] = (0,0,1,1)
        attr['metal'] = hauteur
        # Modelé latéral cuit dans la couleur, peu sensible au relief des vitrines minces.
        nx,ny,nz = p._normale(face)
        k = min(1.09, .82-.17*ny-.17*nx+.24*nz)
        if attr['teinte'] != 2:
            attr['c'] = tuple(v*k for v in attr['c'])
    ob = p.objet(bpy.context.scene.collection, mat)
    print(nom, p.triangles, [round(min(row),4) for row in zip(*p.v)], [round(max(row),4) for row in zip(*p.v)],flush=True)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=str(SORTIE/(ob.name+'.fbx')), use_selection=True, object_types={'MESH'},
                             apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', mesh_smooth_type='OFF',
                             use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False, path_mode='AUTO',
                             axis_forward='-Y', axis_up='Z', colors_type='LINEAR')
