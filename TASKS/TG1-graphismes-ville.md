# TG1 — Graphismes de la ville : de 6/20 à ses images

> **Créateur, 25/12** : « il faut encore bosser tous les immeubles et maisons, les rues, les éclairages, car actuellement c'est 6/20 comme graphismes, on est très loin » ; et : « je ne peux pas donner un avis si le jeu n'est pas complet ».

## Décisions (25/12)

1. **Sa note de la partie de 45 min ne bloque plus rien.** Elle se donne quand le jeu est complet (après la couche 3). Raison : il ne peut pas juger un jeu dont l'essentiel manque. Risque accepté : un défaut de plaisir se verra plus tard ; parade : les essais automatiques et la partie jouée par une machine restent obligatoires à chaque palier.
2. **Les graphismes passent d'abord**, puis la couche 2 (`GDD-COMPLET-VAGUES.md`).
3. **On lui demande un avis seulement sur ce qui est fini et visible** : d'abord une rue modèle, à côté de son image cible.
4. **La cible** : ses 8 images (`Saved/Claude/Style/references_createur_1311/`), qui tranchent en cas de doute (`STYLE.md` §1). La pierre claire devient donc la couleur dominante ; les façades vives (choix A) restent en accents.

## Constat (18 photos de la ville D, `Saved/Claude/villed1.jpg` et `villed2.jpg`, face aux cibles 1, 3 et 4)

| # | Ce qui cloche | Mesure ou preuve | Dans ses images |
|---|---|---|---|
| 1 | Immeubles tous pareils | 853 bâtiments sur 1 028 (83 %) ont le même style, `CENTRE_ILOT_FERME` ; longues barres au même toit | hauteurs, toits, portes et murs qui changent à chaque maison |
| 2 | Routes géantes et vides | avenue de 3 voies de 4 m par sens (24 m), boulevard 32 m ; le bitume remplit la moitié basse des photos | rue étroite, pavés, arbres et voitures des deux côtés |
| 3 | Rien au bord des rues | 289 voitures garées pour toute la ville ; trottoirs nus | marches, murets, pots, fleurs, bornes, scooters, feuilles au sol |
| 4 | Lumière dure et froide | ombres bleu-gris, une ruelle presque noire (photo 6), lampes sans effet le jour | soleil doré, ombres violettes claires, sol qui reflète |
| 5 | Murs et sols plats | enduit uni, pelouse vert fluo en aplat | blocs de pierre dessinés, lierre, usure |
| 6 | Maisons d'un autre style | maison blanche réaliste au bord de la route (`TJ1/sortieD/ecran_8.png`) | maisons de pierre, volets bleus |
| 7 | Fond répétitif | montagnes couvertes du même arbre | colline habitée avec un grand monument |

## Étapes

- [ ] **A. Rue modèle** : une rue du centre d'environ 100 m, refaite entièrement (façades, sol, bords, plantes, lumière), au plus près de `cible_3`. Un seul essai, photos en jeu au même endroit avant et après. **Il la note.**
- [ ] **B. Lumière de toute la ville** : ombres débouchées, or et violet, sols qui reflètent ; jour, soir, nuit, pluie. (Le réglage se trouve pendant A.)
- [ ] **C. Immeubles** : au moins 6 familles de façades, toits et rez-de-chaussée variés ; aucune barre du même modèle au-delà de 3 immeubles.
- [ ] **D. Rues** : avenues resserrées ou habillées (arbres, stationnement, terre-plein), pavés au centre, bords de rue remplis.
- [ ] **E. Maisons** : villas et village refaits dans le même style.
- [ ] **F. Fond** : colline et monument visibles de loin ; pelouses et montagnes.
- [ ] **G. Intérieurs, voitures, personnages** : même comparaison avec ses images.

## Règles à tenir

- Ses assets d'abord ; pour un modèle qui manque, 3 choix notés sur 20 avant de créer.
- Images par seconde : 63 avant (25/12) ; jamais sous 60 au même endroit.
- Après tout changement de rue ou de mur : portes (34 sur 34), chemins de la police, trous dans les routes, essais réseau si la conduite est touchée.
- Le modèle de conduite reste gelé (20/20).
