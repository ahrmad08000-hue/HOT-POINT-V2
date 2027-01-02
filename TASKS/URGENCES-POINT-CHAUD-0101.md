# Point Chaud · Ce qu’il faut absolument faire
**1er janvier 2027 · Ville-Neuve · Priorités proposées après contrôle du projet local**

**Mise à jour du 2 janvier** · [Ville de 59 minutes](VILLE59.md). 10 voleurs et 5 policiers. Le [GDD maître](../Docs/GDD-COMPLET/24-GDD-MAITRE.md) reprend les décisions du créateur. [PC30](PC30-partie.md) reste le compte rendu du 1er janvier.

**À faire maintenant** · Tester hors ligne la cohérence du personnage, les guichets et les règles de service. Après autorisation d’héberger, jouer [les dix duels](PC30-duels.md) de [T132](T132-tir.md), puis la poursuite et l’arrestation.

| Étape du GDD | Avant de la valider |
|---|---|
| 1 · Tir | Dix duels humains en alternant les camps et les distances. Relever arme, distance, premier tir reçu, temps avant mise à terre, possibilité de se rendre, note sur 20 et cause de la défaite. Mesurer aussi la part des duels qui laissent une arrestation possible. |
| 2 · Poursuite | Refaire le trajet avec voiture civile puis sportive. Contrôler les quatre roues, le turbo et la glisse, puis refaire le même saut avec un observateur réseau. |
| 3 · Arrestation et retour | Menottes, libération possible, choix de l’envoi ou du convoi, cellule jouable et quatre issues. Une mort confirmée ramène le voleur au QG. Vérifier la libération de la place et la perte unique du sac. |
| 4 · Enquête | Montrer les cinq preuves au voleur, tester leur effacement et le mandat. Vérifier séparément les renforts déclenchés par le score et les alertes horaires. |
| 5 · Partie à deux PC | Deux profils isolés, deux camps, IA comptée, 59 min sans avance d’horloge. Bilan unique, nouvelle manche, note des deux joueurs. |
| 6 et 7 · Suite | Confiance des quartiers, otages et Journal du soir, puis vagues 2 et 3. |

## 2 janvier · Précision de conduite

Le [comparatif et ses mesures](CONDUITE-COMPARATIF.md) actualisent le bilan de conduite ci-dessous. À 120 km/h, un quart de commande donne désormais 20,1 % de la rotation disponible. Aucun des 450 freinages combinés ne conserve de poussée moteur. Les 66 contrôles ciblés passent et le jeu installé a démarré au QG. Prochain contrôle utile en ville avec une manette physique et le clavier, pour juger de la précision dans le trafic et du recul de caméra après les obstacles.

## 2 janvier · Conduite et reconnexion

Les six contrôles du rapport du 1er janvier ont été rejoués. Au premier passage, `T02q.Effets`, `T02q.SansAssets` et `T08a.Tables` passaient déjà. Les trois parcours `T02p.Plat` échouaient encore. Leurs seuils ont été conservés.

### Pourquoi le mouvement paraissait exagéré

- **Virage.** La direction réclamait toute l’adhérence latérale alors que le moteur continuait à pousser. La Kestrane Verdict, l’un des quatre profils avec transfert de charge par essieu, se retrouvait sur deux roues dans le virage à 120 km/h. La rotation tient maintenant compte de la courbe réelle et la poussée baisse en appui rapide. La direction reste volontairement arcade pour les rues étroites. Un virage à plus de 2 g demeure très sportif.
- **Drift.** Le retour au centre annulait l’angle demandé. Une propulsion ou une intégrale peut désormais tenir la dérive au gaz et la refermer en contre-braquant. La traction reprend plus vite sa ligne. Les commandes de demi-tour, de freinage et de relance restent distinctes.
- **Turbo.** La poussée arrivait en 90 ms. La pression monte désormais en 250 ms, avec un bonus moteur plafonné à 85 % au lieu de 120 %, puis dégressif entre 95 et 155 km/h. Le test part de 40 km/h avec une jauge pleine. Il vérifie l’absence de coupure précoce pendant trois secondes. Il ne garantit pas une poussée jusqu’à 299 km/h une fois la jauge vide.
- **Caméra.** La rotation du véhicule et le rappel après 3,5 s contrariaient le regard du conducteur. La souris ou le stick droit maintiennent un cap indépendant. Clic molette ou pression du stick droit pour reprendre le suivi. Le recul derrière la caisse varie de 1,80 à 9 m, avec une sonde anti-obstacle. Les secousses d’impact et le flou ont été réduits.
- **À pied.** L’ancienne table livrée indiquait 350 et 600 cm/s, le CSV indiquait 325 et 660 cm/s. Le saut de 595 cm/s du CSV aurait donné 1,81 m sur terrain plat. Le jeu et l’éditeur partagent désormais les vitesses du CSV et l’impulsion de 420 cm/s déjà utilisée par le jeu installé. La table a été réimportée sous verrou LFS. Le contrôle `T08a.Tables` compare toute la ligne au CSV.
- **Commandes réseau.** La dernière pédale pouvait rester active après l’arrêt des paquets et le passage des commandes datées aux commandes directes pouvait conserver une ancienne entrée. Le serveur relâche les touches après 0,5 s de silence et remet à zéro la commande au changement de conducteur.

### Reconnexion

Un voyage réseau complet a reproduit un plantage lors de la réplication. Le suivi du suspect changeait de joueur mais ses deux points de recherche conservaient une référence vers l’ancien état détruit. Le départ retire ces références et le retour rattache les deux points au nouvel état. La police conserve le lieu précis, le voleur reçoit sa propre information filtrée. Le temps de présence est conservé dans la réservation et disparaît avec elle en cas d’expiration.

Le premier lancement réseau a été interrompu. PowerShell avait scindé le paramètre d’adresse et le port écoutait sur toutes les interfaces. Seule une connexion locale apparaît dans ce journal. Les relances ont utilisé `'-MULTIHOME=127.0.0.1'`, vérifié dans Windows et les journaux. Aucun serveur permanent.

### Mesures à 60 images/s

Parcours plat, Kestrane Verdict. Les mesures de glisse sont des angles entre la caisse et sa direction de déplacement. Le parcours ne mesure pas les performances graphiques.

| Situation | Avant | Après |
|---|---:|---:|
| Glisse maximale en virage à 60 km/h | 12,0° | 4,4° |
| Vitesse conservée dans ce virage | 84 % | 100 % |
| Accélération latérale dans ce virage | 2,99 g | 2,57 g |
| Glisse maximale à 120 km/h, gaz et volant à fond | 21,67° | 1,99° |
| Minimum de roues au sol à 120 km/h | 2 | 4 |
| Drift, volant centré et gaz maintenu, moyenne de la dernière seconde | 0°, drift perdu | 23,9°, drift tenu |
| Retour durable sous 10° en contre-braquant | Encore instable à 1,50 s | 0,43 s |
| Turbo depuis 40 km/h, vitesse après 3 s | 197,3 km/h, coupure à 176 | 187,1 km/h, poussée continue |
| 0 à 100 km/h avec turbo | 1,60 s | 1,72 s |

La pointe mesurée sans turbo est de 314,2 km/h pour une fiche à 315 km/h. Lors du virage à 120 km/h, la glisse maximale est de 1,99° aux trois fréquences, avec quatre roues au sol. En conduite réelle, ce réglage reste à évaluer en rue étroite et sur bordure. Le sprint de 20 m enchaîné après la marche prend 3,07 s, la marche de 20 m depuis l’arrêt prend 6,23 s. Saut vertical mesuré à 90 cm.

### Livraison Windows

Le 2 janvier à 15 h 45, mise à jour sur place de `Jeu` par `Tools/fabriquer_jeu.ps1`. Les vérifications du manifeste avant et après installation ont réussi. Les tables DT_Joueur et DT_ConduitePoursuite et les CSV des profils sont présents. La préparation des ressources a donné 0 erreur et 518 avertissements, notamment sur des maillages, Blueprints et animations. Le démarrage hors écran en profil isolé a atteint le QG. Le journal signale un retard de textures lors de l’apparition du personnage après 1,9 s. Sortie normale, partie en attente et aucun serveur de jeu laissé actif. Journaux locaux dans `Saved/Claude/Jeu_fabrication/empaquetage.log` et `Saved/ControleVille/demarrage12.log`.

### Contrôles et limites

**58 contrôles réussis sur 58**, passage final du 2 janvier sur le code `05712e822`. Le lot comprend les six contrôles d’origine, les calculs de conduite, la montée et la descente, le saut hors véhicule, la caméra, le retour en partie, les mouvements à pied, les sacs et les dégâts répliqués. Les 1 350 relances du banc de calcul sont revenues sous 5° en une demi-seconde, à 30, 60 et 120 Hz. Ce sont des simulations de manœuvres, pas 1 350 parties.

- **Réseau de conduite.** Un joueur hôte et un invité dans l’éditeur, sur la boucle locale avec 50 ms de retard par sens et 1 % de pertes. En slalom, réponse au changement de direction en 150 ms avec prédiction, 267 ms sans. Sur 924 états du serveur, 918 ont trouvé leur équivalent dans l’historique. Écart de position au même pas de simulation de 0,38 cm en moyenne et de 20,4 cm au maximum. Le décalage entre les positions courantes de l’invité et du serveur atteint 4,73 m en roulant. Cette dernière mesure inclut le retard du réseau. Elle justifie un contrôle des collisions entre deux joueurs à grande vitesse.
- **Réseau de partie.** Serveur dédié temporaire et deux clients locaux. Trois passages réussis après correction de la piste. Dernier retour en 0,61 s avec 50 ms d’écart d’horloge. Le scénario réseau historique force quatre vies au voleur pour éprouver sa réapparition et la conservation des vies. Le scénario séparé `TR1.Deconnexion.Ville59` utilise une seule vie, deux déconnexions, un retour après 49:00 et aucune réservation après la mort.
- **Simulation et rendu.** L’éditeur utilise le rendu désactivé pour ce lot. Les angles, les commandes et les effets logiques ont été contrôlés. Le confort souris et manette, la lisibilité dans une rue encombrée et le rendu des collisions restent à noter en image.
- **Contrôle suivant.** Rejouer banque → boulevard → virage → extraction avec une traction, une propulsion et une intégrale. Vérifier la synchro au contact, le cas d’un porteur de sac déconnecté pendant une arrestation, les soldes de deux profils jusqu’au bilan et une manche complète à 15 joueurs. Aucun test de charge Internet ni hébergement permanent.

Extrait du journal local `Saved/ControleVille/testsRoute11.log`. Les mesures initiales sont dans `testsRoute1.log`, la reproduction du plantage dans `testsRoute8.log`. Le contrôle du renouvellement de la connexion dans `HotPoint.TR1.Partie.Reseau` s’active avec `'-MULTIHOME=127.0.0.1'` et `-HotPointTestRetourLocal` sur l’éditeur.

```text
T02c 20 m en marche : 6.233 s
T02c 20 m en course : 3.067 s
T02c saut : 90.0 cm (attendu 90.0 d'après 420 cm/s)
Reconnexion locale et compteurs synchronisés en 0.61 s, écart horloge 0.050 s
**** TEST COMPLETE. EXIT CODE: 0 ****
```

## 1 · À faire en premier

| Ordre | Travail concret | Preuve à garder avant de passer à la suite |
|---|---|---|
| P0.1 · Partie locale | Partir du titre avec deux profils d’essai, un voleur et un policier déjà débloqué. Reprendre le parcours du lanceur dans Ville-Neuve. Faire le braquage décrit ci-dessous puis une manche de 59 minutes sans saut d’horloge. | Vidéo des deux vues, heure et cause de chaque blocage, gains avant et après. Arriver au bilan, revenir dans la partie suivante, pouvoir de nouveau agir. |
| P0.2 · Serveur | Refaire les points sensibles sur serveur dédié local. Tester la déconnexion du porteur, la perte du policier pendant l’arrestation et le retour d’un joueur après le bilan. Rejouer avec 100 ms aller-retour et 1 % de pertes. | Une seule attribution du sac, des dégâts et des gains. Même état des vitres, alarmes, menottes, cellules, sorties et résultats sur le serveur et les clients. Aucune perte de profil. |
| P0.3 · Poursuite | Refaire exactement le même trajet banque → boulevard → virage serré → point de sortie, à 30, 60 et 144 images/s. Vérifier la vitesse à pied, la montée et la descente du véhicule, le turbo et la reprise d’adhérence. | Captures et mesures comparables. La voiture répond de façon prévisible au freinage, le joueur reprend le contrôle après le dérapage. Les essais automatiques reflètent la conduite retenue. |
| P0.4 · Version Windows | Version autonome construite et démarrée localement. Les deux tables de gestes et les quatorze séquences figurent au manifeste. Comparer les gestes, le son et les impacts à distance. | Même version sur deux PC du réseau local. Héberger, rejoindre, jouer, quitter, revenir et relancer sans outil développeur. Conserver la version et les journaux. |
| P0.5 · Charge | Monter par paliers de 2, 4, 8 puis 15 places. Distinguer les vrais clients des places occupées par l’IA. Tester banque sous alarme, foule, trafic et pluie, puis extraction simultanée. | Compter les déconnexions, mesurer le serveur et les temps d’image des clients, en particulier le 1 % le plus lent. Vérifier l’objectif de 60 images/s sur la machine de référence et expliquer les arrêts au-delà de 100 ms. |

**Règle d’arrêt proposée** — dès qu’une action bloque la partie, que le serveur contredit le joueur ou qu’un gain est dupliqué, garder le journal et l’état initial, corriger la cause et rejouer le même cas. Le premier parcours contrôlé est consigné dans PC30. Reporter la location d’un serveur et les comparaisons AMD/NVIDIA comme demandé.

### Parcours de référence à rejouer

1. **Démarrage.** Deux identités jetables, séparées du compte du créateur. Vérifier qu’au niveau 1 le joueur sait où aller et qu’au niveau 12 le choix policier est disponible. L’invité rejoint. Tester une ville à 10 voleurs et 5 policiers et relever les effectifs réels.
2. **Banque.** Viser `BANQUE_1`, avec deux caisses et six coffres définis dans [les lieux](../Data/Lieux.csv). Entrer, trouver le tiroir, obtenir le code, attendre l’ouverture, prendre le butin. Relever ce que voit le policier au premier délit et vérifier s’il peut intervenir à temps. L’invité tente de prendre le même butin.
3. **Poursuite.** Voler une voiture, franchir le boulevard, perdre le véhicule et continuer à pied. Vérifier que les deux joueurs voient le même bris de vitre. Provoquer une esquive de plaquage puis un contact valable. Contrôler une riposte de civil et une de commerçant.
4. **Deux issues à couvrir.** A — le voleur rejoint une sortie avec son sac. B — dans une autre tentative il est arrêté, fouillé et conduit en cellule. Vérifier le sort du sac, les conditions de retour, le paiement du policier et le cas d’égalité favorable à la police.
5. **Bilan.** Photographier argent, inventaire et XP avant la sortie, au bilan, après reconnexion et au départ suivant. Vérifier qu’un départ précoce est traité une seule fois. La manche suivante doit repartir sans ancien butin, alarme ou état d’arrestation résiduel.

Point de départ technique pour le test — [parcours actuel](../Tools/joueur/controle_partie_reelle.py), [extraction](../Tools/joueur/controle_dedie_extraction.py), [partie dédiée](../Tools/joueur/controle_dedie_partie.py) et [connexion à deux](../Tools/joueur/essai_deux.py). Le lanceur habituel utilise `-StableNullID`. Pour les essais automatisés avec gains, isoler les sauvegardes et employer des identités d’essai.

## 2 · Ce qui motive cet ordre

**Le parcours a déjà de bonnes bases.** L’hébergement et la connexion ont été vérifiés avec deux programmes sur un seul ordinateur ([bilan du 29 décembre, §7](BILAN-2912.md)). Le [parcours de référence DA1](DA1-direction-2712.md) passait par le titre, le salon, le vol d’une voiture et le bilan. L’horloge avait été avancée, sans banque ni réseau. À 3440 × 1440, les mesures donnaient 69 à 83 images/s et au moins un arrêt de 125 ms en voiture. Ce sont des mesures antérieures à la version actuelle.

**Distribution.** Le [jeu unique](../Jeu/) est lancé par le raccourci du Bureau. Les dossiers de livraison du 1er janvier ne sont plus utilisés.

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
| P2 | Élargir le contenu | Reprendre [les vingt mécaniques](GDD-COMPLET-VAGUES.md) dans l’ordre prévu. Pour la première vague, finir T119 sur les actions disponibles puis T114, T111, T112, T122 et T123. Essai par mécanique puis partie de 59 minutes et note sur 20 par vague. Reporter les gestes du chien, du véhicule bélier, du pied à la porte et du bouclier jusqu’à leurs actions jouables. |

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
