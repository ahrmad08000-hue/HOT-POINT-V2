"""TG2 (26/12) : remplace les arbres de la carte ouverte par ceux de /Game/VilleNeuve/Nature, sans en déplacer un seul (éditeur ouvert, MCP).

Chaque composant à instances garde ses places ; seuls changent le maillage et l'échelle (l'arbre garde à peu près sa hauteur, dans des
bornes propres à l'espèce). Rejouable : un composant déjà passé est laissé tel quel, sauf NAT_REFAIRE=1 qui n'a pas de sens ici (rien à refaire :
le modèle se réimporte). `Data/VilleNeuve/Packs.csv` porte les mêmes choix pour une reconstruction complète de la ville.
  NAT_MESURE=1 : compte seulement, ne change rien."""
import collections
import os
import random

import unreal

D = "/Game/VilleNeuve/Nature/SM_NAT_"
# ancien maillage : (nouveau, hauteur la plus petite et la plus grande en m)
CHOIX = {
    "SM_MM00293-Tree_01": ("Platane_A", 9.0, 13.5), "SM_MM00293-Tree_01_Var2": ("Platane_A", 9.0, 13.5),
    "SM_MM00293-Tree_02": ("Platane_B", 8.5, 12.5), "SM_MM00293-Tree_02_Var2": ("Platane_B", 8.5, 12.5),
    "SM_MM00293-Tree_02_Var3": ("Platane_B", 8.5, 12.5),
    "SM_MM00293-Tree_03": ("Platane_C", 7.0, 10.5), "SM_MM00293-Tree_03_Var2": ("Platane_C", 7.0, 10.5),
    "SM_VN_Arbre_Platane": ("Platane_A", 9.0, 13.5),
    "SM_BeechTree01": ("Chene_A", 6.0, 11.0), "SM_BeechTree02": ("Chene_B", 6.0, 10.5), "SM_BeechTree03": ("Tilleul_A", 5.5, 8.5),
    "SM_VN_Arbre_Feuillu": ("Chene_A", 7.0, 11.5), "SM_Cork_Oak_1": ("Chene_A", 7.0, 11.0), "SM_Columnar_Aspen_1": ("Tilleul_B", 6.0, 10.0),
    "SM_ItalianTress_Olive": ("Olivier_A", 4.2, 6.5),
    "SM_VN_Arbre_Pin": ("Pin_A", 9.0, 14.0), "SM_Pine_1": ("Pin_B", 9.0, 14.0),
    "SM_VN_Arbre_Conifere": ("Sapin_A", 9.0, 17.0),
    # les gros palmiers (SM_VN_Arbre_Palmier_2 et _3) sont déjà beaux (photo du 26/12) : gardés
    "SM_Coconut_Tree_1": ("Palmier_A", 8.0, 12.0), "SM_VN_Arbre_Palmier": ("Palmier_A", 8.0, 12.0), "SM_Windmill_Palm_1": ("Palmier_B", 6.5, 9.5),
    "SM_VN_Arbre_Feuillu_loin": ("Chene_B", 7.0, 12.0), "SM_VN_Arbre_Pin_loin": ("Pin_B", 8.0, 14.0),
    "SM_VN_Arbre_Conifere_loin": ("Sapin_B", 9.0, 17.0), "SM_VN_Arbre_Olivier_loin": ("Olivier_A", 4.0, 7.0),
    "SM_VN_Arbre_Cypres_loin": ("Cypres_A", 7.0, 14.0),
    "SM_Shrub01": ("Buisson_A", 0.7, 1.5), "SM_Shrub01_b": ("Buisson_B", 0.6, 1.3),
}
VENT_FIN_CM = 4000


def dire(t):
    unreal.log_warning("TG2 " + t)


mesure = os.environ.get("NAT_MESURE") == "1"
acteurs, change, compte, hauteurs = [], [], collections.Counter(), {}
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    touche = False
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        sm = c.static_mesh
        nom = sm.get_name() if sm else ""
        if nom not in CHOIX:
            continue
        neuf, bas, haut = CHOIX[nom]
        inst = isinstance(c, unreal.InstancedStaticMeshComponent)
        n = c.get_instance_count() if inst else 1
        h0 = sm.get_bounding_box().max.z
        nm = unreal.load_asset(D + neuf)
        h1 = nm.get_bounding_box().max.z
        compte[(a.get_actor_label(), nom, neuf, round(h0))] += n
        if mesure:
            continue
        rng = random.Random(len(compte))
        if inst:
            poses = []
            for i in range(n):
                t = c.get_instance_transform(i, False)
                e = min(max(t.scale3d.z * h0 / 100, bas), haut) * 100 / h1
                k = e * rng.uniform(0.95, 1.05)
                poses.append(unreal.Transform(t.translation, t.rotation.rotator(), unreal.Vector(k, k, e)))
        a.modify()
        c.modify()
        c.set_editor_property("override_materials", [])
        c.set_static_mesh(nm)
        if inst:
            c.clear_instances()
            c.add_instances(poses, False, False)
            c.set_editor_property("instance_end_cull_distance", 25000 if "Buisson" in neuf else 0)
        c.set_editor_property("world_position_offset_disable_distance", VENT_FIN_CM)
        c.set_editor_property("cast_shadow", True)
        touche = True
    if touche:
        change.append(a)
for (a, nom, neuf, h), n in sorted(compte.items(), key=lambda x: -x[1]):
    dire(f"{n:6} {a} : {nom} ({h} cm) -> {neuf}")
if change:
    paquets = [a.get_package() for a in change]
    ok = unreal.EditorLoadingAndSavingUtils.save_packages(paquets, False)
    dire(f"{len(change)} acteurs changés, enregistrés : {ok}")
    for p in sorted({p.get_name() for p in paquets}):
        dire("paquet " + p)
dire("POSE FINIE")
