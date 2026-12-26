"""S9 (carte), 13/11 soir : plan d'une page de la nouvelle ville (consigne §18 du chef) : la ville des 8 images du créateur,
1,5 km², basse (3 à 6 niveaux). Écrit plan_neuf.html (carte en SVG + repères des images + gardé / retiré) ; la photo PNG est
faite par Chrome sans écran (voir faire_png.ps1).

Repère : celui de la ville neuve (x vers le nord, y vers l'est, en mètres), pour que la reconstruction suive ce plan.
"""
import csv
import json
import math
import os
import random

ICI = os.path.dirname(os.path.abspath(__file__))
R = r"D:\Hot Point\HotPoint\Data\VilleNeuve"
IMG = "file:///D:/Hot%20Point/HotPoint/Saved/Claude/Style/references_createur_1311/"


def lire(n):
    return list(csv.DictReader(open(os.path.join(R, n), encoding="utf-8")))


def pts(s):
    return [tuple(float(v) for v in p.split(":")) for p in s.split("|") if p]


def aire_km2(ps):
    s = 0.0
    for (x1, y1), (x2, y2) in zip(ps, ps[1:] + ps[:1]):
        s += x1 * y2 - x2 * y1
    return abs(s) / 2 / 1e6


# ---- cadre de la carte -------------------------------------------------------------------------------------------------
X0, X1 = -960.0, 240.0          # sud, nord
Y0, Y1 = -770.0, 1010.0         # ouest, est
LARG = 1290.0
E = LARG / (Y1 - Y0)
HAUT = (X1 - X0) * E


def P(x, y):
    return ((y - Y0) * E, (X1 - x) * E)


def chemin(ps, ferme=False):
    d = "M" + " L".join(f"{P(x, y)[0]:.1f},{P(x, y)[1]:.1f}" for x, y in ps)
    return d + (" Z" if ferme else "")


def attrs(a):
    return " ".join(f'{k.rstrip("_").replace("_", "-")}="{v}"' for k, v in a.items())


def poly(ps, **a):
    return f'<path d="{chemin(ps, True)}" {attrs(a)}/>'


def ligne(ps, **a):
    return f'<path d="{chemin(ps)}" fill="none" {attrs(a)}/>'


def texte(x, y, t, taille=13, poids="700", couleur="#2b2118", ancre="middle", halo=True, style=""):
    sx, sy = P(x, y)
    h = 'paint-order="stroke" stroke="#fffaf0" stroke-width="3.5" stroke-linejoin="round"' if halo else ""
    return (f'<text x="{sx:.1f}" y="{sy:.1f}" font-size="{taille}" font-weight="{poids}" fill="{couleur}" '
            f'text-anchor="{ancre}" {h} style="{style}">{t}</text>')


# ---- la ville d'aujourd'hui (ce qu'on garde) ---------------------------------------------------------------------------
rel = {l["Name"]: l for l in lire("Relief.csv")}
MER = pts(rel["MER"]["polygone"])
ANCIEN_CONTOUR = pts(rel["CONTOUR"]["polygone"])
Q = {q["Name"]: pts(q["polygone"]) for q in lire("Quartiers.csv")}
G = json.load(open(os.path.join(R, "Graphe_VilleNeuve.json"), encoding="utf-8"))
T = {t["nom"]: [(p[0], p[1]) for p in t["points"]] for t in G["troncons"]}
LARGEUR = {}
for a in G["aretes"]:
    LARGEUR[a["troncon"]] = a["largeur"]
BAT = lire("Batiments_VilleNeuve.csv")

# ---- la ville neuve (1,5 km²) ------------------------------------------------------------------------------------------
CONTOUR = [(130, -600), (155, -330), (125, -60), (110, 250), (95, 600), (50, 870), (-60, 960), (-870, 960), (-850, 700),
           (-835, 300), (-905, -30), (-905, -100), (-800, -360), (-600, -600), (-470, -700), (-120, -715), (50, -680)]
AIRE = aire_km2(CONTOUR)
AIRE_ANCIENNE = aire_km2(ANCIEN_CONTOUR)

COLLINE = (70.0, -500.0)           # sommet de la colline : la basilique (38 m de colline + l'édifice, vue de partout)
VIEILLE_VILLE = [(-182, -624), (-108, -400), (-150, -215), (-75, -212), (28, -172), (127, -85), (140, -200), (60, -330),
                 (0, -420), (-40, -560), (-100, -690)]
FAUB_NORD = [(-292, 268), (-224, 292), (-75, 295), (23, 254), (99, 178), (110, 250), (98, 690), (-292, 690)]
GARE = [(-60, 380), (98, 380), (95, 670), (-60, 670)]
FAUB_SUD = [(-328, 252), (-410, 165), (-509, 125), (-655, 140), (-668, 660), (-430, 690), (-328, 690)]
PORT = [(-690, 705), (-360, 745), (-330, 955), (-860, 955), (-850, 760), (-740, 700)]
PARC_ARC = [(-255, 760), (-120, 745), (-110, 945), (-300, 950), (-335, 790)]
CAMPAGNE = [(-60, 720), (90, 720), (50, 870), (-60, 945), (-100, 945), (-100, 740)]
MARINA = [(-700, -330), (-700, -40), (-760, -15), (-905, -30), (-905, -100), (-800, -360)]
PLAGE = Q["PLAGE"]
ILE = T["ILE_OUEST"] + T["ILE_EST"][::-1]
AVENUE = [(-310, 242), (-310, 680)]
PLACE_ARC = (-310.0, 720.0)
PONTS = [("Pont de Pierre", "AV_ILE_SUD"), ("Pont Neuf", "AV_ILE_MILIEU"), ("Pont des Halles", "AV_ILE_NORD"),
         ("Pont de l'Embouchure", "PONT_EMBOUCHURE")]


def dans(p, poly_):
    x, y = p
    c = False
    for (x1, y1), (x2, y2) in zip(poly_, poly_[1:] + poly_[:1]):
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            c = not c
    return c


def rect_bat(b):
    x, y, L, Pr, la = (float(b["x_m"]), float(b["y_m"]), float(b["longueur_m"]), float(b["profondeur_m"]),
                       math.radians(float(b["lacet_deg"])))
    f = (math.cos(la), math.sin(la))
    a_ = (-f[1], f[0])
    return [(x + a_[0] * u * L / 2 + f[0] * v * Pr / 2, y + a_[1] * u * L / 2 + f[1] * v * Pr / 2)
            for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]


def ilots(zone, pas_x, pas_y, angle_deg, alea, marge=0.25, couleur="#c99b6d", rue=12.0, sauf=None):
    """Îlots schématiques (zones neuves) : une grille tournée, gardée dans la zone."""
    o = []
    xs = [p[0] for p in zone]
    ys = [p[1] for p in zone]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    ang = math.radians(angle_deg)
    ca, sa = math.cos(ang), math.sin(ang)
    n = int(max(max(xs) - min(xs), max(ys) - min(ys)) / min(pas_x, pas_y)) + 2
    for i in range(-n, n + 1):
        for j in range(-n, n + 1):
            u, v = i * pas_x, j * pas_y
            c = (cx + u * ca - v * sa, cy + u * sa + v * ca)
            hx, hy = (pas_x - rue) / 2, (pas_y - rue) / 2
            coins = [(c[0] + du * ca - dv * sa, c[1] + du * sa + dv * ca) for du, dv in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy))]
            if sauf and any(dans(k, sauf) for k in coins):
                continue
            if all(dans(k, zone) for k in coins) and alea.random() > marge * 0.3:
                o.append(poly(coins, fill=couleur, stroke="#8a6a4c", stroke_width=0.6, opacity=0.9))
    return o


# ---- icônes ----------------------------------------------------------------------------------------------------------
def basilique(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<rect x="-26" y="-14" width="52" height="20" fill="#f3ead9" stroke="#5b4630" stroke-width="1.3"/>
<rect x="-30" y="-36" width="11" height="42" fill="#f3ead9" stroke="#5b4630" stroke-width="1.3"/>
<rect x="19" y="-36" width="11" height="42" fill="#f3ead9" stroke="#5b4630" stroke-width="1.3"/>
<path d="M-30,-36 L-24.5,-46 L-19,-36 Z M19,-36 L24.5,-46 L30,-36 Z" fill="#c9a24a" stroke="#5b4630" stroke-width="1"/>
<path d="M-12,-14 A12,12 0 0 1 12,-14 Z" fill="#d9b25c" stroke="#5b4630" stroke-width="1.2"/>
<rect x="-1" y="-34" width="2" height="8" fill="#5b4630"/>
<path d="M-6,6 L-6,-4 A6,6 0 0 1 6,-4 L6,6 Z" fill="#7d5a3a"/></g>'''


def arc(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-17,10 L-17,-16 L17,-16 L17,10 L7,10 L7,-2 A7,7 0 0 0 -7,-2 L-7,10 Z" fill="#f3ead9" stroke="#5b4630" stroke-width="1.4"/>
<rect x="-19" y="-21" width="38" height="5" fill="#e6d6b8" stroke="#5b4630" stroke-width="1.2"/></g>'''


def gare_icone(x, y, s=1.0):
    sx, sy = P(x, y)
    nerv = "".join(f'<path d="M{-30 + 7.5 * k},6 L{-30 + 7.5 * k},-6" stroke="#4a6b80" stroke-width="0.8"/>' for k in range(1, 8))
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-32,8 L-32,-4 Q0,-30 32,-4 L32,8 Z" fill="#cfe6f2" stroke="#3d5566" stroke-width="1.4"/>{nerv}
<rect x="-34" y="7" width="68" height="6" fill="#f3ead9" stroke="#5b4630" stroke-width="1"/>
<circle cx="0" cy="-6" r="4" fill="#fff" stroke="#3d5566" stroke-width="1"/></g>'''


def halle(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-28,8 L-28,-6 L-18,-18 L18,-18 L28,-6 L28,8 Z" fill="#9fd0b0" stroke="#2f6b4b" stroke-width="1.4"/>
<path d="M-18,-18 L-18,8 M-6,-18 L-6,8 M6,-18 L6,8 M18,-18 L18,8" stroke="#2f6b4b" stroke-width="1"/>
<rect x="-10" y="-26" width="20" height="8" fill="#9fd0b0" stroke="#2f6b4b" stroke-width="1.2"/></g>'''


def grue(x, y, s=1.0, sens=1):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s * sens},{s})">
<path d="M-8,10 L-8,-18 M8,10 L8,-18 M-8,-4 L8,-4 M-12,-18 L26,-18 L26,-14 L-12,-14 Z" stroke="#c0392b" stroke-width="2.4" fill="#e67e22"/>
<path d="M20,-14 L20,0" stroke="#333" stroke-width="1"/><rect x="17" y="0" width="6" height="4" fill="#333"/></g>'''


def phare(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-5,10 L-3,-16 L3,-16 L5,10 Z" fill="#fff" stroke="#5b4630" stroke-width="1.2"/>
<path d="M-4.3,0 L4.3,0 L4.6,4 L-4.6,4 Z M-3.5,-10 L3.5,-10 L3.8,-6 L-3.8,-6 Z" fill="#c0392b"/>
<rect x="-4" y="-21" width="8" height="5" fill="#f7d26a" stroke="#5b4630" stroke-width="1"/>
<path d="M4,-19 L16,-23 L16,-15 Z" fill="#f7d26a" opacity="0.7"/></g>'''


def eolienne(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M0,14 L0,-10" stroke="#fff" stroke-width="2.2"/><path d="M0,14 L0,-10" stroke="#7a8a96" stroke-width="0.6"/>
<path d="M0,-10 L-2,-26 L2,-26 Z M0,-10 L13,-3 L11,0 Z M0,-10 L-13,-3 L-11,0 Z" fill="#fff" stroke="#7a8a96" stroke-width="0.6"/></g>'''


def chateau_eau(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-3,12 L-2,-4 L2,-4 L3,12 Z" fill="#e8e1d2" stroke="#666" stroke-width="0.8"/>
<ellipse cx="0" cy="-8" rx="9" ry="6" fill="#e8e1d2" stroke="#666" stroke-width="0.9"/></g>'''


def eglise(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<rect x="-9" y="-4" width="16" height="10" fill="#f3ead9" stroke="#5b4630" stroke-width="0.9"/>
<path d="M-13,6 L-13,-10 L-9,-18 L-5,-10 L-5,6 Z" fill="#f3ead9" stroke="#5b4630" stroke-width="0.9"/>
<path d="M-9,-4 L-1,-10 L7,-4" fill="#b5523b" stroke="#5b4630" stroke-width="0.8"/></g>'''


def yacht(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-16,2 L14,2 L10,8 L-13,8 Z" fill="#fff" stroke="#34495e" stroke-width="1"/>
<path d="M-9,2 L-7,-4 L6,-4 L9,2 Z" fill="#dfe8ee" stroke="#34495e" stroke-width="0.8"/></g>'''


def bateau(x, y, s=1.0):
    sx, sy = P(x, y)
    return f'''<g transform="translate({sx:.1f},{sy:.1f}) scale({s})">
<path d="M-30,0 L28,0 L22,9 L-28,9 Z" fill="#8e2b2b" stroke="#3a1a1a" stroke-width="1"/>
<rect x="-24" y="-7" width="10" height="7" fill="#2e5e9e"/><rect x="-13" y="-7" width="10" height="7" fill="#d9822b"/>
<rect x="-2" y="-7" width="10" height="7" fill="#3f7f4a"/><rect x="14" y="-12" width="9" height="12" fill="#f3ead9" stroke="#3a1a1a" stroke-width="0.7"/></g>'''


def marque(x, y, n):
    sx, sy = P(x, y)
    return (f'<g transform="translate({sx:.1f},{sy:.1f})"><circle r="11" fill="#d35400" stroke="#fff" stroke-width="2.2"/>'
            f'<text y="4.5" font-size="13" font-weight="800" fill="#fff" text-anchor="middle">{n}</text></g>')


def lieu(x, y, lettre, couleur, titre):
    sx, sy = P(x, y)
    return (f'<g transform="translate({sx:.1f},{sy:.1f})"><title>{titre}</title><rect x="-8" y="-8" width="16" height="16" rx="4" '
            f'fill="{couleur}" stroke="#fff" stroke-width="1.6"/><text y="4" font-size="10.5" font-weight="800" fill="#fff" '
            f'text-anchor="middle">{lettre}</text></g>')


# ---- la carte --------------------------------------------------------------------------------------------------------
def carte():
    alea = random.Random(1311)
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{LARG:.0f}" height="{HAUT:.0f}" viewBox="0 0 {LARG:.0f} {HAUT:.0f}" '
         f'font-family="Segoe UI, Arial, sans-serif">',
         '<defs><pattern id="vignes" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(28)">'
         '<rect width="9" height="9" fill="#bcd48a"/><path d="M0,4.5 L9,4.5" stroke="#6f8f3e" stroke-width="2.4" stroke-dasharray="2.2 1.4"/></pattern>'
         '<pattern id="pave" width="6" height="6" patternUnits="userSpaceOnUse"><rect width="6" height="6" fill="#e3b98c"/>'
         '<circle cx="3" cy="3" r="1.1" fill="#c99a6a"/></pattern>'
         '<pattern id="retire" width="10" height="10" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">'
         '<path d="M0,5 L10,5" stroke="#c0392b" stroke-width="1.6" opacity="0.55"/></pattern>'
         '<radialGradient id="colline" cx="50%" cy="50%" r="50%"><stop offset="0" stop-color="#8fbf68"/>'
         '<stop offset="0.7" stop-color="#a9cf82"/><stop offset="1" stop-color="#a9cf82" stop-opacity="0"/></radialGradient>'
         '<linearGradient id="mer" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#6ec1e4"/><stop offset="1" stop-color="#3b8fc4"/></linearGradient>'
         '<clipPath id="cadre"><rect width="100%" height="100%"/></clipPath></defs>',
         f'<rect width="{LARG:.0f}" height="{HAUT:.0f}" fill="#b9d58f"/>']
    # campagne autour (décor, hors de la carte) : vignes au nord-est, bois au nord-ouest
    o.append(poly([(260, 200), (260, 1040), (-200, 1040), (-150, 980), (60, 900), (120, 620), (140, 250)], fill="url(#vignes)"))
    for _ in range(140):
        x, y = alea.uniform(120, 250), alea.uniform(-800, 200)
        if not dans((x, y), CONTOUR):
            sx, sy = P(x, y)
            o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{alea.uniform(4, 8):.1f}" fill="#6f9e4f" opacity="0.8"/>')
    # zone de jeu
    o.append(poly(CONTOUR, fill="#f1e7d3", stroke="none"))
    # colline (relief)
    cx, cy = P(*COLLINE)
    for r, op in ((215, 0.55), (165, 0.6), (115, 0.65), (65, 0.7)):
        o.append(f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{r * E * 1.15:.1f}" ry="{r * E * 0.85:.1f}" fill="#9cc77a" '
                 f'fill-opacity="{op * 0.6:.2f}" stroke="#6f9e4f" stroke-width="0.8" stroke-opacity="0.6"/>')
    # zones
    zones = [(FAUB_SUD, "#f6dcc0"), (FAUB_NORD, "#f6dcc0"), (GARE, "#dfe4ea"), (PORT, "#cfd3d8"), (PARC_ARC, "#a9cf82"),
             (CAMPAGNE, "url(#vignes)"), (Q["CENTRE"], "#f2c9a0"), (VIEILLE_VILLE, "url(#pave)"), (PLAGE, "#f5e2a0"),
             ]
    for z, c in zones:
        o.append(poly(z, fill=c, stroke="#fffaf0", stroke_width=1.2))
    o.append(poly(MER, fill="url(#mer)"))
    # promenade du bord de mer, avec ses palmiers (image 8)
    for k in range(24):
        y = 140 + k * 22
        sx, sy = P(-700 - (y - 140) * 0.02, y)
        o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="2.8" fill="#3f8f4f"/>')
    # fleuve : de la campagne au nord jusqu'à la mer, quais de pierre
    fl = lire("Fleuve.csv")[0]
    eau = [(300, 0)] + T["QUAI_OUEST"] + [(-780, -62), (-780, 112)] + T["QUAI_EST"][::-1] + [(300, 160)]
    o.append(poly(eau, fill="#5fb0dc", stroke="#d8c7a6", stroke_width=3))
    o.append(poly(ILE, fill="#f2d2a2", stroke="#d8c7a6", stroke_width=2.5))
    # îlots : gardés (bâtiments actuels du centre et du port) et neufs (schéma)
    for b in BAT:
        q = b["quartier"]
        if q in ("CENTRE", "PORT", "PORT_NORD", "PLAGE"):
            r_ = rect_bat(b)
            if dans((float(b["x_m"]), float(b["y_m"])), CONTOUR) and not dans((float(b["x_m"]), float(b["y_m"])), VIEILLE_VILLE):
                o.append(poly(r_, fill="#c98f5a" if q == "CENTRE" else "#9aa3ad", stroke="#7a5536" if q == "CENTRE" else "#5d6670",
                              stroke_width=0.5))
    o += ilots(FAUB_SUD, 70, 80, 0, alea)
    o += ilots(FAUB_NORD, 60, 70, 0, alea, sauf=GARE)
    o += ilots(ILE, 45, 55, 8, alea, couleur="#d8a36a")
    o += ilots(VIEILLE_VILLE, 38, 46, 22, alea, couleur="#b97f4c")
    o += ilots(PORT, 55, 30, 0, alea, couleur="#8e98a3")
    # routes gardées (le grand anneau du bord de mer, les quais, les ponts, les rues du centre et du port)
    garder = ["CORNICHE", "PONT_EMBOUCHURE", "BLVD_PORT", "BLVD_PORT_VIRAGE", "QUAI_PORT", "QUAI_OUEST", "QUAI_EST",
              "AV_ILE_SUD_PONT_OUEST", "AV_ILE_SUD", "AV_ILE_SUD_PONT_EST", "AV_ILE_MILIEU_PONT_OUEST", "AV_ILE_MILIEU",
              "AV_ILE_MILIEU_PONT_EST", "AV_ILE_NORD_PONT_OUEST", "AV_ILE_NORD", "AV_ILE_NORD_PONT_EST", "ILE_OUEST", "ILE_EST",
              "AV_CENTRE_NORD", "AV_COMMERCES_EST", "AV_PORT_NORD"] + [n for n in T if n.startswith(("CENTRE_", "PORT_"))]
    for n in garder:
        ps = [p for p in T[n] if dans(p, CONTOUR) or n.startswith(("QUAI", "PONT", "CORNICHE", "BLVD"))]
        if len(ps) < 2:
            continue
        w = LARGEUR.get(n, 20) * E * 0.62
        o.append(ligne(ps, stroke="#8d7a63", stroke_width=f"{w + 1.6:.1f}", stroke_linecap="round", stroke_linejoin="round"))
        o.append(ligne(ps, stroke="#fffaf0", stroke_width=f"{w:.1f}", stroke_linecap="round", stroke_linejoin="round"))
    # routes neuves : la grande avenue de l'Arc, le boulevard de la gare, les rues des faubourgs, la route de campagne
    neuves = [(AVENUE, 45), ([(-310, 720), (-180, 718), (-60, 712), (98, 705)], 36), ([(-60, 712), (-20, 820), (35, 880), (60, 960)], 20),
              ([(-200, 293), (-200, 690)], 20), ([(-110, 295), (-110, 690)], 20), ([(-292, 420), (-75, 420)], 20),
              ([(-292, 560), (-75, 560)], 20), ([(-75, 300), (-75, 700)], 26), ([(20, 258), (20, 380)], 20),
              ([(-560, 132), (-560, 680)], 20), ([(-450, 160), (-450, 690)], 20), ([(-662, 300), (-328, 300)], 20),
              ([(-665, 430), (-328, 430)], 20), ([(-667, 560), (-328, 560)], 20), ([(-328, 690), (-310, 720), (-680, 690)], 30),
              ([(-310, 720), (-330, 955)], 30)]
    for ps, w in neuves:
        o.append(ligne(ps, stroke="#8d7a63", stroke_width=f"{w * E * 0.62 + 1.6:.1f}", stroke_linecap="round", stroke_linejoin="round"))
        o.append(ligne(ps, stroke="#fffaf0", stroke_width=f"{w * E * 0.62:.1f}", stroke_linecap="round", stroke_linejoin="round"))
    # tram et platanes de l'avenue
    o.append(ligne(AVENUE, stroke="#3d8bd0", stroke_width="1.6", stroke_dasharray="5 3"))
    for k in range(0, 23):
        y = 255 + k * 20
        for dx in (-19, 19):
            sx, sy = P(-310 + dx, y)
            o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="2.6" fill="#4f8f3a"/>')
    # ruelles pavées de la vieille ville : elles montent des quais vers la basilique, avec des escaliers
    montees = [[(-75, -215), (-30, -300), (15, -380), (45, -450), (70, -490)],
               [(40, -178), (85, -255), (105, -345), (95, -440), (85, -480)],
               [(-140, -300), (-90, -380), (-40, -470), (20, -540), (60, -520)],
               [(-165, -575), (-100, -620), (-30, -640), (30, -600), (65, -530)]]
    for m in montees:
        o.append(ligne(m, stroke="#8d7a63", stroke_width="6.2", stroke_linecap="round", stroke_linejoin="round"))
        o.append(ligne(m, stroke="#f3dcc0", stroke_width="4.6", stroke_linecap="round", stroke_linejoin="round"))
    o.append(ligne([(-110, -260), (-55, -290), (-10, -320)], stroke="#7a5536", stroke_width="2", stroke_dasharray="2 2"))
    o.append(ligne([(-20, -560), (25, -565), (50, -560)], stroke="#7a5536", stroke_width="2", stroke_dasharray="2 2"))
    # voies ferrées de la gare (elles sortent au nord, vers la campagne)
    for dy in (-30, -10, 10, 30):
        o.append(ligne([(-10, 515 + dy), (95, 515 + dy), (260, 540 + dy)], stroke="#6b6b6b", stroke_width="2.2"))
        o.append(ligne([(-10, 515 + dy), (95, 515 + dy), (260, 540 + dy)], stroke="#fff", stroke_width="0.7", stroke_dasharray="2 3"))
    # place de l'Arc
    sx, sy = P(*PLACE_ARC)
    o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{40 * E:.1f}" fill="#fffaf0" stroke="#8d7a63" stroke-width="1.6"/>')
    o.append(f'<circle cx="{sx:.1f}" cy="{sy:.1f}" r="{18 * E:.1f}" fill="#a9cf82"/>')
    # pontons de la marina
    for k in range(5):
        y = -300 + k * 55
        o.append(ligne([(-735, y), (-800, y + 5)], stroke="#8b6b45", stroke_width="2.4"))
        for j in range(3):
            o.append(yacht(-760 - j * 15, y + 14, 0.38))
    o.append(yacht(-805, -72, 0.75))
    # ponts de pierre (arches)
    for nom, tr in PONTS:
        ps = T[tr]
        a, b = ps[0], ps[-1]
        o.append(ligne([a, b], stroke="#7a5536", stroke_width=f"{36 * E * 0.62 + 4:.1f}"))
        o.append(ligne([a, b], stroke="#efe0c4", stroke_width=f"{36 * E * 0.62:.1f}"))
    # pierres à voir de loin
    o.append(basilique(COLLINE[0] + 10, COLLINE[1] - 10, 1.05))
    o.append(arc(*PLACE_ARC, 0.95))
    o.append(gare_icone(20, 515, 1.0))
    o.append(halle(-140, 45, 0.95))
    for k, yy in enumerate((770, 830, 890)):
        o.append(grue(-855, yy, 0.95, 1 if k % 2 else -1))
    o.append(bateau(-905, 860, 1.1))
    o.append(phare(-885, -55, 1.05))
    for (x, y) in ((205, 760), (185, 880), (225, 960), (150, 1000)):
        o.append(eolienne(x, y, 1.0))
    o.append(chateau_eau(140, 640, 1.0))
    o.append(eglise(200, 450, 1.0))
    o.append(grue(-560, 610, 0.7))  # chantier : grue à tour
    # lieux principaux (petites étiquettes)
    for x, y, l, c, t in ((-593, -97, "B", "#b8860b", "Banque (gardée)"), (-328, -456, "J", "#8e44ad", "Bijouterie (gardée)"),
                          (-370, 450, "B", "#b8860b", "Banque centrale (sur l'avenue)"), (-184, 673, "M", "#16a085", "Musée"),
                          (-152, 351, "G", "#2c3e8f", "Gendarmerie"), (-600, 380, "P", "#c0392b", "Caserne des pompiers"),
                          (-768, 851, "E", "#7f8c8d", "Sortie : port"), (-590, -425, "E", "#7f8c8d", "Sortie : plage"),
                          (40, 900, "E", "#7f8c8d", "Sortie : route de campagne")):
        o.append(lieu(x, y, l, c, t))
    # noms
    o.append(texte(170, -470, "Colline de la Cathédrale", 15))
    o.append(texte(-20, -330, "Vieille ville", 16))
    o.append(texte(-45, -330, "en pente, rues pavées", 11, "600"))
    o.append(texte(-400, -330, "Centre-ville", 17))
    o.append(texte(-425, -330, "haussmannien (gardé)", 11, "600"))
    o.append(texte(-60, 45, "Île des Halles", 13))
    o.append(texte(-285, 470, "Grande avenue de l'Arc", 12, ancre="middle", style=""))
    o.append(texte(-35, 515, "Gare", 15))
    o.append(texte(-160, 480, "Faubourg de la Gare", 12))
    o.append(texte(-590, 610, "chantier (grue)", 10.5, "600"))
    o.append(texte(-500, 360, "Faubourg du Port", 13))
    o.append(texte(-560, 840, "Port à grues", 15))
    o.append(texte(-780, -230, "Marina du Phare", 13))
    o.append(texte(-640, -560, "Plage", 14))
    o.append(texte(-205, 860, "Parc de l'Arc", 12))
    o.append(texte(-715, 420, "promenade de la mer (palmiers)", 11, "600", "#2b5f3a"))
    o.append(texte(25, 790, "Bord de campagne", 12))
    o.append(texte(210, 600, "vignes, éoliennes, village (décor)", 11, "600", "#3d5a1f"))
    o.append(texte(190, 75, "le fleuve", 12, "600", "#1f5f8a"))
    o.append(texte(-930, 500, "la mer", 14, "600", "#eaf6fc", halo=False))
    # repères numérotés (images du créateur)
    for n, (x, y) in enumerate([(30, -575), (-60, -330), (-450, 40), (-215, 75), (-275, 620), (75, 620), (-640, 895), (-835, -175),
                                (75, 840), (-470, -250)], 1):
        o.append(marque(x, y, n))
    # limites : nouvelle carte et ancienne
    o.append(poly(ANCIEN_CONTOUR, fill="none", stroke="#7f8c8d", stroke_width=1.4, stroke_dasharray="3 5"))
    o.append(poly(CONTOUR, fill="none", stroke="#c0392b", stroke_width=2.6, stroke_dasharray="10 6"))
    # nord et échelle
    o.append(f'<g transform="translate({LARG - 40:.0f},40)"><path d="M0,-22 L9,8 L0,2 L-9,8 Z" fill="#2b2118"/>'
             f'<text y="24" font-size="13" font-weight="800" text-anchor="middle" fill="#2b2118">N</text></g>')
    x0, y0 = 24, HAUT - 26
    o.append(f'<g><rect x="{x0}" y="{y0}" width="{200 * E:.1f}" height="6" fill="#2b2118"/>'
             f'<rect x="{x0 + 100 * E:.1f}" y="{y0}" width="{100 * E:.1f}" height="6" fill="#fff" stroke="#2b2118"/>'
             f'<text x="{x0}" y="{y0 - 5}" font-size="11" font-weight="700" fill="#2b2118">0</text>'
             f'<text x="{x0 + 200 * E:.1f}" y="{y0 - 5}" font-size="11" font-weight="700" fill="#2b2118" text-anchor="middle">200 m</text></g>')
    o.append("</svg>")
    return "\n".join(o)


REPERES = [  # n, titre, image, colonnes, rangées, rangée, colonne
    (1, "Colline et basilique", "cible_4_planche_9_scenes.png", 3, 3, 1, 2),
    (2, "Vieille ville en pente", "cible_3_rue_en_pente.png", 1, 1, 0, 0),
    (3, "Fleuve, quais, ponts de pierre", "cible_5_planche_12_scenes_personnages.png", 4, 3, 2, 1),
    (4, "Marché couvert", "cible_2_marche_couvert.png", 1, 1, 0, 0),
    (5, "Avenue à l'Arc (tram)", "cible_4_planche_9_scenes.png", 3, 3, 0, 1),
    (6, "Gare à verrière", "cible_1_gare.png", 1, 1, 0, 0),
    (7, "Port à grues", "cible_4_planche_9_scenes.png", 3, 3, 2, 2),
    (8, "Marina et phare", "cible_5_planche_12_scenes_personnages.png", 4, 3, 1, 3),
    (9, "Bord de campagne", "cible_7_planche_16_scenes_menus_carte.png", 4, 4, 3, 1),
    (10, "Centre : cafés, platanes", "cible_7_planche_16_scenes_menus_carte.png", 4, 4, 0, 1),
]


def vignette(n, titre, img, c, r, i, j):
    bs = f"{c * 100}% {r * 100}%"
    bp = f"{(j / (c - 1) * 100) if c > 1 else 0:.2f}% {(i / (r - 1) * 100) if r > 1 else 0:.2f}%"
    return (f'<div class="vig"><div class="img" style="background-image:url(\'{IMG}{img}\');background-size:{bs};'
            f'background-position:{bp}"></div><div class="lab"><b>{n}</b>{titre}</div></div>')


def km2(v):
    return f"{v:.2f}".replace(".", ",")


def page():
    vigs = "".join(vignette(*r) for r in REPERES)
    a, aa = km2(AIRE), km2(AIRE_ANCIENNE)
    return f'''<!doctype html><html lang="fr"><head><meta charset="utf-8"><title>Plan de la nouvelle ville</title>
<style>
body{{margin:0;background:#f7f1e3;font-family:"Segoe UI",Arial,sans-serif;color:#2b2118}}
.page{{width:1920px;height:1080px;display:grid;grid-template-columns:1290px 630px;grid-template-rows:64px 1fr}}
.tete{{grid-column:1/3;display:flex;align-items:center;gap:18px;padding:0 24px;background:#2b2118;color:#fff}}
.tete h1{{font-size:26px;margin:0;font-weight:800;letter-spacing:.3px}}
.tete .sous{{font-size:16px;opacity:.85}}
.carte{{position:relative;padding:0}}
.carte svg{{display:block}}
.leg{{display:flex;flex-wrap:wrap;gap:6px 26px;padding:12px 22px;font-size:13.5px;line-height:1.5}}
.leg .gros{{flex-basis:100%;font-size:14.5px}}
.leg i{{display:inline-block;width:22px;height:0;border-top:2.6px dashed #c0392b;vertical-align:middle;margin-right:6px}}
.leg i.anc{{border-top:1.6px dashed #7f8c8d}}
.leg span.c{{display:inline-block;width:13px;height:13px;border-radius:3px;vertical-align:-2px;margin-right:6px;color:#fff;font-size:9px;font-weight:800;text-align:center;line-height:13px}}
.droite{{padding:12px 18px 10px 14px;display:flex;flex-direction:column;gap:10px;overflow:hidden}}
h2{{font-size:17px;margin:2px 0 4px;font-weight:800}}
.vigs{{display:grid;grid-template-columns:1fr 1fr;gap:7px}}
.vig{{position:relative;height:118px;border-radius:7px;overflow:hidden;box-shadow:0 1px 3px #0004}}
.vig .img{{position:absolute;inset:0}}
.vig .lab{{position:absolute;left:0;right:0;bottom:0;background:linear-gradient(transparent,#000c);color:#fff;font-size:12.5px;font-weight:700;padding:14px 8px 5px}}
.vig .lab b{{display:inline-block;background:#d35400;border-radius:50%;width:19px;height:19px;text-align:center;line-height:19px;margin-right:6px;font-size:11.5px}}
.cols{{display:grid;grid-template-columns:1fr 1fr;gap:12px;font-size:12.6px;line-height:1.4}}
.cols ul{{margin:0;padding-left:17px}}
.cols li{{margin-bottom:2px}}
.g h3,.r h3{{margin:0 0 3px;font-size:14px}}
.g h3{{color:#2e7d32}} .r h3{{color:#b03a2e}}
.note{{font-size:12.6px;background:#fffaf0;border-left:4px solid #d35400;padding:6px 9px;border-radius:4px;line-height:1.4}}
</style></head><body><div class="page">
<div class="tete"><h1>POINT CHAUD — plan de la nouvelle ville</h1><div class="sous">la ville de tes 8 images · {a} km² (avant : {aa}) · ville basse : 3 à 6 niveaux, aucune tour · à valider avant de reconstruire</div></div>
<div class="carte">{carte()}
<div class="leg"><div class="gros"><b>Vue de dessus, le nord en haut.</b> Ville basse : immeubles de 3 à 6 niveaux, maisons de pierre dans la vieille ville ; la basilique et l'Arc dépassent seuls.</div>
<div><i></i>limite de la carte ({a} km², murs invisibles)</div><div><i class="anc"></i>ancienne limite ({aa} km²)</div>
<div><span class="c" style="background:#d35400">1</span>repère d'une de tes images (à droite)</div>
<div><span class="c" style="background:#b8860b">B</span>banque · <span class="c" style="background:#8e44ad">J</span>bijouterie · <span class="c" style="background:#16a085">M</span>musée · <span class="c" style="background:#2c3e8f">G</span>gendarmerie · <span class="c" style="background:#c0392b">P</span>pompiers · <span class="c" style="background:#7f8c8d">E</span>sortie (extraction)</div></div></div>
<div class="droite">
<h2>Les repères de tes images</h2><div class="vigs">{vigs}</div>
<div class="note"><b>Visible de partout :</b> la basilique sur sa colline (au nord-ouest, au-dessus de la vieille ville) ; en remontant l'avenue vers l'ouest, on la voit au bout ; vers l'est, on voit l'Arc.</div>
<div class="cols"><div class="g"><h3>On garde</h3><ul>
<li>la mer, la plage, le fleuve, l'île et ses 4 ponts (refaits en pierre)</li>
<li>le centre haussmannien : façades du kit, banque, bijouterie, cafés</li>
<li>le port (conteneurs, entrepôts) + des grues</li>
<li>le phare, la jetée et le yacht</li>
<li>voitures garées, sols lisses, arbres et clôtures des packs, outils</li></ul></div>
<div class="r"><h3>On retire / on change</h3><ul>
<li>toutes les tours : plafond de 6 niveaux posé ce soir</li>
<li>{km2(AIRE_ANCIENNE - AIRE)} km² en moins : la bande nord (cité, parc de la rive) et les bords</li>
<li>la cité en boucle → gare + faubourg</li>
<li>la zone des hypermarchés → avenue de l'Arc + faubourg du port</li>
<li>le quartier résidentiel → colline + vieille ville</li></ul></div></div>
</div></div></body></html>'''


if __name__ == "__main__":
    open(os.path.join(ICI, "plan_neuf.html"), "w", encoding="utf-8").write(page())
    print(f"plan_neuf.html écrit : {AIRE:.3f} km² (avant {AIRE_ANCIENNE:.3f})")
