"""Contrôle des gestes T119 en extérieur puis à la première personne.
Avec controle.ps1 -Script controle_t119_mouvement -Dossier lot -LigneEnPlus "-EssaiT119 -UseFixedTimeStep -FPS=30".
Aucun dégât. Contrôler les instants de capture dans les traces T119 VUE.
"""
import unreal as u


GS = u.GameplayStatics
etat = dict(attente=12., camera=None, index=0, signal=False)
film = '-FilmT119' in u.SystemLibrary.get_command_line()
apercu_contact = '-ApercuContact' in u.SystemLibrary.get_command_line()
gestes = ['PLAQUAGE','MATRAQUE','TASER','TIR_IA','GRENADE','MELEE','SPRAY_POIVRE']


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
            cmd(w,'HotPoint.Heure 14')
            cmd(w,'HotPoint.Meteo SOLEIL 0')
            cmd(w,'HotPoint.MenusPack.Reglage Vue 0')
            p.set_actor_location(u.Vector(-13380,330,115), False, True)
            pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=101))
            avant = GS.get_all_actors_of_class(w,u.CameraActor)
            cmd(w,'summon /Script/Engine.CameraActor')
            etat['camera'] = next(a for a in GS.get_all_actors_of_class(w,u.CameraActor) if a not in avant)
            etat['camera'].get_component_by_class(u.CameraComponent).set_constraint_aspect_ratio(False)
            etat.update(attente=7., fp=False, prochain=0)
            return
        if etat['index'] == len(gestes):
            if etat['fp']:
                u.unregister_slate_post_tick_callback(etat['h'])
                cmd(w,'quit')
            else:
                pc.set_view_target_with_blend(p)
                cmd(w,'HotPoint.MenusPack.Reglage Vue 1')
                etat.update(fp=True,index=0,attente=2.)
            return
        if not etat['fp']:
            cam = etat['camera']
            cam.set_actor_location(p.get_actor_location() + u.Vector(-218,142,36), False, True)
            cam.set_actor_rotation(u.Rotator(roll=0,pitch=-7,yaw=-33), True)
            pc.set_view_target_with_blend(cam)
        nom = gestes[etat['index']]
        if not etat['signal']:
            etat.update(signal=True,start=GS.get_time_seconds(w),prochain=0)
            if apercu_contact and nom in ('MATRAQUE','MELEE','TASER','SPRAY_POIVRE'):
                objet = 'POING_AMERICAIN' if nom == 'MELEE' else nom
                cmd(w,'HotPoint.Contact.Geste '+objet)
            else:
                cmd(w,'HotPoint.T119.Geste '+nom)
            if film:
                u.log_warning('T119 VUE %s %s 0.000' % ('FPS' if etat['fp'] else 'EXT',nom))
                cmd(w,'shot showui')
            return
        age = GS.get_time_seconds(w) - etat['start']
        prises = [.35,.58,.72] if etat['fp'] else [.16,.40,.48,.60,.72,1.02,1.42]
        if film:
            prises = [(i+1)/30 for i in range(45)]
        if etat['prochain'] < len(prises) and age >= prises[etat['prochain']]-.014:
            u.log_warning('T119 VUE %s %s %.3f' % ('FPS' if etat['fp'] else 'EXT',nom,age))
            cmd(w,'shot showui')
            etat['prochain'] += 1
        if age >= 1.8:
            etat.update(index=etat['index']+1,signal=False)
    except Exception as exc:
        u.log_error('T119 '+repr(exc))
        u.unregister_slate_post_tick_callback(etat['h'])
        cmd(w,'quit')


etat['h'] = u.register_slate_post_tick_callback(tic)
