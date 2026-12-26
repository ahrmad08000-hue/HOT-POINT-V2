"""TV5. Plan hors ligne calculé sur le relevé de l'éditeur, en mètres. Aucune écriture dans Content."""
import csv
import json
import math
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
D = ROOT / "Saved/Claude/TV5"
sys.path.insert(0, str(ROOT / "Tools/ville_neuve"))
from voirie import Terrain, DATA, STRtree, np, sh, rect


def lire(nom):
    return json.loads((D / nom).read_text(encoding="utf-8"))


def table(nom):
    with (DATA / (nom + ".csv")).open(encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))


def points(nom):
    return sh.points([(float(r["x_m"]), float(r["y_m"])) for r in table(nom)])


def zone(t):
    return sh.Polygon([tuple(map(float, s.split(":"))) for s in t.split("|")])


def categorie(c):
    sm = c['sm']
    if sm.startswith("SM_NAT_Buisson"):
        return "Buisson"
    if sm.startswith(("SM_NAT_", "SM_VN_Arbre_")):
        return "Arbre"
    if sm == "Cube":
        if c['a'] == "VN_Arbres_et_mobilier":
            return {1.34:"Terre", 0.07:"Cadre"}.get(c["pos"][0][4], "Joint")
        return "Collision"
    if sm.startswith("SM_OBJ_"):
        return sm[7:]
    if sm.startswith(("SM_VN_Mob_Panneau", "SM_VN_Mob_Feu")):
        return "Signal"
    if sm.startswith(("SM_Trashbag", "SM_MetalTrash","SM_Cardboard","SM_PlasticCrate")):
        return "Depot"
    if sm.startswith(("SM_VN_Mob_Borne", "SM_VN_Mob_Scooter")):
        return sm[10:]
    return ""


cs = lire('ville.json')
g = Terrain(lire("obj.json"), lire("sol.json"))
ids, poses, genres, acteurs, rayons = [], [], [], [], []
for k,c in enumerate(cs):
    if not c['pos']:
        continue
    genre = categorie(c)
    if not genre or genre == 'Joint':
        continue
    x,y,_,u,v,_ = c["b"]
    for i,t in enumerate(c['pos']):
        ids.append((k,i))
        poses.append(t)
        genres.append(genre)
        acteurs.append(c['a'])
        rayons.append(max((u-x)*t[4], (v-y)*t[5])/2)
P = np.array(poses)
XY = sh.points(P[:, :2])
R = np.array(rayons)
A = np.array(acteurs)
G = np.array(genres)
arbres = np.where(G == 'Arbre')[0]
fosses = np.where(np.isin(G, ['Fosse_Arbre','Terre']))[0]
grilles = np.where(G == 'Cadre')[0]


def distance(tree, pts=XY):
    return sh.distance(pts, tree.geometries[tree.nearest(pts)])


def proches(indices, cibles):
    ids = cibles[STRtree(XY[cibles]).nearest(XY[indices])]
    return ids, sh.distance(XY[indices], XY[ids])


quartier = np.full(len(P), 'HORS',dtype='<U22')
for q in table("Quartiers")[::-1]:
    poly = sh.make_valid(zone(q['polygone']))
    quartier[sh.contains_xy(poly, P[:,0], P[:,1])] = 'PARC' if q["type"]=='PARC' else q["Name"]
fond = np.array([a.endswith('_loin') or a=="VN_Foret_Montagnes" for a in acteurs])
rue = distance(g.rue)
bati = distance(g.bati)
porte = distance(g.entree)
passage = distance(g.zebra)
lampes = distance(STRtree(XY[np.isin(G,['Lampadaire','Lampadaire_Double'])]))
signal = distance(STRtree(XY[G=='Signal']))
abri = distance(STRtree(XY[G=='Abribus']))
trottoir = distance(g.trot)
pied, ecart = proches(fosses, arbres)
bancs = np.where(G=='Banc')[0]
eau = np.where(A=='VN_Rives')[0]
marina = np.where(A=='VN_Marina')[0]
terrasses = distance(STRtree(XY[np.isin(G,['Terrasse','Terrasse_Rouge','Banc'])]))
mobilite = distance(STRtree(np.concatenate([points('PointsApparition'), points('Distributeurs_VilleNeuve')])))
parvis = distance(STRtree(XY[np.isin(G,['Fontaine','Kiosque','Rond_Fleuri','Rond_Petit'])]))
urbain = np.zeros(len(P),bool)
urbain[pied[ecart<.1]] = True
urbain |= (trottoir<.05) | ((rue<5) & (quartier!='PARC'))
# Les esplanades des squares ont les mêmes pavés que les voies de la vieille ville.
reserve = np.isin(A, ['VN_Places_Vides','VN_RueModele'])
bosquet = (quartier=='PARC') | (A=='VN_Marina') | (A=='VN_Rives')
plan = {}
def retirer(i, motif):
    plan.setdefault(i,dict(motif=motif, action='retirer'))


def tourner(i):
    if i not in plan:
        plan[i]=dict(motif="vue du banc",action="retourner")


# Les ronds de la marina sont composés autour d'un arbre et de quatre bancs.
centre = np.zeros(len(P),bool)
mb = bancs[A[bancs]=='VN_Marina']
ma = arbres[A[arbres]=='VN_Marina']
k,ec = proches(mb,ma)
centre[k[ec<4.3]]=True
# Trier par intérêt de la position. La distance au mur tient compte de la couronne,
# la proximité d'une assise est favorable tant qu'elle reste dégagée.
importance = (np.minimum(porte,5) + np.minimum(bati,6)*.5
              + np.minimum(lampes,6)*.6 + np.minimum(signal,6)*.5
              + np.clip(6-abs(terrasses-4),0,6)
              + np.minimum(passage,7)*.4 + (quartier=='PLAGE')*6
              + (centre|reserve|fond)*100)
espacement = np.full(len(P), 4.65)
# Lisières plus ouvertes que le fond. Laisser des clairières irrégulières entre bosquets.
vague = (np.sin(P[:,0]/24)+np.sin(P[:,1]/31+P[:,0]/60))*.5
espacement += 1.15*vague
espacement[rue<48] = 7 + 1.8*vague[rue<48]
espacement[bosquet] = 7.3
espacement[A=='VN_Rives'] = 16
espacement[A=='VN_Marina'] = 8.6
espacement[urbain] = 12.25
espacement[urbain & np.isin(quartier,['PORT','PORT_NORD','FAUBOURG_PORT'])] = 17
espacement[urbain & (quartier=='VIEILLE_VILLE')] = 11
palmiers=np.array(['Palmier' in nom for nom in acteurs])
espacement[(quartier=='PLAGE')|palmiers] = 8
espacement[reserve] = 2
espacement[fond] = 0

def eclaircir():
    cellules = defaultdict(list)
    for i in sorted(arbres, key=lambda x:(-importance[x],P[x,0],P[x,1])):
        x,y,z = P[i,:3]
        cx,cy = int(x//20),int(y//20)
        if not (fond[i] or centre[i] or reserve[i]):
            motif = None
            if passage[i]<4.8 or signal[i]<5.5 or abri[i]<3.8:
                motif='visibilite carrefour'
            elif porte[i]<1.25 or mobilite[i]<1.9 or parvis[i]<3.4:
                motif='acces'
            elif lampes[i]<max(3.1,.92*R[i]):
                motif='lumiere'
            elif bati[i] < max(1.7,.76*R[i]):
                motif='facade'
            elif rue[i]<.65 and quartier[i]!='PARC':
                motif='chaussee'
            else:
                for a in range(cx-1,cx+2):
                    for b in range(cy-1,cy+2):
                        for j in cellules.get((a,b),()):
                            if abs(z-P[j,2])>6:
                                continue
                            mini = (espacement[i]+espacement[j])*.5
                            if not urbain[i] and not urbain[j]:
                                mini=max(mini, .55*(R[i]+R[j]))
                            if (x-P[j,0])**2+(y-P[j,1])**2 < mini**2:
                                motif='alignement' if urbain[i] else 'bosquet' if bosquet[i] else 'lisiere'
                                break
            if motif:
                retirer(i,motif)
                continue
        cellules[cx,cy].append(i)


def associer():
    # Deux générations de pieds superposées. Garder la grille complète et enlever
    # ensemble le terreau et les quatre côtés du cadre quand ils font doublon.
    inclus=set()
    for i in sorted(range(len(fosses)),key=lambda i:genres[fosses[i]]=='Terre'):
        f,a = fosses[i],pied[i]
        if ecart[i]>.1 or a in plan:
            retirer(f, 'sans arbre')
        elif a in inclus:
            retirer(f, 'grille en double')
        else:
            inclus.add(a)
    terre = np.where(G=='Terre')[0]
    t,d = proches(grilles,terre)
    assert np.max(abs(d-.69))<.002 and set(Counter(t).values())=={4}
    for i,j in zip(grilles,t):
        if j in plan:
            retirer(i,'cadre associe')
    # Les boîtes cachées sont des instances indépendantes, une par tronc/banc.
    for groupe in (eau,marina):
        obs = groupe[(G[groupe]=='Collision') & (abs(P[groupe,6]-3)<.001)]
        sources = groupe[G[groupe]=='Arbre']
        k,d = proches(obs,sources)
        assert np.max(d)<.02 and len(set(k))==len(sources)
        for i,j in zip(obs,k):
            if j in plan:
                retirer(i,'collision associee')


def mobilier():
    # Le dossier est du côté -Y. Les bancs du quai doivent voir l'eau et les
    # bancs des salons de verdure doivent regarder vers le centre du cercle.
    cibles,ec = proches(bancs,np.where(G=='Garde_Corps')[0])
    for j,i in enumerate(bancs):
        v = P[cibles[j],:2]-P[i,:2]
        if acteurs[i]=='VN_Marina':
            v = P[k[list(mb).index(i)],:2]-P[i,:2]
        elif ec[j]>3.2:
            continue
        yaw=math.radians(P[i,3])
        if np.dot(v,[-math.sin(yaw),math.cos(yaw)]) < -.84*np.linalg.norm(v):
            tourner(i)
    for i in np.where(np.isin(G,['Potelet','Borne','Corbeille','Depot','Scooter','Jardiniere','Buisson']))[0]:
        if reserve[i] or acteurs[i]=='VN_Places_Decor':
            continue
        typ=genres[i]
        if typ=='Buisson':
            if porte[i]<1.05 or passage[i]<3 or signal[i]<2.6 or mobilite[i]<1.5:
                retirer(i,'passage pieton')
            elif acteurs[i]=='VN_Rives' and terrasses[i]<3.8:
                retirer(i,'vue sur le fleuve')
        elif porte[i]<.85 or passage[i]<2.4 or mobilite[i]<1.15:
            retirer(i,'passage pieton')
        elif typ=='Depot' and (bati[i]<.45 or rue[i]<.5 or terrasses[i]<3.5):
            retirer(i,'depot encombrant')
        elif typ=='Scooter' and (bati[i]<.55 or rue[i]<.4):
            retirer(i,'stationnement')
    # Ouvrir des fenêtres sur les quais et éviter deux poubelles côte à côte.
    for nom,seuil in [('Corbeille',12),('Bac_Tri',9),('Buisson',2.45),('Jardiniere',1.45)]:
        candidats = np.where((G==nom)&~reserve & (A!='VN_Places_Decor'))[0]
        arbre=STRtree(XY[candidats])
        for i in sorted(candidats,key=lambda i:terrasses[i]):
            if i in plan:
                continue
            for j in candidats[arbre.query(XY[i], 'dwithin',distance=seuil)]:
                if i!=j and abs(P[i,2]-P[j,2])<1.6:
                    retirer(j,'mobilier repete')


def produire():
    eclaircir()
    mobilier()
    associer()
    sortie=[]
    for i,action in sorted(plan.items()):
        h,j=ids[i]
        c=cs[h]
        assert c['inst'] and c['n']>0
        sortie.append(dict(**action,acteur=c['a'],paquet=c['p'],comp=c['c'],mesh=c['sm'],n=c['n'],index=j,pose=poses[i]))
    (D/'plan.json').write_text(json.dumps(sortie,ensure_ascii=False),encoding='utf-8')
    print(Counter(r['motif'] for r in sortie))
    print(Counter(genres[i] for i in plan))
    for nom,s in [('rue',urbain),('parcs',~urbain & bosquet),('bois',~urbain & ~bosquet & ~fond),('fond',fond)]:
        avant=arbres[s[arbres]]
        print(nom,len(avant),sum(i in plan for i in avant))
    print(len(set(r['paquet'] for r in sortie)),'acteurs')


if __name__ == '__main__':
    produire()
