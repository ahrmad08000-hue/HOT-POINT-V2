"""Parcours TC4 hors écran dans L_VilleNeuve, profil de test sans StableNullID."""
from pathlib import Path
import sys, subprocess, tempfile, re, time
sys.path.insert(0,str(Path(__file__).parent))
import controle_souris_ville as base
out=base.ROOT/'Saved/Claude/TC4'/sys.argv[1]
out.mkdir(parents=True,exist_ok=True)
menu='HotPoint.MenusPack.'
def page(genre):
    nom='WB_Paused'+genre+'Settings'
    return menu+'Page /Game/UltimateMenu/UserInterface/Examples/InGame/'+nom+'.'+nom+'_C'
suite=[(21,menu+'Ouvrir'),(1.6,'pause'),(.2,menu+'Souris'),(.4,menu+'Page /Game/UltimateMenu/UserInterface/Examples/InGame/WB_PausedSettingsPanel.WB_PausedSettingsPanel_C'),(1.5,'reglages'),(.4,page('Gameplay')),(1.6,'jeu'),(.2,menu+'Geometrie'),(.4,'bas'),(.7,'finjeu'),
       (.6,page('Audio')),(1.6,'son'),(.2,menu+'Geometrie'),(.2,menu+'ClicSur HP_Musique 0.75 0.5'),(.6,menu+'Reglage Musique'),
       (.2,menu+'ClicSur HP_ActionsMusique 0.75 0.5'),(.6,menu+'Reglage Musique'),
       (.2,menu+'ClicSur HP_Musique 0.75 0.5'),(.6,menu+'Reglage Musique'),
       (.2,menu+'ClicSur HP_ActionsMusique 0.75 0.5'),(.6,menu+'Reglage Musique'),(.5,menu+'Touche F8'),(1.6,'image'),(.2,menu+'Geometrie'),(.5,'bas'),(.75,'finimage'),(.1,menu+'Geometrie'),(.2,menu+'ClicSur HP_Etalonnage 0.75 0.5'),(.6,menu+'Reglage Etalonnage'),(.3,'apercu'),(.2,menu+'ClicSur HP_ActionsRendu 0.75 0.5'),(.6,menu+'Reglage Etalonnage'),(.4,menu+'Page /Game/UltimateMenu/UserInterface/Examples/Settings/WB_PausedKeybindingsPanel.WB_PausedKeybindingsPanel_C'),(1.5,'touches'),(.7,'quit')]
script=base.SCRIPT[:base.SCRIPT.index('suite=')]+'suite='+repr(suite)+'\n'+base.SCRIPT[base.SCRIPT.index('temps='):]
script=script.replace("if c=='pres':", """if c=='bas':
            for box in u.ObjectIterator(u.ScrollBox):
                if box.get_world()==m:box.scroll_to_end()
            return
        if c!='quit' and not c.startswith('HotPoint.'):
            u.SystemLibrary.execute_console_command(m,'Shot showui filename="OUTDIR/'+c+'.png"')
            return
        if c=='pres':""".replace('OUTDIR',out.as_posix()))
with tempfile.TemporaryDirectory(prefix='tc4_') as folder:
    sc=Path(folder)/'essai.py'
    sc.write_text(script, encoding="utf-8")
    log=out/'partie.log'
    debut=time.time_ns()
    subprocess.run([base.EXEC, base.ROOT/'HotPoint.uproject','/Game/VilleNeuve/L_VilleNeuve?game=/Script/HotPoint.HotPointModeFPS',
        '-game','-ini:GameUserSettings:[HotPoint.Reglages]:VuePremierePersonne=False','-windowed','-RenderOffScreen','-ResX=1280','-ResY=720','-nosplash','-NoSound','-unattended',
        '-asyncstaticmeshcompilation=0','-dpcvars=r.Shadow.Virtual.Enable=0,Editor.AsyncStaticMeshCompilation=0,r.Streaming.PoolSize=3000',
        '-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameInstanceClass=/Game/UltimateMenu/Blueprints/Framework/UMS_GameInstance.UMS_GameInstance_C',
        f'-ExecCmds=HotPoint.Personnage.Ecran 0, HotPoint.MenusPack.Journal 1, py {sc}',f'-abslog={log}',*sys.argv[2:]],timeout=235,check=True)
    texte=log.read_text(encoding="utf-8",errors="replace")
    assert 'LogPython: Error: TJ8' not in texte
    for commande,valeurs in [('Musique',[3,4,3,4]),('Etalonnage',[1,0])]:
        releve=re.findall(r'TJ1 MENUS : réglage '+commande+r' = ([\d.]+)',texte)
        assert list(map(float,releve))==valeurs,(commande,releve)
    for _,action in suite:
        if action in ('bas','quit') or action.startswith('HotPoint.'):continue
        assert any(p.stat().st_mtime_ns >= debut for p in out.glob(action+'[0-9]*.png')),action
    assert not re.search(r'Accessed None[^\n]*\n[^\n]*HP_Actions',texte)
    print("Neuf captures, deux annulations audio et une annulation de la palette vérifiées.")
