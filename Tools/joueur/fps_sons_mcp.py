"""Depuis execute_python du MCP UE 5.9, éditeur ouvert sur la copie préparée.
Chaque fichier modifié doit être verrouillé par son auteur (voir fiche §13).
Exécuter le contenu puis appeler apply_sound(False) pour vérifier, True pour poser.
"""
import unreal as u

reg = u.AssetRegistryHelpers.get_asset_registry()
assets = reg.get_assets_by_path('/Game/MultiplayerFPSKIT', recursive=True)


def find(n):
    return next(a for a in assets if str(a.asset_name)==n)


def cdo(n):
    return u.get_default_object(u.EditorAssetLibrary.load_blueprint_class(str(find(n).package_name)))


def apply_sound(write):
    lib=u.AnimationLibrary
    result=[]
    track='HotPointAudio'
    for bp,atten in [('BP_WeaponRifle','ATT_Rifle'),('BP_WeaponHandgun','ATT_Pistol')]:
        w=cdo(bp)
        clip=w.character_fire
        cue=w.fire_sound
        setting=find(atten).get_asset()
        names=[str(v) for v in lib.get_animation_notify_track_names(clip)]
        assert clip.get_path_name().startswith('/Game/MultiplayerFPSKIT/') and cue.get_path_name().startswith('/Game/MultiplayerFPSKIT/')
        if write:
            assert cue.get_editor_property('attenuation_settings') in (None,setting)
            if cue.get_editor_property('attenuation_settings')!=setting:
                cue.modify()
                cue.set_editor_property('attenuation_settings',setting)
            if track not in names:
                assert not any(str(e.get_editor_property('notify_name'))=='PlaySound' for e in lib.get_animation_notify_events(clip))
                clip.modify()
                lib.add_animation_notify_track(clip,track)
                sound=lib.add_animation_notify_event(clip,track,0.01,u.AnimNotify_PlaySound)
                assert sound
                sound.set_editor_property('sound',cue)
                sound.set_editor_property('follow',False)
                sound.set_editor_property('volume_multiplier',1.0)
        ns=lib.get_animation_notify_events_for_track(clip,track)
        assert len(ns)==1 and ns[0].get_editor_property('notify').get_editor_property('sound')==cue
        assert cue.get_editor_property('attenuation_settings')==setting
        if write:
            assert u.EditorAssetLibrary.save_loaded_asset(cue)
            assert u.EditorAssetLibrary.save_loaded_asset(clip)
        result.append([clip.get_name(),cue.get_name(),setting.get_name(),len(ns),len(lib.get_animation_notify_events(clip))])
    return result
