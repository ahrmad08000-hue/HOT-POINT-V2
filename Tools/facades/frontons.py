"""Blender 5.2, sans interface. Six silhouettes de rue au-dessus de l'acrotère existant.
Centre sur l'axe de la façade. Les 30 cm arrière restent à l'aplomb du parapet.
"""
import math
import sys
from pathlib import Path
import bpy
from mathutils import Matrix

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/facades'))
from kit import Piece, hexa, BLANC, TEINTE

SORTIE=ROOT/'Saved/Claude/TJ8'
SORTIE.mkdir(exist_ok=True,parents=True)
PIERRE=hexa('f1d7ad')
NUIT=hexa('233745')
CUIVRE=hexa('438985')
DORURE=hexa('ffbf5b')
TUILE=hexa('a84d39')
BOIS=hexa('6d3c34')
MUR=1
ACCENT=2


def teinte(c):
    return dict(c=TEINTE,teinte=c) if isinstance(c,int) else dict(c=c)


def bloc(x,z,w,h,c,y=.13,d=.28,ch=.016,angle=0,effile=None):
    m=Matrix.Translation((x,y,z)) @ Matrix.Rotation(angle,4,'Y')
    p.boite(-w/2,-d/2,-h/2,w/2,d/2,h/2,mat=m,ch=ch,seg=1,effile=effile,**teinte(c))


def disque(x,z,r,c,y=-.055,d=.08,n=24):
    p.cylindre((x,y,z),r,d,axe='y',n=n,**teinte(c))


def barre(x1,z1,x2,z2,e,c,y=.105,d=.41):
    bloc((x1+x2)/2,(z1+z2)/2,math.hypot(x1-x2,z1-z2)+.018,e,c,y,d,.012,math.atan2(z1-z2,x2-x1))


def base(w=9.6):
    bloc(0,.085,w,.21,BLANC,.14,.395)
    bloc(0,.27,w-.21,.17,MUR)
    bloc(0,.38,w,.095,PIERRE,.132,.425)
    bloc(0,.446,w+.04,.05,NUIT,.14,.45)


def oculus(x,z,r):
    disque(x,z,r,BLANC,-.03,.15)
    disque(x,z,r*.84,ACCENT,-.12)
    disque(x,z,r*.69,NUIT,-.165,.04)
    for k in [-1,0,1]:
        bloc(x,z+.30*r*k,r*(1.12 if k else 1.28),.044,PIERRE,-.20,.045,.006)


def riviera():
    # Génoise de terre cuite et pignon à deux pentes.
    base()
    bloc(0,1.30,8.85,1.70,MUR,effile=(1,.015))
    for k in [-1,1]:
        barre(0,2.14,k*4.54,.414,.18,BLANC)
        barre(0,2.29,k*4.54,.564,.132,TUILE,.10,.53)
        for i in range(14):
            x=(i+.45)*.322
            p.cylindre((k*x,.088,2.36-x*.38),.079,.545,axe='y',n=8,c=hexa('e68759'))
    oculus(0,1.131,.516)
    for x in [-1.25,1.25]:
        bloc(x,.88,.62,.086,PIERRE,-.052,.116)


def bastide():
    # Campanile ajouré, deux piliers et cloche de bronze.
    base()
    for k in [-1,1]:
        bloc(k*2,.71,2.66,.52,MUR,effile=(1,.63))
        bloc(k*2,1.015,1.86,.13,TUILE,.11,.44)
        bloc(k*.916,1.307,.46,1.727,PIERRE)
        bloc(k*.916,2.135,.65,.16,BLANC,.127,.416)
    bloc(0,2.392,2.41,.4,MUR)
    bloc(0,2.843,2.64,.52,TUILE,effile=(1,.085))
    for k in [-1,1]:barre(k*1.35,2.61,0,3.196,.104,PIERRE)
    bloc(0,1.883,.099,.612,NUIT)
    p.cylindre((0,.121,1.52),.421,.566,DORURE,rayon2=.224,n=16)
    p.cylindre((0,.121,1.238),.472,.099,BOIS,n=16)
    p.cylindre((0,.121,1.118),.096,.18,DORURE,n=10)


def atelier():
    # Verrière d'atelier, montants en acier peint et toiture à un seul versant.
    base()
    bloc(0,1.053,8.645,1.19,NUIT)
    for i in range(12):
        x=(i-5.5)*.705
        bloc(x,1.041,.642,.991,hexa(['427780','558c92','6c9d9a'][i%3]),-.035,.066)
        barre(x-.300,1.056,x+.024,1.509,.048,hexa('a7d4ca'),-.078,.018)
    bloc(0,1.202,8.57,.063,NUIT,-.101,.079)
    bloc(0,1.67,8.94,.131,CUIVRE,.112,.519)
    for k in [-1,1]:
        bloc(k*4.345,1.004,.17,1.224,BLANC,.119,.406)
    for k in [-1,1]:
        bloc(k*2.166,1.944,4.345,.445,ACCENT,effile=(1,.01))
        for j in [-1,1]:barre(k*2.166,2.19,k*2.166+j*2.17,1.77,.091,NUIT)


def belvedere():
    # Arrondi méditerranéen à trois moulures, rosace en étoile.
    base()
    for i in range(-10,11):
        x=i*.293
        h=math.sqrt(max(0,1-(x/3.15)**2))*1.76
        bloc(x,.447+h/2,.295,h,MUR,ch=0)
        if i<10:
            b=math.sqrt(max(0,1-((x+.293)/3.15)**2))*1.76
            barre(x,.471+h,x+.293,.471+b,.153,BLANC)
    for k in [-1,1]:
        bloc(k*3.23,.814,.489,.791,PIERRE)
        bloc(k*3.23,1.206,.606,.145,BLANC,.113,.424)
        disque(k*3.23,1.411,.173,CUIVRE,.122,.302)
    disque(0,1.224,.689,ACCENT)
    disque(0,1.224,.596,NUIT,-.12)
    for k in range(4):bloc(0,1.224,.937,.091,DORURE,-.183,.084,angle=k*math.pi/4)
    disque(0,1.224,.194,BLANC,-.25)


def marches():
    base()
    for i in range(4):
        w=7.21-i*1.497
        bloc(0,.707+.58*i,w,.534,MUR)
        bloc(0,.974+.58*i,w+.095,.10,BLANC,.126,.409)
    for k in [-1,0,1]:
        bloc(k*.74,1.367,.524,1.281,BLANC,-.015,.104)
        bloc(k*.74,1.345,.384,1.072,ACCENT,-.092,.075)
        for j in range(5):bloc(k*.74,.905+j*.215,.376,.052,NUIT,-.14,.043,.005)
    disque(0,2.371,.238,CUIVRE)


def grand_hotel():
    base()
    for i in range(-3,4):
        h=[2.351,1.91,1.23,.756][abs(i)]
        bloc(i*1.19,.425+h/2,1.191,h,ACCENT)
        bloc(i*1.19,.456+h,1.196,.086,DORURE,.138,.414)
    for i in [-2,-1,1,2]:bloc(i*.385,1.597,.102,2.02-.21*abs(i),BLANC,-.06,.146)
    bloc(0,1.165,5.571,1.114,NUIT,-.141,.135,.032)
    for z in [.633,1.683]:bloc(0,z,5.648,.066,DORURE,-.223,.049)
    debut=len(p.v)
    p.texte('HOTEL',.688,BLANC,epaisseur=.055)
    p.v[debut:]=[(x,-.235+y,.846+z) for x,y,z in p.v[debut:]]
    disque(0,2.17,.302,DORURE,-.129,.151)


bpy.ops.wm.read_factory_settings(use_empty=True)
m=bpy.data.materials.new('Enduit')
for nom,forme in zip(['Riviera','Bastide','Atelier','Belvedere','Marches','GrandHotel'],
                    [riviera,bastide,atelier,belvedere,marches,grand_hotel]):
    p=Piece('Fronton_'+nom)
    forme()
    ob=p.objet(bpy.context.scene.collection,m)
    print(nom,p.triangles,[round(min(row),3) for row in zip(*p.v)],[round(max(row),3) for row in zip(*p.v)],flush=True)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(SORTIE/(ob.name+'.fbx')),use_selection=True,object_types={'MESH'},
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',mesh_smooth_type='OFF',
                             use_mesh_modifiers=True,add_leaf_bones=False,bake_anim=False,path_mode='AUTO',
                             axis_forward='-Y',axis_up='Z',colors_type='LINEAR')
