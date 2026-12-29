"""Jeu a deux sur ce PC, sans image : un hote (HEBERGER) et un invite (REJOINDRE 127.0.0.1), par les memes chemins que
l'ecran titre. Ni ?game= ni reglage en plus sur la ligne de commande : c'est le reglage du projet qui est essaye.
Usage : python -I -B Tools/joueur/essai_deux.py   (journaux et verdict dans Saved/Claude/deux)
Deroule : l'hote heberge ; l'invite rejoint ; les deux lancent la partie ; l'hote quitte ; l'invite doit revenir a la case
de l'adresse avec un message."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Saved/Claude/deux'
EXEC = Path('C:/Users/Ahramd/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe')

COMMUN = r"""import unreal as u, time
ROLE = '@ROLE@'
debut = time.monotonic()
etape = 0
depuis = debut
def monde():
    return u.find_object(None, '/Game/VilleNeuve/L_VilleNeuve.L_VilleNeuve')
def dire(t):
    u.log('DEUX ' + ROLE + ' ' + str(int(time.monotonic() - debut)) + 's : ' + t)
def faire(m, c):
    dire('commande ' + c)
    u.SystemLibrary.execute_console_command(m, c)
def joueurs(m):
    return len(u.GameplayStatics.get_all_actors_of_class(m, u.PlayerState))
def corps(m):
    r = []
    for p in u.GameplayStatics.get_all_actors_of_class(m, u.Character):
        e = p.get_editor_property('player_state')
        if e:
            r.append(p.get_class().get_name() + ' de ' + str(e.get_player_name()))
    return r
def suivant():
    global etape, depuis
    etape += 1
    depuis = time.monotonic()
def ici():
    return time.monotonic() - depuis
"""

HOTE = r"""def tic(dt):
    m = monde()
    if not m:
        return
    if etape == 0 and ici() > 8:
        faire(m, 'HotPoint.Lanceur.Heberger'); suivant()
    elif etape == 1 and ici() > 5 and joueurs(m) >= 2:
        dire('deux joueurs chez l hote'); suivant()
    elif etape == 2 and ici() > 25:
        faire(m, 'HotPoint.Lobby.Demander pret 1'); suivant()
    elif etape == 3 and ici() > 60:
        dire('corps : ' + ' | '.join(corps(m))); faire(m, 'HotPoint.Partie.Etat'); suivant()
    elif etape == 4 and ici() > 5:
        dire('quitte'); faire(m, 'quit'); suivant()
    elif etape == 1 and ici() > 420:
        dire('personne n est venu'); faire(m, 'quit'); suivant()
u.register_slate_post_tick_callback(tic)
"""

INVITE = r"""def tic(dt):
    m = monde()
    if not m:
        return
    if etape == 0 and ici() > 8:
        faire(m, 'HotPoint.Lanceur.Rejoindre 127.0.0.1'); suivant()
    elif etape == 1 and ici() > 3 and joueurs(m) >= 2:
        dire('connecte, joueurs vus : ' + str(joueurs(m))); suivant()
    elif etape == 2 and ici() > 25:
        faire(m, 'HotPoint.Lobby.Demander pret 1'); suivant()
    elif etape == 3 and ici() > 55:
        dire('corps : ' + ' | '.join(corps(m))); suivant()
    elif etape == 4 and joueurs(m) < 2 and ici() > 5:
        dire('l hote est parti'); suivant()
    elif etape == 5 and ici() > 20:
        faire(m, 'HotPoint.Lanceur.Etat'); suivant()
    elif etape == 6 and ici() > 3:
        faire(m, 'quit'); suivant()
    elif etape in (1, 4) and ici() > 240:
        dire('abandon a l etape ' + str(etape)); faire(m, 'quit'); suivant(); suivant(); suivant(); suivant()
u.register_slate_post_tick_callback(tic)
"""


def lancer(role, corps, dossier):
    script = dossier / (role + '.py')
    script.write_text(COMMUN.replace('@ROLE@', role) + corps, encoding='utf-8')
    log = OUT / (role + '.log')
    log.unlink(missing_ok=True)
    args = [str(EXEC), str(ROOT / 'HotPoint.uproject'), '/Game/VilleNeuve/L_VilleNeuve', '-game', '-Titre', '-nullrhi', '-nosound',
            '-unattended', '-nosplash', '-windowed', '-asyncstaticmeshcompilation=0',
            '-dpcvars=Editor.AsyncStaticMeshCompilation=0', f'-ExecCmds=t.MaxFPS 30, py {script.as_posix()}', f'-abslog={log}']
    return subprocess.Popen(args, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS), log


def lire(log):
    return log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    # l'invité enregistre l'adresse tapée dans les réglages du joueur de ce PC : on les rend comme avant l'essai
    reglages = ROOT / 'Saved/Config/WindowsEditor/GameUserSettings.ini'
    avant = reglages.read_bytes() if reglages.exists() else None
    with tempfile.TemporaryDirectory(prefix='deux_') as d:
        dossier = Path(d)
        hote, log_h = lancer('hote', HOTE, dossier)
        invite = log_i = None
        limite = time.monotonic() + 900
        try:
            while time.monotonic() < limite and hote.poll() is None and not re.search(r'NetDriver.*listening on port', lire(log_h)):
                time.sleep(3)
            if re.search(r'NetDriver.*listening on port', lire(log_h)):
                invite, log_i = lancer('invite', INVITE, dossier)
            while time.monotonic() < limite and (hote.poll() is None or (invite and invite.poll() is None)):
                time.sleep(5)
        finally:
            for p in (hote, invite):
                if p and p.poll() is None:
                    p.kill()
        h, i = lire(log_h), lire(log_i) if log_i else ''
    if avant is not None:
        reglages.write_bytes(avant)
    for texte in (h, i):
        for l in texte.splitlines():
            if re.search(r'DEUX |LANCEUR : |listening on port|Join succeeded|Partie : .*joueurs|NetworkFailure|TravelFailure|LogHotPoint: Error|Fatal', l):
                print(l[30:230])
    criteres = {
        'hote ouvert aux autres': 'listening on port' in h,
        'invite accepte': 'Join succeeded' in h,
        'hote : deux joueurs': 'deux joueurs chez l hote' in h,
        'invite connecte': 'DEUX invite' in i and 'connecte, joueurs vus : 2' in i,
        'hote : deux corps du joueur actuel': bool(re.search(r'DEUX hote .*corps : BP_BaseCharacter_C.* \| BP_BaseCharacter_C', h)),
        'invite : son corps est le joueur actuel': bool(re.search(r'DEUX invite .*corps : .*BP_BaseCharacter_C', i)),
        'partie lancee a deux': bool(re.search(r'joueurs inscrits', h)) and ', 2 joueurs inscrits' in h,
        'depart de l hote : retour a la case adresse': 'connexion impossible ou perdue' in i and re.search(r'LANCEUR : etape 5 ', i) is not None,
    }
    for nom, ok in criteres.items():
        print(('OK    ' if ok else 'ECHEC ') + nom)
    sys.exit(0 if all(criteres.values()) else 1)


if __name__ == '__main__':
    main()
