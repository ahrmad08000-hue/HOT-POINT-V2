"""Mesure les 700 sons du pack Interact_Sound_Effects (S7 sons-interaction, fiche TASKS/TS-sons-interaction.md, étape 1).

NE PLUS LANCER sur les packs du créateur (règle du 11/11, 16 h : ses assets sont fonctionnels, on ne les mesure pas) : la mesure
du 11/11 (vers 15 h 15, avant la règle) reste dans Data/SonsInteraction_Mesures.csv ; l'outil ne sert qu'à nos propres sons.

    py -3.14 -I -B Tools/sons_interaction/mesurer_sons.py

Pour chaque Sound Cue `<Nom>_Cue` du pack, lit la SoundWave `<Nom>` du dossier WAV voisin : seuls les blocs audio « fmt » et
« data » du fichier WAV rangé dans l'asset sont lus (aucune autre donnée). Écrit `Data/SonsInteraction_Mesures.csv` :
durée, crête, sonie (norme UIT-R BS.1770-4 : filtre K, blocs de 400 ms), sonie la plus forte en 400 ms (« momentanée max »,
la mesure des sons courts), centre de gravité du spectre et part d'énergie grave (pour classer les portes de la plus légère
à la plus lourde).

Méthode de la sonie : filtre K de la norme (étage « tête » : plateau aigu +4 dB à 1 681,97 Hz, Q 0,7072 ; étage RLB :
passe-haut 38,13 Hz, Q 0,5003), coefficients recalculés pour la fréquence du fichier comme dans pyloudnorm, appliqué par
sa réponse en fréquence (multiplication du spectre : la norme ne regarde que l'énergie) ; blocs de 400 ms tous les 100 ms ;
porte absolue -70 LUFS, porte relative -10 LU ; sonie = -0,691 + 10 log10(somme des énergies des canaux).
"""
import csv
import math
import os
import struct
import sys

import numpy as np

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PACK = os.path.join(RACINE, "Content", "Interact_Sound_Effects")
SORTIE = os.path.join(RACINE, "Data", "SonsInteraction_Mesures.csv")


def lire_wav_dans_asset(chemin):
    """Le premier fichier WAV (RIFF/WAVE) rangé dans l'asset : (fréquence, canaux, échantillons [n, canaux] en -1..1)."""
    octets = open(chemin, "rb").read()
    debut = octets.find(b"RIFF")
    while debut >= 0 and octets[debut + 8:debut + 12] != b"WAVE":
        debut = octets.find(b"RIFF", debut + 4)
    if debut < 0:
        raise ValueError("aucun WAV")
    taille = struct.unpack_from("<I", octets, debut + 4)[0]
    fin = min(len(octets), debut + 8 + taille)
    pos = debut + 12
    fmt = None
    donnees = None
    while pos + 8 <= fin:
        nom = octets[pos:pos + 4]
        longueur = struct.unpack_from("<I", octets, pos + 4)[0]
        corps = octets[pos + 8:pos + 8 + longueur]
        if nom == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", corps, 0)
        elif nom == b"data":
            donnees = corps
        pos += 8 + longueur + (longueur & 1)
    if not fmt or donnees is None:
        raise ValueError("WAV incomplet")
    format_audio, canaux, frequence, _, bloc, bits = fmt
    if format_audio == 3 and bits == 32:
        ech = np.frombuffer(donnees[: len(donnees) // bloc * bloc], dtype="<f4").astype(np.float64)
    elif bits == 16:
        ech = np.frombuffer(donnees[: len(donnees) // bloc * bloc], dtype="<i2").astype(np.float64) / 32768.0
    elif bits == 24:
        brut = np.frombuffer(donnees[: len(donnees) // bloc * bloc], dtype=np.uint8).reshape(-1, 3)
        entiers = (brut[:, 0].astype(np.int32) | (brut[:, 1].astype(np.int32) << 8) | (brut[:, 2].astype(np.int32) << 16))
        entiers = np.where(entiers & 0x800000, entiers - 0x1000000, entiers)
        ech = entiers.astype(np.float64) / 8388608.0
    elif bits == 32:
        ech = np.frombuffer(donnees[: len(donnees) // bloc * bloc], dtype="<i4").astype(np.float64) / 2147483648.0
    else:
        raise ValueError(f"format {format_audio} {bits} bits")
    return frequence, canaux, ech.reshape(-1, canaux)


def biquad_reponse(b, a, w):
    z = np.exp(-1j * w)
    return (b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z)


def filtre_k(frequence, n):
    """|H(f)|² du filtre K (BS.1770-4) sur les n//2+1 cases d'une FFT de n points."""
    # étage 1 : plateau aigu (coefficients comme pyloudnorm, IIRfilter « high_shelf »)
    G, Q, fc = 3.99984385397, 0.7071752369554193, 1681.9744509555319
    A = 10 ** (G / 40.0)
    w0 = 2 * math.pi * fc / frequence
    alpha = math.sin(w0) / (2 * Q)
    b1 = [A * ((A + 1) + (A - 1) * math.cos(w0) + 2 * math.sqrt(A) * alpha),
          -2 * A * ((A - 1) + (A + 1) * math.cos(w0)),
          A * ((A + 1) + (A - 1) * math.cos(w0) - 2 * math.sqrt(A) * alpha)]
    a1 = [(A + 1) - (A - 1) * math.cos(w0) + 2 * math.sqrt(A) * alpha,
          2 * ((A - 1) - (A + 1) * math.cos(w0)),
          (A + 1) - (A - 1) * math.cos(w0) - 2 * math.sqrt(A) * alpha]
    # étage 2 : passe-haut RLB
    Q2, fc2 = 0.5003270373253953, 38.13547087613982
    w2 = 2 * math.pi * fc2 / frequence
    alpha2 = math.sin(w2) / (2 * Q2)
    b2 = [(1 + math.cos(w2)) / 2, -(1 + math.cos(w2)), (1 + math.cos(w2)) / 2]
    a2 = [1 + alpha2, -2 * math.cos(w2), 1 - alpha2]
    w = np.linspace(0, math.pi, n // 2 + 1)
    h = biquad_reponse(b1, a1, w) * biquad_reponse(b2, a2, w)
    return np.abs(h) ** 2


def mesurer(frequence, ech):
    n_ech = ech.shape[0]
    duree = n_ech / frequence
    crete = float(np.max(np.abs(ech))) if n_ech else 0.0
    bloc = int(round(0.4 * frequence))
    pas = int(round(0.1 * frequence))
    # complété de silence jusqu'à un bloc au moins (sons plus courts que 400 ms)
    n = max(n_ech, bloc)
    n_fft = 1 << (n - 1).bit_length()
    hk = filtre_k(frequence, n_fft)
    energie_filtree = np.zeros(n)
    spectre_total = np.zeros(n_fft // 2 + 1)
    for c in range(ech.shape[1]):
        X = np.fft.rfft(ech[:, c], n_fft)
        spectre_total += np.abs(X) ** 2
        y = np.fft.irfft(X * np.sqrt(hk), n_fft)[:n]
        energie_filtree += y * y   # canaux gauche et droit : poids 1 (BS.1770)
    cumul = np.concatenate([[0.0], np.cumsum(energie_filtree)])
    debuts = np.arange(0, n - bloc + 1, pas)
    z = (cumul[debuts + bloc] - cumul[debuts]) / bloc
    with np.errstate(divide="ignore"):
        l_blocs = -0.691 + 10 * np.log10(np.maximum(z, 1e-20))
    momentanee_max = float(np.max(l_blocs))
    gardes = z[l_blocs > -70]
    if gardes.size:
        l_rel = -0.691 + 10 * math.log10(np.mean(gardes)) - 10
        gardes2 = z[(l_blocs > -70) & (l_blocs > l_rel)]
        integree = -0.691 + 10 * math.log10(np.mean(gardes2)) if gardes2.size else -70.0
    else:
        integree = -70.0
    f = np.linspace(0, frequence / 2, n_fft // 2 + 1)
    total = float(np.sum(spectre_total)) or 1e-20
    centre = float(np.sum(f * spectre_total) / total)
    graves = float(np.sum(spectre_total[f < 250]) / total)
    # moment de la crête (début du coup) et durée utile (au-dessus de -40 dB sous la crête)
    enveloppe = np.max(np.abs(ech), axis=1) if n_ech else np.zeros(1)
    t_crete = float(np.argmax(enveloppe)) / frequence if n_ech else 0.0
    seuil = crete * 0.01
    utiles = np.nonzero(enveloppe > seuil)[0]
    duree_utile = float(utiles[-1] - utiles[0]) / frequence if utiles.size else 0.0
    # indices de matière (Klatzky, Pai et Krotkov 2000 : l'amortissement est le premier indice ; métal lent, bois rapide) :
    # pente de l'enveloppe RMS (fenêtres de 10 ms) entre la crête et 30 dB plus bas, en dB/s ; part d'aigus (> 4 kHz) ;
    # platitude du spectre (moyenne géométrique / arithmétique : proche de 1 = bruit, proche de 0 = sons purs, sonnant)
    fen = max(1, int(0.01 * frequence))
    mono = np.mean(ech, axis=1) if n_ech else np.zeros(1)
    nb = max(1, mono.size // fen)
    rms = np.sqrt(np.mean(mono[: nb * fen].reshape(nb, fen) ** 2, axis=1) + 1e-20)
    db = 20 * np.log10(rms / (np.max(rms) or 1e-20))
    i_crete = int(np.argmax(db))
    sous = np.nonzero(db[i_crete:] < -30)[0]
    decroissance = 30.0 / (sous[0] * 0.01) if sous.size and sous[0] > 0 else 0.0
    aigus = float(np.sum(spectre_total[f > 4000]) / total)
    utile_spec = spectre_total[(f > 50) & (f < min(16000, frequence / 2 - 1))] + 1e-20
    platitude = float(np.exp(np.mean(np.log(utile_spec))) / np.mean(utile_spec))
    return {
        "decroissance_db_s": int(round(decroissance)),
        "aigus_pct": round(100 * aigus, 1),
        "platitude": round(platitude, 3),
        "duree_s": round(duree, 3),
        "duree_utile_s": round(duree_utile, 3),
        "crete_dbfs": round(20 * math.log10(crete), 1) if crete > 0 else -120.0,
        "lufs_m_max": round(momentanee_max, 1),
        "lufs_i": round(integree, 1),
        "centre_hz": int(round(centre)),
        "graves_pct": round(100 * graves, 1),
        "t_crete_s": round(t_crete, 3),
    }


def main():
    lignes = []
    for dossier, _, fichiers in sorted(os.walk(PACK)):
        if os.path.basename(dossier) != "CUE":
            continue
        famille = os.path.relpath(os.path.dirname(dossier), PACK).replace("\\", "/")
        for fichier in sorted(fichiers):
            if not fichier.endswith("_Cue.uasset"):
                continue
            nom = fichier[: -len("_Cue.uasset")]
            onde = os.path.join(os.path.dirname(dossier), "WAV", nom + ".uasset")
            frequence, canaux, ech = lire_wav_dans_asset(onde)
            m = mesurer(frequence, ech)
            lignes.append({"Name": nom + "_Cue", "famille": famille, "frequence": frequence, "canaux": canaux, **m})
    colonnes = ["Name", "famille", "frequence", "canaux", "duree_s", "duree_utile_s", "crete_dbfs", "lufs_m_max", "lufs_i",
                "centre_hz", "graves_pct", "t_crete_s", "decroissance_db_s", "aigus_pct", "platitude"]
    with open(SORTIE, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=colonnes, lineterminator="\n")
        w.writeheader()
        w.writerows(lignes)
    print(f"{len(lignes)} sons mesurés -> {os.path.relpath(SORTIE, RACINE)}")


if __name__ == "__main__":
    sys.exit(main())
