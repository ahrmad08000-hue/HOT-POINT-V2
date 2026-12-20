# commit_sur.py "message" <mes fichiers entiers...> -- "mixte=motif|motif" ...   (remplace commit_tri.py : place chaque bloc par sa ligne d'origine)
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tri_sur import *
def main():
    a=sys.argv[1:]; msg=a[0]; k=a.index('--') if '--' in a else len(a); ent=a[1:k]; mix=a[k+1:]
    env=dict(os.environ,GIT_INDEX_FILE=os.path.abspath('.git/index_sur'))
    sh('read-tree','HEAD',env=env)
    if ent: sh('add','--',*ent,env=env)
    for m in mix:
        f,mots=m.split('=',1); mots=[x.encode('utf-8') for x in mots.split('|')]
        h=blocs(f); g=[x for x in h if any(q in x for q in mots)]; assert g,f
        print(f,len(g),'/',len(h)); [print('   ',x.split(b'\n')[0].decode('utf-8','replace')) for x in g]
        blob=sh('hash-object','-w','--path',f,'--stdin',i=appliquer(f,g)).decode().strip()
        sh('update-index','--cacheinfo','100644,%s,%s'%(blob,f),env=env)
    t=sh('write-tree',env=env).decode().strip()
    c=sh('commit-tree',t,'-p','HEAD','-F','-',i=(msg+'\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n').encode('utf-8')).decode().strip()
    sh('update-ref','HEAD',c); os.remove('.git/index_sur'); sh('reset','-q','--',*ent,*[m.split('=')[0] for m in mix])
    print(sh('show','--stat','--format=%h %s','HEAD').decode('utf-8'))
    # controle : plus aucune ligne deplacee entre l'envoye et le disque
    for m in mix:
        f=m.split('=')[0]; mo=set();pl=set()
        for x in blocs(f):
            for l in x.splitlines()[1:]:
                if len(l.strip())>12: (mo if l[:1]==b'-' else pl).add(l[1:].strip())
        for l in mo&pl: print('DEPLACEE ?',f,l.decode('utf-8','replace')[:100])
main()
