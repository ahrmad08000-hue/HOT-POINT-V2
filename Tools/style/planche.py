"""TSA-1 (S15) : planche des 3 versions pour le créateur (une page à ouvrir dans le navigateur).

  python -I Tools/style/planche.py            # carte L_VilleNeuve
  python -I Tools/style/planche.py --temoin   # coin de rue témoin L_CoinDeRue (Saved/Claude/S15/style_temoin)

Réduit les photos de Saved/Claude/S15/style/*.png en JPG 1720 px (PowerShell, System.Drawing) et écrit
Saved/Claude/S15/style/planche.html : une ligne par version (actuel, A, B, C), une colonne par vue, images/s du dernier rapport.
"""
import glob
import html
import os
import subprocess

RACINE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "style")
VERSIONS = [("actuel", "Aujourd'hui (repère, 18 h 30)"), ("A", "A « Plein soleil » (13 h) : l'image de ROB RUN, ciel bleu, couleurs vives"),
            ("B", "B « Après-midi chaud » (16 h 30) : soleil plus bas, couleurs vives et chaudes"),
            ("C", "C « Fin de journée dorée » (18 h 30) : lumière dorée, ombres longues")]
VUES = [("joueur", "Rue (1re personne)"), ("rue_cote", "Façades"), ("voiture", "Voiture"),
        ("voiture_gros_plan", "Voiture, gros plan"), ("banque", "Banque (intérieur)")]

REDUIRE = r"""
Add-Type -AssemblyName System.Drawing
$enc = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
$p = New-Object System.Drawing.Imaging.EncoderParameters(1)
$p.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter([System.Drawing.Imaging.Encoder]::Quality, [long]85)
Get-ChildItem -LiteralPath '%s' -Filter *.png | ForEach-Object {
  $img = [System.Drawing.Image]::FromFile($_.FullName)
  $l = 1720; $h = [int]($img.Height * $l / $img.Width)
  $bmp = New-Object System.Drawing.Bitmap($l, $h)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.InterpolationMode = 'HighQualityBicubic'
  $g.DrawImage($img, 0, 0, $l, $h)
  $bmp.Save(($_.FullName -replace '\.png$', '.jpg'), $enc, $p)
  $g.Dispose(); $bmp.Dispose(); $img.Dispose()
}
"""


VUES_TEMOIN = [("rue", "Rue"), ("large", "Vue d'ensemble"), ("voiture_gros_plan", "Voiture, gros plan"),
               ("boutique", "Façades et boutique"), ("personnage", "Personnage")]


def main():
    import sys
    global DOSSIER, VUES, VERSIONS
    temoin = "--temoin" in sys.argv
    if "--sols" in sys.argv:    # sols au style A (S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "sols")
        VUES = [("joueur", "Départ"), ("rasant", "Rasant (trottoir)"), ("rasant_cote", "Rasant (côté)"),
                ("rue18", "Rue témoin (vue 18)"), ("quai33", "Quai (vue 33)")]
        VERSIONS = [("avant", "Avant : sols de la carte (textures photo des packs)"),
                    ("apres", "Après : sols au style A (couleurs franches, joints dessinés, sans grain photo)")]
    if "--lumiere" in sys.argv:  # lumière des 8 images (S15, 13/11 soir)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "lumiere")
        VUES = [("joueur", "Départ"), ("rue18", "Rue du centre (vue 18)"), ("rue50", "Rue témoin en pente (vue 50)")]
        VERSIONS = [("avant", "Avant : 14 h, lumière d'avant"),
                    ("v1", "v1 : 18 h 30, lumière dorée par défaut (ciel 1 h 30 plus tôt)"),
                    ("v2", "v2 : 18 h 30, ciel 3 h plus tôt (plus bleu), ombres plus violettes"),
                    ("v3", "v3 : 19 h, soleil plus bas et plus doré, couleurs un peu plus vives")]
    if "--pente" in sys.argv:  # rue témoin en pente (S15, 14/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "pente")
        VUES = [("v51", "Vue 51 (mi-pente, vers le bas)"), ("v52", "Vue 52 (montée, vers la basilique)")]
        VERSIONS = [("az0", "18 h 30, lumière v2, soleil d'avant, sol d'avant"),
                    ("az60", "soleil tourné de 60°, pavés de granit"), ("az90", "soleil tourné de 90°, pavés de granit"),
                    ("az120", "soleil tourné de 120°, pavés de granit")]
    if "--definition" in sys.argv:  # définition de rendu en 3440 x 1440 (S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "definition")
        VUES = [("joueur", "Départ"), ("rue18", "Rue du centre (vue 18)")]
        VERSIONS = [("d100", "100 % : image rendue en 3440 × 1440"),
                    ("d62", "~62 % : réglage actuel par défaut d'Unreal (rendu 2150 × 900, agrandi par TSR)"),
                    ("d50", "50 % : rendu 1720 × 720, agrandi par TSR")]
    if "--arbres" in sys.argv:  # feuillage en masses simples (S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "arbres")
        VUES = [("joueur", "Départ"), ("rue18", "Rue témoin (vue 18)"), ("quai33", "Quai (vue 33)")]
        VERSIONS = [("avant", "Avant : feuillage des packs (cartes de feuilles photo)"),
                    ("apres", "Après : feuillage en masses simples aux couleurs franches (mêmes arbres, même transparence)")]
    if "--toon3" in sys.argv:   # 3 forces du rendu cartoon (HotPoint.Rendu.Toon 1, 2, 3)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "toon3")
        VUES = [("joueur", "Départ"), ("rasant", "Rasant (trottoir)"), ("rasant_cote", "Rasant (côté)"),
                ("voiture_gros_plan", "Voiture"), ("rue18", "Rue témoin (vue 18)"), ("quai33", "Quai (vue 33)")]
        VERSIONS = [("n0", "0 : rendu normal"), ("n1", "1 : LÉGER (lumière en 3 tons doux)"),
                    ("n2", "2 : MOYEN (+ textures aplaties, ombres bleu-violet, couleurs plus vives, trait fin de près)"),
                    ("n3", "3 : FORT (tons plus marqués, textures très aplaties, ombres colorées, couleurs franches)")]
    if "--toon" in sys.argv and "--toon3" not in sys.argv:   # rendu cartoon (consigne §16, S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "toon")
        VUES = [("joueur", "Départ"), ("voiture_gros_plan", "Voiture"), ("rue18", "Rue témoin (vue 18)"),
                ("facade35", "Façade (vue 35)"), ("quai33", "Quai (vue 33)")]
        VERSIONS = [("actuel", "Aujourd'hui (13 h, ciel Good SKY)"),
                    ("toon", "Rendu cartoon d'Unreal (post-traitement : lumière en 3 tons doux, trait fin, couleurs gardées)")]
    if "--rue" in sys.argv:    # rue témoin de S9 : carte actuelle contre étalonnage « plein soleil » (S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "rue")
        VUES = [("rue18", "Rue témoin (vue 18)"), ("facade35", "Façade (vue 35)"), ("quai33", "Quai (vue 33)")]
        VERSIONS = [("actuel", "Aujourd'hui : packs du créateur, corniches, ciel Good SKY, 13 h"),
                    ("A", "Proposition : même chose + étalonnage « plein soleil » (couleurs vives, ombres froides, lumière chaude)")]
    if "--ciel" in sys.argv:   # ciel Good SKY : avant / après (S15, 13/11)
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "ciel")
        VUES = [("joueur", "Rue"), ("rue_cote", "Façades")]
        VERSIONS = [("ancien_jour", "Ancien ciel, 13 h"), ("goodsky_jour", "Good SKY, 13 h"),
                    ("ancien_couchant", "Ancien ciel, couchant (19 h 36)"), ("goodsky_couchant", "Good SKY, couchant (19 h 36)"),
                    ("ancien_nuit", "Ancien ciel, nuit (23 h)"), ("goodsky_nuit", "Good SKY, nuit (23 h)")]
    if temoin:   # coin de rue témoin : formes dessin animé (Kenney, CC0), matériau à aplats M_HP_Stylise
        DOSSIER = os.path.join(RACINE, "Saved", "Claude", "S15", "style_temoin")
        VUES = VUES_TEMOIN
        VERSIONS = [("actuel", "Aplats seuls (matériau maître, sans filtre)")] + VERSIONS[1:]
    subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", REDUIRE % DOSSIER], check=True)
    rapports = sorted(glob.glob(os.path.join(DOSSIER, "versions_*.txt")))
    mesures = open(rapports[-1], encoding="utf-8").read() if rapports else ""
    lignes = ["<!doctype html><meta charset='utf-8'><title>POINT CHAUD : 3 versions du style</title>",
              "<style>body{background:#1d1b22;color:#eee;font-family:sans-serif;margin:16px}"
              "img{width:100%;border-radius:6px}td{vertical-align:top;padding:4px;width:20%}"
              "h2{margin:24px 0 6px}pre{background:#2a2730;padding:8px}</style>",
              "<h1>Style : choisis A, B ou C (ou un mélange), avec une note sur 20</h1>"
              "<p>Calage du 12/11 au soir : réalisme stylisé comme ROB RUN (plein soleil, couleurs vives, matières propres), "
              "sur nos vrais assets ; seuls la lumière et l'étalonnage changent ici. Matières à nettoyer ensuite (bitume, "
              "façades, peinture des voitures).</p>",
              ("<p>Coin de rue témoin : formes dessin animé (Kenney, CC0) et matériau à aplats ; seule la façon de peindre l'image "
               "change d'une ligne à l'autre. C'est le genre d'image visé pour tout le jeu.</p>" if temoin else
               "<p>Même rue, même heure (18 h 30), mêmes assets : seule la façon de peindre l'image change. Les formes "
               "(voitures, packs réalistes) seront refaites ensuite selon la version choisie.</p>")]
    for v, titre in VERSIONS:
        lignes.append(f"<h2>{html.escape(titre)}</h2><table><tr>")
        for vue, nom in VUES:
            f = f"{v}_{vue}.jpg"
            if os.path.exists(os.path.join(DOSSIER, f)):
                lignes.append(f"<td><a href='{v}_{vue}.png'><img src='{f}'></a><br>{html.escape(nom)}</td>")
        lignes.append("</tr></table>")
    lignes.append(f"<h2>Images par seconde (même vue, même moment)</h2><pre>{html.escape(mesures)}</pre>")
    open(os.path.join(DOSSIER, "planche.html"), "w", encoding="utf-8").write("\n".join(lignes))
    print(os.path.join(DOSSIER, "planche.html"))


if __name__ == "__main__":
    main()
