"""Parcours TC4 hors écran dans L_VilleNeuve, profil de test sans StableNullID."""
from pathlib import Path
import sys, subprocess, tempfile
sys.path.insert(0,str(Path(__file__).parent))
import controle_souris_ville as base
out=base.ROOT/'Saved/Claude/TC4'/sys.argv[1]
out.mkdir(parents=True,exist_ok=True)
suite=[(23,'depart'),(1.6,'W tenir'),(1,'marche'),(.05,'LeftShift tenir'),(1.1,'course'),
 (.05,'LeftControl tenir'),(.12,'LeftControl lacher'),(.15,'glisse'),(.11,'SpaceBar tenir'),(.17,'SpaceBar lacher'),
 (.1,'saut'),(.65,'W lacher'),(.1,'LeftShift lacher'),(.8,'pres'),(.6,'E tenir'),(.85,'vol'),(.65,'E lacher'),
 (.8,'annulation'),(.5,'E tenir'),(3.9,'crochet'),(.38,'entree'),(.12,'E lacher'),(.04,'W tenir'),
 (.12,'siege'),(.55,'porte'),(.85,'auto'),(1.2,'accel'),(.2,'D tenir'),(.1,'SpaceBar tenir'),(.34,'SpaceBar lacher'),
 (.15,'derive'),(.15,'D lacher'),(.45,'relance'),(.2,'W lacher'),(.12,'S tenir'),(.55,'frein'),(.2,'S lacher'),
 (.1,'HotPoint.TC4.Export'),(.25,'E tenir'),(.22,'E lacher'),(1.5,'sortie'),(.6,'HotPoint.MenusPack.Ouvrir'),(1.0,'HotPoint.MenusPack.Touche F8'),(.7,'options'),(.6,'quit')]
script=base.SCRIPT[:base.SCRIPT.index('suite=')]+'suite='+repr(suite)+'\n'+base.SCRIPT[base.SCRIPT.index('temps='):]
script=script.replace("if c=='pres':", """p=u.GameplayStatics.get_player_pawn(m,0)
        pc=u.GameplayStatics.get_player_controller(m,0)
        if c=='depart':
            p.set_actor_location(u.Vector(-45252.2,-31371,115),False,True)
            pc.set_control_rotation(u.Rotator(yaw=-27.65))
            return
        if p:
            v=p.get_velocity()
            u.log('TC4 '+c+' '+p.get_name()+' '+str(round(hypot(v.x,v.y)))+' vz='+str(round(v.z))+' z='+str(round(p.get_actor_location().z))+' fov='+str(round(pc.player_camera_manager.get_fov_angle(),1)))
        if ' ' in c and not c.startswith('HotPoint.'):c='HotPoint.JoueurPack.Touche '+c
        elif c not in ('pres','quit') and not c.startswith('HotPoint.'):c='Shot showui filename="OUTDIR/'+c+'.png"'
        if c=='pres':""".replace('OUTDIR',out.as_posix())).replace("c.startswith('HotPoint.')","c.startswith(('HotPoint.','Shot '))")
with tempfile.TemporaryDirectory(prefix='tc4_') as folder:
    sc=Path(folder)/'essai.py'
    sc.write_text(script)
    log=out/'partie.log'
    subprocess.run([base.EXEC, base.ROOT/'HotPoint.uproject','/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS',
        '-game','-ini:GameUserSettings:[HotPoint.Reglages]:VuePremierePersonne=False','-windowed','-RenderOffScreen','-ResX=1280','-ResY=720','-nosplash','-NoSound','-unattended',
        '-asyncstaticmeshcompilation=0','-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000',
        '-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C',
        f'-ExecCmds=HotPoint.Personnage.Ecran 0, HotPoint.TC4.Trace 1, py {sc}',f'-abslog={log}',*sys.argv[2:]],timeout=235,check=True)
    for line in log.read_text(encoding="utf-8",errors="replace").splitlines():
        if "LogPython: TC4 " in line:print(line.split('LogPython: ')[1])
