# 07 — CE QUI MANQUE ET LES TÂCHES POUR CLAUDE CODE (19/12/2026)

> Pour que **Claude Code construise tout ce qui manque**. À lire avec `TASKS/_JOURNAL.md` et `TASKS/CONSIGNE.md` (règle de reprise du `CLAUDE.md`).
> **Mise à jour du 19/12 (21:44)** : Ahrmad a **validé les points 8 et 10 à 19 du §7 B** (arme sortie : **modifié**, voir Q18) et m'a **laissé décider en autonomie** pour `11`, `12`, `13` (tâches **T58 à T78**, vague G). Il a demandé que le dépôt soit **organisé pour que Claude Code construise**.
> **Mise à jour du 20/12** : Ahrmad accepte **le principe** de la sortie à tout moment (ancien point 9) et demande un **écran propre** ; vague **H** (T79 à T93, `14` `15` `16`). **T66 et T78 sont remplacées** par T87 et T86.
> **20/12 (14:33) : tout le GDD complet est VALIDÉ par délégation d'Ahrmad** après autocritique (`16`). Les tâches se construisent **dans l'ordre des couches** (`16` §4) ; les défauts « appliqués si pas de réponse » du §7 deviennent des **décisions**.
> Règles du dépôt à respecter (`CLAUDE.md`) : multijoueur d'abord (le **serveur décide**), essai réseau 100 ms / 1 % à chaque changement police/tir/arrestation/voiture, « fait » = essai vert **et** preuve regardée, **note sur 20** pour toute sensation, **3 choix notés sur 20** avant tout asset, jamais de `push --force` sur `main`, enregistrer avec `python -I -B Tools/enregistrer.py … --pousser`, `git lfs lock` avant un `.uasset`/`.umap`.

## 1. Ce qui manque, par domaine (réponse à « ne rien oublier »)

| Domaine | Manque aujourd'hui | Document | Tâches |
|---|---|---|---|
| **But du voleur** | Aucun mobile, aucun objectif de vie, aucune notoriété, aucun plan, aucune signature, aucun journal | `01` | T12, T26, T22, T23 |
| **But du policier** | Aucun mérite, aucun grade en jeu, aucun ordre de mission | `01` §11, `02` §5-6 | T12, T35, T36 |
| **Sens du policier** | Ouïe directionnelle, observer/constat, dossier, chien, caméras, radio, recoupement | `02` | T27 à T34 |
| **Métier du policier** | Sommation, bavure, fouille, négociation, scène complète, contrôle routier | `02` §4 | T29, T31, T37 |
| **Objets** | 8 armes à feu, 6 mêlée, 5 non létal, 16 mods, 5 munitions spéciales, mines et grenades, 12 soins et protections, 12 outils, 12 objets d'information, 4 véhicules (+ plaques, accessoires), ≈ 25 butins, 4 sacs, 9 déguisements, 7 pièges, 8 objets de police, **15 clés, badges, codes et papiers** (`03` §Q) | `03` | T14, T38 à T42, T45 |
| **Personnages** | Parcours, gestes, rôles, 17 contacts, 8 forces IA, 15 civils, rivaux | `04` | T25, T43, T44 |
| **Panneaux du salon** | 11 panneaux sur 14 ; chantiers ; conditions serveur | `05` | T15 à T25 |
| **Compétences** | Aucun `Competences.csv`, aucun achat de rang, aucun effet, 16 nouvelles ; **Savoir-faire** (10 familles) | `06`, `06` §6 bis | T13, T55 |
| **Accès, clés et serrures** | Serrures à 4 voies, clés uniques, Trousseau, codes à déduire, journal d'accès, courant, Mandat | `09` | T47 à T54 |
| **Usages des objets** | Détournements, matières, Établi, 14 recettes, décor interactif, cadeaux aux contacts | `10`, `04` §3.5 | T55, T56 |
| **Données** | ~45 tables `Data/` à créer | tous | T12, T14 |
| **Détection et radars** | Détecteurs de la police, échelle de détection du voleur (radio, radar, ondes), **arme sortie = menace locale** | `11` | T60 à T64 |
| **Signature** | Table « action × canal », spectre, recoupement, masques de météo, pouls du lieu | `12` | T65 à T70 |
| **Fabrication, armes, plaisir** | Combinaisons de terrain, 8 recettes, mods vissables, Récit du coup, événements, Vigilance, commandes, spectateur retardé | `13` | T71 à T78 |
| **Sortir à tout moment** | Fourgon du passeur, Navette, Trappe, cabines ; l'appel est une émission | `14` | T79 à T85 |
| **Écran propre** | Règle de couverture d'écran, poignet, téléphone, carte papier, appareils en main ; révélation par le niveau | `15`, `16` | T86 à T91 |
| **Mutateurs, balancer** | Parties spéciales au choix ; balancer un voleur (conséquence inscrite au profil) | `16` §5 | T92, T93 |
| **Essai** | Banc réseau pour chaque nouvelle règle serveur ; essai global | — | T46, T57, T70, T85 |

## 2. Ce qui est déjà fait et qu'on **réutilise** (ne pas refaire)

| Réutilise | Où |
|---|---|
| Piste, chaleur, signalements | `Source/HotPoint/Piste`, `Heat`, `Data/Signalements.csv`, `Chaleur*.csv` |
| Indices, carnet | `Source/HotPoint/Crime/HotPointIndices*`, `Data/Indices*.csv` |
| Progression, XP | `Source/HotPoint/Progression`, `Data/Progression.csv`, `Experience.csv` |
| Salon, boutique, réserve | `Source/HotPoint/Salon`, `Data/Salon.csv`, `Boutique.csv` |
| Armes (modèle, tir) | `Source/HotPoint/ModeleArme`, `Munitions`, `Equipement`, `Data/Armes*.csv` |
| Sac, butin, poche sûre | `Source/HotPoint/Sac`, `Data/Sac*.csv`, `Butin.csv` |
| Police IA, forces, tenues | `Source/HotPoint/Police`, `Data/Police*.csv` |
| Civils | `Source/HotPoint/PNJ`, `Data/PNJ/Civils.csv` |
| Voitures, peintures | `Data/Voitures*.csv`, `Peintures.csv`, `Carrosseries*.csv` |
| Partie, victoire (compteur) | `Source/HotPoint/Partie`, `Data/Partie/*` (T01) |
| Lobby | `Data/Lobby/*`, T11, TL3 |
| Prison, arrestation | `Source/HotPoint/Prison`, `Data/Arrestation.csv`, `Menottes.csv` |
| Réseau | `Source/HotPoint/Reseau`, banc 100 ms / 1 % |
| Dispositifs, crochetage, forcer, menacer l'employé | `Data/Dispositifs.csv` (colonnes **contourner**, **couper**), `Fouille.csv` : **base** des serrures (`09` §4) |

`graphify query "<mots>"` avant de chercher ✅ (règle du dépôt) ; après un changement : `graphify extract . --code-only --no-gitignore`.

## 3. Les tâches (T12 à T93)

**Skills** : le `CLAUDE.md` impose d'**ouvrir** les `SKILL.md` utiles (1 à 3 par tâche) et de n'annoncer que ceux **lus** en entier. Colonne « Skills » = ceux conseillés.
**Dépend** : à finir **avant**. **Essai** : l'essai automatique minimal. **Asset** : 🎨 = 3 choix notés sur 20 d'abord.

### Vague A — Données et fondations (à faire d'abord)

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T12** | **Données de carrière** : `Motivations`, `ObjectifsVie`, `Rangs`, `Notoriete`, `Plans`, `Signatures`, `Commandes`, `MeritePolice`, `LegendeDepart`, `Grades`. Champs au **profil serveur** : mobile, notoriété, fortune, mérite, journal, rivaux | `01`, `02` §5 | `ue-data-assets-tables`, `ue-serialization-savegames` si présent | — | profil écrit/relu ; tricheur refusé | — |
| **T13** | **Compétences** : `Competences.csv` (64), `CompetencesRangs.csv`, `PointsCompetence.csv` ; **achat de rang décidé par le serveur** ; effets branchés **vague 1** (32 premières) ; écran P13 ; remise à zéro ; **simulateur** de progression | `06` | `ue-data-assets-tables`, `balance-check`, `ue-ui-umg-slate` | T12 | achat refusé sans point ; porte 18/50 | 🎨 icônes |
| **T14** | **Catalogue d'objets en données** : toutes les tables de `03` « Données à créer », **sans comportement** (icône en attendant) ; boutique +150 lignes | `03` | `ue-data-assets-tables`, `balance-check` | — | table lue sans erreur ; prix et niveaux cohérents | 🎨 modèles par lots |

### Vague B — Panneaux du salon (au salon seulement)

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T15** | **Moteur de modules** : `Modules.csv`, `ModulesNiveaux.csv`, **chantiers** (par parties), **conditions serveur** (niveau, argent, objets, confiance, compétence), carte-module d'interface | `05` §1-2, §15 | `ue-ui-umg-slate`, `ue-networking-replication`, `ue-data-assets-tables` | T12, T13 | achat sans conditions refusé ; chantier avance d'1 par partie | — |
| **T16** | **P3 Atelier d'armes + mods** (branche les 16 mods sur `ModeleArme` : recul, bruit, vision, chargeur) | `05` §4, `03` §D | `fps-shooter`, `game-feel`, `ue-actor-component-architecture` | T14, T15 | mods appliqués par le serveur ; tir non perdu | 🎨 mods |
| **T17** | **P4 Infirmerie et protection** (soins avancés, gilets perso, casques, opération) | `05` §5, `03` §F-G | `ue-gameplay-framework` | T15 | soin serveur ; casque réduit tête | 🎨 casques |
| **T18** | **P5 Garage utilitaire** (plaques, coffre de voiture, cache, collection) **sans toucher PV ni conduite gelée** | `05` §6 | `ue-gameplay-framework` | T15 | PV inchangés ; plaque change la description | — |
| **T19** | **P6 Planque** : 5 logements, 12 modules, vitrine, coffre-fort, décor | `05` §7 | `ue-lighting`, `ue-ui-umg-slate` | T15 | déménagement serveur ; coffre jamais perdu ✅ | 🎨 5 décors |
| **T20** | **P7 Commissariat** (salle de briefing, tableau, laboratoire, chenil, médailles) | `05` §8 | idem | T15, T36 | même logique côté police | 🎨 3 décors |
| **T21** | **P8 Marché noir** : cote du jour, receleur 1-5, enchères, blanchiment 3 niveaux, faussaire | `05` §9 | `balance-check` | T15 | cote inondée −10 % puis retour | — |
| **T22** | **P9 Carrière** : écran triangle, mobile, rangs, **Légende** et « Partir et revenir », journal, signatures, rivaux, titres | `01` §3-10, `05` §10 | `ue-ui-umg-slate` | T12 | « Partir et revenir » garde ce qu'il faut ; refus sans Légende III | 🎨 insignes |
| **T23** | **P10 Plan du coup** (8 plans), **commande** du Fixeur, choix d'**extraction** (filière : Navette, Fourgon ou Trappe, voir `14`) | `01` §6, `05` §11 | `ue-gameplay-framework` | T12, T22 | plan réussi/raté juge au serveur | — |
| **T24** | **P11 Champ d'essai** | `05` §12 | `ue-world-level-streaming` | T16 | carte chargée ; aucune récompense | 🎨 petit terrain |
| **T25** | **P14 Contacts + confiance 1-5** (10 + 7), `Contacts.csv`, `Confiance.csv` | `04` §3 | `ue-ui-umg-slate` | T12 | confiance monte/descend au serveur | 🎨 17 portraits |

### Vague C — Le jeu : but du voleur et sens du policier

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T26** | **But du voleur en partie** : notoriété (sources et paliers), **encaisser seulement à la planque**, plans réussis/ratés, **signature** laissée, bilan « PLAN RÉUSSI » | `01` §5-7 | `ue-gameplay-framework`, `ue-networking-replication` | T12, T22, T23 | notoriété perdue à l'arrestation ; encaissée à l'extraction | — |
| **T27** | **Ouïe + vue du policier** : sons directionnels (`SonsIndices.csv`), **écoute attentive**, **Observer** (constat), pièges sonores de la ville | `02` §2.1-2.2 | `ue-audio-system`, `ue-ai-navigation` | T12 | signalement créé avec direction ±20° ; jamais la position exacte | 🎨 sons |
| **T28** | **Dossier du recherché**, rapprochement (« identifié »), planche | `02` §2.4 | `ue-networking-replication` | T27 | dossier partagé aux 4 de l'équipe | — |
| **T29** | **Indices de scène** (pneus, pas, vitre, porte, sac vidé, carte de signature), **périmètre** de barrières ✅ | `02` §2.3 | `ue-actor-component-architecture` | T27 | durées ✅ ; effacement possible | 🎨 décalcomanies |
| **T30** | **Radio du policier** : 6 appels sans voix, reprises, audibles à 20 m | `02` §2.5 | `ue-input-system`, `ue-audio-system` | T27 | appel reçu par l'équipe ; voleur proche l'entend | 🎨 sons |
| **T31** | **Sommation, bavure, fouille, négociation, contrôle routier** | `02` §4.1-4.4, 4.6 | `ue-gameplay-framework`, `ue-networking-replication` | T27 | bavure comptée au serveur ; **aucun** tir bloqué | — |
| **T32** | **Caméras de la ville** (40) + **salle des caméras** | `02` §4.5 | `ue-materials-rendering` | T20 | une caméra à la fois ; angles morts | 🎨 caméras |
| **T33** | **Chien pisteur** (IA serveur) : piste d'odeur, coupures, morsure | `02` §2.6 | `ue-ai-navigation`, `ue-state-trees` | T27 | piste coupée par voiture/eau/fumée | 🎨 chien |
| **T34** | **Recoupement + points d'intuition** | `02` §2.6 | `ue-networking-replication` | T27 | 2 signalements → rayon −35 % | — |
| **T35** | **Ordres de mission** (8) + **rapport de fin de service** | `02` §6 | `ue-ui-umg-slate` | T20, T31 | ordre jugé au serveur | — |
| **T36** | **Grades** en jeu (déblocage d'objets, armoire par grade, insignes) | `02` §5 | `ue-data-assets-tables` | T12 | objet verrouillé grisé avec raison | 🎨 insignes |
| **T37** | **Police IA logique** : écoute, observation, sommation avant tir en posture « armé », secours des civils, demande de renfort | `02` §7 | `ue-ai-navigation`, `ue-state-trees` | T27, T31 | IA ne tire pas un non-recherché ✅ | — |

### Vague D — Objets et personnages

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T38** | **Mêlée + non létal** (matraque, taser, spray, bean-bag, lacrymo, bouclier) | `03` §A, C | `fps-shooter`, `game-feel` | T14 | paralysie/étourdissement jugés au serveur | 🎨 armes |
| **T39** | **Mods en jeu** : silencieux, optiques, poignées, chargeurs (ajoute la **vision** et le **bruit**) | `03` §D | `fps-shooter` | T16 | −10 % dégâts avec silencieux ; portée d'écoute ÷4 | 🎨 mods |
| **T40** | **Objets d'information** : scanner, téléphone jetable, jumelles, mini-drone, caméra jetable, détecteur de mouvement | `03` §I, N | `ue-ai-navigation` | T14 | drone audible 25 m ; 20 s | 🎨 drone |
| **T41** | **Outils d'effraction et pièges du joueur** (perceuse, brouilleur, ventouse, alarme portative, fil piège, leurres) | `03` §H, N | `ue-gameplay-framework` | T14 | brouilleur coupe 60 s | 🎨 outils |
| **T42** | **Tenues et déguisements** : effets (chantier, livreur, sécurité, luxe, police volée, nuit, pluie), accessoires de prestige | `03` §M | `ue-assets` | T14 | tenue de police volée → contrôle de près | 🎨 tenues |
| **T43** | **Civils nouveaux + comportements** (témoin qui filme, journaliste, agent de nettoyage…) | `04` §4 | `ue-mass-entity` si foule ; `ue-ai-navigation` | T27 | civil filme 5 s → signalement | 🎨 15 modèles |
| **T44** | **Contacts 3D, parcours, gestes** (en attente du choix Mixamo d'Ahrmad) | `04` §1, §3 | `ue-animation-system` | T25 | geste joué sur 2 clients | 🎨 17 + gestes |
| **T45** | **Véhicules ajoutés** (moto, vélo, dépanneuse, blindée) **sur validation** ; ne change **ni PV ni conduite gelée** | `03` §J | `ue-character-movement` | T14 | PV inchangés | 🎨 4 véhicules |

### Vague F — Accès, clés, serrures et usages des objets (T47 à T57, `08` `09` `10`)

> À faire **après** T14 (catalogue en données) et T15 (modules). **T46 reste l'essai global final** : il rejoue aussi T57. **Aucune tâche n'ajoute un mur** : si une voie est impossible dans un lieu, c'est un **bug de données** (`09` §16).

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T47** | **Données d'accès** : `Serrures`, `Voies`, `Cles`, `Porteurs`, `Cachettes`, `Codes`, `Journal`, `Trousseau`, `Mandats` ; colonnes `voies` et `serrure` dans `Dispositifs.csv` ; lignes `COUPURE_COURANT` et `DEMANDE_MANDAT` dans `Signalements.csv` | `09` §4, §15 | `ue-data-assets-tables`, `balance-check` | T14 | un script vérifie : **chaque serrure a au moins 4 voies**, dont **1 silencieuse** et **1 sans achat** | — |
| **T48** | **Moteur de serrure** (serveur) : lit `Serrures.csv`, résout une tentative (voie, durée, bruit, trace) ; **aucune règle codée en dur** | `09` §1-4, §16 | `ue-gameplay-framework`, `ue-networking-replication` | T47 | 2 joueurs sur la même porte ; client qui annonce « porte ouverte » **refusé** | 🎨 serrures de décor |
| **T49** | **Clés et Trousseau** : clé unique (usages, porteur, copie), **saisie à l'arrestation** sauf poche sûre, clé de contact de ta voiture, **serrure changée** (3 min), débutant ≤ 3 protégé | `09` §5-6, `08` R6, R12 | `ue-actor-component-architecture`, `ue-networking-replication` | T48, T15 | une clé perd **1 usage** à chaque passage ; arrêté → clé saisie ; clé de voiture jamais perdue | 🎨 10 clés et papiers |
| **T50** | **Codes** : digicode à 4 chiffres, **3 essais** puis alarme silencieuse, **touches grasses** (UV) et **chaudes** (thermique, 45 s), **molette** (écoute 30 s), post-it, **carnet des codes** | `09` §8 | `ue-gameplay-framework`, `ue-ui-umg-slate` | T48 | l'UV montre **les 4 chiffres sans l'ordre** (24 ordres) ; 3 échecs → alarme 20 s | 🎨 clavier, molette |
| **T51** | **Porteurs et cachettes** tirés par **graine de partie** (2 ou 3 choix par clé) ; vigile = passe-partout ; banquier, gardien, nettoyage de nuit, commerçant, convoyeur | `09` §7, `04` §4.2 | `ue-data-assets-tables`, `ue-gameplay-framework` | T47, T49 | même graine → mêmes cachettes ; autre graine → autres | — |
| **T52** | **Journal d'accès, cloneur, ruse** : écriture au journal, lecture police (6 s), effacement (20 s, −30 % avec le kit), **cloneur** (8 s à 1 m), déguisement comme voie | `09` §9, `10` §5 | `ue-gameplay-framework` | T48, T42 | badge cloné → le journal **accuse le porteur** ; journal effacé → indice « effacé » | 🎨 cloneur |
| **T53** | **Mandat et flagrant délit** : appel `DEMANDE_MANDAT` (20 s), mandat de 10 min, **bavure légère sans mandat** (entrée **jamais bloquée**), Mérite avec mandat | `09` §11, `02` §2.4, §4.2 | `ue-gameplay-framework`, `ue-networking-replication` | T31, T47 | entrer sans mandat → bavure légère **et entrée permise** ; flagrant délit 30 s sans bavure | — |
| **T54** | **Disjoncteur et courant** : couper 6 s, 90 s de panne, badges et digicodes morts, **sécurité incendie ouverte**, `COUPURE_COURANT` (20 s, 50 m) | `09` §10 | `ue-gameplay-framework`, `ue-lighting` | T48 | badge sur porte sans courant : **1 usage perdu** ; les autres voies restent | 🎨 boîtier |
| **T55** | **Établi, matières, recettes, Savoir-faire** : démontage (5 matières), 14 recettes, 10 familles de Savoir-faire, casier de refroidissement | `10` §2-4, `06` §6 bis, `05` P6 P8 | `ue-data-assets-tables`, `ue-ui-umg-slate` | T15, T47 | démonter → unités ; recette → objet ; **trophée jamais démontable** ; objet chaud ×0,8 puis ×1,0 | 🎨 icônes matières |
| **T56** | **Matrice des usages branchée** : détournements (tir sur serrure, sac passé, cadeau à un contact, soin à un civil, décor interactif) **tous en données** | `10` §5, §7 | `ue-gameplay-framework`, `ue-physics-collision` | T48, T55, T14 | **script** : chaque ID de `03` figure dans `10` ; chaque détournement = **une ligne de données** | 🎨 décor interactif |

### Vague G — Détection, Signature, fabrication et plaisir en plus (T58 à T78, `11` `12` `13`)

> Ajoutée le 19/12 (21:44+). **Dépend** de la vague F pour les clés et les serrures. **Aucune tâche n'ajoute un mur.** Les **chiffres** de `11` `12` `13` sont des **hypothèses à mesurer** (`balance-check` : « NOT ASSESSED » tant qu'il n'y a pas de données). **T46 rejoue aussi T70.**

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T58** | **Fusion dans `GAME_DESIGN.md`** des décisions validées (`07` §8), **un document à la fois**, après son « validé » | `07` §8, `08` | — | « validé » d'Ahrmad par document | script : chaque décision de `08` se retrouve dans le fichier cible ; aucune règle d'Ahrmad modifiée | — |
| **T59** | **Ménage des documents** (`08` R14) | `08` R14 | — | T58 | liste de `08` R14 : chaque ligne corrigée ; `graphify` inchangé | — |
| **T60** | **Arme sortie = menace locale** : réaction des civils, employés, gardes, policiers ; **aucun** signalement ni chaleur avant le 1er tir ; 5 scènes d'essai | `11` §2 | `ue-networking-replication`, `ue-ai-navigation` | T43, T27 | **5 scènes** de `11` §2.4 + réseau 100 ms / 1 % : position **jamais** dans les données du client adverse | — |
| **T61** | **Détecteurs de la police** : lecteur de plaques, sonde, goniomètre, drone, capteurs de quartier (+ thermique, chien, jumelles existants) | `11` §3, `12` §13 | `ue-networking`, `ue-gameplay-framework` | T14, T30, T65 | un essai **par détecteur** : crée le **bon signalement**, jamais la position exacte ; réseau | 🎨 sons : tic de sonde, bourdon de drone, bip de goniomètre |
| **T62** | **Échelle de détection du voleur** : écoute attentive, voir ce qui me trahit, détecteur d'ondes, leurre d'ondes, brouilleur renforcé | `11` §4 | `ue-networking`, `ue-ui-umg-slate` | T14, T21, T65 | détecteur **passif** : n'émet rien ; leurre : fausse émission 60 s ; réseau | 🎨 icônes |
| **T63** | **Écrire dans `GAME_DESIGN.md`** : zone du point chaud **dès le palier 1** (`08` R15), statut « recherché » et arme sortie (`11` §2), **radar du voleur** (idée d'Ahrmad du 15/11) | `11` §1.3, §4.1, `08` R15 | — | T58 | relecture : §5 et §8 d'accord avec `Chaleur.csv` | — |
| **T64** | **Construire le radar du voleur** (niveau 15, 2 500 $ sale, 150 m, 20 s, « Brouillage détecté » côté police) d'après `TASKS/PRODUCTION-AAA/05_voleur-economie.md` B7 et `03_chaleur-police.md` R11 | `11` §4.1 | `ue-networking-replication`, `ue-gameplay-framework` | T21, T63 | 1 par groupe / 2 min ; signalement `RADAR` ✅ reçu ; perdu à la mort / arrestation ; réseau | 🎨 icône |
| **T65** | **Signature : données et composant serveur** : `Canaux`, `Emissions`, `Masques`, `Detecteurs`, `Eveil` ; calcul **à la demande**, jamais à chaque image | `12` §4, §12-13 | `ue-data-assets-tables`, `ue-networking-replication` | T14 | la table donne les chiffres du CSV ; aucune valeur en dur | — |
| **T66** | **(remplacée par T87)** Spectre : **donnée** à répliquer au **propriétaire seulement** ; l'affichage est au **poignet** | `12` §3, `15` §3.2 | `ue-networking-replication` | T65 | `COND_OwnerOnly` : l'autre camp **ne reçoit rien** ; réseau ; captures 16:9 et 21:9 | 🎨 icônes des 5 canaux |
| **T67** | **Recoupement croisé** dans le central (2 canaux −50 %, 3 canaux −65 %) | `12` §7 | `ue-gameplay-framework` | T34, T65 | 2 canaux → −50 % ; jamais la position exacte (hors traque palier 4) | — |
| **T68** | **Masques** : météo, heure, zones | `12` §6 | `ue-gameplay-framework` | T65 | brouillard : 👁 −2 ; orage : 🔊 −2 | — |
| **T69** | **Pouls du lieu** : CALME → VERROUILLÉ, **branché** sur les états des lieux existants | `12` §9, `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md` | `ue-gameplay-framework`, `ue-world-level-streaming` | T65, T54 | un lieu verrouillé garde **3 voies** au moins ; réseau | — |
| **T70** | **Essai global de la détection et de la Signature** (T60 à T69) | `11` §6, `12` §13 | `ue-testing-debugging`, `balance-check` | T60 à T69 | banc réseau 100 ms / 1 % ; **tricheur refusé** ; **note sur 20** d'Ahrmad pour chaque sensation ; `balance-check` sur les données mesurées | — |
| **T71** | **Combinaisons de terrain** (4) | `13` §2.2 | `ue-data-assets-tables`, `ue-gameplay-framework` | T14, T55 | 6 s ; résultat plus faible que l'Établi | 🎨 sons |
| **T72** | **8 recettes en plus** (n° 15 à 22), dont 3 de l'**Établi du policier** | `13` §2.3 | `ue-data-assets-tables` | T55, T61, T62 | chaque recette a **un équivalent à l'achat** ; script | — |
| **T73** | **Mods fixés ou vissables** (silencieux, compensateur, frein, cache-flamme en 4 s) + colonnes de canaux | `13` §1 | `fps-shooter`, `game-feel`, `ue-networking-replication` | T16, T39, T65 | 4 s ; 1 place du sac ; le serveur décide ; **note sur 20** | 🎨 son de vissage |
| **T74** | **Le Récit du coup** : journal de position 1 Hz (anneau de 45 min), écran de fin à deux colonnes | `13` §6 | `ue-ui-umg-slate`, `ue-networking-replication` | T65, T26 | calculé par le serveur, envoyé **une fois** à la fin ; rien en direct | — |
| **T75** | **Événements de ville** (5 types, 3 par partie) | `13` §7 | `ue-gameplay-framework` | T65, T68 | tirage au hasard, annoncé à tous | 🎨 sons |
| **T76** | **Vigilance du quartier** et **commandes du Receleur** | `13` §4 n° 17-18, §5 | `ue-data-assets-tables` | T21, T43 | 3 braquages en 10 min → délai des témoins 15 s → 8 s ; commande ×1,3 | — |
| **T77** | **Spectateur retardé** (10 s, sans son des alliés) | `13` §4 n° 16 | `ue-networking-replication` | — | le spectateur n'a **aucune** donnée en direct | — |
| **T78** | **(remplacée par T86)** Lisibilité : règle de couverture d'écran | `15` §5 | `ue-ui-umg-slate` | T66 | captures 16:9 et 21:9 regardées | — |

### Vague H — Sortir à tout moment, écran propre, mutateurs, balancer (T79 à T93, `14` `15` `16`)

> Ajoutée le 20/12 à la demande d'Ahrmad (« point 9 oui, par où et comment ? » et « écran pas chargé »). **Dépend** de la vague G (Signature `T65`). **Aucune tâche n'ajoute un mur.** Chiffres = **hypothèses** (`Data/Extraction.csv`). **Couche 2** de l'ordre de construction (`16`) : **pas avant la porte 1**.

| N° | Tâche | Lire | Skills | Dépend | Essai | Asset |
|---|---|---|---|---|---|---|
| **T79** | **Données de sortie** : `Extraction.csv`, `AiresRDV.csv`, `GaragesPasseur.csv`, `SortiesVille.csv`, `Cabines.csv`, `Filieres.csv` ; signalements `APPEL_PASSEUR`, `APPEL_CABINE` | `14` §7, §11 | `ue-data-assets-tables` | T14, T65 | aucune valeur en dur | — |
| **T80** | **Fourgon** : appel, route dans la ville, arrivée, attente, « change de coin » | `14` §2-3 | `ue-ai-navigation`, `ue-networking-replication` | T79, T45 | réseau 100 ms / 1 % ; l'appelant jamais localisé par la police | 🎨 modèle du fourgon |
| **T81** | **Montée, fuite 20 s, arrêt par la police, passagers clandestins** | `14` §4-5 | `ue-networking-replication`, `ue-gameplay-framework` | T80 | fourgon arrêté : passagers éjectés **avec leurs sacs** **une seule fois**, aucun sac dupliqué ; places du groupe prioritaires 10 s | — |
| **T82** | **Trappe** et `CLE_TRAPPE` (descente selon la charge, scellé) | `14` §6.2, `09` §12 | `ue-gameplay-framework` | T79, T48 | clé à usage unique ; descente = 3 s + 2 s par palier, à découvert | 🎨 plaque, clé |
| **T83** | **Navette** : 3 quais, horaires, panneaux, dernier convoi (remplace les départs fixes) | `14` §6.1, §7 | `ue-gameplay-framework` | T79 | horaires lisibles au quai ; aucune minuterie d'écran | 🎨 panneau d'horaires |
| **T84** | **Cabines** et émission d'appel | `14` §3 | `ue-gameplay-framework` | T65, T80 | cabine : aucune lecture du goniomètre, cabine exacte 30 s plus tard ; téléphone : quartier tout de suite, lecture 60 m | 🎨 cabine |
| **T85** | **Essais d'extraction** (réseau 100 ms / 1 %) | `14` §10-11 | `ue-networking-replication` | T80 à T84 | **moins d'un voleur sur quatre** parti avant 20:00 ; aucun voleur perdu si déconnexion en montant | — |
| **T86** | **Règle d'écran** : opacité au repos, effacement, message unique, **essai de couverture** 16:9 et 21:9 | `15` §2, §3.1, §5 | `ue-ui-umg-slate` | — | ≤ 10 % (jeu normal), ≤ 18 % (combat) ; captures regardées | — |
| **T87** | **Poignet** (spectre, pouls en chiffre) ; remplace `T66` à l'écran | `15` §3.2, `12` §3 | `ue-ui-umg-slate`, `ue-networking-replication` | T65, T86 | `COND_OwnerOnly` : l'autre camp **ne reçoit rien** | 🎨 montre |
| **T88** | **Téléphone** (appel, minuterie du fourgon) | `15` §3.2, `14` §3 | `ue-ui-umg-slate` | T80, T86 | minuterie visible **seulement** téléphone en main | 🎨 téléphone |
| **T89** | **Carte papier**, **boussole et mini-carte** qui s'estompent | `15` §3.1-3.2 | `ue-ui-umg-slate` | T86 | M ouvre sans pause ✅ ; fondu à l'arrêt | 🎨 carte papier |
| **T90** | **Appareils en main** (modèles, petits écrans peints) | `15` §3.3, `11` §3-4 | `ue-ui-umg-slate`, `ue-materials-rendering` | T61, T62 | aucun appareil ne colle un rectangle à l'écran ; captures regardées | 🎨 6 appareils |
| **T91** | **Révélation par le niveau** : brancher le tableau **décidé** de `16` §3 (données `Revelation.csv` ; astuce liée au Récit) | `16` §3 | `ue-ui-umg-slate`, `ue-data-assets-tables` | T86 | un joueur de niveau 1 ne voit que ce que dit `16` §3 ; captures regardées | — |
| **T92** | **Mutateurs de partie** : partie spéciale **au choix** dans la file ; ne change que les **masques** (`12` §6) | `16` §5 | `ue-gameplay-framework` | T68 | aucune règle changée ; partie normale toujours proposée | — |
| **T93** | **Balancer** : menotté, 5 s, signalement `BALANCE` (50 m, une fois), un objet gardé ; « balance » au profil si c'est son groupe ; confiance des contacts en baisse | `16` §5 | `ue-networking-replication` | T49, T25 | décidé par le serveur ; réseau 100 ms / 1 % | — |

### Vague E — Essai

| N° | Tâche | Contenu |
|---|---|---|
| **T46** | **Essai global** | Banc réseau 100 ms / 1 % sur les règles nouvelles (plan, notoriété, sommation, bavure, chien, signature, chantier, rang de compétence), **tricheur refusé**, captures regardées en 16:9 et 21:9, **note sur 20** d'Ahrmad pour chaque sensation nouvelle (tir avec mods, taser, chien…) |
| **T57** | **Essai global des accès** (`09`) | Banc réseau 100 ms / 1 % : **serrure changée pendant l'ouverture**, clé **usée** en cours d'usage, 2 joueurs sur une porte, **tricheur refusé** ; captures regardées en 16:9 et 21:9 ; **note sur 20** d'Ahrmad pour chaque nouvelle sensation (crochetage, molette, digicode, coupure de courant). **À faire avant T46**, qui le rejoue. |

## 4. Définition de « fait » (règle d'Ahrmad ✅)

1. **Essai automatique vert** (dont réseau si le serveur est concerné).
2. **Preuve regardée** (capture, vidéo, journal) par Claude Code **lui-même**.
3. **Dire ce qui n'est pas vérifié.**
4. **Une sensation** (tir, conduite, taser, chien) n'est finie qu'après sa **note sur 20** par Ahrmad.
5. Fiche de la tâche mise à jour dans `TASKS/` et une ligne dans `TASKS/_JOURNAL.md`.

## 5. Contradictions : reconstruites le 19/12 soir (`08`)

Règle de départage (`08` §0) : (1) la décision datée d'Ahrmad la plus récente ; (2) sinon la valeur de `Data/` ; (3) sinon la plus logique. **Aucune décision d'Ahrmad n'est modifiée.**

| # | Contradiction | Décision reconstruite (détail dans `08`) | À valider ? |
|---|---|---|---|
| R1 | Niveau max 30 ou 100 | **30 + Légende** ; Trousseau +1 par palier | non |
| R2 | 42, 48 ou 64 compétences | **64** + **Savoir-faire** à l'usage | non |
| R3 | Points par niveau 1 ou 3 | **3** | ✅ validé 19/12 |
| R4 | Victoire « à définir » | **Trois victoires emboîtées** ; 4 bilans | égalité = police : ✅ validé 19/12 |
| R5 | Menottes 4 s ou 8 s ; plaqué 5 s ou 10 s | **Selon l'état de la cible** (2, 4, 4, 8 s) | à l'essai (note /20) |
| R6 | Voiture de départ | **La tienne, avec ta clé** (12/11) | non |
| R7 | Vies du voleur | **Aucune** (10/12) ; policier 2 | non |
| R8 | SWAT et armée 20:00 / 30:00 ou 40:00 / 44:00 | **40:00 et 44:00** ; annonces radio (information seulement) | annonces : ✅ validé 19/12 |
| R9 | Cibles des militaires | **Voleurs seuls** (16/11) | non |
| R10 | 7 policiers ou voleurs + 2 | **min (7 ; voleurs + 2)** | ✅ validé 19/12 |
| R11 | 20 ou 13 lieux | **13 grands lieux** | non |
| R12 | Débutant ≤ 3 ou « 16 » | **≤ 3** ; Trousseau protégé aussi | non |
| R13 | Police niveau 5 ou 12 | **12**, ou **5 par l'Académie** | ✅ validé 19/12 |
| R14 | Ménage (`RPG_Engine`, ancien dépôt, 4 vies) | Liste de corrections (`08` R14) | non |
| R15 | Zone du point chaud : palier 3 (texte) ou 1 (CSV) | **CSV** : dès le palier 1 (`08` R15) | non |

## 6. Assets à demander à Ahrmad (🎨, règle : 3 choix notés sur 20 d'abord)

| Lot | Contenu | Nombre |
|---|---|---|
| Armes | 8 armes à feu, 6 mêlée, 5 non létales, 16 mods | 35 |
| Protection | 3 gilets, 3 casques, genouillères, protège-cou | 8 |
| Outils | 12 outils d'effraction, 7 pièges, 12 objets d'information | 31 |
| Butin | ≈ 25 objets (art, luxe, électronique…) | 25 |
| Véhicules | moto, vélo, dépanneuse, blindée, voiture d'état-major | 5 |
| Tenues | 10 déguisements + accessoires de prestige | 20 |
| Personnages | 17 contacts, 15 civils, 8 forces IA, chien, hélicoptère | 42 |
| Salon | 5 décors de planque, 3 de commissariat, mobilier (≈ 15), 40 icônes de modules | ≈ 63 |
| Sons | radio, taser, spray, pièges, drone, caméra, chien, pas sur gravier | ≈ 30 |
| Gestes | 12 animations (Mixamo, choix d'Ahrmad en attente) | 12 |
| Clés et papiers | 6 clés (porte, coffre, vitrine, voiture, passe-partout, menottes), 2 badges, post-it, pâte d'empreinte, cloneur de badge (`03` §Q) | 10 |

**Total ≈ 280 assets.** Le **décor interactif** (`10` §5 P : extincteur, cônes, borne, boîtier de feux…) **réutilise d'abord les assets déjà importés** ; sinon, 3 choix notés sur 20. Aucun n'est créé sans l'accord d'Ahrmad ✅ (règle du dépôt). **Ordre conseillé** : d'abord ce qui bloque un essai (mods, taser, chien), puis le décor.

## 7. Questions pour Ahrmad (regroupées, **aucun mur n'est ajouté sans son oui**)

**A. Là où un mur *pourrait* être utile** (je propose un **coût**, pas un mur ; dis-moi si tu veux un mur) :

| # | Question | Mon défaut (appliqué si pas de réponse) |
|---|---|---|
| 1 | **Dette du Parrain** : +1 % par jour réel (max +25 %) ? | Oui, c'est le sens du mobile « La Dette » |
| 2 | **Chien policier** : oui, fragile, piste coupée par voiture/eau/fumée/brouilleur ? | Oui |
| 3 | **Journalistes** : un civil qui filme fait monter **ta notoriété** (et ton mérite côté police) ? | Oui |
| 4 | **Tenue de police volée** : possible, la police te contrôle de près ? | Possible |
| 5 | **Butin comme matériau** pour les panneaux (lingots, bijoux…) ? | Oui |
| 6 | **Chantiers** par parties jouées, ou **tout instantané** ? | Par parties (1 à 3) |
| 7 | **Moto, vélo, dépanneuse, blindée** : ajouter ? | Oui (ne change ni PV ni conduite gelée) |

**B. Là où il faut ton avis** (pas des murs). **Les points 8 et 10 à 19 sont ✅ validés par Ahrmad le 19/12 (21:44)** ; le défaut devient une **décision**. **Le point 9 (extraction à tout moment) : validé le 20/12** (`14`).

| # | Question | Défaut |
|---|---|---|
| 8 | **Points de compétence : 3 par niveau** (au lieu de 1) ? | 3 |
| 9 | **Extraction à tout moment** ? | ✅ **Validé le 20/12** : `14` (le choix B de la fiche 96 devient le **Fourgon**) |
| 10 | **Police débloquée au niveau 5 ou 12** ? | **Deux voies** : 12 automatique **ou** 5 par l'**Académie** (`08` R13) |
| 11 | **Police engagée = min (7 ; voleurs + 2)** (`08` R10) ? | Oui |
| 12 | **Égalité au compteur = victoire de la police** (`08` R4) ? | Oui |
| 13 | **Annonces radio** à 20:00 et 30:00 (information seulement, pas de force en plus) ; **vagues SWAT** de 20:00 et 30:00 (idée du 15/11) ? | Annonces **oui** ; vagues **non** |
| 14 | **Badge et manifeste** quittent le **sac** pour le **Trousseau** (`09` §6) ? | Oui (une place de sac en plus pour le butin) |
| 15 | **Mandat** : sans mandat, entrer ou fouiller coûte une **bavure légère** (jamais un blocage) ? | Oui, en coût |
| 16 | **Clé balisée** (appât de la police, `09` §5.3) : oui ? | Oui, hors règle du « policier en civil sans appât » (objet **posé**, non porté) |
| 17 | **Objet chaud** : butin vendu tout de suite **×0,8**, ×1,0 après une partie au **casier de refroidissement** ? | Oui |
| 18 | **Arme sortie = menace locale** : les civils **qui la voient** lèvent les mains ou fuient (`10` §4 B) ; **sa position n'est pas dévoilée tant qu'il n'a pas tiré** (`11` §2) ? | ✅ **Oui, modifié par Ahrmad** : la menace est **locale**, aucune chaleur ni signalement avant le 1er tir |
| 19 | **Établi du policier** (atelier du parc, `05` §8 P7) ? | Oui |

**B bis. Nouvelles questions (19/12 soir, `13` §9)** : ✅ **décidées le 20/12** (`16` §5) : Q20 oui (couche 3, T92), Q21 oui comme conséquence (couche 3, T93), Q22 oui (T63).

| # | Question | Ma recommandation |
|---|---|---|
| 20 | **Mutateurs de partie** (nuit noire, brouillard permanent, heure de pointe) ? | Oui, **plus tard**, après la Signature |
| 21 | **Balancer** : un voleur arrêté livre un allié contre une remise de peine ? | **Non pour l'instant** ; « négocier » (`02` §4.6) suffit |
| 22 | **Écrire le radar du voleur dans `GAME_DESIGN.md`** (ton idée du 15/11) ? | **Oui** (T63, T64) |

**C. Les interdits déjà décidés par toi** (liste à relire ; je n'en ai levé **aucun**) : police ne vole pas de voiture · 2 armes au plus · pas de tir en voiture · pas de bus ni de camion en circulation · voitures civiles non volables · scooters décor · aucune musique ni voix humaine · aucun sang · niveau minimum pour les gros braquages (banque 20) · sac d'un débutant (niveau 3 et moins) non prenable · pas de dépôt direct du butin · rien ne s'achète en partie · militaires invincibles qui ne tirent pas · tous les véhicules ont les mêmes PV · conduite gelée. **Si tu veux en lever, dis lesquels.**

## 8. Après validation : fusionner dans les documents du dépôt

| Quand Ahrmad valide… | Claude Code met à jour… |
|---|---|
| `01` But et carrière | `GAME_DESIGN.md` (nouvelle section « But et carrière », §16 « Victoire d'équipe ») ; `Docs/Propositions/Progression-niveaux-competences.md` marqué « remplacé » |
| `02` Police | `GAME_DESIGN.md` (police), `ARCHITECTURE.md` (sens → signalements) |
| `03` Objets | `Docs/Propositions/Objets-du-jeu.md` marqué « remplacé » ; `GAME_DESIGN.md` (objets) |
| `04` Personnages | `GAME_DESIGN.md` (personnages) |
| `05` Panneaux | `GAME_DESIGN.md` (salon) ; `TASKS/TL2-salon-maquette.md` |
| `06` Compétences | `Docs/Propositions/Progression-niveaux-competences.md` ; `Data/Progression.csv` (points par niveau) |
| `08` Contradictions | `GAME_DESIGN.md` §1 (militaires), §2 (lieux), §16 (victoire) ; `TASKS/PRODUCTION-AAA/00_VISION.md` (vies, SWAT) ; `Data/Progression.csv`, `Partie.csv`, `Menottes.csv`, `Police.csv` ; `README.md` et `ARCHITECTURE.md` (`RPG_Engine`) |
| `09` Accès et clés | `GAME_DESIGN.md` (nouvelle section « Accès, clés et serrures ») ; `ARCHITECTURE.md` (moteur de serrure, une base par système) ; `Data/Dispositifs.csv` |
| `10` Usages des objets | `Docs/Propositions/Objets-du-jeu.md` marqué « remplacé » ; `GAME_DESIGN.md` (objets, matières, Établi) ; `Data/SacObjets.csv` |
| `11` Détection | `GAME_DESIGN.md` §5 (zone dès le palier 1, `08` R15), §6 « À terre ! », §8 (recherché) ; `Data/Signalements.csv`, `Detecteurs.csv`, `Boutique.csv` |
| `12` Signature | `ARCHITECTURE.md` (composant de Signature, une base par système, §5) ; `Data/Canaux.csv`, `Emissions.csv`, `Masques.csv`, `Eveil.csv` |
| `13` Fabriquer, équiper | `GAME_DESIGN.md` (objets, mods vissables, Récit) ; `Data/Combinaisons.csv`, `Recettes.csv`, `Armes_Mods.csv`, `Evenements.csv` |
| `14` Sortir à tout moment | `GAME_DESIGN.md` §1 et §19 (extraction : remplace « dès 35:00 » puis les départs fixes) ; `Data/Extraction.csv`, `AiresRDV.csv`, `Filieres.csv` ; fiche `TASKS/PRODUCTION-AAA/96_EXTRACTION-A-TOUT-MOMENT.md` marquée « remplacée par `14` » |
| `15` Écran propre | `STYLE.md` §6 (interface : opacité au repos, couverture d'écran) ; `GAME_DESIGN.md` (interface) |
| `16` Verdict et ordre | `TASKS/DEMARRAGE-GDD.md` ; `TASKS/_JOURNAL.md` |
| `07` Tâches | `TASKS/_INDEX.md` (T12 à T93) ; `TASKS/_JOURNAL.md` (une ligne) |

Le document `claude/GDD-POINT-CHAUD.md` du Projet reçoit une **note** : « GDD complet du 19/12 : voir `claude/GDD-COMPLET/` ».
