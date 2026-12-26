"""Ancrage sur le parapet avant du kit de façades, unités Unreal en cm."""
from collections import defaultdict
import math
import random

MODELES=('Riviera','Bastide','Atelier','Belvedere','Marches','GrandHotel')
# Enduits, boiseries. Tons plus profonds sur le port, plus lumineux sur les collines.
NUANCIER=(
    ('da805f','285e58'),('b8d5bc','7c3940'),('f4ce81','326554'),('ecb4a1','446c72'),
    ('91b9bd','904339'),('f0d7b2','235169'),('c46d56','f4e3ba'),('b6cba3','743e48'),
    ('f1e2c6','516846'),('cc9994','1b5666'),('e9b46b','713648'),('e0ddc4','ab4e41'),
    ('85aca3','ece3bd'),('ce876c','513b4e'),('eee6cb','1b7075'),('e5bc9b','436078'))


def lineaire(s):
    return [(int(s[i:i+2],16)/255.)**2.2 for i in (0,2,4)]


def point(t,x,y=0):
    a=math.radians(t[3])
    return t[0]+math.cos(a)*x-math.sin(a)*y,t[1]+math.sin(a)*x+math.cos(a)*y


def cle(t):
    return round(t[0]/10),round(t[1]/10),round((t[3]%360)*10)%3600


def planifier(toits,corniches):
    """Les pans partent du même pivot que la dalle, 42 cm plus bas."""
    debuts=defaultdict(list)
    for i,c in enumerate(corniches):
        debuts[cle(c)].append((i,c))
    lots={k:[] for k in MODELES}
    colonnes={}
    voisins=defaultdict(list)
    for t in sorted(toits,key=lambda a:tuple(round(v,2) for v in a[:4])):
        if not (6.2<t[4]<35 and t[2]>950):
            continue
        trajet=[]
        longueur=t[4]*100
        x=0
        while x<longueur-3:
            u,v=point(t,x)
            a,b,l=cle((u,v,0,t[3]))
            candidats=[(i,c) for da in (-1,0,1) for db in (-1,0,1)
                       for i,c in debuts.get((a+da,b+db,l),())
                       if math.dist((u,v,t[2]-42),c[:3])<2.8]
            if len(candidats)!=1:
                break
            i,c=candidats[0]
            trajet.append((i,c))
            x+=300*c[4]
        if abs(x-longueur)>3 or len(trajet)<2:
            continue
        cx,cy=point(t,longueur/2)
        a,b=int(cx//4000),int(cy//4000)
        proches=[(math.hypot(u-cx,v-cy),m,j) for da in (-1,0,1) for db in (-1,0,1)
                 for u,v,m,j in voisins[a+da,b+db] if math.hypot(u-cx,v-cy)<4000]
        proches.sort()
        rng=random.Random(round(cx)*73856093 ^ round(cy)*19349663)
        candidats=list(range(len(NUANCIER)))
        rng.shuffle(candidats)
        couleur=next(k for k in candidats if k not in {j for _,_,j in proches[:7]})
        mur,accent=map(lineaire,NUANCIER[couleur])
        choix=['Riviera','Belvedere','Marches','Atelier']
        if cy>40000:choix+=['Atelier','Atelier']
        if rng.random()<.12 and t[4]>13:choix+=['Bastide','Bastide']
        if rng.random()<.14 and t[4]>18 and cx<-25000:choix+=['GrandHotel']*3
        choix=[k for k in choix if all(k!=m or d>3100 for d,m,_ in proches)]
        modele=rng.choice(choix) if choix and rng.random()<.54 else None
        if modele and any(d<910 and m for d,m,_ in proches):
            modele=None
        largeur=min(t[4]-.94,rng.uniform(8.15,12.6))
        if modele:
            hauteur=rng.uniform(.91,1.20)
            lots[modele].append([cx,cy,t[2]+88,t[3],largeur/9.64,1.,hauteur]+mur+accent+[.12,rng.random()])
        voisins[a,b].append((cx,cy,modele,couleur))
        # Traiter chaque travée d'un même immeuble ensemble. Les volets gardent
        # leur couleur jusqu'en haut et l'enduit clair couronne certains immeubles.
        haut=(rng.random()<.32)
        for i,c in trajet:
            k=cle(c)
            if k in colonnes:
                raise ValueError(f'Travée partagée {k}')
            colonnes[k]=(c,mur,accent,haut)
    return lots,colonnes


def teintes(t,colonnes):
    info=colonnes.get(cle(t))
    if not info:
        return None
    c,mur,accent,haut=info
    if math.dist(c[:2],t[:2])>1 or not -1<c[2]-t[2]<3300:
        return None
    if haut and c[2]-t[2]<315:
        mur=[.63*v+.37*w for v,w in zip(mur,(.95,.85,.67))]
    return mur+accent
