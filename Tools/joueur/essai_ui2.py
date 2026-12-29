"""UI2. Visite locale du QG sans StableNullID et sans transaction commerciale."""
from pathlib import Path
import tempfile, subprocess, sys, json, time, statistics, re
sys.path.insert(0,str(Path(__file__).parent))
import controle_souris_ville as base

def visite():
    plan=[(1,'HotPoint.Lanceur.Ouvrir 0'),(2,'#titre'),(.35,'HotPoint.Lanceur.Touche'),(1.6,'#accueil'),(.4,'HotPoint.Lanceur.Touche entree'),
          (4,'HotPoint.Carriere.Exemple'),(.6,'HotPoint.Planque.Exemple')]
    pages=[('0','jouer'),('1 0','equipement'),('2','reserve'),('3 0 ARME_FUSIL_ASSAUT_V','marche'),
           ('3 2','soins'),('4 0 VOITURE_RoebuckStriker','garage'),('8','planque'),('7','competences'),
           ('5','carriere'),('6','personnage')]
    for args,nom in pages:
        plan.extend([(.4,'HotPoint.Lobby.Onglet '+args),(6 if nom=='jouer' else 1.4,'@'+nom),(1.6,'#'+nom)])
    for i,nom in enumerate(['mobile','journal','signature','titres','articles'],1):
        plan.extend([(.35,'HotPoint.Lobby.Onglet 5 '+str(i)),(.7,'#'+nom)])
    plan.extend([(.4,'HotPoint.Lobby.Onglet menu'),(.8,'#menu'),(.3,'HotPoint.MenusPack.Touche Escape'),
                 (.4,'HotPoint.Lobby.Demander camp 2'),(1.4,'HotPoint.Lobby.Onglet 0'),(2,'#police'),
                 (.4,'HotPoint.Lobby.Onglet 8'),(1,'#commissariat'),(.4,'HotPoint.Lobby.Onglet 3 0'),(1.7,'#armurerie'),
                 (.4,'HotPoint.Lobby.Onglet 4 0 VOITURE_car_048'),(2.4,'#parc'),
                 (.4,'HotPoint.Lobby.Demander camp 1'),(1,'HotPoint.Lobby.Onglet 0'),(.6,'HotPoint.Lobby.Demander pret 1'),
                 (1.3,'#depart'),(5,'#entree'),(12,'#ville'),(1,'quit')])
    return plan

TIC=r"""
import unreal as u
import time, json
attente=0.
page=''
dernier=time.perf_counter()
def tic(dt):
    global attente,page,dernier
    m=u.find_object(None, '/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve')
    if not m or not u.GameplayStatics.get_player_controller(m,0):return
    t=time.perf_counter()
    if page:mesures[page].append(round(1000*(t-dernier),3))
    dernier=t
    attente+=dt
    if attente<suite[0][0]:return
    attente=0.
    _,c=suite.pop(0)
    if c.startswith('@'):
        page=c[1:]
        mesures[page]=[]
        return
    if c.startswith('#'):
        page=''
        c='Shot showui filename="'+dossier+'/'+c[1:]+'.png"'
    if c=='quit':
        u.unregister_slate_post_tick_callback(handle)
        with open(dossier+'/mesures.json','w') as f:json.dump(mesures,f)
    u.SystemLibrary.execute_console_command(m,c)
handle=u.register_slate_post_tick_callback(tic)
"""
def lancer(tag,taille='1600x900'):
    assert re.fullmatch(r'[A-Za-z0-9_]+',tag)
    x,y=map(int,taille.split('x'))
    out=base.ROOT/'Saved/Claude/UI2'/tag
    out.mkdir(exist_ok=True,parents=True)
    plan=visite()
    log=out/'partie.log'
    debut=time.time_ns()
    with tempfile.TemporaryDirectory(prefix='ui2_') as folder:
        sc=Path(folder)/'essai.py'
        sc.write_text('mesures={}\nsuite='+repr(plan)+'\ndossier='+repr(out.as_posix())+'\n'+TIC,encoding='utf8')
        subprocess.run([base.EXEC,base.ROOT/'HotPoint.uproject','/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS',
            '-game','-Titre','-ProfilPersonnage=essai_ui2','-windowed','-RenderOffScreen',f'-ResX={x}',f'-ResY={y}','-nosplash','-NoSound','-unattended',
            '-asyncstaticmeshcompilation=0','-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000',
            '-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C',
            f'-ExecCmds=HotPoint.Personnage.Ecran 0,HotPoint.Lobby.ArmesOuvertes 1,DisableAllScreenMessages,t.MaxFPS 0, r.VSync 0,py {sc}',f'-abslog={log}'],timeout=360,check=True)
    assert 'LANCEUR : JOUER' in log.read_text(encoding='utf8',errors='replace'), 'QG masqué par le lanceur'
    for _,c in plan:
        if c.startswith('#'):assert any(f.stat().st_mtime_ns>=debut for f in out.glob(c[1:]+'[0-9]*.png')),c
    for nom,temps in json.loads((out/'mesures.json').read_text()).items():
        print(nom,len(temps),round(statistics.median(temps),2),round(statistics.quantiles(temps,n=20)[18],2))
if __name__=='__main__':lancer(*sys.argv[1:])
