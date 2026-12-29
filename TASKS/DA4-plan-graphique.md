# Point Chaud · Plan de production graphique

**Décision du 29 décembre 2026.** La direction artistique s’applique à tout le jeu. Priorité à la construction, à la cohérence visuelle et à la lisibilité en partie. L’optimisation des images par seconde est reportée au moment où le jeu atteindra **80 à 90 % de sa construction globale**. Aucun seuil de FPS ne bloque un quartier avant ce jalon. Le pourcentage actuel reste à établir.

**Reprise en cours.** Lot 1 sur l’avenue des Halles, dans le projet existant sous Unreal 5.9. Le lot 0 conserve les références. Le journal en fin de fiche distingue les réalisations et les contrôles restants.

## 0 · Conserver la direction et les preuves

- [x] [Charte DA3](DA3-charte-fortnite-robrun.md) du 28 décembre et confirmation du 29. **50 % Fortnite** pour la stylisation, les matériaux et la lisibilité. **50 % ROB RUN de Kefir** pour les proportions, l’architecture, les infrastructures et la vie criminelle. L’identité de Ville-Neuve s’appuie sur la pierre claire, les arches vert pétrole, le verre bleuté et les quais.
- [x] Deux concepts originaux, à pied le jour et en poursuite la nuit. Ils fixent la cible de finition. La topographie réelle et les voies du [GDD](../GAME_DESIGN.md) priment.
- [x] Audit illustré du 29 décembre, 31 points, 20 captures récentes et 9 mesures courtes archivées. Les numéros entre parenthèses ci-dessous renvoient à cet audit. Les captures d’archives des menus et des actions sont à reconfirmer.
- [x] Repères locaux sur le PC de création, hors du dépôt public. Dans le dossier de session Codex du 27 décembre intitulé `point-chaud-audit-de-la-conduite-4/outputs`, ouvrir `Point-Chaud-Direction.html`, `Halles-direction.png` et `Halles-nuit.png`. Les cadrages sont dans `observations/parcours.json`. Planche locale du projet dans `Saved/Claude/DA3/planche_charte.jpg`.

## 1 · Réaliser une rue témoin aux Halles (01, 02, 04 à 06, 09 à 13)

**Premier résultat attendu.** Depuis le carrefour, le joueur repère les Halles, reconnaît un commerce accessible puis retrouve sa voiture. Il doit pouvoir le faire sans ouvrir la carte.

- [x] **1A · Entrée du marché.** Conserver l’horloge et la charpente. Encadrer la première travée de pierre claire, renforcer les arcs et distinguer un étal depuis la place. Équilibrer la lumière sous le porche. Vérifier la silhouette d’un personnage sombre et le passage du soleil à l’ombre.
- [x] **1B · Café et trottoir.** Sur le café témoin HALLES_B042, simplifier les sillons du tronc et les feuilles. Donner de la profondeur aux rayons, varier les bouteilles, dessiner la machine et la caisse. Distinguer une porte ouverte d’une vitrine décorative par la poignée, le seuil et la lumière.
- [ ] **1C · Rue et pluie.** Aligner les bordures, le mobilier et la signalisation. Ajouter reprises de bitume, grilles et raccords de chaussée. Concentrer les reflets dans les creux et aux caniveaux. Préserver la lecture des marquages et des roues.
- [ ] **1D · Nuit.** Donner la priorité aux accès et à la circulation. Tempérer les fenêtres lointaines. Comparer les vitrines crème, les ombres bleutées, le freinage rouge et les gyrophares bleus. Ajouter un essai de nuit sous la pluie, absent de la série initiale.
- [x] **1E · Preuve.** Reprendre les vues `91_halles_avenue`, `96_halles_marche_pignon`, `82_marche_dedans`, `85_echoppe`, `86_echoppe_dedans` et `94_halles_carrefour` de `Tools/ville_neuve/photos_jeu.py`. Comparer avant et après à cadrage constant. Fournir une séquence à pied puis en voiture dans les deux sens.

**Limites du premier passage.** Travailler localement autour des points témoins. Conserver les emprises, entrées, collisions utiles, chemins de police et trajectoires du trafic. Préserver les retouches de carte en cours. Ne pas lancer une reconstruction globale de la ville pour cette rue. Voir [méthode DA2](DA2-ville-par-secteurs.md) et [carte des secteurs](../Docs/Style/da1_secteurs/plan_secteurs.jpg).

## 2 · Vérifier une sortie de braquage (03, 15 à 22)

- [ ] **Cible et butin.** Créer un repère de banque identifiable depuis le trottoir opposé. Vérifier en jeu la visibilité de l’or derrière le comptoir. Ajouter un fond mat sous les objets précieux et un reflet fin limité aux objets visibles et accessibles.
- [ ] **Personnages.** Comparer voleur, policier et civil dans la même rue. Régler silhouettes, expressions, plis, sangles et coiffures. Vérifier les tenues de détenus, les uniformes et les déguisements dans la logique des témoins du GDD.
- [ ] **Gestes.** Distinguer course, saut, arme, couverture, spray, taser, crochetage et bris de vitre. Vérifier en première et troisième personne les mains, le cadrage, l’interruption et la reprise. Synchroniser serrure, porte, siège et accélération.
- [ ] **Quatre véhicules témoins.** Choisir des gabarits contrastés parmi les modèles présents. Comparer les matériaux dans la rue et au garage. Préserver les peintures travaillées et les commandes de [TC4](TC4-sensations.md). Vérifier les 11 modèles légers signalés pour leurs surfaces de feux avant de préciser les corrections nécessaires.
- [ ] **Poursuite.** Accorder les traces, la fumée, les embruns et les étincelles au contact réel. Garder la sortie de virage, le viseur et les adversaires lisibles. Vérifier une partie de la préparation à l’extraction, puis les actions partagées à deux joueurs, de chaque côté.

## 3 · Étendre la méthode aux six secteurs (07, 08, 14)

Achever le secteur témoin avant d’étendre sa palette de matériaux. Travailler les secteurs dans l’ordre DA2. Garder un angle de façade, une silhouette et un repère de navigation propres à chaque quartier.

| Ordre | Secteur | Signature proposée | Vérification sur place |
| --- | --- | --- | --- |
| 1 | Les Halles | Métal vert, pierre claire, verre et stores rayés | Retrouver la halle et distinguer les accès. Préserver les 108 boutiques ouvertes sur 180 recensées par DA2. |
| 2 | Centre et plage | Balcons, enduits clairs, palmiers et promenade | Reconnaître la banque et la direction du littoral en roulant. |
| 3 | Gare | Brique, structures métalliques et grande horloge | Identifier le parvis et les traversées au milieu du trafic. |
| 4 | Vieille ville et colline | Pierre, volets, ferronnerie et silhouettes étagées | Repérer les escaliers, raccourcis et sorties depuis les ruelles. |
| 5 | Faubourg du Port | Ateliers, canaux et petits commerces | Distinguer ponts, entrées d’ateliers et bords de quai la nuit. |
| 6 | Port, entrepôts et parc de l’Arc | Acier peint, grands volumes et transition ocre | Lire la route de sortie, les entrepôts et la limite entre ville et terrain sec. |

Pour chaque secteur, contrôler les raccords avec le voisin, la végétation, les intérieurs, le mobilier et les accès de nuit. Photographier les carrefours depuis les deux approches, parcourir une boucle à pied et en voiture et rejouer les interactions modifiées. Consigner ce qui reste à corriger avant de passer au secteur suivant.

## 4 · Harmoniser les autres éléments du jeu (20, 23 à 31)

- [ ] **75 véhicules.** Après les témoins, examiner chaque carrosserie avec sa teinte, son vernis, son vitrage, ses pneus, ses jantes et ses feux. Inscrire par modèle le constat et la correction. Préserver les indices réseau, les dimensions jouables et la distinction des véhicules de service.
- [ ] **Objets et lieux.** Reprendre armes, outils, sacs, bijoux, butin, cellules, planques, commissariat, commerces et lieux de braquage avec le même niveau de finition. Rejouer au moins une interaction par famille.
- [ ] **Accueil et QG.** Raccorder le fond à la rue témoin, ancrer l’avatar au sol, ajuster la lumière du garage. Sur Jouer, Équipement, Réserve, Marché, Garage, Planque, Compétences, Carrière et Personnage, vérifier l’action dominante, le focus et la transition. Contrôler aussi les sous-pages et les variantes police.
- [ ] **En partie.** Retrouver la même hiérarchie sur la carte, le compteur, les alertes, la pause et les paramètres. Prévoir des aperçus pris au même endroit pour les réglages visuels. Vérifier clavier, souris, manette, écran large et mode confort. Voir [UI2](UI2-QG.md).

## Règle commune aux nouveaux assets Fab

Tenir une ligne par ressource examinée avec son origine, son usage, son échelle et sa décision. Classer chaque modèle dans une des trois catégories suivantes, conserver, adapter ou écarter. Examiner d’abord un exemplaire par famille à côté du même personnage, de la même voiture et de la même façade. Contrôler à 60 m la silhouette, à 15 m la fonction et à 2 m les matières et les points de contact. Garder les couleurs vives réservées aux signaux du jeu. Les ajouts en bibliothèque restent à inventorier. Conserver les sources intactes.

## 5 · Optimisation différée à 80–90 % de construction globale

**Déclenchement.** Utiliser l’avancement du jeu entier, y compris les systèmes jouables, la ville et ses intérieurs, les personnages, les véhicules et l’interface. Le nombre de secteurs terminés ne suffit pas à estimer ce pourcentage. Reprendre le chantier lorsque le suivi de production situe le projet dans cette plage. Ne pas attribuer de pourcentage sur la seule base de l’audit.

**D’ici là.** Conserver les relevés existants. Continuer les contrôles visuels, de stabilité, de collisions et de jeu en réseau. Corriger ce qui empêche concrètement de jouer ou de construire. Consigner les ralentissements observés sans engager de campagne de profilage ni dégrader les graphismes pour tenir un chiffre.

**À ce jalon.** Reprendre le boulevard, le café et l’avenue des Halles avec les cadrages archivés. Ajouter des trajets répétés dans chaque secteur, une poursuite multijoueur sous la pluie de nuit et un braquage avec foule. Mesurer temps GPU et processeur, images lentes, mémoire et chargements. Traiter les causes mesurées une à une. Comparer le rendu avant et après sur plusieurs niveaux de qualité. Réexaminer la cible DA3 de 60 images/s à 3440 × 1440 sur la machine de référence et vérifier une configuration plus modeste.

## Journal de reprise

| Date | Étape | Preuve et prochaine action |
| --- | --- | --- |
| 29/12/2026 | Plan établi | Audit et concepts disponibles. Prochaine action, lot 1A à l’entrée du marché. Reporter ici la première comparaison et les éventuels défauts de passage. |
| 29/12/2026 | 1A, 1B et 1E réalisés, 1C et 1D en cours | 16 comparaisons, cinq prises en jeu, accès vérifiés. Poursuivre les contrôles de pluie et de nuit. |

### Premier passage du 29 décembre · Lot 1 en cours

**Périmètre.** Les deux pignons de MARCHE_1, le café HALLES_B042 et huit emplacements de voirie aux cadrages 91 et 94. Trois maillages décoratifs sans collision, sept sources lumineuses locales. Aucune modification du plan viaire, des entrées, du trafic, du maillage de navigation, des deux CSV en cours de retouche ni du matériau commun des fenêtres. Pas de ressource Fab ajoutée.

- **1A.** Arcs et piles en pierre, détails de fonte et de laiton, lanternes, repères sur le cadran et étal de primeurs signalé sous la nef. Charpente, horloge et bornes conservées. Les fruits blanchissaient au premier essai. Après correction, le panneau est plus lisible de jour. Par temps sec à 23 h, le fond de l’étal reste lumineux.
- **1B.** Seuil, poignée, enseigne perpendiculaire et indication « CAFÉ • OUVERT ». Premier rang de bouteilles étiquetées, rayons éclairés, tiroir, tasses et machine à deux groupes. La machine a été décalée après comparaison pour laisser la caisse jouable visible. Sillons de l’écorce atténués, feuillage plus sobre. Le seul palmier concerné garde sa pose et sa collision. Le groupe compte toujours 130 sujets.
- **1C et 1D.** Grilles, joints et reprises de bitume calés sur les axes du plan. Deux variantes du sol existant réagissent à l’humidité. Le caniveau proche du débouché de rue a été décalé. Les reflets restent étendus au milieu de l’avenue. Revoir la signalisation, les raccords du mobilier et la lumière des fenêtres éloignées sans changer globalement les autres quartiers. Comparer les gyrophares et le freinage dans une même poursuite.
- **1E.** 16 paires de vues à 3 440 × 1 440, mêmes positions, orientations et commandes météo. Six de jour, quatre de nuit sèche, quatre de nuit pluvieuse, deux sous la pluie à 16 h. Piétons et voitures peuvent varier. Originaux locaux dans `Saved/Claude/DA4/avant` et `final`, avec leurs `parcours.json`. La première itération dans `apres` sert uniquement au diagnostic.

**Méthode et contrôles.** Réemploi des pièces de `blender/marche.py`, des repères de `blender/salles.py` et de la pose par paquets de `instances.py`. Matières issues de `Tools/nature/importer.py` et `Tools/graphismes/sols_textures.py`. Reprise avec Blender 5.2 en mode arrière-plan sur `Tools/ville_neuve/blender/da4.py` puis, après verrouillage LFS des ressources DA4 et de VN_Alignements_Palmiers, `python -I -B Tools/ville_neuve/lancer_unreal.py poser_da4 --rendu`. Nécessite le `boutiques.json` de DA2. Ne pas lancer le constructeur global. Les commandes `photos_da4.py` et `parcours_da4.py` attendent chacune un nom de dossier neuf sous `Saved/Claude/DA4`.

**Résultats.** Contrôle des immeubles vert, 16 essais du plan et 6 des vitrines réussis. Unreal 5.9, `HotPoint.TM3.Casse` 7/7, journal `Saved/Claude/DA4/controles/rapport_tests/index.json`. Le test Ville signale 14 poses d’animation à actualiser et 35 points d’apparition refusés. Aucun achat. Pas de profilage ni d’estimation de l’avancement global.

**Accès et parcours.** En partie, Unreal trouve 108 chemins sur 108 entre les points de part et d’autre des portes des boutiques ouvertes et un passage entre les bornes de chaque pignon. Sur les prises en troisième personne, le personnage en tenue sombre franchit le porche dans les deux sens et entre au café. La grille longe la bordure devant le palmier. La caisse reste visible à côté de la machine. L’écriteau « Ouvert » est un repère fixe de porte accessible. Il ne suit pas le délai de fermeture après un vol.

**Preuves locales.** Dans `Saved/Claude/DA4`, `porche` pour la prise d’entrée et le détail de la grille, `parcours24` pour la sortie, le café, l’aller de jour et le retour pluvieux à 23 h. Crochetage puis prise du volant confirmés dans le journal. Freinage rouge visible. Cinq prises en jeu montées à 24 images/s, départs repositionnés entre les prises. Dans les sorties Codex de cette session, `Halles-DA4.html` réunit les 16 comparaisons et `Halles-Parcours.mp4` dure 24,5 s. Les originaux et la vidéo restent hors Git.

**Prochaine vérification.** Faire le parcours complet depuis le carrefour jusqu’à la voiture sans repositionnement, contrôler la lisibilité des roues sous la pluie, le contraste de la tenue sombre au seuil du café et les feux de police en réseau. Garder les lots suivants ouverts et ne pas généraliser cette palette avant la validation du secteur témoin.
