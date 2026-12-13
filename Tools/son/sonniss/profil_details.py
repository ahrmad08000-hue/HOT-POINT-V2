"""Details pour quelques candidats (enveloppes fines, attaques, sifflet, frequence d'un bourdon).
Usage : python -I profil_details.py <partie>"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from outils import *

partie = sys.argv[1] if len(sys.argv) > 1 else "tout"


def ligne_env(x, pas, t0=0.0, t1=None, par_ligne=40):
    e = enveloppe(x, pas)
    d = [int(round(db(v))) for v in e]
    i0 = int(t0 / pas)
    i1 = len(d) if t1 is None else int(t1 / pas)
    for k in range(i0, i1, par_ligne):
        print("   %7.2f s : %s" % (k * pas, " ".join("%d" % v for v in d[k:min(k + par_ligne, i1)])))


def evenements(ch, seuil, dmin, x, maxi=60):
    evts, total = silencedetect(ch, seuil, dmin)
    for d, f in evts[:maxi]:
        seg = x[int(d * SR): int(f * SR)]
        if len(seg) < 10:
            continue
        g, b, m, a, ta = parts_spectre(seg)
        print("     evt %8.3f -> %8.3f (%.3f s) crete %.1f moyen %.1f | g %.0f b %.0f m %.0f a %.0f ta %.0f"
              % (d, f, f - d, db(np.max(np.abs(seg))), db(np.sqrt(np.mean(seg ** 2))), g, b, m, a, ta))
    print("     %d evenements" % len(evts))
    return evts


def bande(x, f0, f1):
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1.0 / SR)
    X[(f < f0) | (f > f1)] = 0
    return np.fft.irfft(X, len(x))


if partie in ("cloches", "tout"):
    ch = trouver("Church Bells", "Near Distance")
    x = decoder(ch, 1)
    print("== cloches proches, enveloppe 0,25 s (0 a 46 s)")
    ligne_env(x, 0.25, 0, 46)
    # attaques : hausse brusque de l'enveloppe 20 ms
    e = enveloppe(x, 0.02)
    d = np.array([db(v) for v in e])
    att = [k * 0.02 for k in range(3, len(d)) if d[k] - d[k - 2] > 6 and d[k] > -32]
    fus = []
    for t in att:
        if not fus or t - fus[-1] > 0.15:
            fus.append(t)
    print("   coups (hausse > 6 dB en 40 ms) :", " ".join("%.2f" % t for t in fus))
    ch = trouver("Church Bells", "Far Distance")
    x = decoder(ch, 1)
    print("== cloches lointaines : niveau par 2 s, bande 400-3000 Hz puis bande 3000-12000 Hz")
    ligne_env(bande(x, 400, 3000), 2.0)
    ligne_env(bande(x, 3000, 12000), 2.0)
    ligne_env(bande(x, 20, 400), 2.0)

if partie in ("souffle", "tout"):
    ch = trouver("Vox Hominis", "Panting")
    x = decoder(ch, 1)
    print("== souffle, enveloppe 25 ms")
    ligne_env(x, 0.025)
    evenements(ch, -50.0, 0.04, x)

if partie in ("sifflet", "tout"):
    ch = trouver("Transit Tunes", "Whistle")
    x = decoder(ch, 1)
    print("== quai de gare : recherche d'un son etroit entre 1,5 et 6 kHz (tranches de 50 ms)")
    N = 2400
    nb = len(x) // N
    f = np.fft.rfftfreq(N, 1.0 / SR)
    sel = (f >= 1500) & (f <= 6000)
    res = []
    for k in range(nb):
        s = np.abs(np.fft.rfft(x[k * N:(k + 1) * N] * np.hanning(N))) ** 2
        tot = s[f >= 100].sum() + 1e-20
        sb = s[sel]
        i = int(np.argmax(sb))
        pic = sb[max(0, i - 3): i + 4].sum()
        res.append((k * N / SR, 10 * np.log10(pic + 1e-20), pic / tot, f[sel][i]))
    forts = [r for r in res if r[2] > 0.5]
    print("   tranches ou un pic etroit porte plus de 50 %% de l'energie : %d" % len(forts))
    grp = []
    for r in forts:
        if grp and r[0] - grp[-1][-1][0] < 0.3:
            grp[-1].append(r)
        else:
            grp.append([r])
    for g in grp:
        print("     %.2f -> %.2f s  niveau max %.1f dB  frequence %.0f a %.0f Hz  (%d tranches)" % (
            g[0][0], g[-1][0] + 0.05, max(r[1] for r in g), min(r[3] for r in g), max(r[3] for r in g), len(g)))
    print("   enveloppe 0,5 s, 85 a 100 s :")
    ligne_env(x, 0.5, 85, 100)

if partie in ("artifice", "tout"):
    for bibli, mot, seuil in [("Fireworks FX", "powerful explosions", -40.0), ("Fireworks Ambience", "Distant Fireworks", -36.0),
                              ("Melee Weapons", "WHIP", -45.0)]:
        ch = trouver(bibli, mot)
        x = decoder(ch, 1)
        print("== %s (seuil %.0f dB)" % (os.path.basename(ch)[:60], seuil))
        evenements(ch, seuil, 0.15, x)
    ch = trouver("Melee Weapons", "WHIP")
    x = decoder(ch, 1)
    ligne_env(x, 0.01)

if partie in ("papier", "tout"):
    for bibli, mot in [("Paper Foley", "Newspaper"), ("Car Foley", "FAN SPEED DIAL"), ("Antique Typewriter", "Carriage Movement"),
                       ("Antique Telephone", "Rotary Dial"), ("Velcro", "VelcroSqueeze")]:
        ch = trouver(bibli, mot)
        x = decoder(ch, 1)
        print("== %s : enveloppe 10 ms" % os.path.basename(ch)[:60])
        ligne_env(x, 0.01, par_ligne=50)
        # attaques dans la bande 2-12 kHz
        xb = bande(x, 2000, 12000)
        e = enveloppe(xb, 0.002)
        d = np.array([db(v) for v in e])
        pics = [k for k in range(2, len(d) - 2) if d[k] > d[k - 1] and d[k] >= d[k + 1] and d[k] - min(d[k - 2], d[k + 2]) > 6
                and d[k] > d.max() - 30]
        ts = np.array(pics) * 0.002
        if len(ts) > 2:
            ecarts = np.diff(ts)
            print("   %d clics (bande 2-12 kHz) ; ecart median %.1f ms ; de %.3f a %.3f s" % (
                len(ts), 1000 * np.median(ecarts), ts[0], ts[-1]))

if partie in ("pas", "tout"):
    for mot in ("FFG002", "FFW003"):
        ch = trouver("Flip Flops", mot)
        x = decoder(ch, 1)
        e = enveloppe(x, 0.005)
        fond = db(np.percentile(e, 10))
        print("== %s fond %.1f dB" % (mot, fond))
        evenements(ch, -38.0, 0.08, x, maxi=30)

if partie in ("coups", "tout"):
    ch = trouver("Melee Weapons", "SWING IMPACTS")
    x = decoder(ch, 1)
    print("== coups sourds (melee) : 3 premiers evenements, enveloppe 10 ms")
    for t0 in (0.0, 3.0, 6.05):
        ligne_env(x, 0.01, t0, t0 + 1.2, par_ligne=60)
        seg = x[int(t0 * SR): int((t0 + 1.2) * SR)]
        k = int(np.argmax(np.abs(seg)))
        print("     crete a %.3f s" % (t0 + k / SR))
    ch = trouver("Haunting Ambiences Vol. 3", "Wooden Hit")
    x = decoder(ch, 1)
    print("== coups de bois (horreur)")
    evenements(ch, -40.0, 0.3, x, maxi=40)
    ch = trouver("Melee Weapons", "METAL SWING HIT")
    x = decoder(ch, 1)
    print("== metal swing hit, enveloppe 10 ms")
    ligne_env(x, 0.01, par_ligne=60)

if partie in ("bourdon", "tout"):
    for bibli, mot in [("East Coast America", "Electricity Hum"), ("Fridge Hums", "Deep Fridge"), ("Fridge Hums", "Rhythmic"),
                       ("InMotionAudio - Arc", "Buzz27"), ("Basic Transportation", "BOATMotr")]:
        ch = trouver(bibli, mot)
        x = decoder(ch, 1)
        n = min(len(x), SR * 20)
        seg = x[len(x) // 2 - n // 2: len(x) // 2 + n // 2]
        s = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
        f = np.fft.rfftfreq(len(seg), 1.0 / SR)
        tot = s[f >= 20].sum()
        ordre = np.argsort(s)[::-1]
        pics = []
        for i in ordre:
            if f[i] < 20:
                continue
            if all(abs(f[i] - p[0]) > 3 for p in pics):
                pics.append((f[i], 100 * s[max(0, i - 4): i + 5].sum() / tot))
            if len(pics) >= 8:
                break
        g, b, m, a, ta = parts_spectre(seg)
        print("== %s | g %.0f b %.0f m %.0f a %.0f ta %.0f" % (os.path.basename(ch)[:60], g, b, m, a, ta))
        print("   pics : " + "  ".join("%.1f Hz (%.0f %%)" % p for p in pics))
        if "Rhythmic" in mot:
            ligne_env(x, 1.0)
