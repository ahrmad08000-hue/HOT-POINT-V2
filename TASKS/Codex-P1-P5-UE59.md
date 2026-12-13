# HOT POINT | Plan de développement P1 à P5

**12 décembre 2026 · Version 1 · Validé le 12 décembre 2026**

**Accord du créateur** — Autoriser l’évaluation de la version actuelle, puis les améliorations P1 à P5 sur une branche dédiée et leur vérification. La fusion dans la branche de travail commune, les achats et la publication du jeu restent hors périmètre.

La migration vers Unreal Engine 5.9 est déclarée terminée par le créateur. Elle ne sera pas refaite. Le feu vert couvre l’audit et les améliorations.

## 1. Ordre des opérations après accord

1. **Identifier la version de référence.** Relever la branche et le commit après migration, les changements locaux, les fichiers Git LFS manquants et les travaux en cours des autres sessions. Vérifier les droits d’écriture et la disponibilité des ressources locales. Préserver les changements non publiés. Si une copie de travail est incomplète, documenter ce qui manque avant de comparer.
2. **Évaluer les cinq axes avant la première modification.** Faire l’inventaire P1, jouer les scénarios P2 à P5 sur la version actuelle et conserver les résultats. Communiquer la note de départ, ses preuves et les défauts prioritaires. Le feu vert couvre aussi la suite.
3. **Améliorer par petits lots.** Commencer par les défauts bloquants de P1, puis traiter P2 à P5. Isoler chaque changement dans Git, avec sa justification, son test et sa procédure de retour arrière. Faire relire les changements avant leur livraison.
4. **Rejouer les mêmes essais.** Présenter les deux notes sur 20, l’écart, les mesures et les limites. Signaler les pistes écartées et les régressions éventuelles.

## 2. Travaux et critères de réussite

| Axe | Diagnostic et intervention prévue | Preuve attendue |
|---|---|---|
| **P1 · Intégration et fiabilité** | Comparer les sources, réglages, correctifs, cartes, sons et ressources du pack à Hot Point. Classer chaque famille comme active, partielle, inactive, absente ou incompatible. Vérifier en jeu le mode réellement chargé. Corriger les références cassées et les écarts utiles identifiés. | Tableau reliant source, destination, état et test. Chargement des contenus retenus sans nouvelle erreur. Tests existants concernés au vert. |
| **P2 · Conduite et caméra** | Comparer la conduite actuelle et le mode du pack sur les mêmes véhicules. Examiner freinage, reprise d’adhérence, drift, direction à haute vitesse et visibilité en virage. Ajuster les réglages ciblés et le C++ si nécessaire. | Chronos 0–100 km/h, distance 100–0, temps de stabilisation après glisse, pertes de visibilité et essai manette/clavier. Comparaison filmée si la capture est disponible. |
| **P3 · Véhicules et audio** | Contrôler les associations moteur, son, carrosserie et roues. Vérifier les dépendances audio disponibles en 5.9. Traiter en priorité les ruptures de son au changement de rapport, les décalages de régime et les défauts visuels observés. | Séquence ralenti, accélération, passage de rapport, décélération, choc. Contrôle intérieur et extérieur, puis à distance pour un second joueur. |
| **P4 · Ville et décors** | Inventorier District, RaceTrackComplex et les objets d’environnement. Distinguer les modèles complets des matériaux isolés. Sélectionner une rue existante pour une première intégration cohérente avec le style de Hot Point. | Vues avant/après au même endroit, collisions et circulation vérifiées, mémoire et temps de rendu comparés. Étendre uniquement les améliorations validées sur cette rue. |
| **P5 · Gameplay et IA** | Étudier les profils de conduite, la circulation et les courbes d’équilibrage. Améliorer en priorité les réactions des civils et la poursuite policière, du premier signalement à la perte de contact. Préserver les règles de progression et les décisions du serveur. | Poursuites répétées avec trafic identique. Compter blocages, collisions évitables, pertes de cible incohérentes et désaccords entre clients. Vérifier que le joueur peut comprendre comment il a semé la police. |

Les interventions dépendent des défauts constatés. Un réglage déjà meilleur dans Hot Point sera conservé. Pour toute nouvelle création visuelle, appliquer la procédure de choix du projet avant de lancer une série.

## 3. Protocole Unreal Engine 5.9

- Utiliser exclusivement l’installation **5.9** associée au projet pour l’éditeur, la compilation, les tests et la préparation des contenus. Vérifier les chemins des scripts et les versions des plugins. Isoler les ressources provenant de 5.8 avant conversion. Conserver les originaux.
- Vérifier les outils disponibles dans cette installation et la documentation Epic avant un nouveau procédé. Utiliser **Unreal Insights** pour les ralentissements CPU et GPU, **Memory Insights** pour les allocations, **Asset Audit** et **Reference Viewer** pour les dépendances, **Automation Tests** et les sessions multijoueurs pour les régressions. Utiliser les connexions MCP prévues par le projet.
- Fixer les conditions de comparaison dès le départ. Même PC, résolution, qualité graphique, version de compilation, trajet, trafic, météo et paramètres réseau. Attendre la fin de la compilation des shaders. Séparer le premier chargement des mesures en régime stable.
- Prendre une voiture de départ et une voiture de police. Parcourir une ligne droite, une épingle, une rue dense et une poursuite à deux clients. Faire **trois passages par scénario et par version**, conserver la médiane et l’étendue. Répéter si les résultats sont trop dispersés.
- Comparer temps d’image médian et 95e centile, mémoire maximale, chargement et erreurs réseau. Une dégradation répétée de plus de **5 %** du temps d’image au 95e centile ou de la mémoire déclenche une analyse avant de retenir le changement. Ce seuil est proposé pour la comparaison. Tout nouveau plantage, blocage ou défaut de synchronisation critique empêche de valider le lot.

## 4. Barème commun aux deux versions

La note représente la qualité de Hot Point sur le périmètre P1 à P5. Elle ne couvre pas l’ensemble des fonctionnalités commerciales du jeu.

| Axe | Critères et maximum | Avant | Après |
|---|---|---|---|
| P1 | Fiabilité des intégrations 2 · Stabilité et performance 2 | — /4 | — /4 |
| P2 | Maîtrise du véhicule 2 · Caméra 1 · Ressenti du créateur 2 | — /5 | — /5 |
| P3 | Cohérence des véhicules 1 · Son moteur et spatialisation 2 | — /3 | — /3 |
| P4 | Cohérence visuelle 1 · Collisions 1 · Fluidité de la rue 1 | — /3 | — /3 |
| P5 | Poursuite et lisibilité 2 · Civils 1 · Équilibre 1 · Réseau 1 | — /5 | — /5 |
| **Total** | **Objectif du projet ≥ 18/20** | **— /20** | **— /20** |

Pour chaque critère, attribuer 0 % si inutilisable, 25 % si souvent bloquant, 50 % si fonctionnel avec défauts fréquents, 75 % si fiable avec défauts mineurs, 100 % si les scénarios passent sans défaut perceptible et que les mesures le confirment. Justifier chaque score par une observation. Arrondir uniquement le total au dixième.

Pour le ressenti, le créateur note le même trajet sur 20 avant et après, avec trois remarques courtes. Diviser cette note par dix pour les deux points correspondants. Si un test manque, afficher les points réellement évalués et garder le total provisoire. Ne jamais remplacer une mesure absente par une estimation. Une amélioration n’est retenue que si son bénéfice est observable sans régression critique.

## 5. Livrables après exécution

- Inventaire comparatif du pack et du jeu, avec anomalies classées par impact.
- Bilan initial communiqué avant modification et bilan final sur la même grille.
- Changements isolés et réversibles, résultats des tests 5.9, captures ou traces disponibles, liste des fichiers touchés.
- Synthèse des gains, limites, risques restants et dépenses éventuelles. Aucun achat ni serveur payant prévu.
