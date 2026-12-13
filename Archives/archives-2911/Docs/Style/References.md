# Style : les 10 jeux regardés (TSA-1, S15, 12/11)

Repères imposés par le créateur le 12/11 : *ROB RUN* et *Fortnite*, très dessin animé et colorés. Les 8 autres viennent de
`STYLE.md` §1. Pour chacun : ce qu'on prend, et dans quelle version (A « Fortnite », B « ROB RUN », C mélange).

| Jeu | Ce qui fait son style | Ce qu'on prend | Version |
| --- | --- | --- | --- |
| *Fortnite* (Epic, UE5) | Rendu normal (PBR) sur des formes simples ; couleurs franches et saturées ; ombres douces et bleutées ; lumière chaude ; pas de contour ; textures sans détail fin (le détail vient de la forme) ; Lumen et Nanite | couleurs vives, ombres colorées froides contre lumière chaude, textures aplaties, aucun trait | A, C |
| *ROB RUN* (Kefir, 2026, gendarmes et voleurs) | Dessin animé simple de Kefir (*Last Day on Earth*, *Grim Soul*) : formes trapues, couleurs très saturées, peu de matières, lisible de loin, jeu léger | couleurs poussées, peu de nuances (aplats), lisibilité, légèreté | B, C |
| *Fortnite × Les Simpson* (Epic, 2026 ; article Inven Global) | Dessin animé en 3D : contour en post-traitement (profondeur + normales), lumière en bandes selon le soleil, Lumen coupé, exposition fixe, occlusion ambiante très réduite | méthode du contour en post-traitement, ombres ambiantes réduites, aplats de lumière | B (contour fort), C (léger) |
| *Overwatch 2* | Formes exagérées, matières peintes, couleurs par équipe très lisibles, contour seulement par l'éclairage | lisibilité des silhouettes, couleur par camp | toutes (règle de contenu, TSA-2) |
| *Sea of Thieves* | Peinture à la main, ciel et eau très travaillés, couleurs riches mais naturelles | textures peintes, étalonnage chaud | A |
| *Valorant* | Aplats propres, peu de bruit visuel, lisibilité du tir avant tout | peu de détails fins, contraste lisible | C |
| *Rocket League* | Couleurs saturées, éclairage simple, voitures lisibles | voitures en aplats vifs | A, B |
| *Splitgate 2* | Rendu UE5 stylisé, couleurs vives, lumière franche | étalonnage vif sur UE5 sans contour | A |
| *Sunset Overdrive* | Ville très colorée, presque bande dessinée, contours légers | ville colorée, trait léger | C |
| *Brawl Stars 3D* / *High on Life* | Dessin animé assumé, formes rondes, couleurs pleines, traits | dessin animé franc | B |

## Ce que les trois versions montrent sur la carte actuelle

Les versions sont posées **sur la carte telle qu'elle est** (assets des packs, souvent réalistes) par un **post-traitement**
(matériau `/Game/HotPoint/Style/M_PP_Style`) et un **étalonnage** ; c'est une direction à choisir, pas le rendu final : le rendu
final viendra du matériau maître `M_HP_Stylise` (TSA-2) et des assets retouchés ou remplacés (TSA-6), qui ôtent le réalisme des
formes et des textures que le post-traitement ne peut pas ôter.

- **A « Fortnite »** : aucun trait ; couleurs vives (saturation 1,28) ; ombres bleutées, lumière chaude ; textures aplaties d'un
  niveau (`r.MipMapLODBias 1`) ; occlusion ambiante réduite.
- **B « ROB RUN »** : traits sombres (1,5 pixel, effacés au-delà de 40 m) ; lumière en 4 aplats ; couleurs très poussées
  (saturation 1,5) ; textures aplaties de deux niveaux.
- **C mélange** : trait fin et léger au premier plan (25 m) ; 6 aplats doux ; saturation 1,38 ; textures aplaties d'un niveau
  et demi.

Sources : [Inven Global, « The Simpsons Comes to Fortnite: Cartoon Rendering Beyond the Limits of PBR »](https://labs.invenglobal.com/articles/22947/the-simpsons-comes-to-fortnite-cartoon-rendering-beyond-the-limits-of-pbr) ;
[GDC 2018, développement du style de *Fortnite*](https://gamedeveloper.com/art/video-developing-the-stylized-art-of-i-fortnite-i-) ;
[games.gg, fiche *ROB RUN*](https://games.gg/rob-run/) ; `Docs/Recherche/ROB-RUN-analyse.md`.
