# Session Joueur (TJ1), correction n° 18 (15/11) : LES BALLES DU PACK NE TOUCHAIENT RIEN dans notre projet.
# Constat (essai serveur dedie + 2 clients, Saved/Claude/TJ1/dedie) : 33 tirs sur 33 classes « rien touche » chez le tireur, a 2,5 m,
# point rouge sur le torse de l'autre ; aucune annonce de degats ne part vers le serveur.
# Cause : dans un Blueprint, un trace « par canal » ne nomme pas le canal, il donne son RANG parmi les canaux de trace du projet
# (TraceTypeQuery1 = Visibility, 2 = Camera, 3 = le premier canal de trace ajoute par le projet, etc. ; moteur 5.8 :
# Engine/Source/Runtime/Engine/Private/Collision/CollisionProfile.cpp, lignes 334 a 500). Le projet d'origine du pack ne declare que
# deux canaux : « Projectile » (rang 3) et « Interact » (rang 4). Le notre declare d'abord les trois canaux de Narrative Pro : le rang 3
# y est « NarrativeInteraction », que tout ignore. Le 14/11 nous avions garde les NUMEROS des canaux du pack (4 et 5 : les reponses de
# ses objets sont justes), mais pas leur RANG.
# Correction : dans notre copie du pack, chaque « rang 3 » devient le rang de « Projectile » chez nous, chaque « rang 4 » celui
# d'« Interact » (lus dans Config/DefaultEngine.ini, pas ecrits en dur). Fichiers : ceux du joueur (composant principal, grenade
# electrique, reglages du personnage). Pas touches (IA du pack et pose des pieds, pas en service chez nous) : 3 requetes d'IA
# (EQS_Dodge, EQS_MoveBackWalk, EQS_FindRunAwayPosition) et CR_Mannequin_FootPlant.
# Sans danger si rejoue (une copie deja corrigee n'a plus de rang 3 ni 4). Sauvegardes : Saved/Claude/TJ1/avant/. Journal : « TJ1 CANAUX ».
import io
import json
import os
import re
import shutil

import unreal

from editor_toolset.toolsets.blueprint import BlueprintTools as BT
from editor_toolset.toolsets.object import ObjectTools as OT

racine = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
BLUEPRINTS = ["/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent",
              "/Game/RPG_Engine/World/Blueprints/Spawn/Grenades/Electro/BP_Grenade_Electroshock",
              "/Game/RPG_Engine/World/Blueprints/Data/Assets/GlobalSettings/BP_GS_Character"]
# le rang de chaque canal dans le projet d'origine du pack (son Config/DefaultEngine.ini, lu le 15/11 : canaux 4 et 5, les seuls)
RANG_DU_PACK = {"Projectile": 3, "Interact": 4}
vert = True


def log(m):
    unreal.log_warning("TJ1 CANAUX : " + m)


def rangs_du_projet():
    """Le rang de trace de chaque canal de trace declare par notre projet (les deux premiers rangs sont ceux du moteur)."""
    texte = io.open(racine + "Config/DefaultEngine.ini", encoding="utf-8", errors="ignore").read()
    canaux = []
    for m in re.finditer(r"^\+DefaultChannelResponses=\(Channel=ECC_GameTraceChannel(\d+),.*?bTraceType=(True|False).*?Name=\"([^\"]+)\"\)", texte, re.M):
        if m.group(2) == "True":
            canaux.append((int(m.group(1)), m.group(3)))
    return {nom: 3 + i for i, (_, nom) in enumerate(sorted(canaux))}


def sauvegarder(chemin_jeu):
    source = racine + "Content" + chemin_jeu[len("/Game"):] + ".uasset"
    copie = racine + "Saved/Claude/TJ1/avant/" + os.path.basename(source).replace(".uasset", "_avant_canaux_18.uasset")
    if os.path.exists(source) and not os.path.exists(copie):
        os.makedirs(os.path.dirname(copie), exist_ok=True)
        shutil.copy2(source, copie)


def restants(chemin_jeu, avant):
    """Combien de fois le fichier enregistre cite encore un des anciens rangs (controle hors Unreal, octet par octet)."""
    donnees = open(racine + "Content" + chemin_jeu[len("/Game"):] + ".uasset", "rb").read()
    return sum(donnees.count(a.encode("ascii")) for a in avant)


projet = rangs_du_projet()
table = {}
for nom, rang in RANG_DU_PACK.items():
    if nom not in projet:
        log("le canal « %s » n'est pas declare dans Config/DefaultEngine.ini : rien n'est change" % nom)
        vert = False
    else:
        table["TraceTypeQuery%d" % rang] = "TraceTypeQuery%d" % projet[nom]
log("rangs de trace du projet : %s ; conversion : %s" % (projet, table))
if vert and all(a == b for a, b in table.items()):
    log("les rangs sont deja ceux du pack : rien a faire")
    table = {}

for chemin in (BLUEPRINTS if (vert and table) else []):
    bp = unreal.EditorAssetLibrary.load_asset(chemin)
    if not bp:
        log("introuvable : " + chemin)
        vert = False
        continue
    nom = chemin.rsplit("/", 1)[1]
    faits = []
    # 1. les broches des noeuds (trace par canal : la valeur est ecrite sur la broche)
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if not ed:
            continue
        for n in ed.list_all_nodes():
            for p in n.list_all_pins():
                v = str(p.get_pin_value())
                if v in table and not p.list_connected_pins():
                    p.set_pin_value(table[v])
                    faits.append("%s / %s . %s : %s -> %s" % (g.get_name(), str(n.get_node_title()).replace(chr(10), " "), p.get_pin_name(), v, table[v]))
    # 2. les valeurs par defaut des variables (reglages ecrits dans le Blueprint lui-meme)
    classe = bp.generated_class()
    defaut = unreal.get_default_object(classe) if classe else None
    if defaut:
        try:
            valeurs = json.loads(OT.get_properties(defaut, list(json.loads(OT.list_properties(defaut)).keys())))
        except Exception as e:
            valeurs = {}
            log("%s : valeurs par defaut illisibles (%s)" % (nom, str(e)[:120]))
        for cle, v in valeurs.items():
            texte = json.dumps(v)
            if any(a in texte for a in table):
                neuf = texte
                for a, b in table.items():
                    neuf = re.sub(a + r"\b", b, neuf)
                if OT.set_properties(defaut, json.dumps({cle: json.loads(neuf)})):
                    faits.append("variable %s : %s -> %s" % (cle, texte[:60], neuf[:60]))
                else:
                    log("%s : variable %s non ecrite" % (nom, cle))
                    vert = False
    if not faits:
        log("%s : aucun ancien rang trouve (deja corrige) ; cite encore dans le fichier : %d" % (nom, restants(chemin, table)))
        continue
    for f in faits:
        log("%s : %s" % (nom, f))
    sauvegarder(chemin)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    erreurs = []
    for g in BT.list_graphs(bp):
        ed = unreal.BlueprintGraphEditor.get_graph_editor(g)
        if ed:
            erreurs += [str(x.get_node_title()) for x in ed.list_nodes_with_errors()]
    if erreurs:
        log("%s : %d noeud(s) en erreur apres compilation %s : PAS enregistre" % (nom, len(erreurs), erreurs[:3]))
        vert = False
        continue
    if not unreal.EditorAssetLibrary.save_loaded_asset(bp, False):
        log("%s : ENREGISTREMENT REFUSE (fichier tenu par un jeu ouvert ?)" % nom)
        vert = False
        continue
    r = restants(chemin, table)
    log("%s : %d valeur(s) converties, enregistre ; cite encore un ancien rang : %d fois" % (nom, len(faits), r))
    if r:
        vert = False
log("FINI " + ("vert" if vert else "ROUGE"))
