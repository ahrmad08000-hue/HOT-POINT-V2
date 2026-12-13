# S12 ambiances : fabrique les sons qui manquent aux packs du créateur (fiche TASKS/TS-ambiances.md, « Sons fabriqués »).
#   py -3.14 -I -B Tools/ambiances/synthese.py
# Méthodes de synthèse procédurale éprouvées (A. Farnell, « Designing Sound », MIT Press 2010 : ch. « Water », « Insects »,
# « Bells » ; synthèse modale des cloches d'après les partiels mesurés des cloches d'église : hum 0,5, prime 1, tierce 1,2,
# quinte 1,5, nominal 2 ; T. Rossing, « Science of Percussion Instruments ») :
#   - mer : bruit coloré mis en forme par spectrogramme (STFT) : chaque vague monte, se brise (aigus), puis le ressac lave la
#     plage (écume : souffle aigu qui ondule) ; période 7 à 12 s ; fond grave des vagues lointaines ;
#   - clapot du port : petites claques creuses (bruit filtré en bande, 80 à 200 ms) groupées par la houle (4 à 6 s) ;
#   - cigales (jour) : 30 chanteuses, bande 4 à 7 kHz, pulsations 4 à 9 par seconde, chants de 5 à 30 s ;
#   - grillons et grillon d'Italie (nuit) : trilles sinusoïdaux 4,3 à 5 kHz (grillon champêtre) et trille continu à 2,5 kHz ;
#   - cloche d'église : un coup (synthèse modale, battements lents) ; le code le répète pour sonner l'heure.
# Toutes les boucles finissent par un fondu de la fin dans le début (audio_outils.boucle_sans_coupure) ; sonie -23 LUFS.
# Les enregistrements réels demandés au créateur (DEMANDES-ASSETS.txt, partie S12) remplaceront ces sons s'il les fournit.
import math
import os
import sys

import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import audio_outils as A  # noqa: E402

RACINE = os.path.normpath(os.path.join(ICI, "..", ".."))
SORTIE = os.path.join(RACINE, "Saved", "Claude", "S12", "prets", "Synthese")
FE = 48000
N_FFT, PAS = 2048, 512


def istft(spectre, n):
    """Spectrogramme complexe [trames, bins] -> signal (fenêtre de Hann, recouvrement 75 %)."""
    fen = np.hanning(N_FFT)
    y = np.zeros(n + N_FFT)
    poids = np.zeros(n + N_FFT)
    trames = np.fft.irfft(spectre, N_FFT, axis=1) * fen
    for i in range(spectre.shape[0]):
        d = i * PAS
        y[d:d + N_FFT] += trames[i]
        poids[d:d + N_FFT] += fen * fen
    return (y / np.maximum(poids, 1e-6))[:n]


def bruit_forme(rng, amplitude):
    """Bruit de phase aléatoire dont le module suit `amplitude` [trames, bins]."""
    phase = rng.uniform(0, 2 * math.pi, amplitude.shape)
    return amplitude * np.exp(1j * phase)


def normaliser(x):
    x = x * (0.5 / max(1e-9, float(np.max(np.abs(x)))))       # d'abord à -6 dB de crête : la porte absolue (-70 LUFS) ne joue plus
    l = A.sonie_lufs(x, FE)
    g = -23.0 - l
    g = min(g, -1.0 - A.crete_db(x))
    return x * 10 ** (g / 20)


def ecrire(nom, x):
    os.makedirs(SORTIE, exist_ok=True)
    x = normaliser(x)
    A.ecrire_wav(os.path.join(SORTIE, nom + ".wav"), x, FE)
    print(f"{nom:26s} {len(x) / FE:6.1f} s  {A.sonie_lufs(x, FE):6.1f} LUFS  crête {A.crete_db(x):5.1f} dB")


def enveloppes_vagues(rng, n_trames, periode_min, periode_max, montee, lavage):
    """(force, brillance) par trame : une vague = montée concave, brisure, puis lavage qui décroît ; plusieurs se chevauchent."""
    dt = PAS / FE
    t = np.arange(n_trames) * dt
    force = np.zeros(n_trames)
    brillance = np.zeros(n_trames)
    debut = rng.uniform(0, periode_min)
    while debut < t[-1] + 5:
        taille = rng.uniform(0.55, 1.0)
        m = rng.uniform(*montee)
        l = rng.uniform(*lavage)
        u = t - debut
        avant = (u >= 0) & (u < m)
        apres = u >= m
        e = np.zeros(n_trames)
        e[avant] = (u[avant] / m) ** 2.2
        e[apres] = np.exp(-(u[apres] - m) / (l / 3.0))
        b = np.zeros(n_trames)
        b[apres] = np.exp(-(u[apres] - m) / 0.9)                 # la brisure est brillante, puis l'eau s'assourdit
        b[avant] = 0.25 * (u[avant] / m) ** 4
        force += taille * e
        brillance = np.maximum(brillance, taille * b)
        debut += rng.uniform(periode_min, periode_max)
    return force, brillance


def mer_ressac(graine, duree_s=96.0):
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    n_trames = n // PAS + 1
    f = np.fft.rfftfreq(N_FFT, 1 / FE)
    sortie = np.zeros((n, 2))
    commun_force, commun_brill = enveloppes_vagues(rng, n_trames, 7.0, 12.0, (1.2, 2.6), (3.0, 6.5))
    for canal in range(2):
        # chaque oreille entend la même houle et des brisures un peu décalées (la plage est large)
        decal = int(rng.uniform(0.1, 0.6) * FE / PAS)
        force = 0.75 * np.roll(commun_force, decal * canal) + 0.25 * enveloppes_vagues(rng, n_trames, 7, 12, (1.2, 2.6), (3, 6.5))[0]
        brill = np.roll(commun_brill, decal * canal)
        rose = 1 / np.sqrt(np.maximum(f, 20.0))                 # bruit rose
        coupure = 350.0 + 4200.0 * brill[:, None]
        passe_bas = 1 / np.sqrt(1 + (f[None, :] / coupure) ** 3)
        corps = force[:, None] * rose[None, :] * passe_bas
        # écume : souffle aigu et doux pendant le lavage (bulles qui éclatent), qui ondule lentement (15 valeurs par seconde,
        # interpolées : jamais de coupure d'une trame à l'autre, sinon on entend des crépitements)
        t_trames = np.arange(n_trames) * PAS / FE
        noeuds = np.arange(0.0, t_trames[-1] + 1.0, 1.0 / 15.0)
        ondule = np.interp(t_trames, noeuds, rng.uniform(0.55, 1.0, len(noeuds)))
        lavage = force * (1 - 0.7 * brill)
        bande_ecume = np.exp(-((np.log2(np.maximum(f, 1.0) / 5000.0)) ** 2) / 0.9) * rose
        ecume = 0.9 * (lavage * ondule)[:, None] * bande_ecume[None, :]
        # fond : vagues lointaines, grave et continu
        fond = 0.2 * (1 / np.maximum(f, 20.0))[None, :] * (f[None, :] < 500) * 6 * (0.8 + 0.2 * np.sin(np.arange(n_trames)[:, None] * PAS / FE * 0.3))
        sortie[:, canal] = istft(bruit_forme(rng, corps + ecume + fond), n)
    sortie = A.filtre_spectral(sortie, FE, lambda fr: 1 / np.sqrt(1 + (25.0 / np.maximum(fr, 1.0)) ** 4))
    return A.boucle_sans_coupure(sortie, FE, 6.0)


def mer_large(graine, duree_s=90.0):
    """La mer entendue de la ville : grondement continu des vagues (aigus perdus avec la distance)."""
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    n_trames = n // PAS + 1
    f = np.fft.rfftfreq(N_FFT, 1 / FE)
    sortie = np.zeros((n, 2))
    for canal in range(2):
        force = sum(enveloppes_vagues(rng, n_trames, 5.0, 9.0, (2.0, 3.5), (4.0, 8.0))[0] for _ in range(3)) / 3 + 0.35
        spectre = force[:, None] * (1 / np.maximum(f, 25.0))[None, :] / np.sqrt(1 + (f[None, :] / 700.0) ** 4)
        sortie[:, canal] = istft(bruit_forme(rng, spectre), n)
    return A.boucle_sans_coupure(sortie, FE, 6.0)


def port_clapot(graine, duree_s=80.0):
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    t = np.arange(n) / FE
    sortie = np.zeros((n, 2))
    houle = 0.5 + 0.5 * np.sin(2 * math.pi * t / 5.2 + 1.3) * np.sin(2 * math.pi * t / 13.7)
    for canal in range(2):
        y = np.zeros(n)
        temps = 0.0
        while temps < duree_s - 0.5:
            i = int(temps * FE)
            longueur = int(rng.uniform(0.08, 0.22) * FE)
            centre = rng.uniform(280.0, 950.0)
            bruit = rng.standard_normal(longueur)
            spectre = np.fft.rfft(bruit)
            fr = np.fft.rfftfreq(longueur, 1 / FE)
            spectre *= np.exp(-((np.log2(np.maximum(fr, 1) / centre)) ** 2) / 0.35)
            u = np.arange(longueur)
            attaque = np.minimum(1.0, u / (0.008 * FE)) ** 2                # 8 ms de montée : pas de clic
            relache = np.minimum(1.0, (longueur - 1 - u) / (0.025 * FE)) ** 2     # et 25 ms de fin : pas de coupure
            claque = np.fft.irfft(spectre, longueur) * attaque * relache * np.exp(-u / (0.05 * FE))
            claque *= rng.uniform(0.3, 1.0) * (0.25 + houle[i])
            y[i:i + longueur] += claque
            temps += rng.exponential(0.22) / (0.4 + houle[i])
        sortie[:, canal] = y
    # glouglou grave continu (l'eau qui remue sous le quai)
    n_trames = n // PAS + 1
    f = np.fft.rfftfreq(N_FFT, 1 / FE)
    fond = (0.4 + 0.6 * np.interp(np.arange(n_trames) * PAS, np.arange(n), houle))[:, None] * (1 / np.maximum(f, 30.0))[None, :] * (f[None, :] < 400) * 4
    for canal in range(2):
        sortie[:, canal] += 0.02 * istft(bruit_forme(rng, fond), n) / max(1e-9, np.std(istft(bruit_forme(rng, fond), n)))
    return A.boucle_sans_coupure(sortie, FE, 4.0)


def cigales(graine, duree_s=90.0):
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    t = np.arange(n) / FE
    sortie = np.zeros((n, 2))
    for _ in range(30):
        centre = rng.uniform(4200.0, 7200.0)
        distance = rng.uniform(0.15, 1.0) ** 2                 # quelques-unes proches, la plupart loin
        pan = rng.uniform(0.15, 0.85)
        rythme = rng.uniform(4.0, 9.0)
        cycle = rng.uniform(0.35, 0.65)
        # bruit en bande étroite autour de `centre`
        bruit = rng.standard_normal(n)
        spectre = np.fft.rfft(bruit)
        fr = np.fft.rfftfreq(n, 1 / FE)
        spectre *= np.exp(-((fr - centre) / (centre * 0.12)) ** 2) + 0.25 * np.exp(-((fr - 2 * centre) / (centre * 0.2)) ** 2)
        bande = np.fft.irfft(spectre, n)
        bande /= np.std(bande) + 1e-12
        # pulsations (claquement des cymbales) et périodes de chant / de silence
        phase = (t * rythme + rng.random()) % 1.0
        pulsation = np.clip((cycle - phase) / 0.08, 0, 1) * np.clip(phase / 0.02, 0, 1)
        pulsation = 0.35 + 0.65 * pulsation
        chant = np.zeros(n)
        temps = rng.uniform(-10, 5)
        while temps < duree_s:
            longueur = rng.uniform(5.0, 30.0)
            a, b = int(max(0.0, temps) * FE), int(min(duree_s, temps + longueur) * FE)
            if b > a:
                env = np.ones(b - a)
                m = min(int(0.6 * FE), (b - a) // 2)
                env[:m] = np.linspace(0, 1, m)
                env[-m:] = np.linspace(1, 0, m)
                chant[a:b] = env
            temps += longueur + rng.uniform(2.0, 10.0)
        y = bande * pulsation * chant * distance
        sortie[:, 0] += y * math.cos(pan * math.pi / 2)
        sortie[:, 1] += y * math.sin(pan * math.pi / 2)
    return A.boucle_sans_coupure(sortie, FE, 5.0)


def grillons(graine, duree_s=80.0):
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    t = np.arange(n) / FE
    sortie = np.zeros((n, 2))
    for _ in range(9):                                          # grillons champêtres : chirps de 3-4 impulsions
        f0 = rng.uniform(4300.0, 5000.0)
        distance = rng.uniform(0.2, 1.0) ** 2
        pan = rng.uniform(0.1, 0.9)
        chirps_par_s = rng.uniform(2.0, 3.6)
        y = np.zeros(n)
        temps = rng.uniform(0, 1)
        while temps < duree_s - 0.2:
            for k in range(rng.integers(3, 5)):
                d = int((temps + k * 0.033) * FE)
                L = int(0.018 * FE)
                if d + L >= n:
                    break
                u = np.arange(L) / FE
                env = np.sin(math.pi * u / u[-1]) ** 2
                y[d:d + L] += env * np.sin(2 * math.pi * f0 * u * (1 + 0.02 * u / u[-1]))
            temps += 1.0 / chirps_par_s * rng.uniform(0.9, 1.1)
            if rng.random() < 0.02:
                temps += rng.uniform(1.0, 4.0)                # une pause de temps en temps
        y *= distance
        sortie[:, 0] += y * math.cos(pan * math.pi / 2)
        sortie[:, 1] += y * math.sin(pan * math.pi / 2)
    for _ in range(4):                                          # grillons d'Italie : trille doux et continu
        f0 = rng.uniform(2300.0, 2800.0)
        pan = rng.uniform(0.2, 0.8)
        trille = 0.5 + 0.5 * np.sin(2 * math.pi * rng.uniform(40, 55) * t)
        lent = 0.6 + 0.4 * np.sin(2 * math.pi * t / rng.uniform(6, 14) + rng.random() * 6)
        y = 0.18 * np.sin(2 * math.pi * f0 * t) * trille ** 3 * lent
        sortie[:, 0] += y * math.cos(pan * math.pi / 2)
        sortie[:, 1] += y * math.sin(pan * math.pi / 2)
    return A.boucle_sans_coupure(sortie, FE, 4.0)


def cloche(graine, nominal_hz, duree_s=9.0):
    """Un coup de cloche d'église (synthèse modale : partiels relatifs au nominal, durées et battements de chaque mode)."""
    rng = np.random.default_rng(graine)
    n = int(duree_s * FE)
    t = np.arange(n) / FE
    # (rapport au nominal, amplitude, durée de décroissance en s)
    modes = [(0.25, 0.55, 7.5), (0.5, 0.45, 5.0), (0.6, 0.55, 3.8), (0.75, 0.25, 3.0), (1.0, 1.0, 2.6), (1.25, 0.3, 1.8),
             (1.5, 0.35, 1.4), (2.0, 0.25, 1.0), (2.5, 0.12, 0.7), (2.66, 0.1, 0.6), (3.0, 0.08, 0.5)]
    y = np.zeros(n)
    for rapport, amp, decroit in modes:
        f = nominal_hz * rapport * rng.uniform(0.997, 1.003)
        battement = rng.uniform(0.3, 1.6)
        y += amp * np.exp(-t / decroit) * np.sin(2 * math.pi * f * t + rng.random() * 6) \
            * (0.75 + 0.25 * np.cos(2 * math.pi * battement * t))
    choc = rng.standard_normal(int(0.012 * FE)) * np.exp(-np.arange(int(0.012 * FE)) / (0.002 * FE)) * 0.6
    y[:len(choc)] += choc
    y *= np.minimum(1.0, t / 0.002)
    stereo = np.stack([y, np.roll(y, int(0.0007 * FE))], axis=1)
    return A.fondus(stereo, FE, 0.0, 1.5)


def main():
    ecrire("A_Lit_Mer_Ressac_01", mer_ressac(101))
    ecrire("A_Lit_Mer_Ressac_02", mer_ressac(202))
    ecrire("A_Lit_Mer_Large", mer_large(303))
    ecrire("A_Lit_Port_Clapot", port_clapot(404))
    ecrire("A_Lit_Cigales", cigales(505))
    ecrire("A_Lit_Grillons", grillons(606))
    ecrire("A_Ponc_Cloche", cloche(700, 622.0))                 # la cloche de l'église (nominal 622 Hz : un ré dièse, cloche de village)


if __name__ == "__main__":
    main()
