"""Blender en arrière-plan, sans écriture sur les FBX de production. Vérification du gradient sur le vrai fond."""
import json
from pathlib import Path
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commun as C
import sol as S
import maquette as M
import plan as P
import eau_profondeur as EP


def main():
    C.scene_vide()
    plan = P.Plan()
    plan.analyser()
    r = S.construire(plan)
    eau = r["eau"]
    couches = M.objets({"VN_Eau":eau}, C.collection("ControleDA7"))
    communs, compte, erreurs, variantes = {}, 0, 0, set()
    for (i,j), t in sorted(eau.tuiles.items()):
        teintes = EP.couleurs_tuile(t)
        assert len(teintes) == len(t["liste"])
        for n in t.get("mer", {}):
            p = t["liste"][n]
            c = teintes[n]
            variantes.add(tuple(round(v*255) for v in c))
            if p in communs and max(abs(a-b) for a,b in zip(communs[p],c))>.002:
                erreurs+=1
            communs[p]=c
            compte+=1
    assert len(variantes)>20 and compte>100 and erreurs==0, (len(variantes), compte, erreurs)
    export = {}
    for ob in couches:
        mesh=ob.data
        couleurs=mesh.color_attributes["Couleur"]
        assert len(couleurs.data)==len(mesh.loops)
        lu={}
        for loop, pixel in zip(mesh.loops, couleurs.data):
            c=tuple(pixel.color)
            assert lu.setdefault(loop.vertex_index,c)==c, ob.name
        tuile = eau.tuiles[tuple(map(int, ob.name[-2:]))]
        if tuile.get('mer'):
            # Repère du plan en mètres. Utiliser les couleurs réellement lues dans Blender.
            export[ob.name] = [[*tuile['liste'][i], *lu[i][:3]] for i in sorted(tuile['mer'])]
    if '--teintes' in sys.argv:
        cible = Path(__file__).resolve().parents[3] / 'Saved/Claude/DA7/teintes_mer.json'
        cible.parent.mkdir(parents=True, exist_ok=True)
        cible.write_text(json.dumps(export), encoding="utf-8")
    print("DA7 MER",len(couches),"tuiles",compte,"sommets mer",len(variantes),"teintes",erreurs,"raccords divergents")


if __name__=="__main__":
    main()
