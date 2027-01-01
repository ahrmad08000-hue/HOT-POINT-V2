"""À lancer par controle.ps1 -Script controle_t119 -Dossier t119 -LigneEnPlus "-EssaiT119".
La commande est réservée à l'essai local. Pas de dégâts ni de cible à révéler.
Une capture et un enregistrement du mix du jeu par geste, sans micro.
Laisser chaque cycle se terminer avant le geste suivant.
"""
import unreal as u
from pathlib import Path

GS = u.GameplayStatics
etat = dict(attente=12., camera=None, index=0, signal=False)
gestes = ['REPOS','PLAQUAGE','MATRAQUE','TASER','TIR_IA','GRENADE','MELEE','SPRAY_POIVRE']


def cmd(w, commande):
    u.SystemLibrary.execute_console_command(w, commande)


def tic(dt):
    etat['attente'] -= dt
    if etat['attente'] > 0:
        return
    w = u.find_object(None, '/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve')
    pc = GS.get_player_controller(w, 0) if w else None
    p = pc.get_controlled_pawn() if pc else None
    if not p:
        etat['attente'] = 1.
        return
    try:
        if etat['camera'] is None:
            lot = next(a.split('=',1)[1] for a in u.SystemLibrary.get_command_line().split() if a.startswith('-TJ1Dossier='))
            # UE 5.9 limite la sortie WAV à un sous-dossier de Saved/BouncedWavFiles.
            etat['dossier'] = 'T119/' + Path(lot).name
            etat['mixeur'] = u.get_default_object(u.load_class(None, '/Script/AudioMixer.AudioMixerBlueprintLibrary'))
            cmd(w,'HotPoint.Heure 14')
            cmd(w,'HotPoint.Meteo SOLEIL 0')
            cmd(w,'HotPoint.MenusPack.Reglage Vue 0')
            p.set_actor_location(u.Vector(-13380,330,115), False, True)
            pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=101))
            avant = GS.get_all_actors_of_class(w,u.CameraActor)
            cmd(w,'summon /Script/Engine.CameraActor')
            etat['camera'] = next(a for a in GS.get_all_actors_of_class(w,u.CameraActor) if a not in avant)
            etat['camera'].get_component_by_class(u.CameraComponent).set_constraint_aspect_ratio(False)
            etat['attente'] = 5.
            return
        if etat['index'] == len(gestes):
            u.unregister_slate_post_tick_callback(etat['h'])
            cmd(w,'quit')
            return
        cam = etat['camera']
        position = p.get_actor_location()
        cam.set_actor_location(position + u.Vector(-191,149,45), False, True)
        cam.set_actor_rotation(u.Rotator(roll=0,pitch=-8,yaw=-38), True)
        pc.set_view_target_with_blend(cam)
        nom = gestes[etat['index']]
        if etat['signal'] == 'fin':
            etat['mixeur'].call_method('StopRecordingOutput', (w, u.AudioRecordingExportType.WAV_FILE, nom, etat['dossier'], None, None))
            etat.update(signal=False, index=etat['index']+1, attente=.9)
            return
        if not etat['signal']:
            etat['mixeur'].call_method('StartRecordingOutput', (w, 2., None))
            etat.update(signal='avant', attente=.25)
            return
        if etat['signal'] == 'avant':
            if nom != 'REPOS':
                cmd(w,'HotPoint.T119.Geste '+nom)
            etat.update(signal=True,attente=.34)
            return
        u.log_warning('T119 CAPTURE '+nom+' '+str(position))
        cmd(w,'shot showui')
        etat.update(signal='fin', attente=.66)
    except Exception as exc:
        u.log_error('T119 '+repr(exc))
        u.unregister_slate_post_tick_callback(etat['h'])
        cmd(w,'quit')


etat['h'] = u.register_slate_post_tick_callback(tic)
