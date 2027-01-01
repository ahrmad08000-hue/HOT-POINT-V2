"""Assembler les deux vues T119 par geste, à vitesse de jeu puis à demi-vitesse."""
import subprocess, os, re
from pathlib import Path
import sys
d=Path('Saved/Claude/TJ1')/sys.argv[1]
os.chdir(d)
names=['Plaquage','Matraque','Taser','Premier tir IA','Grenade','Mêlée','Spray au poivre']
shots=re.findall(r'T119 VUE (FPS|EXT) (\w+) ([.\d]+)',Path('journal_seul.log').read_text(encoding="utf-8",errors="replace"))
assert len(shots)==len(list(Path('.').glob('ecran_*.png')))==644
for i in range(322):
    assert shots[i][1:]==shots[i+322][1:]
    assert abs(float(shots[i][2])-(i%46)/30)<.01
# Un même cadrage pour comparer la garde, le contact et la récupération.
def label(t,x,y,size,color,enable=None):
    f=f"drawtext=fontfile='C\\:/Windows/Fonts/arialbd.ttf':text='{t}':x={x}:y={y}:fontsize={size}:fontcolor={color}"
    return f if not enable else f+":enable='"+enable+"'"
cmd=['ffmpeg','-hide_banner','-loglevel','error','-y']
files=[]
for i,name in enumerate(names):
    fx=['pad=1584:824:24:90:color=0x10161a',
        label('POINT CHAUD    /    GESTES SANS ACCESSOIRES',24,18,16,'0xfac23f'),
        label(f'0{i+1}     {name}',24,43,31,'white'),
        label('CORPS',478,51,17,'0xb1bdc5'),label('PREMIÈRE PERSONNE',583,51,17,'0xb1bdc5'),
        label('PRÉPARATION',24,783,16,'0xe6edf2'),label('CONTACT',625,783,16,'0xfac23f'),
        label('RÉCUPÉRATION',755,783,16,'0xe6edf2'),
        'drawbox=x=24:y=758:w=1536:h=5:color=0x46525b:t=fill',
        'drawbox=x=638:y=758:w=102:h=5:color=0xfac23f:t=fill',
        "drawtext=fontfile='C\\:/Windows/Fonts/arialbd.ttf':text='I':x='21+1536*n/45':y=750:fontsize=24:fontcolor=white",
        'setsar=1']
    base='[0:v]trim=end_frame=46,crop=528:648:398:72[a];[1:v]trim=end_frame=46,scale=1008:568,pad=1008:648:0:40:color=0x10161a[b];[a][b]hstack,'+','.join(fx)
    filters=base+'[c];[c]split[v][w];[v]'+label('VITESSE DE JEU',1346,49,20,'white')+'[normal];[w]setpts=2*PTS,'+label('RALENTI   × 0,5',1350,49,20,'0xfac23f')+'[lent];[normal][lent]concat=n=2:v=1:a=0,fps=30,format=yuv420p[out]'
    args=[]
    for start in [1+i*46,323+i*46]:
        args+=['-framerate','30','-start_number',str(start),'-i','ecran_%d.png']
    clip=f"geste_{i+1}.mp4"
    subprocess.run(cmd+args+['-filter_complex_threads','3','-filter_complex',filters,'-map','[out]','-c:v','libx264','-threads','4','-preset','veryfast','-crf','16',clip],check=True)
    files.append("file '"+clip+"'")
    print(name,flush=True)
Path("plan.txt").write_text("\n".join(files))
subprocess.run(cmd+['-f','concat','-safe','0','-i','plan.txt','-c','copy','-movflags','+faststart','Point-Chaud-T119.mp4'],check=True)
Path('atelier.html').write_bytes((Path(__file__).resolve().parent/'atelier.html').read_bytes())
