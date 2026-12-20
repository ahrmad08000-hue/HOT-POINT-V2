# 16 — VERDICT HONNÊTE « NIVEAU TRIPLE A » ET ORDRE DE CONSTRUCTION (20/12/2026)

> **Question d'Ahrmad (20/12)** : « Je valide tout si tu penses que ce que tu as proposé est digne des plus grands jeux triple A. Ensuite on dit à Claude Code de commencer. »
> **Statut** : avis de Claude, **à relire** par Ahrmad. L'**ordre de construction** ci-dessous est une **proposition de méthode**, pas une règle du jeu : **il ne vaut que si Ahrmad dit « validé »**.
> **Légende** : ✅ existe · 🟡 écrit, pas construit · 🆕 proposé.

## 1. Le verdict, sans détour

**Sur le papier : oui, je le défends. Comme jeu fini : personne ne peut le dire aujourd'hui, et moi non plus.**

Un jeu triple A se juge à **ce qu'on ressent en jouant** : la conduite, le tir, le rythme, le son, la lisibilité. Ce sont des **sensations**. Aucun document ne les prouve. Voilà ce que je peux dire en vérité :

| | Mon avis |
|---|---|
| **Ce qui est au niveau des grands jeux (sur le papier)** | **Une seule grammaire pour tout** : la Signature (`12`) rend la police, les voleurs, les objets, les lieux et la sortie **cohérents entre eux**. L'**information est symétrique** (la police ne sait rien par magie ; le voleur voit ce qui le trahit). **Chaque filière de sortie répond à une autre** (`14`). **Aucun mur** : des conséquences. Peu de jeux ont cette cohérence. |
| **Ce qui est original (à ma connaissance, non prouvé)** | Le **passeur vivant** que les deux camps se disputent ; l'**appel qui est une émission** ; la **dernière ligne droite** ; la **police qui a un vrai métier** (sommation, bavure, mandat). Voir `14` §8. |
| **Ce qui n'est PAS prouvé** | **Tous les chiffres** (hypothèses). Que la **conduite 20/20** et le **tir** tiennent à 7 contre 7 en réseau. Que le jeu soit **compris sans aide**. Que **45 minutes** restent **fun** avec tout ça. |
| **Ce qui m'inquiète** | Voir §2. |

> **Ma réponse à ta condition** : je ne peux pas te promettre « digne des plus grands » avant qu'on y ait **joué**. Je peux te dire que **le plan n'est pas en dessous** de ce que font les grands ; ce qui décidera est **l'exécution**. C'est pour ça que je te propose un ordre qui **te laisse juger en jouant** (§3).

## 2. Les 5 risques que je vois

| # | Risque | Pourquoi c'est sérieux | Ce que je propose |
|---|---|---|---|
| 1 | **Trop de systèmes d'un coup** (≈ 80 tâches T12 à T90) | Le **vrai** danger : tout est à moitié fait, rien n'est **bon**. Les grands jeux ont **peu de systèmes, très polis**. | **Trois couches** (§3) : on ne passe à la suivante qu'après **avoir joué** |
| 2 | **Incompréhensible pour un nouveau joueur** | Critère du dépôt (`TASKS/PRODUCTION-AAA/00_VISION.md`) : « première partie comprise sans aide ». 5 canaux, 3 filières, mandat, clés… c'est **beaucoup**. | **Révélation par le niveau** : le niveau 1 ne voit **que** vie, arme, butin, chaleur. Les canaux (`12`) s'ouvrent **avec le niveau** (`06`). **À écrire** : T91 (voir §5) |
| 3 | **Les chiffres sont inventés** | Aucun n'est mesuré. Un chiffre faux **casse** un système entier (ex. commission trop basse → tout le monde part à 3:00). | Tout dans `Data/`, **essais de partie** (`balance-check`) ; **première mesure** : « moins d'un voleur sur quatre parti avant 20:00 » (`14` §10) |
| 4 | **Assets** : ~12 sons, ~20 icônes, 6 appareils, fourgon, cabine… | Ta règle : 3 choix notés sur 20, tu peux fournir. **Sans assets, les systèmes sont invisibles.** | `TASKS/ASSETS-A-FOURNIR.md` à jour **avant** chaque couche |
| 5 | **Réseau 7 contre 7 + IA + fourgon + Signature** | Chaque système **ajoute des données** envoyées aux clients. | Essai réseau **à chaque tâche** ✅ (règle du dépôt) ; `COND_OwnerOnly` pour tout ce qui est **privé** |

**Aussi** : je n'ai **jamais** fait tourner Claude Code sur ce dépôt avec ces fiches. **Il peut trouver un trou.** C'est normal : on corrige la fiche **avant** de coder (règle du dépôt).

## 3. L'ordre de construction proposé : trois couches et des « portes »

> **Idée** : construire **d'abord ce qui fait le jeu** ; **jouer** ; **puis** ajouter. Le critère de qualité reste celui du dépôt : **18/20 par système** (`AGENTS.md` : « 18/20 au minimum, jugée contre un jeu triple A comparable »).

### Couche 1 — LE NOYAU (ce sans quoi ce n'est pas ce jeu)

| Pourquoi | Tâches |
|---|---|
| **Le but du voleur et la carrière** | T12, T14, T22, T23, T26 |
| **Les sens du policier et son métier** | T27, T28, T29, T30, T31, T36, T37 |
| **Comment on te repère** (arme sortie, Signature : données) | T60, T65 |
| **Accès de base** (serrures, clés, Trousseau) | T47, T48, T49 |
| **Écran propre** (**avant** de poser quoi que ce soit à l'écran) | T86 |
| **Révélation par le niveau** (le débutant ne voit que l'essentiel ; tableau à valider par Ahrmad) | T91 |

**Porte 1** : **une partie complète de 45 min** (7 contre 7, IA pour les places vides) **jouée**, avec le **tir**, la **voiture**, la **sortie actuelle** (convois ✅ 10:00 / 20:00 / 30:00 et dès 35:00 ✅ déjà dans `T01`). **Note d'Ahrmad sur 20.** **Ni la couche 2 ni 3 ne commencent avant.**

### Couche 2 — LE RELIEF (ce qui rend le jeu profond)

| Pourquoi | Tâches |
|---|---|
| **Sortie à tout moment** (ton point 9) | T79, T80, T81, T83, T85 |
| **Panneaux du salon** | T13, T15 à T21, T24, T25 |
| **Détection** (radars, radios, détecteurs) | T61, T62, T63, T64, T66 (donnée), T87 (poignet), T89, T88 |
| **Le reste du métier de policier et du terrain** | T32 à T35, T38 à T45, T49 à T56 (sauf ce qui est en couche 1) |

**Porte 2** : **une partie complète** + **les essais réseau** verts + **note d'Ahrmad sur 20**. Mesure `14` §10.

### Couche 3 — L'ÉCLAT (ce qui fait la signature du jeu)

| Pourquoi | Tâches |
|---|---|
| **Cabines, trappe** | T82, T84 |
| **Signature complète** (recoupement, masques, pouls du lieu) | T67, T68, T69, T70 |
| **Fabrication, mods, Récit du coup, événements, vigilance** | T71 à T76 |
| **Appareils en main** (modèles 3D) | T90 |
| **Spectateur retardé** | T77 |

**Fusion dans `GAME_DESIGN.md`** (T58, T59, T63) : **un document à la fois, après ton « validé »**, comme prévu.

> **Ce que je ne te cache pas** : cet ordre **retarde** des choses que tu as demandées (la détection, la Signature complète). **Il te protège** d'un jeu où **tout existe et rien n'est bon**. **C'est ton choix** : si tu préfères tout en parallèle, dis-le.

## 4. Ce qui reste ouvert (je ne décide pas)

| # | Question | Où |
|---|---|---|
| Q20 | **Mutateurs de partie** (règles qui changent une partie) | `13` §9 |
| Q21 | **Balancer un allié** (remise de peine) | `13` §9 |
| Q22 | **Écrire le radar du voleur** dans `GAME_DESIGN.md` | `13` §9 |
| **Dépôt** | **`HOT-POINT-V2` est public** alors que ta règle dit **privé**. **Je ne peux pas le changer** (c'est une décision de compte). | GitHub → Settings → Danger Zone → *Change visibility* |
| **Projet claude.ai** | La description cite encore l'**ancien dépôt** `ahrmad41-hub/hot-point` | Page du Projet |

## 5. Ce qui manque encore dans mes documents (honnêtement)

| Manque | Tâche proposée |
|---|---|
| **Révélation par le niveau** : quel niveau ouvre quel canal, quel détecteur, quelle filière ? | **T91** : tableau « niveau → ce qui apparaît » dans `06` (à valider) |
| **Premier match guidé** (le tout nouveau joueur) | à relier à `TASKS/CODEX-mission-nouveau-joueur.md` ✅ |
| **Sons du fourgon, de la navette, de la trappe** | `TASKS/DIRECTION-SONORE.md` ✅ à compléter |
| **Réglages de lisibilité** (daltonisme, taille du texte) | à proposer après la porte 1 |

## 6. Démarrer Claude Code

Quand Ahrmad aura dit « validé » : lire `TASKS/DEMARRAGE-GDD.md` (une page, le message de départ), sur la branche `agent/claude/T58-gdd-complet` fusionnée dans la branche de travail.
