"""TSA-0 (S15) : mesure de départ du contenu, en tableau (Docs/Style/Mesure-depart.md, partie « Contenu »).

  python -I Tools/style/lancer.py mesurer_registre   # registre des assets (éditeur sans écran, ~2 min)
  python -I Tools/style/mesurer.py                   # disque + registre -> tableau imprimé (à recopier dans la fiche)

Disque : taille de Content/ par dossier de premier niveau (fichiers .uasset, .umap, .ubulk, .uexp), lue sur le disque.
"""
import json
import os
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CONTENT = os.path.join(RACINE, "Content")
REGISTRE = os.path.join(RACINE, "Saved", "Claude", "S15", "registre.json")


def taille(d):
    t, n = 0, 0
    for racine, _, fichiers in os.walk(d):
        for f in fichiers:
            try:
                t += os.path.getsize(os.path.join(racine, f))
                n += 1
            except OSError:
                pass
    return t, n


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    dossiers = sorted(((taille(os.path.join(CONTENT, d)), d) for d in os.listdir(CONTENT)
                       if os.path.isdir(os.path.join(CONTENT, d))), reverse=True)
    total = sum(t for (t, _), _ in dossiers)
    reg = json.load(open(REGISTRE, encoding="utf-8")) if os.path.exists(REGISTRE) else {}
    print(f"Content/ : {total / 1e9:.1f} Go, {sum(n for (_, n), _ in dossiers)} fichiers ; "
          f"{reg.get('assets', '?')} assets au registre, {reg.get('maillages', '?')} maillages statiques")
    print(f"textures : {reg.get('textures', {})}")
    print("| Dossier | Go | Fichiers | Assets | Textures ≥ 4096 / 2048 | Matériaux maîtres |\n|---|---|---|---|---|---|")
    for (t, n), d in dossiers:
        if t < 50e6:
            continue
        tx = reg.get("textures_par_dossier", {}).get(d, {})
        print(f"| {d} | {t / 1e9:.2f} | {n} | {reg.get('par_dossier', {}).get(d, '?')} | {tx.get('4096+', 0)} / "
              f"{tx.get('2048', 0)} | {reg.get('materiaux_maitres', {}).get(d, 0)} |")
    petits = [(t, d) for (t, n), d in dossiers if t < 50e6]
    print(f"| {len(petits)} autres dossiers | {sum(t for t, _ in petits) / 1e9:.2f} | | | | |")
    print(f"matériaux maîtres en tout : {sum(reg.get('materiaux_maitres', {}).values())}")
    print("10 maillages les plus lourds (triangles) :")
    for tri, chemin in reg.get("maillages_lourds", [])[:10]:
        print(f"  {tri:>10,}  {chemin}")


if __name__ == "__main__":
    main()
