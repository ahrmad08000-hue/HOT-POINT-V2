# version sure : applique des blocs choisis sur le texte de HEAD, par numero de ligne d'origine, sans git apply
import subprocess,re
def sh(*c,i=None,env=None):
    r=subprocess.run(['git',*c],input=i,capture_output=True,env=env)
    if r.returncode: raise SystemExit(r.stderr.decode('utf-8','replace'))
    return r.stdout
def blocs(f):
    d=sh('diff','HEAD','-U0','--',f)
    return re.split(rb'(?m)^(?=@@ )',d)[1:]
def appliquer(f,h):
    L=sh('show','HEAD:'+f).splitlines(keepends=True)
    for x in reversed(h):
        lignes=x.splitlines(keepends=True); m=re.match(rb'@@ -(\d+)(?:,(\d+))?',lignes[0])
        a=int(m[1]); n=int(m[2]) if m[2] is not None else 1
        moins=[l[1:] for l in lignes[1:] if l[:1]==b'-']; plus=[l[1:] for l in lignes[1:] if l[:1]==b'+']
        k=a if n==0 else a-1
        norm=lambda s:[l.rstrip(b'\r\n') for l in s]
        assert norm(L[k:k+n])==norm(moins),(f,a)
        L[k:k+n]=plus
    return b''.join(L)
