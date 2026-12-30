"""Découpe les motifs originaux sur les triangles peints des 20 modèles.
D'abord exécuter unreal/relever_panneaux.py dans Unreal. Puis python -B Tools/voitures_3d/livrees.py.
Aucun accès aux maillages ni projection de texture pendant la conduite.
"""
from pathlib import Path
import math
import csv
import json
import struct

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Data/Livrees'
IN = ROOT / 'Saved/Claude/Reliefs'
NOIR, ALU = '151924', '99a5b1'
# Corps du motif, filet et rappel. Les numéros désignent les dessins et non l'ordre du CSV.
MODELES = {
    'Vrille':     (1, 'f8eaca', 'fc344c', '251924'),
    'Riff':       (2, '262432', 'b62b44', 'da9948'),
    'Tremolo':    (3, '252130', 'ffedbc', '8c302c'),
    'Rebond':     (4, '102c31', 'd4ff53', 'f4f6c4'),
    'Boucle':     (5, '241e33', 'ec3251', 'ffffdf'),
    'Boucan':     (6, 'fff3c9', 'f5c34c', '0d2f29'),
    'Fournaise':  (7, 'ffbc54', 'ff3842', '251a28'),
    'Frisson':    (8, 'ef4587', 'ffdab1', '211830'),
    'Toccata':    (9, 'f7ecd5', '272230', 'd3a771'),
    'Alibi':     (10, '172339', 'a4e235', '596877'),
    'Quadrille': (11, 'eff5ff', '287ce7', 'e32a44'),
    'Schuss':    (12, 'd5eaff', '2873da', 'ec3248'),
    'Furet':     (13, 'f9f7e9', '2573d0', 'd92d39'),
    'Cordon':    (14, 'dfedff', '2b83ef', 'ea2841'),
    'Fanfare':   (15, '18305a', '214888', 'bd2339'),
    'Fauve':     (16, '2265bf', 'e3efff', 'ff2b3c'),
    'Vigie':     (17, 'e2edff', '2382e8', 'ee3445'),
    'Molosse':   (18, '1a509d', 'ebf6ff', 'ff303e'),
    'Masque':    (19, '262935', '767f91', '404756'),
    'Verdict':   (20, '1452b5', 'f0f8ff', 'f3223b'),
}


def capot(n, a, b, c, arriere):
    # x normalisé du pare-brise vers le nez, y sur la largeur. Garder les prises d'air d'origine.
    motifs = []

    def bande(y, largeur, ton, fin=None, delta=0, x=-1, bout=101):
        f = largeur if fin is None else fin
        motifs.append((ton, [(x,y), (bout,y+delta), (bout,y+delta+f), (x,y+largeur)]))

    def paire(y, w, ton, fin=None, delta=0, **kw):
        bande(y,w,ton,fin,delta,**kw)
        motifs.append((ton, [(x,-v) for x,v in motifs[-1][1]]))

    if n == 1:  # ruban décentré, interrompu à la pointe
        bande(-21,9,a,bout=79)
        bande(-21,9,b,x=81)
        bande(-10,2,b)
    elif n == 2:
        paire(1,6,a)
        paire(9,1.8,b)
    elif n == 3:
        bande(-8,16,a,8,4)
        paire(10,1.5,b,1.4,-4)
    elif n == 4:
        paire(17,11,a,3,-10)
        paire(30,2,b,1.8,-18)
    elif n == 5:
        bande(-23,13,a,6,9)
        bande(-8,3,b,2,2)
        bande(17,2,a,2,-9)
    elif n == 6:
        paire(1.6,10,a)
        paire(13,1.5,b)
    elif n == 7:
        paire(21,3,a,1.4,-10)
        paire(26,3,b,3,-11)
    elif n == 8:
        paire(19,10,c,2,-15)
        paire(29,3,a,1.5,-23)
        paire(34,1.4,b,1,-25)
    elif n == 9:
        bande(-9,18,a)
        paire(10,2,b)
    elif n == 10:
        paire(9,13,a,2,-6)
        paire(6,2,b,1,-5)
    elif n == 19:
        paire(16,6,a,1,-5)
        paire(23,1.3,b,1,-9)
    else:
        # Fanfare possède déjà un grand panneau ivoire. Le bleu des intercepteurs est plus large.
        y,w,d = {11:(14,6,-6),12:(23,4,-12),13:(2,4,0),14:(10,8,-4),15:(15,3,0),
                 16:(11,14,-7),17:(18,7,-10),18:(1.5,10,0),20:(16,12,-13)}[n]
        paire(y,w,a,max(2,w+d*.45),d)
        paire(y+w+1.6,2,b,1.6,d+max(2,w+d*.45)-w)
        if n in (16,18,20):
            paire(y+w+5,1.6,c,1.2,d+max(2,w+d*.45)-w)
    if not arriere:
        # Ouïes rapportées. L'arête haute dépasse la tôle de 12 mm, retour à la base sur le bord arrière.
        ouies = {
            1:(22,25,3), 4:(33,7,3), 5:(27,26,3), 7:(31,30,4), 8:(38,26,3),
            10:(24,25,4), 11:(27,25,2), 14:(28,27,3), 16:(27,30,3), 17:(35,25,3),
            18:(38,19,4), 19:(32,25,3), 20:(31,33,3)
        }.get(n)
        if ouies:
            x,y,count = ouies
            for j in range(count):
                u = x+j*6
                for signe in (-1,1):
                    motifs.append((NOIR,[(u,y*signe),(u+3,y*signe),(u+5,(y+10-j)*signe),(u+2,(y+10-j)*signe)], 'ouie'))
    return motifs

def porte(n,a,b,c,h):
    # x arrière -> avant, y hauteur depuis le bas du panneau en cm.
    m = []

    def trait(ton, x, z, fin, ep, pente=0, biseau=0):
        m.append((ton, [(x,z),(fin,z+pente),(fin+biseau,z+pente+ep),(x+biseau,z+ep)]))

    if n > 10 and n != 19:
        # Dégager l'inscription POLICE déjà posée au-dessus de la ceinture.
        haut = min(h-4, 20)
        bleu = '114490' if n != 15 else '1e3057'
        trait(bleu,-20,haut-10,120,10)
        trait(c,-20,haut+1.4,120,2)
        for i in range({11:3,12:2,13:1,14:4,15:0,16:3,17:4,18:2,20:4}[n]):
            x=8+i*8
            trait('e3edff',x,haut-10,x+4,10,0,6)
        if n in (16,18,20):
            trait(c,71,haut-10,79,10,0,6)
            trait('e3edff',81,haut-10,86,10,0,6)
        elif n!=15:
            for i in range(4):
                trait('deeafa',72+i*4,haut-10+(i%2)*5,76+i*4,5)
    elif n == 1:
        trait(c,-1,4,103,10)
        trait(a,-1,15,103,2)
        for i in range(3):
            trait(a if i==0 else b,13+i*11,4,21+i*11,10,0,7)
    elif n == 2:
        trait(a,-2,7,102,7)
        trait(b,-2,16,102,2)
        trait(c,14,7,19,7,0,4)
    elif n == 3:
        trait(a,-5,3,106,9)
        trait(b,-5,13,106,2)
        for i in range(3):
            trait(b,66+i*7,3,69+i*7,9,0,-4)
    elif n in (4,8,10,19):
        base = c if n==8 else a
        haut = {4:34,8:39,10:31,19:28}[n]
        m.append((base,[(-2,3),(103,3),(103,7),(15,haut),(-2,haut)]))
        m.append((a if n==8 else b,[(15,haut+1.2),(103,8.2),(103,10.2),(15,haut+4.4)]))
        if n!=19:
            for i in range(3):
                trait(b,13+i*8,6,17+i*8,14-i*2,0,9-i)
    elif n == 5:
        trait(a,-3,3,103,12)
        trait(b,-3,16,103,3)
        for i in range(4):
            trait(c if i%2 else b,10+i*8,3,15+i*8,12,0,9)
    elif n == 6:
        trait(a,-2,6,103,4)
        trait(b,-2,12,103,1.7)
    elif n == 7:
        trait(c,-3,3,103,11)
        trait(a,-3,15,103,2)
        for i in range(3):
            trait(b if i!=2 else a,7+i*10,3,13+i*10,11,0,8)
    elif n == 9:
        trait(b,-2,6,103,10)
        trait(a,-2,17,103,4)
    return m


def clip(poly, points):
    # Sutherland-Hodgman. Conserver la profondeur interpolée et le sens des faces Unreal.
    for i,(x,y) in enumerate(poly):
        dx,dy = poly[i-1][0]-x, poly[i-1][1]-y
        dernier = points[-1]
        d0 = (dernier[0]-x)*dy - (dernier[1]-y)*dx
        sortie = []
        for p in points:
            d = (p[0]-x)*dy - (p[1]-y)*dx
            if (d>=0) != (d0>=0):
                k=d0/(d0-d)
                sortie.append(tuple(a+(b-a)*k for a,b in zip(dernier,p)))
            if d>=0:
                sortie.append(p)
            dernier,d0 = p,d
        points = sortie
        if len(points)<3:
            return []
    return points



# Limites des ouvertures avant/arrière. Abscisses et hauteurs en centimètres
# au droit des traverses internes, relevées sur pare-chocs de série et kits.
# Les cloisons restent en retrait derrière le débattement des pièces endommagées.
CLOISONS = {
    1: (177,25,53, 181,31,56), 2: (170,29,53, 194,37,57),
    3: (161,30,51, 176,36,55), 4: (181,19,53, 167,32,62),
    5: (195,19,53, 175,32,61), 6: (161,21,49, 164,24,53),
    7: (190,19,51, 193,26,62), 8: (201,17,51, 199,19,62),
    9: (204,16,40, 191,40,61), 10:(186,19,48, 191,22,55),
    11:(193,19,55, 171,26,61), 12:(180,18,53, 180,25,58),
    13:(184,19,47, 186,28,58), 14:(187,22,55, 192,25,58),
    15:(187,26,52, 209,37,62), 16:(190,18,56, 179,29,58),
    17:(206,15,54, 185,27,62), 18:(178,14,49, 188,36,54),
    19:(219,11,45, 181,17,56), 20:(203,22,60, 198,28,65)
}


def doublure(n,pivots,sommets,indices):
    def sommet(p,normal,c):
        cle=tuple(round(q*100) for q in p)+tuple(round(q*127) for q in normal)+(c,c,c+1)
        return sommets.setdefault(cle,len(sommets))

    def quad(a,b,c,d):
        indices.extend((a,b,c,a,c,d))

    # Demi-coques de passage de roue, concentriques à l'essieu. Deux rayons
    # de raccordement pour éviter une arête franche entre le fond et l'aile.
    for essieu in ('AV','AR'):
        for cote in ('G','D'):
            x,y,z = pivots['ROUE_'+essieu+cote]
            s=1 if y>0 else -1
            r=z+4
            profondeur=24 if essieu=='AV' else 19
            origine=sommet((x,y-s*profondeur,z),(0,s,0),3)
            precedent=None
            for j in range(35):
                angle=math.radians(-16+j*212/34)
                co,si=math.cos(angle),math.sin(angle)
                ligne=[]
                for rayon,retrait,phi,ton in ((r-6,profondeur,0,3),(r-3,profondeur-1,.55,4),
                                               (r-1,profondeur-3,1.10,4),(r,profondeur-6,math.pi/2,4),
                                               (r,1,math.pi/2,5)):
                    normale=(-math.sin(phi)*co,s*math.cos(phi),-math.sin(phi)*si)
                    ligne.append(sommet((x+rayon*co,y-s*retrait,z+rayon*si),normale,ton))
                if precedent:
                    indices.extend((origine,precedent[0],ligne[0]) if s>0 else (origine,ligne[0],precedent[0]))
                    for k in range(4):
                        face=(precedent[k],precedent[k+1],ligne[k+1],ligne[k])
                        quad(*(face if s>0 else face[::-1]))
                precedent=ligne

    # Les ouïes restent ouvertes. Un radiateur nervuré et une traverse arrière
    # arrêtent les lignes de vue à travers la caisse sans remplir les phares.
    av,bas,haut,ar,b,h=CLOISONS[n]
    for sens,x,z0,z1 in ((1,av,bas,haut),(-1,ar,b,h)):
        demi=min(abs(pivots['ROUE_AVG' if sens>0 else 'ROUE_ARG'][1])-11,65)
        for etage in range(3 if sens==1 else 1):
            penultieme=None
            for j in range(-10,11):
                t=j/10
                px=sens*(x-9*t*t+etage*.45)
                norm=(sens*math.cos(.28*t),math.sin(.28*t),0)
                lo=z0 if etage==0 else z0+(z1-z0)*etage/3
                hi=z1 if etage==0 else lo+.82
                ligne=[sommet((px,demi*t,v),norm,3+etage*3) for v in (lo,hi)]
                if penultieme:
                    face=(penultieme[0],penultieme[1],ligne[1],ligne[0])
                    quad(*(face if sens>0 else face[::-1]))
                penultieme=ligne





def garnir(piece,n,sommets,indices):
    def sommet(p,normal,c):
        cle=tuple(round(q*100) for q in p)+tuple(round(q*127) for q in normal)+(c,c,c+1)
        return sommets.setdefault(cle,len(sommets))

    def relier(ligne,avant,inverse=False):
        if avant:
            for i in range(len(ligne)-1):
                a,b,c,d=avant[i],avant[i+1],ligne[i+1],ligne[i]
                indices.extend((a,d,c,a,c,b) if inverse else (a,b,c,a,c,d))

    if piece=='FEUX':
        # Les quatre bagues chromées couvrent la liaison entre l'optique et
        # la carrosserie de la Boucan. Même repère et même déplacement au choc.
        for s in (-1,1):
            for x,y,z in ((-182.,39.79,20.63),(-182.45,48.69,21.42)):
                precedent=None
                for j in range(33):
                    angle=math.tau*j/32
                    co,si=math.cos(angle),math.sin(angle)
                    ligne=[]
                    for rayon,profondeur,ton in ((3.48,1.,7),(3.62,.33,34),(3.9,.18,122),(4.22,.65,52),(4.25,8.,9)):
                        ligne.append(sommet((x+profondeur,s*y+co*rayon,z+si*rayon),(-1,0,0),ton))
                    relier(ligne,precedent)
                    precedent=ligne
    elif piece.startswith('ROUE_'):
        # Disque en retrait, fixé au moyeu. Les rayons gardent leur silhouette.
        s = 1 if piece.endswith('D') else -1
        rayon,deport={3:(13.5,0),4:(17,4.5),11:(17.2,3.8),13:(14,-1),14:(17.2,4)}[n]
        avant=None
        for j in range(49):
            a=math.tau*j/48
            co,si=math.cos(a),math.sin(a)
            ligne=[]
            for r,offset,c in ((.01,1.3,12),(.42,1.3,14),(.48,.1,8),(.55,0,35),(.91,0,48),(.96,0,33),(1,-.4,8),(1,-1.7,5)):
                ligne.append(sommet((rayon*r*co,s*(deport+offset),rayon*r*si),(0,s,0),c))
            relier(ligne,avant,s<0)
            avant=ligne
    elif piece.endswith('PARECHOC_AV'):
        kit=piece.startswith('KIT_')
        # Ombre de fond et lamelles bombées, sous le bord supérieur de la bouche.
        # Plusieurs abscisses car les deux kits n'ont pas la profondeur de la série.
        if n==3:
            x,z0,z1,largeur,bombe=199.3,50.4,58.4,42.,4.7
        elif kit:
            x,z0,z1,largeur,bombe=212.,16.8,33.,35.,2.
        else:
            x,z0,z1,largeur,bombe=202.,22.5,38.5,36.,1.4
        for rang in range(4 if n==3 else 5):
            prec=None
            for j in range(-14,15):
                t=j/14
                coupe=abs(t)**10
                bas=z0+coupe*1.65
                haut=z1-coupe*.64
                px=x-bombe*t*t
                if rang==0:
                    profil=[(bas,0,2),(haut,0,2)]
                else:
                    z=bas+(haut-bas)*rang/(4 if n==3 else 5)
                    profil=[(z-.45,.05,6),(z,.64,28),(z+.38,.38,45),(z+.47,.01,8)]
                ligne=[sommet((px+avance,largeur*t,h),(math.cos(.22*t),math.sin(.22*t),0),c)
                       for h,avance,c in profil]
                relier(ligne,prec)
                prec=ligne



        # La plaque d'origine traverse le galbe de la Rebond. Fixer un porte-plaque
        # arrondi en saillie et raccorder son épaisseur au pare-chocs, y compris sans kit.
        X,Y,Z=(204.8,16.9,33.3) if n==3 else ((227.,16.8,30.9) if kit else (214.1,16.8,39.1))
        def cadre(y,z,demi_l,demi_h,r,profil):
            precedent=None
            for coin in range(4):
                for i in range(6):
                    angle=(coin+i/5)*math.pi/2
                    cy=(demi_l-r)*(1 if coin in (0,3) else -1)
                    cz=(demi_h-r)*(1 if coin<2 else -1)
                    ligne=[sommet((X+dx,y+cy+rayon*math.cos(angle),z+cz+rayon*math.sin(angle)),(1,0,0),c)
                           for dx,rayon,c in profil]
                    if precedent:
                        relier(ligne,precedent)
                    else:
                        initiale=ligne
                    precedent=ligne
            relier(initiale,precedent)
        cadre(0,Z,Y,8.85,1.9,[(-8 if n==3 else -3,1.9,4),(-.32,1.9,10),(0,1.65,46),
                                     (.1,1.35,20),(0,1,7)])
        # Surface centrale convexe et vis inox.
        derniere=None
        for j in range(-10,11):
            t=j/10
            ligne=[sommet((X+.08-.12*t*t,t*(Y-.7),Z+dz), (1,0,0),c)
                   for dz,c in ((-8.,9),(-7.3,18),(7.3,26),(8.,10))]
            relier(ligne,derniere)
            derniere=ligne
        for y in (-13.,13.):
            cadre(y,Z+5.8,.52,.52,.52,[(0,.52,7),(.26,.39,102),(.29,.01,43)])


def decouper(piece, p, idx, serie, normales, pivots):
    n,a,b,c = serie
    lateral = piece.startswith('PORTE')
    sens = -1 if piece=='PORTE_G' else 1
    arriere = piece=='COFFRE'
    u,v,w = zip(*p)
    x0,x1 = min(u),max(u)
    y0 = min(w) if lateral else 0
    echelle = max(map(abs,v))/50
    if n==19 and not lateral:
        x0,x1,echelle = 98,225,1.6
    largeur = (x1-x0)/100
    if arriere:
        largeur,x0 = -largeur,x1
    if lateral:
        h = -min(w)-11
        motifs = porte(n,a,b,c,h)
        pts = [((x-x0)/largeur,z-y0,y*sens) for x,y,z in p]
    else:
        motifs = capot(n,a,b,c,arriere)
        pts = [((x-x0)/largeur,y/echelle,z) for x,y,z in p]
    decoupes=[]
    for ordre,(ton,poly,*relief) in enumerate(motifs):
        xx,yy=zip(*poly)
        if sum(poly[i-1][0]*y-poly[i-1][1]*x for i,(x,y) in enumerate(poly))<0:
            poly.reverse()
        couleur = tuple(round(((v/255+0.055)/1.055)**2.4*255) for v in bytes.fromhex(ton))
        decoupes.append((min(xx),max(xx),min(yy),max(yy),poly,couleur,relief,ordre))
    sommets={}
    indices=[]
    if piece=='CAISSE':
        doublure(n,pivots,sommets,indices)
    for ia,ib,ic in zip(idx[::3],idx[1::3],idx[2::3]):
        x,y,z=p[ia]
        dx,dy,dz=(d-f for d,f in zip(p[ib],p[ia]))
        ex,ey,ez=(d-f for d,f in zip(p[ic],p[ia]))
        normal = (ez*dy-ey*dz,ex*dz-ez*dx,ey*dx-ex*dy)
        # Unreal emploie le sens horaire.
        normal = tuple(-s for s in normal)
        norme = math.hypot(*normal)
        if norme<.001 or (normal[1]*sens if lateral else normal[2]) < norme*.44:
            continue
        normale=tuple(round(q*127/norme) for q in normal)
        triangle = [pts[i]+tuple(normales[i]) for i in (ia,ib,ic)]
        xx,yy,*_ = zip(*triangle)
        xmin,xmax,ymin,ymax=min(xx),max(xx),min(yy),max(yy)
        for l,r,bas,haut,poly,color,relief,ordre in decoupes:
            if l>=xmax or r<=xmin or bas>=ymax or haut<=ymin:
                continue
            res=clip(poly,triangle)
            if not res:
                continue
            bloc=[]
            for x,y,z,*norm in res:
                taille = math.hypot(*norm)
                if taille>.01:
                    normale = tuple(round(q*127/taille) for q in norm)
                couleur=color
                z+=.26+.034*ordre
                if relief:
                    k = max(0,min(1,(x-l-2*(abs(y)-min(abs(bas),abs(haut)))/(haut-bas))/3))
                    z+=1.2*k
                    couleur=tuple(int(val+32*k**4) for val in color)
                xyz=(x0+x*largeur,sens*z,y+y0) if lateral else (x0+x*largeur,y*echelle,z)
                key=tuple(round(t*100) for t in xyz)+normale+couleur
                bloc.append(sommets.setdefault(key,len(sommets)))
            for j in range(2,len(bloc)):
                face=(bloc[0],bloc[j-1],bloc[j])
                if len(set(face))==3:
                    indices.extend(face)
    return encoder(piece,sommets,indices)


def encoder(piece,sommets,indices):
    if not indices:
        return b''
    return (struct.pack('<15sHI',piece.encode(),len(sommets),len(indices))+
            b''.join(struct.pack('<hhhbbbBBB',*s) for s in sommets)+struct.pack('<%dH'%len(indices),*indices))


def fabriquer():
    OUT.mkdir(exist_ok=True)
    for ligne in csv.DictReader((ROOT/'Data/VoituresJouables.csv').read_text(encoding="utf-8-sig").splitlines()):
        nom=ligne['nom']
        serie=MODELES[nom.split('_')[-1]]
        pieces=json.loads((IN/(nom+'.json')).read_text())
        blocs=[]
        for piece in ('CAPOT','PORTE_G','PORTE_D','COFFRE','CAISSE'):
            for mat,p,idx,norm in pieces.get(piece,[]):
                if mat=='M_PeintureVoiture':
                    if piece=='CAISSE' and serie[0]!=19:
                        idx=[]
                    bloc=decouper(piece,p,idx,serie,norm,pieces['pivots'])
                    if bloc:
                        blocs.append(bloc)
                    break
        pieces_annexes=[]
        if serie[0] in (3,4,11,13,14):
            pieces_annexes.extend(['ROUE_AVG','ROUE_AVD','ROUE_ARG','ROUE_ARD'])
        if serie[0] in (3,4):
            pieces_annexes.extend(['PARECHOC_AV','KIT_PARECHOC_AV'])
        if serie[0]==6:
            pieces_annexes.append('FEUX')
        for piece in pieces_annexes:
            assert piece in pieces['pivots']
            sommets,indices={},[]
            garnir(piece,serie[0],sommets,indices)
            blocs.append(encoder(piece,sommets,indices))
        assert 3<=len(blocs)<=12 and all(blocs),nom
        contenu = struct.pack('<4sB',b'VNL1',len(blocs))+b''.join(blocs)
        (OUT/('DA_'+nom+'.vnl')).write_bytes(contenu)
        print(nom,len(contenu),[len(b) for b in blocs])


if __name__ == '__main__':
    fabriquer()
