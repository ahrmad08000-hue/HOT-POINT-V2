# POINT CHAUD — proposition du QG pour le système de chaleur (20/10/2026)

> **Statut : adopté par Ahrmad le 20/10 (11 h)** : oui aux questions 1 à 4 ; la prime de cavale (5) attend le test du système (après T10). Reporté dans `GAME_DESIGN.md` (§3, §5, §8, §14, §16), `PROTOTYPE.md` §5 (T04b, T07b, T09a), `TASKS/_ENCHAINEMENT.md`, `ARCHITECTURE.md` (§3, §6) et la fiche `TASKS/T04b-piste.md`. Ce document garde la genèse ; en cas d'écart, `GAME_DESIGN.md` fait foi. Tous les chiffres sont des **hypothèses à tester** (versions facile / moyen / dur de l'ARRÊT J1).
> Vient de `Docs/Recherche/Chaleur-systemes-existants.md` (ce que font GTA, RDR2, NFS, Watch Dogs, Payday, The Division…). Règle de construction : **la logique du réel, simplifiée pour rester arcade** ; chaque mécanisme dit ce qui vient du réel.

## 1. L'idée en une phrase

**Le point chaud, c'est toi.** Chaque délit laisse une trace chaude sur la carte de la police ; la police suit les traces, pas le bandit. Trois morceaux :

| | Question | Ce que c'est |
| --- | --- | --- |
| **La Chaleur** | *Combien* la ville réagit ? | La jauge 0 à 100 à 4 paliers (gardée), plus une **posture** : voleur ou tireur |
| **La Piste** | *Où* la police te cherche ? | Un **point chaud** sur sa carte, nourri par des **signalements** réels, qui **vieillit** et porte une **description** |
| **Le Central** | *Qui* fait quoi ? | Envoie les policiers IA sur les points les plus chauds et parle aux policiers humains par radio |

Et la vraie nouveauté : **le bandit voit la même image que la police.** Il voit son propre point chaud (où on le cherche, depuis quand, à quelle précision) et ce qui le trahit (sa voiture, son sac, sa tenue). Aucun jeu ne le fait aussi franchement ; GTA VI s'en approche avec ses « indicateurs de chaleur », en solo.

Pourquoi « point chaud » : c'est le nom du cercle rouge sur la carte de la police, et c'est le thermomètre dans l'écran du bandit. Le titre du jeu dit la mécanique.

## 2. La Chaleur (combien la ville réagit)

Gardé tel quel : 0 à 100, 4 paliers, points par acte (`ChaleurActes.csv`), barre « oubli » (`Oubli.csv`), jauge de repérage (T07a).

**Nouveau : la posture.** Les actes sont de deux sortes :

| Sorte | Actes | Réel |
| --- | --- | --- |
| **Délit** | Cambriolage, alarme, butin porté, vol de voiture | Un suspect à interpeller |
| **Violence** | Coup, tir, percuter un policier, voler une voiture de police | Un suspect « armé et dangereux » |

- Un acte de violence **signalé** (vu ou entendu) met le bandit en posture **« armé »** ; sans violence signalée, il reste **« à interpeller »**.
- **Police IA** : sur un « à interpeller », elle **plaque et menotte, ne tire pas** ; sur un « armé », elle **tire** (selon le palier, section 4).
- **Policier humain** : libre de tirer sur tout recherché (règle actuelle). En version 1, tirer sur un « à interpeller » coûte de l'**Intégrité** dans son profil.
- La posture **retombe** quand le bandit perd un palier sans nouvelle violence.
- Pourquoi : un voleur qui ne tire jamais n'est jamais visé (juste, arcade, pas de sang pour rien) ; sortir son arme devient un **vrai choix**, pas un réflexe. RDR2 fait « recherché » contre « mort ou vif » ; Cyberpunk, qui tire sur tout, est le contre-exemple.

## 3. La Piste (où la police te cherche) — le cœur du système

### 3.1 Les signalements

La police n'apprend jamais rien par magie. Chaque information vient d'une **source**, avec un **délai**, une **précision** et une **répétition**. Le bandit peut **éviter chaque source** par son jeu : c'est là qu'est le talent.

| Source | Réel | Délai | Précision | Répétition | Quand |
| --- | --- | --- | --- | --- | --- |
| **Alarme d'un lieu** (fouille bruyante) | L'alarme appelle le central | 0 s | 30 m | une fois | Prototype (T06a) |
| **Alarme d'une voiture volée** | Antivol | 0 s | 30 m | une fois | Prototype (T04, déjà là) |
| **Vu par un policier IA** (jauge pleine) | Il le dit à la radio | 0 s | 5 m | toutes les 2 s tant que vu | Prototype (T07a) |
| **Vu par un policier humain** (étiquette rouge à l'écran 1 s) | Idem, automatique | 0 s | 10 m | toutes les 5 s tant que vu | J1 (T09a) |
| **Coup de feu** | On l'entend de loin | 0 s | 60 m (pistolet), 40 m (rafale) | à chaque rafale, 5 s au moins | J2 (T05b) |
| **Témoin civil** (piéton, voiture civile) | Il appelle, ça prend du temps | 15 s | 50 m + **direction** | une fois par témoin, 30 s | Version 1 (TM2) |
| **Caméra de carrefour** (voiture recherchée sous un feu) | Vidéosurveillance | 2 s | 10 m + direction | un feu toutes les 15 s | Version 1 (125 feux sur la carte) |
| **Traceur de la voiture** (sportive, muscle) | GPS antivol | 0 s | 20 m | toutes les 20 s tant qu'on est dedans | Version 1 |
| **Traceur du sac** (bijouterie, banque) | Balise dans le sac | 0 s | 30 m | toutes les 30 s hors planque | Version 1 |

**Le palier décide comment le Central traite le signalement** : c'est ici que « de plus en plus précis » devient une logique et non une période fixe.

| Palier | Délai de traitement | Précision | Réel |
| --- | --- | --- | --- |
| 1 | 20 s | × 2 | Un appel de routine, mal localisé |
| 2 | 10 s | × 1,5 | Priorité |
| 3 | 5 s | × 1 | Cellule de crise |
| 4 | 2 s | × 0,5 + **traque** : position presque exacte toutes les 5 s, sauf en planque ou point d'extraction (règle actuelle gardée) | Toute la ville est sur lui |

Exemple : au palier 1, une alarme de supérette devient un point de 60 m sur la carte de la police **20 s plus tard** (le bandit a eu le temps de partir : juste et réaliste). Au palier 4, la même alarme devient un point de 15 m en 2 s.

### 3.2 Le point chaud vieillit

- Un point chaud = **position, rayon, âge, description**. C'est ce que `OnZoneRecherche` (T04) donne déjà aux policiers IA de T07a : **rien ne change pour eux**, seule la façon de calculer la zone change.
- Sans nouveau signalement, le rayon **grandit** à la vitesse présumée du suspect : 3 m/s à pied, 12 m/s si le dernier signalement le disait en voiture ; plafond 400 m. Réel : « il peut être n'importe où dans ce rayon maintenant ». La couleur pâlit avec l'âge.
- Après `piste_oubli_s` (hypothèse 90 s) sans signalement, le point **disparaît** : la police a perdu la piste. Les policiers IA finissent de parcourir le dernier cercle puis s'en vont (règle de T07a, 20 s).
- Les périodes fixes des paliers 1 à 3 (60 / 30 / 10 s) **disparaissent** : remplacées par les signalements et le vieillissement. Le palier 4 garde sa traque toutes les 5 s. « Jamais de position en continu » reste vrai.
- Version 1 : les points précédents restent affichés 30 s, pâles : une **traînée** que la police peut lire comme une direction.

### 3.3 La description

- Chaque signalement note **ce qui a été vu** : la **voiture** (modèle, couleur) si le bandit était dedans ; la **tenue** (version 1).
- **Police IA** : jauge de repérage normale si le bandit correspond encore à la description ; **deux fois plus lente** s'il a changé de voiture (ou de tenue) depuis. Réel : « on cherche une sportive rouge ».
- **Policier humain** : étiquette rouge à **50 m** si le bandit correspond, à **20 m** sinon (il faut regarder de près).
- Un nouveau signalement **rafraîchit** la description.
- Pourquoi : « changer de voiture » et « changer de tenue » (déjà des bonus dans `Oubli.csv`) deviennent de vrais gestes d'évasion, visibles et compris, comme dans RDR2 et GTA VI. Les bonus d'oubli sont gardés.

### 3.4 L'oubli (gardé)

Barre « se faire oublier » inchangée : 60 s par palier, × 2 en planque, × 0,5 avec du butin, + 1/3 en changeant de voiture ou de tenue, palier 4 en planque seulement, figée quand on est vu, à zéro après 3 s vu ou à chaque délit. En version 1, le traceur du sac pourra remplacer le × 0,5 (une seule mécanique au lieu de deux).

## 4. Le Central (qui fait quoi)

- **Envoi des policiers IA** : chaque policier IA est envoyé sur le point chaud le plus **chaud et le plus frais** (palier × fraîcheur). Plusieurs bandits recherchés : les IA se répartissent au prorata des paliers. Conséquence voulue : la **diversion** (un bandit fait du bruit à l'ouest pendant que l'autre vide la bijouterie à l'est) marche sans code spécial. Le central de T07a fait déjà un tour de rôle ; ce n'est qu'un changement de règle de tri.
- **Ce que chaque palier envoie** (gardé et complété) :

| Palier | Policiers IA | Armement IA | Posture « armé » | Outils | En plus |
| --- | --- | --- | --- | --- | --- |
| 1 | 2 | Pistolet (rangé) | Tirent à vue | — | Appel radio |
| 2 | 4 | Mitraillette | Tirent à vue | Herse (v1) | Description diffusée |
| 3 | 6 | Mitrailleuse | Tirent à vue | Barrage (v1) | Prime (v1) |
| 4 | 8 | Mitrailleuse | Tirent à vue | — | Traque toutes les 5 s ; drone (v2) |

- **Appels radio** aux policiers humains, fabriqués à partir du signalement : « [Alarme] Supérette du city stade, il y a 20 s » ; « [Témoin] Survêt bleu, sportive rouge, vers le nord, il y a 15 s » ; « [Caméra] Sportive rouge, carrefour de la poste, il y a 2 s ». Texte au prototype, voix en version 1.
- **Prime** (version 1) : apparaît au palier 3, monte avec le temps passé aux paliers 3 et 4 et le butin porté ; partagée entre les policiers qui arrêtent. Côté bandit, **prime de cavale** : mettre son butin à l'abri alors qu'on est au palier 3 ou plus rapporte **+ 10 % par palier atteint** pendant la cavale (plafond + 25 %), **sur le butin seulement**. Risque connu : pousser des joueurs à faire monter la chaleur en tirant pour la prime ; parade : la violence ne rapporte rien, seul le butin compte. Vient de The Division (« monter la mise ») et de NFS Heat.

## 5. Ce que le bandit voit (T09a)

- Le **thermomètre** à 4 paliers (décidé) et une petite icône de **posture** (à interpeller / armé).
- Un **radar** : son propre point chaud sur sa boussole ou sa mini-carte : **où la police croit qu'il est, à quelle précision, depuis quand**. Il voit la police se tromper, et il voit le cercle se refermer. C'est le moment « ils sont à 80 m, je marche tranquillement » qui fait le jeu.
- Des icônes de ce qui le trahit : voiture signalée, tenue signalée (v1), sac à traceur (v1), vu.
- Côté police : la carte avec les points chauds (taille, couleur du palier, âge, flèche de direction) et la liste des appels radio.

## 6. Pourquoi c'est mieux

- **Tout a une cause.** Le bandit sait ce qui l'a trahi, la police sait d'où vient l'info. On peut apprendre, progresser, raconter sa partie.
- **Information symétrique.** Les deux camps regardent la même carte, chacun de son côté : aucun jeu connu ne le fait en multijoueur.
- **Réaliste et simple** : délai d'appel, caméras, traceurs, description, suspect armé ou non. Chaque règle tient en une phrase.
- **Chaque source s'évite** : fouiller discrètement, changer de voiture, éviter les carrefours, couper par les ruelles, poser le sac. Le talent compte plus que la chance.
- **Fait pour 5 contre 10** : la diversion et la répartition des IA donnent un jeu d'équipe aux bandits ; la radio et la description donnent un jeu d'enquête aux policiers humains.
- **La police a toujours quelque part où aller** (le dernier cercle), mais **jamais la position en continu** : les deux craintes de `GAME_DESIGN.md` §5 sont tenues.

## 7. Risques, honnêtement

| Risque | Gravité | Parade |
| --- | --- | --- |
| Plus de règles que le système actuel : une tâche de plus (T04b) et de nouvelles colonnes de CSV | Moyenne | T04b est petite (S) : les signalements du prototype existent déjà (alarmes, « vu ») ; seule la zone change de calcul ; `OnZoneRecherche` inchangé pour T07a |
| Les policiers humains trouvent la description injuste (« je le vois, mais pas l'étiquette ») | Moyenne | Étiquette à 20 m au lieu de 50, jamais zéro ; à juger à J1, chiffres dans un CSV |
| Au palier 1, 20 s de délai = police désœuvrée | Faible | L'appel radio part tout de suite avec « il y a 20 s » ; la zone, elle, arrive après |
| La traînée et la direction ne servent qu'aux humains (les IA à pied vont au cercle) | Faible | C'est voulu : les humains enquêtent, les IA ratissent |
| Prime de cavale exploitée | Moyenne | Version 1 seulement, sur le butin seulement, plafond + 25 % ; retirée si les mesures de T10a le montrent |
| Trop d'indices en version 1 (témoins + caméras + traceurs) : le bandit ne s'échappe plus | Élevée | Chaque source a sa répétition et son délai ; on les ajoute une par une et on mesure (T10a : ~50 % de victoires par camp) |

## 8. Ce que ça change dans le plan

| Quoi | Où | Qui | Taille |
| --- | --- | --- | --- |
| **T04b — La Piste** : signalements du prototype (alarme de lieu, alarme de voiture, vu par IA, vu par humain), point chaud qui vieillit, délai et précision par palier, description = voiture ; remplace les périodes fixes des paliers 1 à 3 ; `Signalements.csv`, `Piste.csv`, colonnes de `Chaleur.csv` ; tests sans écran | J1, après T06a, avant T08a | Ahrmad (session conduite, dossier `Crime/`) | S |
| **Posture** : champ `ArmeSignalee` dans l'état du joueur (Core) ; la police IA plaque ou tire selon lui | T07b (fiche d'Ibrahim) | Ibrahim | dans T07b |
| **Écran** : radar du point chaud, icône de posture, icônes « ce qui me trahit », appels radio en texte | T09a | Ibrahim | dans T09a |
| Témoins, caméras de carrefour, traceurs, tenue signalée, traînée, prime, radio parlée | Version 1 | — | — |
| Drone, brouilleur, indic, policier corrompu qui efface un signalement | Version 2 | — | — |

## 9. Chiffres de départ (hypothèses, dans les CSV)

- `Signalements.csv` : `Name, source, delai_s, precision_m, repetition_s, direction, version` ; une ligne par source du tableau 3.1.
- `Chaleur.csv`, colonnes ajoutées par palier : `traitement_delai_s` (20, 10, 5, 2), `precision_mult` (2, 1.5, 1, 0.5), `traque_periode_s` (0, 0, 0, 5). Les colonnes `zone_periode_s` des paliers 1 à 3 ne servent plus.
- `Piste.csv` : `vitesse_presumee_pied_m_s` 3, `vitesse_presumee_voiture_m_s` 12, `rayon_max_m` 400, `piste_oubli_s` 90, `description_jauge_mult` 2, `description_etiquette_m` 20, `trainee_affichage_s` 30 (v1).
- `Police.csv` : `tire_si_arme_seulement` 1.

## 10. Questions pour Ahrmad (oui / non)

1. **La Piste par signalements** remplace les périodes fixes au prototype (tâche T04b en J1) ?
2. **La posture** « à interpeller / armé » : la police IA ne tire que sur un bandit qui a été violent ?
3. **La description** : voiture au prototype, tenue en version 1 ?
4. **Le bandit voit son propre point chaud** (information symétrique) ?
5. **La prime de cavale** (version 1) : oui / non / plus tard ?

Dès ses réponses, le QG écrit les règles dans `GAME_DESIGN.md` (§5, §8, §14, §16), ajoute T04b à `PROTOTYPE.md` §5 et `_ENCHAINEMENT.md` §2, complète `ARCHITECTURE.md` §6, et rédige la fiche `TASKS/T04b-piste.md`.
