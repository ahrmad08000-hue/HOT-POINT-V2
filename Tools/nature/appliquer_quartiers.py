"""TV5. Depuis l'éditeur sur Ville-Neuve, sur les seuls paquets verrouillés du plan."""
from collections import defaultdict
from pathlib import Path
import math
import json
import os
import unreal as u

racine = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dossier = racine / "Saved/Claude/TV5"
actions = json.loads((dossier / "plan.json").read_text(encoding="utf-8"))
par_groupe = defaultdict(list)
attendus = set()
for ligne in actions:
    nom = ligne["paquet"]
    assert nom.startswith("/Game/__ExternalActors__/VilleNeuve/L_VilleNeuve/") and ".." not in nom
    attendus.add(nom)
    par_groupe[nom,ligne["comp"]].append(ligne)
acteurs = {a.get_package().get_name():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
           if a.get_package().get_name() in attendus}
sauve = u.EditorLoadingAndSavingUtils
assert set(acteurs)==attendus
assert not attendus.intersection(p.get_name() for p in list(sauve.get_dirty_content_packages())+list(sauve.get_dirty_map_packages()))
for p in attendus:
    chemin = racine / (p.replace("/Game/", "Content/") + ".uasset")
    assert chemin.is_file() and os.access(chemin,os.W_OK), p

travail = []
for (p,comp), lignes in par_groupe.items():
    a = acteurs[p]
    c, = [v for v in a.get_components_by_class(u.InstancedStaticMeshComponent) if v.get_name()==comp]
    n = c.get_instance_count()
    changements, retraits = [], []
    assert len(set(r["index"] for r in lignes))==len(lignes)
    for r in lignes:
        i = r["index"]
        assert a.get_actor_label()==r["acteur"] and c.static_mesh.get_name()==r["mesh"]
        assert n==r["n"] and 0<=i<n
        t = c.get_instance_transform(i, True)
        v,rot,s = t.translation,t.rotation.rotator(),t.scale3d
        assert math.dist((v.x/100,v.y/100,v.z/100,rot.yaw,s.x,s.y,s.z),r["pose"])<.002, r
        if r["action"]=="retirer":
            retraits.append(i)
        else:
            assert r["action"]=="retourner" and r["mesh"]=="SM_OBJ_Banc"
            changements.append((i,u.Transform(v,u.Rotator(roll=rot.roll,pitch=rot.pitch,yaw=rot.yaw+180),s)))
    travail.append((a,c,n,changements,retraits))

for a,c,n,changements,retraits in travail:
    a.modify()
    c.modify()
    for i,t in changements:
        assert c.update_instance_transform(i,t,True,True,True)
    if retraits:
        assert c.remove_instances(sorted(retraits,reverse=True))
    assert c.get_instance_count()==n-len(retraits)
paquets = [acteurs[p].get_package() for p in sorted(attendus)]
assert sauve.save_packages(paquets,False)
u.log_warning("TV5 ville enregistree %d paquets, %d actions" % (len(paquets),len(actions)))
