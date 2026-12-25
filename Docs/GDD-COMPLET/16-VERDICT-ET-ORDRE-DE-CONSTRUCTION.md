# 16 — AUTOCRITIQUE, VALIDATION ET ORDRE DE CONSTRUCTION (20/12/2026)

> **Décision d'Ahrmad (20/12, 14:33)** : « Je te fais confiance : si tu penses que tout est cohérent, innovant et que ça peut créer un véritable jeu triple A, ne demande pas ma confirmation. Fais une autocritique, corrige, valide, prépare le prompt pour Claude Code. Prends les décisions les plus amusantes en te mettant à la place de divers joueurs. »
> **Statut** : **le GDD complet (`00` à `16`) est VALIDÉ par délégation d'Ahrmad le 20/12/2026**, après l'autocritique ci-dessous. Les **chiffres** restent des **hypothèses** à mesurer en jeu. Le dépôt reste **public pour le moment** (choix d'Ahrmad, 20/12).
> **Légende** : ✅ existe · 🟡 écrit, pas construit · 🆕 proposé ici.

## 1. Le verdict, sans détour

**Je valide.** Sur le papier, le jeu tient : **une seule grammaire** (la Signature, `12`) relie la police, les voleurs, les objets, les lieux et la sortie ; **la police ne sait rien par magie** ; **aucun mur**, des conséquences ; une **sortie qui est un événement** que les deux camps se disputent (`14`) ; un **écran propre** (`15`). Je n'ai pas trouvé ce mélange dans les jeux regardés.

**Ce que je ne peux pas promettre** : « triple A » se prouve **en jouant**. Aucun chiffre n'est mesuré, aucune partie de 45 min n'a été jouée avec ces systèmes. D'où l'**ordre en trois couches avec des portes** (§4) : c'est lui qui transforme un bon plan en bon jeu.

## 2. L'autocritique : 10 défauts trouvés, 10 corrections faites

Je me suis mis à la place de 6 joueurs : **le débutant**, **le voleur solo**, **l'équipe de 4**, **le vétéran**, **le policier humain**, **le policier qui attend** (place tenue par l'IA à côté de lui).

| # | Défaut trouvé | Qui en souffre | Correction (faite) | Où |
|---|---|---|---|---|
| 1 | La **Navette gratuite**, une toutes les 2 min, rendait la sortie éclair **sans coût** : la commission du Fourgon ne servait à rien. **Mon `balance-check` l'avait raté.** | tout le monde (parties vidées tôt) | **La commission vaut pour toutes les filières** (« le réseau prend sa part ») : 20 % avant 15:00, 10 % jusqu'à 30:00, 0 % ensuite. **Première navette à 5:00**, puis **une toutes les 3 min** quelque part | `14` §1, §6.1, §7, §10 |
| 2 | Un **rival** pouvait remplir les 4 places du fourgon d'un groupe | l'équipe de 4 | **Le groupe de l'appelant a 10 s de priorité**, puis les places s'ouvrent à tous | `14` §5 |
| 3 | Fourgon arrêté : **sacs au sol** et voleurs « **plaqués** » (mot faux : plaquer est un geste de police) ; la poursuite s'arrêtait net | le voleur, le spectateur | Les passagers sont **éjectés avec leurs sacs**, **sonnés 3 s**, puis **la poursuite continue à pied** | `14` §4 |
| 4 | La **cabine** donnait la position exacte **sans avantage** | le voleur malin | **Ligne fixe = délai** : la police reçoit la cabine exacte **30 s après** ; le téléphone donne le **quartier tout de suite** | `14` §3.1 |
| 5 | La **Trappe** : 20 s « sous terre » **intouchable** ; le scellé arrivait trop tard | le policier | Temps passé **à la plaque**, **à découvert** (ouvrir + descendre, plus long si chargé), puis on disparaît ; le scellé est **préventif** | `14` §6.2 |
| 6 | « **Voiture saisie** » avant la montée : incohérent (le fourgon vide n'est pas recherché) | le policier | Avant la montée, la police **bloque le passage** avec sa voiture ou **reste en vue** (la montée se suspend) ; la saisie ne vaut qu'**après** la montée | `14` §7 |
| 7 | Un **débutant** au niveau 1 n'avait que la Navette, **campable** | le débutant | **Navette et Fourgon dès le niveau 1** ; Trappe au niveau 10 | `14` §1, §3 ici |
| 8 | Doc `15` : « **4** segments » au poignet (il y a **5** canaux) ; et j'avais **oublié** le message déjà construit « REPÉRÉ : ce qui t'a trahi » ✅ | le voleur | **5 segments** ; le message existant **reste** (c'est un message d'événement, 4 s, règle n° 3 de `15`) | `15` §3 |
| 9 | Doc `16` laissait **T91** (révélation par le niveau) et **Q20 à Q22** ouverts, alors qu'Ahrmad délègue | Claude Code (bloqué) | **Décidés** | §3, §5 |
| 10 | **Le plus gros risque reste la taille** (≈ 80 tâches) | tout le projet | Cette passe **n'ajoute aucun système** : elle en **simplifie** deux (cabine, trappe). L'**ordre en couches** est **décidé** | §4 |

## 3. Révélation par le niveau (T91 décidé) : le débutant ne voit que l'essentiel

> Critère du dépôt (`TASKS/PRODUCTION-AAA/00_VISION.md`) : « première partie comprise sans aide ». Tout le système existe dès le niveau 1 **côté serveur** (la Signature calcule toujours) ; **ce qui change, c'est ce que le joueur a en main**.

| Niveau du voleur | Ce qui apparaît | Pourquoi |
|---|---|---|
| **1** | vie, munitions, chaleur, boussole, mini-carte ✅ ; **écoute attentive** ; crocheter, forcer ✅ ; **Navette** et **Fourgon** (téléphone) ; **cabines** ; le **Récit du coup** à la fin de chaque partie | jouer, voler, **sortir**, puis **comprendre** pourquoi on a été vu |
| **3** | **le poignet** (spectre des 5 canaux) ; « voir ce qui me trahit » | le joueur a déjà été repéré : il veut savoir **pourquoi** |
| **4** | **Repérer** les seuils d'un lieu (`12` §8) | les coups deviennent des **plans** |
| **5** | jumelles 🟡 | lire de loin |
| **7 / 8 / 9** | scanner radio 🟡 / brouilleur ✅ / détecteur d'ondes et scanner d'alarme | un outil nouveau **à la fois** (`11` §4.2) |
| **10** | **Trappe** (clé au marché noir) | la sortie **secrète** se mérite |
| **12** (ou 5 par l'Académie ✅) | **le policier** (détecteurs par grade, `11` §3) | le deuxième jeu s'ouvre quand le premier est compris |
| **15 / 16** | radar à police 🟡 / leurre d'ondes | les outils **d'expert** |
| **20** | banque ✅ | le très gros coup |

**Les 3 premières parties** : une seule **astuce** par écran de chargement ✅, liée à la dernière erreur du joueur (lue dans son Récit). Aucun tutoriel imposé.

## 4. L'ordre de construction (décidé)

> Barre de qualité : **18/20 par système** (`AGENTS.md`). **Une porte = une partie complète de 45 min jouée et notée sur 20 par Ahrmad.** On ne passe pas une porte sans sa note.

| Couche | Contenu | Tâches |
|---|---|---|
| **1 — Le noyau** | but du voleur, carrière ; sens et métier du policier ; arme sortie ; Signature (données) ; accès de base ; écran propre ; révélation par le niveau | T12, T14, T22, T23, T26, T27 à T31, T36, T37, T47 à T49, T60, T65, T86, T91 |
| **Porte 1** | partie de 45 min, 7 contre 7 (IA pour les places vides), sortie actuelle (départs ✅ de `T01`) ; note d'Ahrmad **(changé le 25/12 : cette note ne bloque plus rien ; graphismes d'abord, `TASKS/TG1-graphismes-ville.md`, puis couche 2)** | — |
| **2 — Le relief** | **sortir à tout moment** (Navette, Fourgon) ; panneaux du salon ; détection ; reste du métier et du terrain | T79 à T81, T83, T85, T13, T15 à T21, T24, T25, T61 à T64, T66, T87 à T89, T32 à T35, T38 à T45, T50 à T56 |
| **Porte 2** | partie de 45 min + essais réseau verts ; mesure : **moins d'un voleur sur quatre** sorti avant 20:00 | — |
| **3 — L'éclat** | cabines, trappe ; Signature complète ; fabrication, mods, Récit, événements ; appareils en main ; spectateur retardé ; mutateurs ; balancer | T82, T84, T67 à T76, T90, T77, T92, T93 |

**Fusion dans `GAME_DESIGN.md`** (T58, T59, T63) : **au fil des couches**, section par section, quand une tâche est construite. D'ici là, **une règle validée du GDD complet l'emporte** sur l'ancienne règle de `GAME_DESIGN.md` qu'elle remplace (`CLAUDE.md`).

## 5. Les dernières questions, décidées (Q20 à Q22)

| # | Décision | En se mettant à la place de… |
|---|---|---|
| **Q20 Mutateurs** | **Oui, en couche 3** : **une partie spéciale** au choix dans la file (nuit noire, brouillard, heure de pointe), **jamais imposée** ; elle ne change que les **masques** de la Signature (`12` §6), aucune règle | du **vétéran** qui veut de la variété ; du **débutant** qui garde la partie normale |
| **Q21 Balancer** | **Oui, en couche 3**, comme une **conséquence** : un voleur **menotté** peut, en 5 s, **donner** un autre voleur ; la police reçoit un signalement `BALANCE` (**50 m, une fois**) ; lui **garde un objet de plus** en plus de sa poche sûre. **Balancer quelqu'un de son groupe** est **possible** mais **inscrit au profil** (« balance », visible à vie ✅ comme toute trahison) et fait **baisser la confiance de tous ses contacts** (`04` §3) | du **vrai criminel** (« tout est permis entre voleurs » ✅) ; de l'**équipe** (le prix d'une trahison est **lourd et public**) ; du **policier** (une piste gagnée par le **métier**) |
| **Q22 Radar** | **Oui** : le radar du voleur (idée d'Ahrmad du 15/11) est **écrit dans `GAME_DESIGN.md`** par `T63` | — |

**Tâches ajoutées** : **T92** mutateurs de partie (`16` §5) · **T93** balancer (`16` §5, signalement `BALANCE`).

## 6. Ce qui reste à Ahrmad (ses choix à lui, je n'y touche pas)

- Ses **assets** et ses **sensations** : gestes (Mixamo), lustre de la bijouterie, ambiances, **notes sur 20** (règles du dépôt).
- La **description du Projet** claude.ai : je ne peux pas la modifier moi-même (claude.ai bloque les actions d'un agent sur ses propres pages).
- Le dépôt **public** : son choix du 20/12, à revoir quand il veut.

## 7. Démarrer Claude Code

Lire `TASKS/DEMARRAGE-GDD.md` (une page) : c'est le message de départ. **Couche 1 d'abord.**
