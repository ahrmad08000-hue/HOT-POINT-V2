# POINT CHAUD — Plan de production du jeu complet

> **Cible : le jeu complet V1.** Ce document organise la construction de la version complète décrite dans `GAME_DESIGN.md`. Il n'existe pas de jalon de livraison « prototype », de quartier gris destiné à devenir le produit, ni de version volontairement amputée des systèmes prévus.
>
> Les développeurs peuvent intégrer et tester le jeu par étapes techniques. Ces étapes servent à sécuriser l'intégration ; elles ne réduisent pas le périmètre fonctionnel du jeu final. Les règles de gameplay en vigueur sont dans `GAME_DESIGN.md`, le style dans `STYLE.md`, l'architecture dans `ARCHITECTURE.md`, et la coordination dans `TASKS/_ENCHAINEMENT.md`.

## 1. Objectif de production

Construire directement POINT CHAUD comme un jeu multijoueur complet : ville ouverte, deux camps jouables, parties avec matchmaking, serveurs dédiés, progression persistante, véhicules, armes, cambriolages, braquages, PNJ, police, extraction du butin, intérieurs, interface, communication et optimisation.

Le contenu fonctionnel de la V1 est celui de `GAME_DESIGN.md`. Une fonctionnalité décrite dans cette référence ne doit pas être retirée ou artificiellement simplifiée sous prétexte qu'une première version jouable doit être testée. Les fonctions explicitement classées V2 restent dans le périmètre futur prévu, sans devenir des interdictions générales.

## 2. Principes de construction

1. **Concevoir pour la version complète dès le départ.** Les systèmes sont conçus avec leurs vrais contrats réseau, données, sauvegardes, règles de sécurité et interactions avec les autres systèmes.
2. **Construire par systèmes intégrables.** Chaque session possède un périmètre clair et des fichiers propriétaires. Les dépendances sont définies avant le développement.
3. **Tester chaque système dans son contexte final.** Tests unitaires, réseau, serveur dédié, intégration, performance et essais de jeu sont réalisés au fil du développement. Un banc de test ou une carte de test n'est pas une version du jeu.
4. **Ne pas créer de version grise servant de produit intermédiaire.** Les lieux, véhicules, personnages, interface et effets visuels sont préparés pour le rendu final prévu ; les outils de test restent séparés du jeu livré.
5. **Aucune règle temporaire de prototype.** Une règle ne peut être limitée à un prototype ou repoussée à une étape ultérieure que si `GAME_DESIGN.md` ou une décision récente du créateur le prévoit explicitement.
6. **Une seule source de vérité pour les règles.** `GAME_DESIGN.md` contient les règles de jeu actuelles. Les fiches de tâches décrivent leur réalisation, sans créer une règle contradictoire. En cas de divergence, la règle la plus récente explicitement validée par le créateur prévaut et les documents concernés sont harmonisés.
7. **Validation du créateur.** Les sensations de conduite, de tir, de déplacement et d'interface sont vérifiées par des essais réels du jeu et des retours du créateur. L'interface de réglage du jeu est réservée au joueur : sensibilité, touches, son, musique et autres paramètres de ce type. Une éventuelle personnalisation de performances en garage doit être conçue comme une mécanique de progression distincte.

## 3. Grandes phases de production

Les phases indiquent les dépendances et l'ordre de construction. Elles ne constituent pas des versions simplifiées du produit.

| Phase | Périmètre à livrer |
| --- | --- |
| **A — Socle technique** | Projet Unreal 5.8, structure C++, contrats entre modules, données, gestion des erreurs, autorité serveur, réplication, configuration et automatisation des tests. |
| **B — Services multijoueurs** | Authentification et identifiants, amis et groupes, matchmaking, création et fermeture des parties, serveurs dédiés, reconnexion, synchronisation et persistance du profil. |
| **C — Monde et véhicules** | Carte complète, quartiers, routes, circulation légère, véhicules jouables et de police, systèmes de conduite adaptés aux catégories ou aux modèles, dégâts, effets, éclairage, météo, sons, navigation et interactions du monde. |
| **D — Joueurs et combat** | Personnages, apparence, déplacement, animations, armes, munitions, santé, armure, mise à terre, interactions et combat réseau. |
| **E — Criminalité et réponse policière** | Vols, cambriolages, braquages, civils, employés, otages transportés, boucliers humains, chaleur, signalements, police humaine et IA, arrestations, libérations, butin, cachettes et extraction. |
| **F — Contenu jouable** | Commerces, banque, yacht, grands coups, intérieurs, commissariat, planques, équipements, objets, véhicules rares et activités définies pour la V1. |
| **G — Expérience joueur** | Menus, HUD, cartes, inventaires, profil, progression, audio, voix, notifications, tutoriels, options, accessibilité et signalements. |
| **H — Stabilisation et sortie** | Tests de charge, tests multi-machines, sécurité, anti-triche, performances, compatibilité matérielle, sauvegardes, déploiement serveur, télémétrie, correction des défauts et préparation de la publication. |

Les phases peuvent se chevaucher lorsque les interfaces et responsabilités sont établies. Une session ne doit pas inventer seule un contrat partagé : elle le documente et le fait harmoniser avec les propriétaires concernés.

## 4. Définition de « terminé » pour un système

Un système n'est considéré comme complet que lorsque les points pertinents suivants sont vérifiés :

- Le parcours fonctionnel complet existe, y compris les cas normaux, erreurs, interruptions et reprises.
- Les règles importantes sont appliquées par le serveur lorsqu'elles affectent la partie multijoueur.
- Les données sont validées, persistées lorsqu'elles doivent l'être, et restaurées après reconnexion ou redémarrage prévu.
- Les autres systèmes concernés utilisent une interface documentée et stable.
- Les tests automatiques couvrent les comportements critiques et échouent réellement lorsqu'un défaut est introduit.
- Les essais réseau couvrent au minimum hôte, client, latence, perte de paquets et serveur dédié lorsque le système est concerné.
- Le coût CPU, mémoire, GPU, réseau et stockage est mesuré dans un scénario représentatif de la partie complète.
- Le comportement est vérifié selon les fréquences d'images et configurations retenues ; la relation entre fréquence d'images et physique est un choix d'architecture, pas une règle imposée.
- Les retours du créateur sont intégrés pour les sensations et l'expérience de jeu.
- La fiche, les données, le journal et les dépendances reflètent le fonctionnement réellement livré.

## 5. Validation du jeu complet

La validation se fait progressivement sur l'intégration réelle, avec les systèmes définitifs. Les environnements de test peuvent employer des cartes, bots, comptes et scénarios dédiés, mais ne constituent pas un produit prototype.

Les scénarios de validation comprennent notamment :

- Une partie complète avec les deux camps, les limites de joueurs définies dans `GAME_DESIGN.md`, les objectifs, les signalements, les arrestations et l'extraction.
- Les boucles de vol, cambriolage, braquage, transport du butin, perte du butin, libération d'un coéquipier et fin de partie.
- La circulation et les véhicules, avec les règles de vol et de conduite définies dans `GAME_DESIGN.md`.
- Les PNJ, les interactions de violence, les otages transportés et les boucliers humains.
- La sauvegarde et la restauration du profil, les amis, les groupes, le matchmaking et la reconnexion.
- Le serveur dédié, les clients distants, la charge maximale prévue et les comportements en cas de déconnexion.
- Les tests de sécurité, d'exploitation réseau et de stabilité.

## 6. Décisions de conception actuellement applicables

 ### Véhicules et conduite

- **Bus et camions :** exclus de la V1. Aucun modèle, véhicule de circulation, conducteur PNJ, apparition, interaction ou système de conduite ne doit être développé pour eux.
- **Voitures de circulation :** voitures légères de tourisme pilotées par l'IA ; non volables et non conduisibles par les joueurs. Elles doivent céder le passage et ne pas bloquer les poursuites.
- **Voitures garées et rares :** elles restent des objectifs de vol, selon les règles de `GAME_DESIGN.md`. Les camping-cars garés sont conservés dans la limite définie par TC1.
- **Conduite :** aucune règle n'impose une conduite commune à toutes les voitures. Chaque modèle peut partager des réglages ou disposer de son propre comportement.
- **Police :** les voitures banalisées sont autorisées.
- **Marques et logos :** les marques automobiles et logos réels ou fictifs sont autorisés.
- **Réglages :** l'interface de réglage du jeu est réservée au joueur (sensibilité, touches, son, musique et autres paramètres de ce type).
- **Fréquence d'images :** la relation entre la fréquence d'images et la physique est un choix d'architecture et de conception ; l'indépendance stricte à la fréquence d'images n'est pas une interdiction imposée.
- **Caméra et physique :** les effets de caméra peuvent être couplés à la physique lorsqu'un effet de jeu le justifie.
- **Temps en réseau :** les effets de ralentissement ou de dilatation temporelle du monde en réseau sont autorisés à concevoir et à tester.
- **Aspiration automobile :** autorisée.

### Gameplay

- **Otages et boucliers humains :** le transport d'otages et l'utilisation de personnages comme boucliers humains sont autorisés ; leurs règles, animations, réactions policières et conditions d'interruption sont à concevoir.
- **Drogues et médicaments :** leur représentation, y compris celle de substances et médicaments réels, est autorisée dans le jeu.
- **Violence :** le gameplay peut permettre de menacer, frapper, blesser et tuer des personnages. Les règles de combat, de réaction des PNJ et de conséquences doivent être décrites dans `GAME_DESIGN.md`.
- **Manette :** elle peut être configurée, activée et testée dès qu'un système ou un essai en a besoin ; aucun jalon préalable ne l'interdit.

### Ressources

- Les ressources, formats, packs, sons, modèles et médias fournis ou autorisés par le créateur peuvent être examinés, inventoriés, adaptés et utilisés.
- **Style et allègement** (décision du créateur, 12/11) : tout le visuel passe en 3D stylisée semi-cartoon avec les budgets de `STYLE.md` §10. La tâche `TASKS/TSA-style-allege.md` passe **avant** toute nouvelle série d'assets et avant la vague 1 des bâtiments exploitables (`TASKS/TBE-batiments-exploitables.md`).

## 7. Organisation des sessions et des tâches

- Un système possède un responsable identifié et une fiche de tâche.
- Les fichiers partagés ont un propriétaire explicite ; toute modification croisée est coordonnée.
- Les contrats entre systèmes sont documentés avant leur utilisation par plusieurs sessions.
- Les tâches sont ordonnées par dépendances, pas par l'existence d'un prototype minimal.
- Une tâche ne se dit pas terminée uniquement parce que le code compile : ses tests, son intégration, ses mesures et ses validations doivent être terminés.
- Le cycle de travail détaillé est défini dans `TASKS/_CYCLE_COMPLET.md`. Les propriétaires, branches, créneaux et règles de coordination sont définis dans `TASKS/_ENCHAINEMENT.md`.

## 8. Références

- [TC4 · Conduite et sensations de jeu](TASKS/TC4-sensations.md) — Le 28/12, quatre voitures pilotes intégrées. Reprendre par les essais humains sur carte et les réglages en partie avant extension aux 71 autres profils.
- Règles de jeu : `GAME_DESIGN.md`
- Règles visuelles : `STYLE.md`
- Architecture technique : `ARCHITECTURE.md`
- Consignes générales de développement : `AGENTS.md` et `CLAUDE.md`
- Cycle complet d'une tâche : `TASKS/_CYCLE_COMPLET.md`
- Coordination des sessions : `TASKS/_ENCHAINEMENT.md`
- Liste des systèmes et tâches : `TASKS/JEU-COMPLET.md`
