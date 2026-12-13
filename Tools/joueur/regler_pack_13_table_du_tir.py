# Session Joueur (TJ1), reglage n° 13 : LA TABLE « ce qu'on peut faire selon le mouvement » (regle du createur, 14/11, 21 h :
# « le joueur doit pouvoir tirer lorsqu'il fait des mouvements ; par contre lorsqu'il fait un double saut ou un dash sur les cotes, au
# moment meme de faire le dash il n'a pas le droit de tirer, mais des qu'il finit il peut ; pareil pour le double saut ; pour le saut
# normal il peut »). References : Warzone, Apex Legends, ARC Raiders, The Division 2.
# Le pack a deja UNE table de regles par etat (DT_CharacterStates : ce qui interdit de commencer un etat, ce qu'il annule en
# commencant) ; ses etats sont repliques par le pack. La table du createur s'y regle par donnees, sans creer de mouvement :
#   saut simple   : tirer et viser permis (le saut n'annule plus le tir, la visee ni le rechargement) ;
#   double saut   : ni tir ni visee pendant l'impulsion seulement (0,30 s), permis ensuite meme en l'air (regle du 15/11) ;
#   recharger     : permis en saut simple et en double saut ;
#   elan / ecart  : ni tir, ni visee, ni changement d'arme ; commencer un elan coupe le tir et la visee (au lieu d'etre interdit
#                   pendant le tir) ;
#   franchir      : rien pendant le geste ;
#   course rapide : tirer ou viser coupe la course ; recharger est permis en courant et courir n'annule plus le rechargement ;
#   changer d'arme: pas de tir avant la fin du geste ; il annule le rechargement.
# Chaque changement est ecrit au journal avec la valeur d'avant. Sans danger si rejoue.
import json

import unreal

from editor_toolset.toolsets.data_table import DataTableTools as DT

P = "CharacterStates."
TABLE = "/Game/RPG_Engine/Character/Blueprints/Data/Tables/DT_CharacterStates"
INTERDIT = "forbidden Tags For Activating"
ANNULE_APRES = "after Activating Cancel Tags"
ANNULE_AVANT = "before Activating Cancel Tags"
ESQUIVES = ["UnusualSkills.SimpleDash", "UnusualSkills.JumpDash", "UnusualSkills.StepDodge"]
IMPULSION = "HotPoint.ImpulsionDoubleSaut"
# (etat, champ, a retirer, a ajouter)
REGLES = [
    # saut simple : tir, visee et rechargement continuent
    ("Movement.Jump", ANNULE_APRES, ["Weapons.Shoot", "Weapons.Aim", "Weapons.Reload"], []),
    # double saut (regle du createur du 15/11, remplace celle du 14/11) : le tir et la visee ne sont interdits que pendant l IMPULSION
    # (notre etiquette HotPoint.ImpulsionDoubleSaut, posee 0,30 s par Source/HotPoint/Player/HotPointJoueurPack), plus jusqu a l atterrissage
    # (15/11, mesure en jeu : un tir continuait pendant un saut mais ne pouvait pas COMMENCER en l air ; « Movement.Jump » sort donc aussi
    # de la liste, comme le veut la regle « saut simple : tirer permis »)
    ("Weapons.Shoot", INTERDIT, ["Movement.Falling", "Movement.Run", "Movement.Jump", "UnusualSkills.DoubleJump"], ESQUIVES + [IMPULSION, "Movement.Parkour", "Weapons.SwitchWeapon", "Weapons.TakeWeapon", "Weapons.RemoveWeapon"]),
    ("Weapons.Aim", INTERDIT, ["Movement.Jump", "Movement.Falling", "UnusualSkills.DoubleJump"], ESQUIVES + [IMPULSION, "Movement.Parkour"]),
    ("Weapons.Reload", INTERDIT, ["Movement.Run", "Movement.Jump", "Movement.Falling"], ESQUIVES + ["Movement.Parkour"]),
    # tirer coupe la course rapide (viser la coupait deja) ; courir n'annule plus le rechargement
    ("Weapons.Shoot", ANNULE_AVANT, [], ["Movement.Run"]),
    ("Movement.Run", ANNULE_APRES, ["Weapons.Reload"], []),
    # double saut : il coupe le tir et la visee (deja), rien a ajouter ; elan et ecart : ils coupent le tir et la visee
    ("UnusualSkills.DoubleJump", ANNULE_APRES, [], ["Weapons.Shoot", "Weapons.Aim"]),
    ("UnusualSkills.SimpleDash", ANNULE_APRES, [], ["Weapons.Shoot", "Weapons.Aim"]),
    ("UnusualSkills.JumpDash", ANNULE_APRES, [], ["Weapons.Shoot", "Weapons.Aim"]),
    ("UnusualSkills.StepDodge", ANNULE_APRES, [], ["Weapons.Shoot", "Weapons.Aim"]),
    ("UnusualSkills.SimpleDash", INTERDIT, ["Weapons.Shoot"], []),
    ("UnusualSkills.JumpDash", INTERDIT, ["Weapons.Shoot"], []),
    ("UnusualSkills.StepDodge", INTERDIT, ["Weapons.Shoot"], []),
    # franchir VOLONTAIRE (banc d essai du 16/11) : notre etiquette HotPoint.FranchirInterdit interdit de commencer un franchissement ;
    # notre code ne la tient que si HotPoint.JoueurPack.FranchirVolontaire vaut 1 (0 par defaut : rien ne change en jeu)
    ("Movement.Parkour", INTERDIT, [], ["HotPoint.FranchirInterdit"]),
    # franchir : rien pendant le geste
    ("Movement.Parkour", ANNULE_APRES, [], ["Weapons.Shoot", "Weapons.Aim"]),
    # changer d'arme : pas pendant une esquive ; il annule le rechargement
    ("Weapons.SwitchWeapon", INTERDIT, [], ESQUIVES + ["UnusualSkills.DoubleJump", "Movement.Parkour"]),
    ("Weapons.TakeWeapon", INTERDIT, [], ESQUIVES + ["UnusualSkills.DoubleJump", "Movement.Parkour"]),
    ("Weapons.SwitchWeapon", ANNULE_APRES, [], ["Weapons.Reload"]),
    ("Weapons.TakeWeapon", ANNULE_APRES, [], ["Weapons.Reload"]),
    ("Weapons.RemoveWeapon", ANNULE_APRES, [], ["Weapons.Reload"]),
]


def log(m):
    unreal.log_warning("TJ1 REGLAGE 13 : " + m)


dt = unreal.EditorAssetLibrary.load_asset(TABLE)
tous = set(DT.list_rows(dt))
etats = sorted(set(P + r[0] for r in REGLES) & tous)
lignes = json.loads(DT.get_rows(dt, etats))
changes = 0
modifs = {}
for etat, champ, retirer, ajouter in REGLES:
    ligne = lignes.get(P + etat)
    if ligne is None:
        log("etat absent de la table : " + etat)
        continue
    cle = next((k for k in ligne if k.lower() == champ.lower()), None)
    if cle is None:
        log("champ absent : %s | %s" % (etat, champ))
        continue
    boite = ligne[cle] if isinstance(ligne[cle], dict) else {}
    avant = [t.get("TagName", "") for t in boite.get("GameplayTags", [])]
    apres = [t for t in avant if t[len(P):] not in retirer]
    for t in ajouter:
        if P + t not in apres and (P + t) != (P + etat):
            apres.append(P + t)
    if apres == avant:
        continue
    parents = set(t.get("TagName", "") for t in boite.get("ParentTags", []))
    for t in apres:
        morceaux = t.split(".")
        for n in range(1, len(morceaux)):
            parents.add(".".join(morceaux[:n]))
    ligne[cle] = {"GameplayTags": [{"TagName": t} for t in apres], "ParentTags": [{"TagName": t} for t in sorted(parents)]}
    modifs.setdefault(P + etat, {})[cle] = ligne[cle]      # seuls les champs changes sont ecrits
    changes += 1
    moins = [t[len(P):] for t in avant if t not in apres]
    plus = [t[len(P):] for t in apres if t not in avant]
    log("%s | %s : retire %s ; ajoute %s" % (etat, champ, moins or "rien", plus or "rien"))
vert = True
if changes:
    try:
        DT.set_rows(dt, json.dumps(modifs))
        unreal.EditorAssetLibrary.save_loaded_asset(dt, False)
        relu = json.loads(DT.get_rows(dt, [P + "Weapons.Shoot"]))[P + "Weapons.Shoot"]
        cle = next(k for k in relu if k.lower() == INTERDIT.lower())
        noms = [t.get("TagName", "")[len(P):] for t in relu[cle].get("GameplayTags", [])]
        vert = "UnusualSkills.SimpleDash" in noms and "Movement.Run" not in noms
        log("table enregistree ; relu pour le tir, interdit pendant : %s" % ", ".join(noms)[:1500])
    except Exception as e:
        vert = False
        log("ECHEC de l'ecriture : %s" % str(e)[:300])
else:
    log("rien a changer (deja fait)")
log("FINI " + ("vert" if vert else "ROUGE") + " ; %d champs changes" % changes)
