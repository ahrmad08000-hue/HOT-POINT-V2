"""Corbeille sans pièce mobile. Source par pièce, puis copie statique à palette unique."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys

ICI = Path(__file__).resolve().parent
SAVED = ICI.parents[1] / "Saved/Claude"
sys.path.insert(0, str(SAVED / "TM6/deps"))
import numpy as np

BOB = ICI / "bob.exe"
PIPE = ICI / "modeles/corbeille_da12.pipe"
VARIANTES = {"rue": (.24, .82, 24, 42), "quai": (.28, .94, 26, 13), "passage": (.21, .71, 20, 7)}


def verifier_glb(fichier, rayon, haut, palette=False):
    """Bob 2.0, GLB statique Y haut, attributs compacts sans transformation de nœud."""
    b = fichier.read_bytes()
    assert struct.unpack_from("<4sII", b) == (b"glTF", 2, len(b))
    taille, nature = struct.unpack_from("<I4s", b, 12)
    assert nature == b"JSON" and b[24+taille:28+taille] == b"BIN\0"
    g = json.loads(b[20:20+taille])
    for n in g["nodes"]:
        assert not set(n) & {"camera","rotation","matrix","scale"} and n.get("translation",[0]*3)==[0]*3
    root, = g["scenes"][0]["nodes"]
    if palette:
        assert len(g["nodes"]) == len(g["materials"]) == 1 and len(g["images"])==2
        mat=g["materials"][0]["pbrMetallicRoughness"]
        assert "baseColorTexture" in mat and "metallicRoughnessTexture" in mat
    else:
        assert g["nodes"][root]["children"] == [i for i,n in enumerate(g["nodes"]) if "mesh" in n]
    def lire(i):
        a = g["accessors"][i]
        v = g["bufferViews"][a["bufferView"]]
        assert "byteStride" not in v and "sparse" not in a
        d = {5126:"<f4",5125:"<u4",5123:"<u2"}[a["componentType"]]
        k = {"SCALAR":1,"VEC3":3,"VEC2":2}[a["type"]]
        offset = 28+taille+v.get("byteOffset",0)+a.get("byteOffset",0)
        return np.frombuffer(b,d,count=k*a["count"],offset=offset).reshape(-1,k)
    sommets, bilan = [], {}
    for n in g["nodes"]:
        if "mesh" not in n:
            continue
        p, = g["meshes"][n["mesh"]]["primitives"]
        assert p.get("mode",4)==4 and 0 <= p["material"] < len(g["materials"])
        pos, normales, uv = [lire(p["attributes"][k]) for k in ("POSITION","NORMAL","TEXCOORD_0")]
        assert len(pos)==len(normales)==len(uv) and all(np.isfinite(t).all() for t in (pos,normales,uv))
        assert np.allclose(np.linalg.norm(normales,axis=1),1,atol=.002)
        i = lire(p["indices"]).reshape(-1,3)
        a,b1,c = pos[i].transpose(1,0,2)
        faces = np.cross(b1-a,c-a)
        assert np.all((faces * normales[i].mean(axis=1)).sum(axis=1)>0), n["name"]
        u,v,w = uv[i].transpose(1,0,2)
        j,k = v-u,w-u
        aire = np.abs(j[:,0]*k[:,1]-j[:,1]*k[:,0])
        assert uv.min()>=-.0001 and uv.max()<=1.0001, n["name"]
        if palette:
            # --merge échantillonne une case uniforme par triangle. Pas d'UV de lumière.
            assert np.array_equal(u,v) and np.array_equal(u,w) and len(np.unique(u,axis=0))==5
        else:
            assert aire.min()>0, n["name"]
        bilan[n["name"]] = {"triangles":len(i), "aire_uv":float(aire.sum()/2)}
        sommets.append(pos)
    assert set(bilan)==({"merged"} if palette else {"socle","cuve","lattes","bague","levre"})
    assert sum(p["triangles"] for p in bilan.values())<=1500
    pts=np.vstack(sommets)
    r=rayon+.03
    assert np.allclose(pts.min(axis=0),[-r,0,-r],atol=.0001)
    assert np.allclose(pts.max(axis=0),[r,haut,r],atol=.0001)
    return bilan


def produire(nom, exporter):
    rayon,haut,nombre,graine=VARIANTES[nom]
    dossier=SAVED/"Bob/DA12"/nom
    dossier.mkdir(parents=True,exist_ok=True)
    parametres=dict(rayon=rayon,haut=haut,nombre=nombre,graine=graine)
    args=[str(BOB),"eval","--strict","--json"]
    for k,v in parametres.items():
        args.extend(["--set", f"{k}={v}"])
    cle=hashlib.sha256(PIPE.read_bytes()+json.dumps(parametres).encode()).hexdigest()
    trace=dossier/"apercu.json"
    if exporter:
        if not trace.exists() or json.loads(trace.read_text())["source"]!=cle or not (dossier/"vue.png").exists():
            raise ValueError("Prévisualiser cette version avant export")
        args.extend(["--scene","--out",str(dossier/"modele.glb")])
    else:
        args.extend(["--preview","--render",str(dossier/"vue.png")])
    # --scene garde la caméra de présentation. Ne livrer que le groupe de mobilier.
    code = PIPE.read_text(encoding="utf-8")
    if exporter:
        code = "\n".join(l for l in code.splitlines() if not l.startswith("camera("))
    r=json.loads(subprocess.check_output([*args,"-"],input=code.encode()))
    assert r["ok"] and not r.get("warnings"),r
    for p in r["parts"].values():
        assert p["watertight"] and p["volume"]>0
    assert r["parts"]["lattes"]["components"]==2*nombre
    r.update(source=cle, parametres=parametres, id="DA12_corbeille_"+nom,
             bob=subprocess.check_output([BOB,"version"],text=True).splitlines()[0])
    if exporter:
        r["geometrie"]=verifier_glb(dossier/"modele.glb",rayon,haut)
        copie=dossier/"palette.glb"
        fusion=json.loads(subprocess.check_output([*args[:-3],"--merge","--out",str(copie),"-"],input=code.encode()))
        assert fusion["ok"] and not fusion.get("warnings"), fusion
        r["palette"]=verifier_glb(copie,rayon,haut,True)
        assert r["palette"]["merged"]["triangles"]==sum(p["triangles"] for p in r["geometrie"].values())
        r["collision_proposee_cm"]={"type":"cylindre convexe","rayon":round((rayon+.03)*100,2),"hauteur":haut*100}
        trace=dossier/"export.json"
    trace.write_text(json.dumps(r,indent=2))
    print(nom, trace)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--export",action="store_true",help="Après examen des trois aperçus")
    opts=parser.parse_args()
    for nom in VARIANTES:
        produire(nom,opts.export)
