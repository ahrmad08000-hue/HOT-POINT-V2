"""TJ8. Partie locale sans fenêtre avec le mode de Tools/Jouer.bat. Journal dans Saved/Claude/TJ8."""
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Saved/Claude/TJ8'
EXEC = Path('C:/Users/Ahramd/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe')
SCRIPT = r"""import unreal as u
from math import *
suite=[
(22,'HotPoint.ArmesMains.Donner FUSIL_ASSAUT'),(1,'HotPoint.ArmesMains.Case 0'),
(2,''),(.1,'60 25'),(.4,''),(.1,'droite 1'),(.7,''),(.1,'gauche 1'),(.055,'gauche 0'),(.4,''),
(.1,'droite 0'),(.85,''),(.1,'tronc'),(.1,'pres'),(.6,'tronc'),(.2,'HotPoint.JoueurPack.Touche E tenir'),(3.0,'HotPoint.JoueurPack.Touche E lacher'),
(2.2,''),(.2,'-60 -34'),(.35,''),(2.7,''),(1.85,''),(.2,'quit')]
temps=0.
def tic(dt):
    global temps
    temps+=dt
    if not suite or temps<suite[0][0]:return
    m=u.find_object(None, '/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve')
    if not m:return
    temps=0.
    _,c=suite.pop(0)
    try:
        if c=='pres':
            perso=u.GameplayStatics.get_player_pawn(m,0)
            v=min(u.GameplayStatics.get_all_actors_of_class(m,u.HotPointVoiture),key=lambda a:(a.get_velocity().length()>5,a.get_distance_to(perso)))
            perso.set_actor_location(v.get_actor_location()+v.get_actor_right_vector()*160+u.Vector(0,0,45),False,True)
            u.GameplayStatics.get_player_controller(m,0).set_control_rotation(u.MathLibrary.find_look_at_rotation(perso.get_actor_location(),v.get_actor_location()))
            u.log('TJ8 auto '+v.get_name())
            return
        if c=='quit':u.unregister_slate_post_tick_callback(handle)
        u.SystemLibrary.execute_console_command(m,c if c=='quit' or c.startswith('HotPoint.') else ('HotPoint.TJ8.Souris '+c))
    except Exception as e:
        u.log_error('TJ8 '+str(e))
handle=u.register_slate_post_tick_callback(tic)
"""

def test():
    OUT.mkdir(parents=True,exist_ok=True)
    log=OUT/'partie.log'
    with tempfile.TemporaryDirectory(prefix='tj8_') as folder:
        sc=Path(folder)/'essai.py'
        sc.write_text(SCRIPT)
        subprocess.run([EXEC,ROOT/'HotPoint.uproject','/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS',
            '-game','-windowed','-RenderOffScreen','-ResX=1280','-ResY=720','-nosplash','-NoSound','-unattended',
            '-asyncstaticmeshcompilation=0','-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000',
            '-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C',
            f'-ExecCmds=HotPoint.Personnage.Ecran 0, py {sc}',f'-abslog={log}'],timeout=240,check=True)
    s=log.read_text(encoding='utf8',errors='replace')
    etats=re.findall(r'TJ8 etat (\w+) ([-.\d]+) ([-.\d]+) (\d+) ([-\d]+) ([.\d]+)',s)
    print(*etats,sep='\n')
    assert [a[0] for a in etats]==['pied']*5+['auto']*4
    a,b,c,d,e,v,w,x,y=[list(map(float,r[1:])) for r in etats]
    assert abs(b[0]-a[0])>1 and abs(b[1]-a[1])>.5
    assert c[2] and c[4]<a[4] and d[3]<c[3] and not e[2]
    assert abs(w[0]-v[0])>1 and abs(w[1]-v[1])>.5 and abs(x[0]-w[0])<1 and abs(y[0])<1
    print(re.findall('TJ8 tronc.*',s))
    if 'TJ8 tronc impacts=' in s: assert re.search(r'TJ8 tronc impacts=([4-9]|10) libre=1',s)
    print('TJ8 OK')

if __name__=='__main__':test()
