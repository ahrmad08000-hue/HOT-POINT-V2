# Point Chaud · Ce qu’il faut absolument faire
**1er janvier 2027 · Ville-Neuve · Priorités proposées après contrôle du projet local**

**Feuille de route V1** · Le [GDD maître, §16 à 18](../Docs/GDD-COMPLET/24-GDD-MAITRE.md) validé le 1er janvier remplace les anciennes durées et capacités. Une partie dure 30 minutes pour quatre joueurs par camp, IA comprise. Les quatorze places viennent ensuite. [PC30](PC30-partie.md) décrit le parcours déjà contrôlé en local et ses limites.

**À faire maintenant** · Jouer [les dix duels](PC30-duels.md) de [T132](T132-tir.md), puis la poursuite et l’arrestation. Capturer sur les deux écrans le premier point où le joueur perd le contrôle ou ne comprend plus la conséquence de son action. Ne pas retoucher la direction de base déjà approuvée pour faire passer un ancien essai de conduite.

| Étape du GDD | Avant de la valider |
|---|---|
| 1 · Tir | Dix duels humains en alternant les camps et les distances. Relever arme, distance, premier tir reçu, temps avant mise à terre, possibilité de se rendre, note sur 20 et cause de la défaite. Mesurer aussi la part des duels qui laissent une arrestation possible. |
| 2 · Poursuite | Refaire le trajet avec voiture civile puis sportive. Contrôler les quatre roues, le turbo et la glisse, puis refaire le même saut avec un observateur réseau. |
| 3 · Arrestation et retour | Menottes pendant 30 s, libération possible, choix de l’envoi ou du convoi, cellule jouable et quatre issues. Tester le retour du voleur mort en 90 s avec dette ou en 15 s par un allié. Vérifier la perte unique du sac et les rôles Guetteur et Central. |
| 4 · Enquête | Montrer les cinq preuves au voleur, tester leur effacement et le mandat. Vérifier séparément les renforts déclenchés par le score et les alertes horaires. |
| 5 · Partie à deux PC | Deux profils isolés, deux camps, IA comptée, 30 min sans avance d’horloge. Bilan unique, nouvelle manche, note des deux joueurs. |
| 6 et 7 · Suite | Confiance des quartiers, otages et Journal du soir, puis vagues 2 et 3. |

## 1 · À faire en premier

| Ordre | Travail concret | Preuve à garder avant de passer à la suite |
|---|---|---|
| P0.1 · Partie locale | Partir du titre avec deux profils d’essai, un voleur et un policier déjà débloqué. Reprendre le parcours du lanceur dans Ville-Neuve. Faire le braquage décrit ci-dessous puis une manche de 30 minutes sans saut d’horloge. | Vidéo des deux vues, heure et cause de chaque blocage, gains avant et après. Arriver au bilan, revenir dans la partie suivante, pouvoir de nouveau agir. |
| P0.2 · Serveur | Refaire les points sensibles sur serveur dédié local. Tester la déconnexion du porteur, la perte du policier pendant l’arrestation et le retour d’un joueur après le bilan. Rejouer avec 100 ms aller-retour et 1 % de pertes. | Une seule attribution du sac, des dégâts et des gains. Même état des vitres, alarmes, menottes, cellules, sorties et résultats sur le serveur et les clients. Aucune perte de profil. |
| P0.3 · Poursuite | Refaire exactement le même trajet banque → boulevard → virage serré → point de sortie, à 30, 60 et 144 images/s. Vérifier la vitesse à pied, la montée et la descente du véhicule, le turbo et la reprise d’adhérence. | Captures et mesures comparables. La voiture répond de façon prévisible au freinage, le joueur reprend le contrôle après le dérapage. Les essais automatiques reflètent la conduite retenue. |
| P0.4 · Version Windows | Version autonome construite et démarrée localement. Les deux tables de gestes et les quatorze séquences figurent au manifeste. Comparer les gestes, le son et les impacts à distance. | Même version sur deux PC du réseau local. Héberger, rejoindre, jouer, quitter, revenir et relancer sans outil développeur. Conserver la version et les journaux. |
| P0.5 · Charge | Monter par paliers de 2, 4 puis 8 places. Distinguer les vrais clients des places occupées par l’IA. Tester banque sous alarme, foule, trafic et pluie, puis extraction simultanée. | Compter les déconnexions, mesurer le serveur et les temps d’image des clients, en particulier le 1 % le plus lent. Vérifier l’objectif de 60 images/s sur la machine de référence et expliquer les arrêts au-delà de 100 ms. |

**Règle d’arrêt proposée** — dès qu’une action bloque la partie, que le serveur contredit le joueur ou qu’un gain est dupliqué, garder le journal et l’état initial, corriger la cause et rejouer le même cas. Le premier parcours contrôlé est consigné dans PC30. Reporter la location d’un serveur et les comparaisons AMD/NVIDIA comme demandé.

### Parcours de référence à rejouer

1. **Démarrage.** Deux identités jetables, séparées du compte du créateur. Vérifier qu’au niveau 1 le joueur sait où aller et qu’au niveau 12 le choix policier est disponible. L’invité rejoint. Tester une partie 4 contre 4 avec IA pour les places vides et relever les effectifs réels.
2. **Banque.** Viser `BANQUE_1`, avec deux caisses et six coffres définis dans [les lieux](../Data/Lieux.csv). Entrer, trouver le tiroir, obtenir le code, attendre l’ouverture, prendre le butin. Relever ce que voit le policier au premier délit et vérifier s’il peut intervenir à temps. L’invité tente de prendre le même butin.
3. **Poursuite.** Voler une voiture, franchir le boulevard, perdre le véhicule et continuer à pied. Vérifier que les deux joueurs voient le même bris de vitre. Provoquer une esquive de plaquage puis un contact valable. Contrôler une riposte de civil et une de commerçant.
4. **Deux issues à couvrir.** A — le voleur rejoint une sortie avec son sac. B — dans une autre tentative il est arrêté, fouillé et conduit en cellule. Vérifier le sort du sac, les conditions de retour, le paiement du policier et le cas d’égalité favorable à la police.
5. **Bilan.** Photographier argent, inventaire et XP avant la sortie, au bilan, après reconnexion et au départ suivant. Vérifier qu’un départ précoce est traité une seule fois. La manche suivante doit repartir sans ancien butin, alarme ou état d’arrestation résiduel.

Point de départ technique pour le test — [parcours actuel](../Tools/joueur/controle_partie_reelle.py), [extraction](../Tools/joueur/controle_dedie_extraction.py), [partie dédiée](../Tools/joueur/controle_dedie_partie.py) et [connexion à deux](../Tools/joueur/essai_deux.py). Le lanceur habituel utilise `-StableNullID`. Pour les essais automatisés avec gains, isoler les sauvegardes et employer des identités d’essai.

## 2 · Ce qui motive cet ordre

**Le parcours a déjà de bonnes bases.** L’hébergement et la connexion ont été vérifiés avec deux programmes sur un seul ordinateur ([bilan du 29 décembre, §7](BILAN-2912.md)). Le [parcours de référence DA1](DA1-direction-2712.md) passait par le titre, le salon, le vol d’une voiture et le bilan. L’horloge avait été avancée, sans banque ni réseau. À 3440 × 1440, les mesures donnaient 69 à 83 images/s et au moins un arrêt de 125 ms en voiture. Ce sont des mesures antérieures à la version actuelle.

**Distribution.** La [copie Windows du 1er janvier](../Saved/Claude/PC30/Livraison5/Windows/) démarre sans éditeur. Utiliser son propre `Jouer.bat`. La copie du 6 décembre et les livraisons intermédiaires sont incomplètes. Le [compte rendu](PC30-partie.md#version-windows-locale-du-1er-janvier) détaille les essais et les avertissements. Le contrôle réseau sur deux machines reste ouvert.

**Contenu visible.** [Lieux](../Data/Lieux.csv) recense 128 entrées pour Ville-Neuve et 6 pour le prototype. Une ligne ne garantit ni un intérieur ni une interaction. [Catalogue](../Data/Catalogue/Objets.csv) déclare 53 objets en jeu sur 212. [Révélation](../Data/Interface/Revelation.csv) marque 9 entrées prêtes sur 31. Ces chiffres décrivent les tables, aucun ne mesure l’avancement global. **Vérifier en priorité la banque** — le scénario réseau de S13 passe mais la ligne de révélation BANQUE est au niveau 20 avec `pret=0`. La fonction d’interface `Ouvert` renvoie faux pour cette ligne. Vérifier ce que découvrent réellement les niveaux 1 et 20 avant de modifier l’accès au bâtiment.

### Historique avant PC30 · contrôles Unreal du 1er janvier

Compilation de l’éditeur réussie. Seules les tables de gestes des civils et des commerces ont été régénérées. Journaux locaux dans `Saved/Claude/T119/`. Les exécutions sans rendu contrôlent les règles et la réplication. Elles ne mesurent ni la fluidité ni le plaisir de jeu.

- **Premier passage ciblé, tests6.log — 20 réussites sur 28.** Les lieux livrés, les noms de carte, les astuces, les règles de recherche et les deux tests d’économie passent. Le constat sur les noms des Halles du 29 décembre est donc à réévaluer en image avant d’y consacrer du temps.
- **Cinq échecs de conduite** — `T02p.Plat.30/60/144` et `T02q.Effets/SansAssets`. Turbo coupé à 176 km/h alors que le test demande 95 % de la pointe du véhicule, soit 299 km/h ici. À 60 images/s le virage à 60 km/h produit 12° de glisse pour 10° attendus. Le dérapage se termine trop tôt dans un scénario. Traces au sol et montée de l’effet turbo divergent également. Comparer les réglages réellement appliqués au véhicule, sa fiche et la physique avant de changer les seuils.
- **Un écart de référence** — `T08a.Tables` attend 4,1 et 5 m/s. [Joueur.csv](../Data/Joueur.csv) définit 3,25 et 6,6 m/s. Chronométrer 20 m en jeu et vérifier l’intention du réglage TC3. Éviter de ralentir le joueur seulement pour satisfaire l’ancien test.
- **Second passage ciblé, tests8.log — 88 réussites sur 89.** Passage réussi pour les commerces, la banque, les gestes T119, la mêlée, les civils, les règles de départ, d’extraction, de déconnexion et de bilan. L’essai réseau de partie vérifie aussi la séparation des informations entre camps. La travée cassée sur serveur dédié (`T04c.ReseauDedie`) a échoué au premier passage puis réussi au deuxième. Rechercher une intermittence en situation de jeu.
- **Ambiance** — `TSA.Reseau` échoue lors des deux lancements sans audio. Le même contrôle exige une pluie supérieure à 0,6 **et** une couche sonore en lecture chez l’hôte et l’invité. Avec le moteur sonore activé, cet essai et celui de la travée cassée passent tous les deux dans `tests9.log`. Relancer les essais sonores avec audio.

**Bilan des trois passages** — 107 réussites sur 113 contrôles distincts en retenant le dernier résultat de chacun. Les six échecs concernent la conduite et la vitesse à pied. Cette sélection couvre plusieurs systèmes et deux états du dossier local. Il reste à exécuter la suite complète sur une version figée. Pour les animations, les [preuves de T119](T119-mecanique.md) comprennent aussi deux séries de 70 captures en jeu.

## 3 · À perfectionner ensuite

| Priorité | Élément | Amélioration et signe de réussite |
|---|---|---|
| P1 | Combat et animations | Avec les huit objets de contact équipés, tester marche, sprint, virage, accroupissement et interruption par arrestation. Filmer le porteur et l’invité. Mains sur les poignées, jambes qui poursuivent la foulée, geste lisible avant le coup, aucun bras en double. Créer dans Blender une prise spécifique à deux mains pour la batte. Garder les tirs humains immédiats. |
| P1 | Police et voleur | Mesurer depuis chaque camp combien de temps prend le premier objectif. Vérifier la lisibilité de l’indice, du motif de recherche, du temps restant en cellule et du lieu de sortie. Un joueur neuf doit savoir quoi tenter après son premier échec. |
| P1 | Ville et performances | Mesurer en roulant sur le boulevard, dans les Halles, devant la banque, près de la gare et au port. Refaire le trajet de nuit sous la pluie. Examiner le chargement des quartiers et l’avertissement de navigation signalant une collision de 500 078 triangles avant de retoucher les matériaux. |
| P1 | Progression | Après dix vraies parties sur un profil de mesure, comparer les gains nets par camp, les sorties avant la 20e minute et les achats réellement utiles. Contrôler que chaque objet vendu peut être utilisé. |
| P2 | Élargir le contenu | Reprendre [les vingt mécaniques](GDD-COMPLET-VAGUES.md) dans l’ordre prévu. Pour la première vague, finir T119 sur les actions disponibles puis T114, T111, T112, T122 et T123. Essai par mécanique puis partie de 30 minutes et note sur 20 par vague. Reporter les gestes du chien, du véhicule bélier, du pied à la porte et du bouclier jusqu’à leurs actions jouables. |

**Fiche à remplir à chaque incident** — révision, carte, profil d’essai, rôle, heure de partie, manipulation, résultat attendu, résultat observé chez chacun, capture, extrait du journal, correction et résultat après répétition. Noter séparément les problèmes qui bloquent la partie et les améliorations de confort.

## 4 · Suivi des essais prioritaires

| Essai | État au 1er janvier | Résultat et preuve à ajouter |
|---|---|---|
| Banque → poursuite → sortie → bilan → nouvelle manche | Banque, bilan et relance vérifiés séparément de la poursuite et de la sortie. À jouer en continu | Durée, premier blocage, captures des deux bilans |
| Arrestation → cellule → retour | À jouer avec deux profils | Sort du sac et délai avant de rejouer |
| Départ du porteur et reconnexion | Règles isolées testées | Soldes et inventaires après reconnexion |
| Trajet à trois fréquences d’image | Effets et variantes sans ressources revérifiés. Trois anciens essais de conduite à diagnostiquer | Comparatif du trajet et du temps de reprise |
| Version Windows sur deux PC | Construite et démarrée sur un PC, à essayer sur deux | Révision et journaux des deux machines |
| 8 places en ville | À mesurer sur cette version | Nombre de clients réels, IA et temps d’image |

Références de conception — [GDD maître prioritaire](../Docs/GDD-COMPLET/24-GDD-MAITRE.md), [ordre de construction](../Docs/GDD-COMPLET/16-VERDICT-ET-ORDRE-DE-CONSTRUCTION.md), [partie et extraction](T01-boucle-partie.md), [état des animations](T119-mecanique.md), [journal](_JOURNAL.md).
