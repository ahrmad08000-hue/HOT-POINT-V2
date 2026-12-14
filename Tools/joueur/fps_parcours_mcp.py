"""Sonde du joueur FPS pour execute_python via MCP dans une session PIE dédiée.

Démarrer un serveur UE 5.9 et deux clients PIE sur VilleNeuve et HotPointModeFPS
en un seul processus. Lancer ce fichier quand les deux joueurs sont présents.
Une fois le parcours fini, builtins._hp_bilan(builtins._hp_mesure) doit rendre VERT.
"""
import builtins
import unreal as u


def persos(world):
    return list(u.GameplayStatics.get_all_actors_of_class(world, u.HotPointJoueurFPS))


worlds = u.EditorLevelLibrary.get_pie_worlds(True)
assert len(worlds) == 3 and all(len(persos(world)) == 2 for world in worlds)
server=next(m for m in worlds if u.GameplayStatics.get_game_mode(m))
clients=[m for m in worlds if m!=server]
m=clients[0]
pc = u.GameplayStatics.get_player_controller(m, 0)
pawn=pc.get_controlled_pawn()
assert isinstance(pawn,u.HotPointJoueurFPS) and pawn.is_locally_controlled()
assert pawn.lire_balles_fps()[:3] == (30, 30, 120), "Repartir d'une session neuve"


def cmd(s):
    u.SystemLibrary.execute_console_command(m,s,pc)


def state(j):
    mov = j.character_movement
    chargeur, _, reserve, _ = j.lire_balles_fps()
    return [
        j.get_name(), round(j.get_velocity().length(), 1), round(mov.max_walk_speed),
        round(mov.max_walk_speed_crouched), mov.is_crouching(), j.case_fps(),
        chargeur, reserve, j.recharge_fps(), j.vise_fps()
    ]


def inspectfps():
    assert not hasattr(builtins, '_hp_mvt')
    builtins._hp_bilan = bilan
    data={'t':0.0,'rows':[],'i':0,'glisse':False,'vmax':0.,'zmax':0.,'fin':False}
    plan=[
        (0.4,'HotPoint.JoueurPack.Vue 1'),
        (1.0,'W tenir'),
        (1.65,'marche'),
        (1.8,'LeftShift tenir'),
        (2.5,'course'),
        (2.55,'LeftControl'),
        (2.96,'glisse'),
        (3.25,'LeftShift lacher'),
        (3.8,'bas'),
        (3.95,'LeftControl'),
        (4.4,'SpaceBar'),
        (4.65,'saut'),
        (5.3,'retour'),
        (5.4,'RightMouseButton tenir'),
        (6.1,'visee'),
        (6.3,'RightMouseButton lacher'),
        (6.35,'W lacher'),
        (6.8,'B'),
        (7.1,'LeftMouseButton tenir'),
        (7.65,'LeftMouseButton lacher'),
        (8.1,'simple'),
        (8.3,'B'),
        (8.7,'LeftMouseButton tenir'),
        (9.2,'LeftMouseButton lacher'),
        (9.7,'auto'),
        (9.9,'R'),
        (10.3,'recharge'),
        (12.8,'pret'),
        (13.1,'Two'),
        (14.5,'LeftMouseButton'),
        (15.2,'pistolet'),
        (15.4,'R'),
        (17.9,'fin')
    ]
    builtins._hp_mesure=data
    def tick(dt):
        try:
            data['t']+=dt
            t=data['t']
            speed=pawn.get_velocity().length()
            mov=pawn.character_movement
            ai=pawn.mesh.get_anim_instance()
            active=ai.get_current_active_montage()
            if active and mov.is_crouching():data['glisse']=True
            data['vmax']=max(data['vmax'],speed if not mov.is_falling() else 0)
            data['zmax']=max(data['zmax'],pawn.get_velocity().z)
            if t<plan[data['i']][0]:return
            c=plan[data['i']][1]
            data['i']+=1
            if c.startswith('HotPoint.'):cmd(c)
            elif c[0].isupper():cmd('HotPoint.JoueurPack.Touche '+c)
            else:
                data['rows'].append([c, state(pawn), [state(j) for j in persos(server)], [state(j) for j in persos(clients[1])]])
            if c=='fin':
                data['fin']=True
                u.unregister_slate_post_tick_callback(builtins._hp_mvt)
                del builtins._hp_mvt
        except Exception as e:
            data['error']=str(e)
            u.unregister_slate_post_tick_callback(builtins._hp_mvt)
            del builtins._hp_mvt
    builtins._hp_mvt=u.register_slate_post_tick_callback(tick)


def bilan(d):
    assert d['fin'] and d['glisse'] and d['zmax']>0
    states={c:(p,s,o) for c,p,s,o in d['rows']}
    for c,(p,s,o) in states.items():
        assert len(o)==len(s)==2,c
        assert any(j[5:]==p[5:] for j in s),c
        assert any(j[5]==p[5] and j[6:8]==[0,0] and j[8:]==p[8:] for j in o),c
    for phase, vitesse in [('marche', 410), ('course', 500)]:
        joueur, serveur, _ = states[phase]
        assert joueur[2] == vitesse and abs(joueur[1] - vitesse) < 2, phase
        assert any(abs(j[1] - vitesse) < 2 for j in serveur), phase
    assert all(any(j[4] and 150<j[3]<=500 for j in group) for group in states['glisse'][1:])
    assert states['bas'][0][3]==150 and states['bas'][0][4]
    assert states['visee'][0][2]==150 and states['visee'][0][9]
    assert states['simple'][0][6]==29 and 0<states['auto'][0][6]<29
    assert states['recharge'][0][8] and states['pret'][0][6:8]==[30,90+states['auto'][0][6]]
    assert states['pistolet'][0][5:8]==[1,11,60] and states['fin'][0][5:8]==[1,12,59]
    return 'VERT'

inspectfps()
