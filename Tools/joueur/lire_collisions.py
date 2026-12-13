# TJ1 (15/11) : lit, sans rien modifier, comment les composants d'un personnage repondent aux canaux de trace du pack (« Projectile »,
# « Interact ») et a la visibilite : le joueur du pack, notre personnage (policier IA) et un civil.
#   .\Tools\joueur\lancer_script.ps1 -Nom lire_collisions -Motif "TJ1 COLLISIONS"
import unreal

CLASSES = ["/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C", "/Script/HotPoint.HotPointPersonnage", "/Script/HotPoint.HotPointCivil"]
def canal(*noms):
    for n in noms:
        if hasattr(unreal.CollisionChannel, n):
            return getattr(unreal.CollisionChannel, n)
    unreal.log_warning("TJ1 COLLISIONS : canaux connus de Python : %s" % [x for x in dir(unreal.CollisionChannel) if x.startswith("ECC")])
    return None


CANAUX = [(n, c) for n, c in (("Visibility", canal("ECC_VISIBILITY")), ("Pawn", canal("ECC_PAWN")),
                              ("Projectile", canal("ECC_GAME_TRACE_CHANNEL4", "ECC_GAME_TRACE_CHANNEL_4", "ECC_GAMETRACECHANNEL4", "ECC_PROJECTILE")),
                              ("Interact", canal("ECC_GAME_TRACE_CHANNEL5", "ECC_GAME_TRACE_CHANNEL_5", "ECC_GAMETRACECHANNEL5", "ECC_INTERACT"))) if c is not None]
for chemin in CLASSES:
    classe = unreal.load_class(None, chemin)
    if not classe:
        unreal.log_warning("TJ1 COLLISIONS : classe introuvable : " + chemin)
        continue
    defaut = unreal.get_default_object(classe)
    comps = []
    try:
        sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        bp = unreal.EditorAssetLibrary.load_asset(chemin.rsplit(".", 1)[0]) if chemin.startswith("/Game/") else None
        if bp:
            for h in sds.k2_gather_subobject_data_for_blueprint(bp):
                o = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h))
                if isinstance(o, unreal.PrimitiveComponent):
                    comps.append(o)
    except Exception as e:
        unreal.log_warning("TJ1 COLLISIONS : composants du Blueprint illisibles : %s" % str(e)[:120])
    if not comps:
        comps = [c for c in defaut.get_components_by_class(unreal.PrimitiveComponent)]
    unreal.log_warning("TJ1 COLLISIONS : === %s : %d composant(s) a collision" % (classe.get_name(), len(comps)))
    for c in comps:
        try:
            reponses = ", ".join("%s %s" % (n, str(c.get_collision_response_to_channel(k)).split(".")[-1].replace("ECR_", "")) for n, k in CANAUX)
            unreal.log_warning("TJ1 COLLISIONS : %s . %s (%s) : profil « %s », collision %s ; %s" % (
                classe.get_name(), c.get_name(), c.get_class().get_name(), c.get_collision_profile_name(), str(c.get_collision_enabled()).split(".")[-1], reponses))
        except Exception as e:
            unreal.log_warning("TJ1 COLLISIONS : %s : %s" % (c.get_name(), str(e)[:100]))
unreal.log_warning("TJ1 COLLISIONS : FINI")
