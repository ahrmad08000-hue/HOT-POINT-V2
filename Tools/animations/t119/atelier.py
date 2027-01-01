"""Blender 5.2 en arrière-plan, depuis la racine du projet. Les distances sont en cm.
Les poses de départ viennent de sources.py. Les poignets et le bassin pilotent les
arcs de mouvement. Les deux appuis restent à la position du repos du personnage.
"""
from pathlib import Path
import math
import sys
import json
import bpy
from mathutils import Vector as V, Quaternion as Q

out = Path('Saved/Claude/T119/Blender').resolve()
s = json.loads((out/'sources.json').read_text(encoding='utf-8'))
# Repère de dessin du mannequin (+Y devant). Les clés sont à 30 i/s, contact à 18.
# image, déplacement du bassin, flexion du dos, rotation du thorax, poignets D et G.
def key(f, hips, flex, twist, r, l):
    return [f, *hips, flex, twist, *r, *l]


idle = s['idle'][0]
def pos(p,n):
    return V(p[n][:3])


def rot(p,n):
    return Q(p[n][3:]).normalized()


def axis(i, angle):
    return Q(i, math.radians(angle))


def mirror(q):
    return Q((q.w, -q.x, q.y, -q.z))


def flip(v):
    return V((v.x,-v.y,v.z))


rest = key(0,(0,0,0),0,0,pos(idle,'hand_r'),pos(idle,'hand_l'))
guard = key(33,(-1,0,-5),5,6,(-23,23,121),(17,31,127))
gestes = {
'PLAQUAGE': [
 key(5,(-2,-4,-7),8,-4,(-27,4,91),(26,21,96)),
 key(12,(-4,-6,-22),23,-9,(-31,20,91),(29,33,99)),
 key(15,(-2,-1,-24),27,-5,(-32,33,92),(33,46,99)),
 key(18,(2,11,-20),36,7,(-26,73,93),(24,80,95)),
 key(21,(4,14,-22),38,10,(-17,88,91),(16,89,92)),
 key(24,(4,11,-22),32,6,(-11,64,92),(11,69,94)),
 key(30,(2,3,-15),17,0,(-19,34,100),(20,41,108)),
 key(37,(0,0,-4),4,0,(-26,9,92),(27,25,95))],
'MATRAQUE': [
 key(5,(-1,0,-4),3,9,(-34,4,116),(16,30,118)),
 key(11,(-5,-4,-8),-5,30,(-35,-15,157),(6,37,137)),
 key(14,(-5,-5,-9),-6,32,(-31,-22,170),(5,38,141)),
 key(16,(-1,1,-7),4,11,(-41,15,176),(14,39,134)),
 key(18,(3,8,-9),16,-22,(-13,70,139),(29,22,123)),
 key(21,(5,10,-13),23,-35,(23,67,103),(37,14,119)),
 key(25,(4,7,-10),16,-21,(5,54,102),(27,25,124)),
 guard],
'MELEE': [
 key(5,(-2,-1,-5),5,5,(-28,18,119),(14,31,121)),
 key(10,(-3,-4,-10),11,23,(-37,5,127),(1,34,135)),
 key(14,(-5,-5,-13),13,33,(-44,-8,120),(-1,31,130)),
 key(16,(-2,1,-10),11,9,(-50,30,129),(15,39,126)),
 key(18,(4,8,-8),14,-28,(-4,73,135),(32,19,128)),
 key(20,(6,9,-10),18,-43,(34,52,134),(38,9,126)),
 key(24,(4,6,-9),14,-28,(6,41,130),(29,18,125)),
 guard],
'TASER': [
 key(5,(0,-2,-3),1,-5,(-21,9,109),(14,27,105)),
 key(10,(-2,-3,-5),4,-8,(-12,23,128),(-1,30,125)),
 key(15,(-1,1,-6),6,-9,(-10,47,146),(-1,49,143)),
 key(18,(0,2,-6),6,-9,(-10,49,146),(-1,51,143)),
 key(20,(-1,0,-6),4,-9,(-10,45,148),(-1,47,145)),
 key(26,(0,2,-6),6,-9,(-10,48,146),(-1,50,143)),
 key(34,(0,0,-4),3,-6,(-14,28,125),(-2,31,123))],
'TIR_IA': [
 key(5,(-2,-1,-4),2,8,(-23,5,111),(6,34,108)),
 key(11,(-3,-3,-6),4,15,(-17,7,132),(-6,40,130)),
 key(15,(-2,1,-6),6,17,(-15,10,142),(-6,46,143)),
 key(18,(-1,3,-6),7,17,(-15,12,142),(-6,48,143)),
 key(19,(-2,0,-6),3,17,(-15,7,144),(-6,43,149)),
 key(23,(-1,2,-6),6,17,(-15,11,142),(-6,47,143)),
 key(30,(-1,2,-6),6,17,(-15,11,141),(-6,47,142)),
 key(37,(-1,0,-4),3,10,(-18,10,121),(-2,39,120))],
'GRENADE': [
 key(5,(-1,-1,-4),2,2,(-10,27,119),(3,31,117)),
 key(8,(-3,-3,-6),0,12,(-16,21,134),(14,41,132)),
 key(13,(-5,-6,-10),-9,38,(-32,-32,163),(5,53,138)),
 key(15,(-4,-4,-10),-10,40,(-28,-40,170),(4,56,143)),
 key(17,(1,4,-6),3,2,(-34,16,197),(27,31,131)),
 key(18,(3,8,-6),11,-19,(-20,58,172),(31,25,120)),
 key(21,(6,11,-13),27,-40,(14,75,110),(31,20,105)),
 key(26,(4,6,-12),21,-28,(18,52,96),(31,21,102)),
 key(34,(1,0,-5),6,-8,(-16,25,100),(26,19,98))],
'SPRAY_POIVRE': [
 key(5,(0,-1,-3),1,-6,(-21,12,111),(20,28,102)),
 key(10,(1,-3,-5),0,-20,(-18,30,132),(31,17,114)),
 key(14,(1,-4,-7),-2,-30,(-11,54,139),(31,12,124)),
 key(18,(2,-2,-7),0,-35,(-4,62,139),(27,12,129)),
 key(22,(3,-2,-7),0,-40,(9,60,139),(27,9,129)),
 key(26,(2,-3,-7),-2,-34,(-7,58,139),(30,14,125)),
 key(34,(1,-1,-4),0,-15,(-19,29,121),(27,22,111))]}



# Les poignets du porteur sont dessinés depuis l'œil. Le torse conserve son axe
# pour ne pas traverser la caméra. Même instant de contact que le corps entier.
def bras(f,r,l):
    return key(f,(0,0,0),0,0,r,l)


yeux = {
'PLAQUAGE':[
 bras(6,(-26,35,131),(27,38,132)), bras(11,(-23,43,143),(24,48,144)),
 bras(15,(-24,43,146),(25,49,146)), bras(18,(-17,52,149),(18,60,149)),
 bras(21,(-12,51,148),(13,58,148)), bras(27,(-17,43,144),(18,49,144)),
 bras(34,(-27,32,134),(27,35,134))],
'MATRAQUE':[
 bras(6,(-24,36,140),(22,39,136)), bras(12,(-21,40,157),(21,43,143)),
 bras(15,(-26,37,163),(22,44,142)), bras(18,(-7,52,151),(25,37,132)),
 bras(22,(13,46,141),(29,31,128)), bras(28,(-11,44,144),(25,40,138)), bras(34,(-19,39,141),(24,38,136))],
'MELEE':[
 bras(6,(-23,37,138),(21,37,139)), bras(12,(-25,38,146),(17,43,146)),
 bras(15,(-31,37,145),(18,44,145)), bras(18,(-7,52,150),(25,38,138)),
 bras(21,(13,46,149),(30,33,134)), bras(27,(-12,43,145),(21,42,144)),
 bras(34,(-21,39,140),(22,39,140))],
'GRENADE':[
 bras(5,(-7,39,141),(5,42,140)), bras(10,(-20,40,150),(19,49,144)),
 bras(14,(-32,33,162),(21,52,145)), bras(16,(-25,36,165),(22,49,144)),
 bras(18,(-10,52,157),(28,35,133)), bras(22,(9,48,141),(28,34,131)), bras(31,(-18,37,132),(27,32,126))],
'SPRAY_POIVRE':[
 bras(5,(-20,34,135),(23,29,127)), bras(10,(-18,42,146),(23,32,135)),
 bras(15,(-13,50,149),(23,36,138)), bras(18,(-9,52,149),(25,38,138)),
 bras(22,(-2,51,148),(25,41,137)), bras(26,(-13,49,147),(24,37,135)),
 bras(34,(-21,39,139),(25,30,128))],
'TASER':[
 bras(5,(-15,33,132),(12,37,132)), bras(11,(-10,43,146),(-2,46,143)),
 bras(15,(-9,49,148),(-1,51,145)), bras(18,(-9,49,148),(-1,51,145)),
 bras(20,(-9,45,150),(-1,47,147)), bras(26,(-9,48,148),(-1,50,145)),
 bras(35,(-12,37,137),(2,40,135))],
'TIR_IA':[
 bras(6,(-18,27,135),(7,44,137)), bras(13,(-15,30,144),(-4,54,143)),
 bras(18,(-15,31,145),(-4,55,144)), bras(20,(-15,28,147),(-4,51,148)),
 bras(26,(-15,31,145),(-4,55,144)), bras(34,(-18,26,137),(7,44,136))]}

def sample(keys, frame):
    # Interpolation Hermite monotone. Vitesse nulle aux extrêmes, continue au contact.
    i = next(i for i in range(len(keys)-1) if frame <= keys[i+1][0])
    a,b = keys[i:i+2]
    h = b[0]-a[0]
    t = (frame-a[0])/h
    def slope(k,j):
        if k==0 or k==len(keys)-1: return 0
        p,q,r = keys[k-1:k+2]
        x = (q[j]-p[j])/(q[0]-p[0])
        y = (r[j]-q[j])/(r[0]-q[0])
        return 2*x*y/(x+y) if x*y>0 else 0
    return [a[j]+(b[j]-a[j])*t*t*(3-2*t)+h*t*(1-t)*((1-t)*slope(i,j)-t*slope(i+1,j)) for j in range(1,len(a))]


relire = '--relire' in sys.argv
if not relire:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(Path('Saved/Claude/PNJ/mannequin/SKM_Manny_Simple.fbx').resolve()),use_anim=False)
scene = bpy.context.scene
scene.render.fps = 30
scene.frame_start,scene.frame_end = 0,45
rig = next(x for x in scene.objects if x.type=='ARMATURE')
rig.animation_data_create()
bones = rig.data.bones
ref = s['ref']
parent = {b.name:b.parent.name if b.parent else 'root' for b in bones}
assert max((b.head_local-flip(pos(ref,b.name))).length for b in bones)<.05
# Changement de base entre les axes de repos des os Unreal et ceux du FBX importé.
basis = {b.name:mirror(rot(ref,b.name)).inverted() @ b.matrix_local.to_quaternion() for b in bones}
def local(p,n):
    return rot(p,parent[n]).inverted() @ rot(p,n)
bind = {n:local(ref,n) for n in parent}
stand = {n:local(idle,n) for n in parent}
rel = {n:rot(ref,parent[n]).inverted() @ (pos(ref,n)-pos(ref,parent[n])) for n in parent}

def solve(name,keys,t):
    v=sample(keys,t)
    w=min(1.,t/8,(45-t)/10)
    w=w*w*(3-2*w)
    bend,twist=v[3:5]
    P={'root':V(), 'pelvis':pos(idle,'pelvis')+V(v[:3])}
    R={'root':Q()}
    fingers={'TIR_IA':'fusil','TASER':'taser','SPRAY_POIVRE':'taser','MATRAQUE':'baton',
             'MELEE':'baton','GRENADE':'baton','PLAQUAGE':'spray'}
    grip=s[fingers[name]][0]
    def place(n):
        p=parent[n]
        if n not in P:P[n]=P[p]+R[p]@rel[n]
        if n not in R:R[n]=R[p]@stand[n]
    # La torsion part des hanches et remonte jusqu'au sternum. Le regard reste devant.
    for n,a,b in [('pelvis',.12,.34),('spine_01',.3,.46),('spine_02',.51,.59),('spine_03',.73,.73),
                  ('spine_04',.9,.9),('spine_05',1,1),('neck_01',.78,.66),('neck_02',.52,.42),('head',.28,.14)]:
        place(n)
        R[n]=axis((1,0,0),-bend*a)@axis((0,0,1),twist*b)@rot(idle,n)

    def ik(n,m,h,target,pole):
        place(n)
        a,b=rel[m].length,rel[h].length
        delta=target-P[n]
        d=min(a+b-.18,max(abs(a-b)+.2,delta.length))
        forward=delta.normalized()
        across=(pole-forward*pole.dot(forward)).normalized()
        dx=(d*d+a*a-b*b)/(2*d)
        mid=P[n]+dx*forward+math.sqrt(max(0,a*a-dx*dx))*across
        final=P[n]+forward*d
        for bone,end,dest in [(n,m,mid),(m,h,final)]:
            place(bone)
            orig=R[bone]@rel[end]
            R[bone]=orig.rotation_difference(dest-P[bone])@R[bone]
        place(h)

    for side,sgn in [('r',-1),('l',1)]:
        def bone(n):
            return n+'_'+side
        thigh,knee,ankle=map(bone,('thigh','calf','foot'))
        pole0=pos(idle,knee)-pos(idle,thigh)
        pole0=(pole0-pole0.project(pos(idle,ankle)-pos(idle,thigh))).normalized()
        ik(thigh,knee,ankle,pos(idle,ankle),pole0.lerp(V((sgn*.34,1,0)),w*.7))
        R[ankle]=rot(idle,ankle)
        cl,arm,elbow,hand=map(bone,('clavicle','upperarm','lowerarm','hand'))
        place(cl)
        target=V(v[5:8] if side=='r' else v[8:11])
        reach=min(1., max(0.,(target.y-23)/37))
        R[cl]=axis((0,0,1),sgn*reach*15)@axis((0,1,0),-sgn*w*max(0,(target.z-116)*.15))@R[cl]
        place(arm)
        pole0=pos(idle,elbow)-pos(idle,arm)
        pole0=(pole0-pole0.project(pos(idle,hand)-pos(idle,arm))).normalized()
        pole=V((sgn*.72,-.83,-1.15))
        if side=='r' and name in ('MATRAQUE','GRENADE','MELEE'):
            pole.x=-1.55
            pole.y=-.44
            if name=='MELEE':pole.z=-.42
        if side=='l' and name=='GRENADE':pole=V((1.3,-1,-.28))
        if name=='PLAQUAGE':pole=V((sgn*1.25,-.6,-.62))
        ik(arm,elbow,hand,target,pole0.lerp(pole,w))
        # La paume suit l'avant-bras. Sur l'équipement elle épouse la prise d'origine.
        palm=R[elbow]@local(grip,hand)
        if name in ('TIR_IA','TASER') or (name=='SPRAY_POIVRE' and side=='r'):
            palm=rot(grip,hand)
        if name=='PLAQUAGE':
            palm=R[elbow]@stand[hand]
        R[hand]=R[hand].slerp(palm,w)
        open_hand=(name=='GRENADE' and (side=='l' or t>=18))
        for b in bones[hand].children_recursive:
            n=b.name
            a=w
            if open_hand:a*=max(0,1-(t-17)/3) if side=='r' else 0
            R[n]=R[parent[n]]@stand[n].slerp(local(grip,n),a)
            place(n)
    for n in parent:
        if n not in P:place(n)
    return R,P


def animate(name,ks):
    keys=[rest]+ks+[[45]+rest[1:]]
    action=bpy.data.actions.new(name)
    rig.animation_data.action=action
    action.use_fake_user=True
    last={}
    for t in range(46):
        R,P=solve(name.removesuffix('_FP'),keys,t)
        for pb in rig.pose.bones:
            n=pb.name
            q=basis[n].inverted()@mirror(bind[n].inverted()@R[parent[n]].inverted()@R[n])@basis[n]
            if n in last and q.dot(last[n])<0:q.negate()
            last[n]=q
            pb.rotation_mode='QUATERNION'
            pb.rotation_quaternion=q
            pb.keyframe_insert('rotation_quaternion', frame=t, group=n)
            if n=='pelvis':
                pb.location=bones[n].matrix_local.to_quaternion().inverted()@(flip(P[n])-bones[n].head_local)
                pb.keyframe_insert('location',frame=t,group=n)
    for frame,label in [(0,'Appui'),(14,'Armé'),(18,'Contact'),(21,'Récupération'),(45,'Repos')]:
        action.pose_markers.new(label).frame=frame
    return action


def bake(name):
    # Relire les matrices réellement évaluées par Blender, corrections manuelles incluses.
    rig.animation_data.action=bpy.data.actions[name]
    tracks={}
    measured=[]
    drift=0
    for f in range(46):
        scene.frame_set(f)
        deps=bpy.context.evaluated_depsgraph_get()
        pose=rig.evaluated_get(deps).pose.bones
        r={'root':Q()}
        for pb in pose:
            n=pb.name
            r[n]=mirror(pb.matrix.to_quaternion()@basis[n].inverted())
            q=(r[parent[n]].inverted()@r[n]).normalized()
            a=tracks.setdefault(n,[])
            if a and Q(a[-1][3:]).dot(q)<0:q.negate()
            tr=flip(pb.head) if n=='pelvis' else rel[n]
            a.append([round(x,7) for x in (*tr,*q)])
        drift=max(drift,*[(flip(pose[n].head)-pos(idle,n)).length for n in ('foot_l','foot_r')])
        measured.append({n:[round(x,2) for x in flip(pose[n].head)] for n in ('pelvis','hand_r','hand_l','foot_l','foot_r','head')})
    print('T119',name, 'dérive pieds cm',round(drift,3), 'poignet droit',measured[18]['hand_r'])
    if drift > .5:
        raise ValueError(f"{name} appuis instables, dérive {drift:.2f} cm")
    for bone,poses in tracks.items():
        for i,(before,after) in enumerate(zip(poses,poses[1:])):
            if abs(Q(before[3:]).dot(Q(after[3:]))) < math.cos(math.radians(35)):
                raise ValueError(f"{name} {bone} discontinuité de plus de 70° à {i}")
    (out/(name+'.json')).write_text(json.dumps(dict(tracks=tracks,points=measured)),encoding='utf-8')


for name,ks in {**gestes, **{k+'_FP':v for k,v in yeux.items()}}.items():
    if not relire:
        animate(name,ks)
    bake(name)
rig.animation_data.action=bpy.data.actions['PLAQUAGE']
scene.frame_set(14)
for f,label in [(0,'Départ'),(18,'Contact'),(21,'Repos'),(45,'Libre')]:
    scene.timeline_markers.new(label,frame=f)
bpy.context.view_layer.objects.active=rig
bpy.ops.object.select_all(action='DESELECT')
rig.select_set(True)
if not relire:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'T119.blend'))
