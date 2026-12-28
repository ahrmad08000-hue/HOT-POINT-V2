"""Photos locales des 75 carrosseries. Aucune modification du niveau ni des sauvegardes."""
import csv, subprocess, sys, time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'joueur'))
import controle_souris_ville as base

def lire(nom):
    return list(csv.DictReader((base.ROOT/'Data'/f'{nom}.csv').read_text('utf-8-sig').splitlines()))

def catalogue():
    peintures=lire('Peintures')
    # Choix de présentation par modèle pour comparer les vernis dans la même lumière.
    selection=dict(Tremolo=0, Alibi=3, Toccata=2, Riff=1, Boucan=0, Boucle=4, Frisson=3, Vrille=8,
        Fournaise=1, Rebond=2, Fanal=1, Ambassade=3, Alcove=0, Sprint=2, Mirador=3, Horizon=2,
        Spirale=7, Polka=7, Doyen=2, Tonnerre=1, Orage=2, Grelot=5, Etincelle=1, Pepin=0, Meteore=0,
        Rafale=1, Brise=4, Zephyr=3, Alize=2, Tourbillon=3, Toupie=4, Belier=2, Taureau=2,
        Glissade=3, Virage=6, Eclair=0, Foudre=3, Notable=0, Derive=6, Ranch=3, Etalon=2, Comete=1,
        Bourrasque=2, Orniere=0, Gravier=1, Ravine=2)
    for ligne in lire('Carrosseries')+lire('CarrosseriesRares'):
        if ligne['Name'] in ('POLICE','BANDIT'):continue
        nom=ligne['nom']
        gamme=[p for p in peintures if p['voiture']==nom]
        choix=gamme[selection.get(nom.split('_')[-1],0)]
        yield (ligne['Name'],ligne['camp'],0 if ligne['camp']=='police' else int(choix['n']),nom)
    for ligne in lire('CarrosseriesLegeres'):
        if ligne['type_garee']:yield (ligne['voiture_paquet'],'rue',0,ligne['nom'])

def lancer():
    autos=list(catalogue())
    assert len({v[-1] for v in autos})==75
    if len(sys.argv)>1:autos=[v for v in autos if v[-1] in sys.argv[1:]]
    if not autos:raise ValueError("Aucune voiture reconnue")
    out=base.ROOT/'Saved/Claude/TC4/garage'
    out.mkdir(exist_ok=True,parents=True)
    suite=[(17,'HotPoint.Heure 16'),(.3,'HotPoint.Meteo SOLEIL 0'),(.5,'showhud')]
    for i,(ident,camp,teinte,nom) in enumerate(autos):
        suite.extend([(2 if not i else .22,f'HotPoint.TC4.Garage {ident} {camp} {teinte} {nom}'),
                      (3.4 if not i else 1.06,f'Shot filename="{out.as_posix()}/{nom}.png"')])
    suite.append((1.5,'quit'))
    script=base.SCRIPT[:base.SCRIPT.index('suite=')]+'suite='+repr(suite)+'\n'+base.SCRIPT[base.SCRIPT.index('temps='):]
    script=script.replace("if c=='pres':","if c=='showhud':\n            u.GameplayStatics.get_player_pawn(m,0).set_actor_hidden_in_game(True)\n        if c=='pres':")
    script=script.replace("c if c=='quit' or c.startswith('HotPoint.') else ('HotPoint.TJ8.Souris '+c)","c")
    sc=out/'photos.py'
    sc.write_text(script,encoding='utf8')
    log=out/'partie.log'
    debut=time.time_ns()
    subprocess.run([base.EXEC,base.ROOT/'HotPoint.uproject','/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointJeuGameMode',
        '-game','-windowed','-RenderOffScreen','-ResX=1280','-ResY=720','-nosplash','-NoSound','-unattended',
        '-asyncstaticmeshcompilation=0','-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000',
        f'-ExecCmds=HotPoint.Personnage.Ecran 0, t.MaxFPS 45, py {sc}',f'-abslog={log}'],timeout=600,check=True)
    texte=log.read_text(encoding='utf8',errors='replace')
    for _,_,teinte,nom in autos:
        assert f'TC4GARAGE {nom} {nom} OK teinte {teinte}' in texte and any(f.stat().st_mtime_ns >= debut for f in out.glob(nom+'*.png')),nom
    print(len(autos),'modèles contrôlés')
if __name__=='__main__':lancer()
