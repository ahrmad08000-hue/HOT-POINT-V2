"""Calage des présentoirs sur les baies du kit, en centimètres dans le repère du monde."""
import math
from collections import defaultdict

NOMS = ('Librairie','Patisserie','Disques','Cafe','Fleuriste','Ceramique')


def decalage(t, dx, dy):
    a = math.radians(t[3])
    return t[0]+math.cos(a)*dx-math.sin(a)*dy, t[1]+math.sin(a)*dx+math.cos(a)*dy


def position_cle(x,y,z):
    return round(x/10),round(y/10),round(z/10)


def vitrines(pieces, lieux):
    """Seules les grandes vitres de RDC_Vitrine sont éligibles, jamais une porte ou une coque de lieu."""
    fenetres = [t for t in pieces['Vitre'] if t[4]>1.8 and abs(t[6]-2.442)<.01]
    baie = {position_cle(t[0],t[1],t[2]):t for t in fenetres}
    assert len(baie)==len(fenetres)
    occupees = set()
    lignes = []
    for t in pieces['RDC_Vitrine']:
        x,y = decalage(t,27.4*t[4],-15.6)
        z = t[2]+60.4
        candidats = []
        a,b,c = position_cle(x,y,z)
        for i in range(a-1,a+2):
            for j in range(b-1,b+2):
                v = baie.get((i,j,c))
                if v and math.dist(v[:3],(x,y,z)) < .35 and abs(t[4]*2.452-v[4])<.003:
                    candidats.append(v)
        if len(candidats)!=1:
            raise ValueError(f'Pas de correspondance unique entre la vitrine et le verre à {x}, {y}, {z}')
        v = candidats[0]
        if abs(math.remainder(t[3]-v[3],360))>.05:
            raise ValueError('Rotation incohérente')
        cx,cy = decalage(t,150*t[4],0)
        if any(math.hypot(cx-u,cy-w)<r+160 for u,w,r in lieux):
            continue
        cle = position_cle(*v[:3])
        assert cle not in occupees
        # Châssis de HotPointCiel à -18,5 cm et ancienne tablette à -23 cm.
        # Le décor reste toujours en retrait du verre, même en cas de casse.
        # 27/12 : partout la même profondeur ; à .90, le mur de l'immeuble (30 cm derrière la vitre) cachait l'étalage hors du centre.
        echelle = .064
        px,py = decalage(v,0,-3.3)
        pose = [px,py,v[2]+.3,v[3],v[4]/2.452,echelle,1.0]
        occupees.add(cle)
        lignes.append((cle,cx,cy,pose))
    # Palette de quartier. Les boutiques voisines n'ont pas le même étalage.
    repartition = {nom:[] for nom in NOMS}
    grille = defaultdict(list)
    for (x,y,z),cx,cy,t in sorted(lignes):
        a,b = int(cx//800),int(cy//800)
        proches = {k for i in range(a-1,a+2) for j in range(b-1,b+2) for u,v,k in grille[i,j]
                    if math.hypot(cx-u,cy-v)<740}
        graine = (x*73856093 ^ y*19349663 ^ z*83492791) % len(NOMS)
        k = next(((graine+i)%len(NOMS) for i in range(len(NOMS)) if (graine+i)%len(NOMS) not in proches),graine)
        grille[a,b].append((cx,cy,k))
        repartition[NOMS[k]].append(t)
    return repartition


def reserves(table):
    return [(100*float(r['x_m']),100*float(r['y_m']),50*math.hypot(float(r['longueur_m']),float(r['largeur_m']))) for r in table]
