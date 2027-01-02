# GDD complet (19/12) — les vagues de tâches T12 à T93

## Priorité du créateur · les 20 mécaniques

[Document 22](../Docs/GDD-COMPLET/22-20-MECANIQUES.md). Commencer par T119. Un essai et une preuve par tâche. Partie de 45 minutes et note sur 20 par vague.

**Vague 1** · [T119 Tu vois le coup venir (danger annoncé)](T119-mecanique.md) → [T114 Le Geste net (timing parfait)](T114-mecanique.md) → [T111 La bonne porte (risque et récompense)](T111-mecanique.md) → [T112 La Mise (quitte ou double)](T112-mecanique.md) → [T122 Le Bouclage (zone qui se referme)](T122-mecanique.md) → [T123 Le dernier mètre (« si près »)](T123-mecanique.md)

**Vague 2** · [T130 Les lois de la ville (systèmes qui se percutent)](T130-mecanique.md) → [T115 Les Atouts du coup (un choix sur trois)](T115-mecanique.md) → [T116 Les mélanges (synergie)](T116-mecanique.md) → [T118 Le Sang-froid (une jauge, deux usages)](T118-mecanique.md) → [T117 Léger, Tireur, Colosse (contres)](T117-mecanique.md)

**Vague 3** · [T113 L'Enchaînement (combo)](T113-mecanique.md) → [T128 Le souffle (tension et relâche)](T128-mecanique.md) → [T120 La Valise noire (montée en puissance)](T120-mecanique.md) → [T121 Le coup de pouce (remontée)](T121-mecanique.md) → [T125 Le clac du coffre (surprise)](T125-mecanique.md)

**Vague 4** · [T127 Les passages (raccourcis cachés)](T127-mecanique.md) → [T129 Le grappin (un outil qui ouvre le monde)](T129-mecanique.md) → [T124 Encore ! (reprise instantanée)](T124-mecanique.md) → [T126 Ton fantôme](T126-mecanique.md)


> Fiche d'entrée pour Claude Code. Source : `Docs/GDD-COMPLET/07-MANQUE-ET-TACHES.md` (colonnes **Skills**, **Essai**, **Asset** complètes là-bas). Commencer par `Docs/GDD-COMPLET/00-LISEZMOI.md`. Dans la colonne « Lire », `01` à `13` sont les documents de `Docs/GDD-COMPLET/` (ex. `09` = `09-ACCES-CLES-SERRURES.md`).

## Comment prendre une tâche

1. `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, puis cette page ; `git pull` ; branche `agent/<nom>/Txx-nom` (Ahrmad : `agent/claude/…`, Ibrahim : `agent/collab/…`).
2. Créer la fiche de la tâche d'après `TASKS/_MODELE_TACHE.md` (copier la ligne de `07` : lire, skills, dépend, essai, asset) et l'ajouter à `TASKS/_INDEX.md`.
3. Lire **le document indiqué en « Lire »**, par section ; ouvrir les skills de la ligne (3 au plus) ; `git lfs lock` avant tout `.uasset` ou `.umap`, `unlock` après le push.
4. **Le serveur décide de tout**. Essai réseau 100 ms / 1 % pour tout ce qui touche police, tir, arrestation, voiture. « Fait » = essai vert **et** preuve regardée ; une sensation attend la **note sur 20** d'Ahrmad.
5. **Aucune tâche n'ajoute un mur.** Un asset (🎨) : 3 choix notés sur 20 d'abord. Les chiffres sont des **hypothèses** : les mettre dans `Data/`, jamais dans le code.

## Ce qui est validé

- **20/12 (14:33) : tout le GDD complet (`00` à `16`) est validé par délégation d'Ahrmad**, après autocritique et 10 corrections (`Docs/GDD-COMPLET/16-…` §2).
- **Ordre de construction décidé** : couche 1 (noyau) → porte 1 (partie de 45 min notée sur 20 par Ahrmad) → couche 2 → porte 2 → couche 3 (`16` §4). Démarrage : `TASKS/DEMARRAGE-GDD.md`.
- `GAME_DESIGN.md` est mis à jour **au fil de la construction** (T58) ; d'ici là, une règle validée du GDD complet l'emporte sur l'ancienne règle qu'elle remplace.
- Les chiffres restent des **hypothèses** : dans `Data/`, jamais dans le code.

## Les tâches, par vague


### Vague A — Données et fondations (à faire d'abord)

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T12 | Données de carrière | `01`, `02` §5 | — |
| T13 | Compétences | `06` | T12 |
| T14 | Catalogue d'objets en données | `03` | — |

### Vague B — Panneaux du salon (au salon seulement)

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T15 | Moteur de modules | `05` §1-2, §15 | T12, T13 |
| T16 | P3 Atelier d'armes + mods | `05` §4, `03` §D | T14, T15 |
| T17 | P4 Infirmerie et protection | `05` §5, `03` §F-G | T15 |
| T18 | P5 Garage utilitaire | `05` §6 | T15 |
| T19 | P6 Planque | `05` §7 | T15 |
| T20 | P7 Commissariat | `05` §8 | T15, T36 |
| T21 | P8 Marché noir | `05` §9 | T15 |
| T22 | P9 Carrière | `01` §3-10, `05` §10 | T12 |
| T23 | P10 Plan du coup | `01` §6, `05` §11 | T12, T22 |
| T24 | P11 Champ d'essai | `05` §12 | T16 |
| T25 | P14 Contacts + confiance 1-5 | `04` §3 | T12 |

### Vague C — Le jeu : but du voleur et sens du policier

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T26 | But du voleur en partie | `01` §5-7 | T12, T22, T23 |
| T27 | Ouïe + vue du policier | `02` §2.1-2.2 | T12 |
| T28 | Dossier du recherché | `02` §2.4 | T27 |
| T29 | Indices de scène | `02` §2.3 | T27 |
| T30 | Radio du policier | `02` §2.5 | T27 |
| T31 | Sommation, bavure, fouille, négociation, contrôle routier | `02` §4.1-4.4, 4.6 | T27 |
| T32 | Caméras de la ville | `02` §4.5 | T20 |
| T33 | Chien pisteur | `02` §2.6 | T27 |
| T34 | Recoupement + points d'intuition | `02` §2.6 | T27 |
| T35 | Ordres de mission | `02` §6 | T20, T31 |
| T36 | Grades | `02` §5 | T12 |
| T37 | Police IA logique | `02` §7 | T27, T31 |

### Vague D — Objets et personnages

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T38 | Mêlée + non létal | `03` §A, C | T14 |
| T39 | Mods en jeu | `03` §D | T16 |
| T40 | Objets d'information | `03` §I, N | T14 |
| T41 | Outils d'effraction et pièges du joueur | `03` §H, N | T14 |
| T42 | Tenues et déguisements | `03` §M | T14 |
| T43 | Civils nouveaux + comportements | `04` §4 | T27 |
| T44 | Contacts 3D, parcours, gestes | `04` §1, §3 | T25 |
| T45 | Véhicules ajoutés | `03` §J | T14 |

### Vague F — Accès, clés, serrures et usages des objets (T47 à T57, `08` `09` `10`)

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T47 | Données d'accès | `09` §4, §15 | T14 |
| T48 | Moteur de serrure | `09` §1-4, §16 | T47 |
| T49 | Clés et Trousseau | `09` §5-6, `08` R6, R12 | T48, T15 |
| T50 | Codes | `09` §8 | T48 |
| T51 | Porteurs et cachettes | `09` §7, `04` §4.2 | T47, T49 |
| T52 | Journal d'accès, cloneur, ruse | `09` §9, `10` §5 | T48, T42 |
| T53 | Mandat et flagrant délit | `09` §11, `02` §2.4, §4.2 | T31, T47 |
| T54 | Disjoncteur et courant | `09` §10 | T48 |
| T55 | Établi, matières, recettes, Savoir-faire | `10` §2-4, `06` §6 bis, `05` P6 P8 | T15, T47 |
| T56 | Matrice des usages branchée | `10` §5, §7 | T48, T55, T14 |

### Vague G — Détection, Signature, fabrication et plaisir en plus (T58 à T78, `11` `12` `13`)

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T58 | Fusion dans `GAME_DESIGN.md` | `07` §8, `08` | « validé » d'Ahrmad par document |
| T59 | Ménage des documents | `08` R14 | T58 |
| T60 | Arme sortie = menace locale | `11` §2 | T43, T27 |
| T61 | Détecteurs de la police | `11` §3, `12` §13 | T14, T30, T65 |
| T62 | Échelle de détection du voleur | `11` §4 | T14, T21, T65 |
| T63 | Écrire dans `GAME_DESIGN.md` | `11` §1.3, §4.1, `08` R15 | T58 |
| T64 | Construire le radar du voleur | `11` §4.1 | T21, T63 |
| T65 | Signature : données et composant serveur | `12` §4, §12-13 | T14 |
| T66 | Spectre : donnée au propriétaire (affichage = T87) | `12` §3 | T65 |
| T67 | Recoupement croisé | `12` §7 | T34, T65 |
| T68 | Masques | `12` §6 | T65 |
| T69 | Pouls du lieu | `12` §9, `TASKS/PRODUCTION-AAA/04_lieux-securites-butin.md` | T65, T54 |
| T70 | Essai global de la détection et de la Signature | `11` §6, `12` §13 | T60 à T69 |
| T71 | Combinaisons de terrain | `13` §2.2 | T14, T55 |
| T72 | 8 recettes en plus | `13` §2.3 | T55, T61, T62 |
| T73 | Mods fixés ou vissables | `13` §1 | T16, T39, T65 |
| T74 | Le Récit du coup | `13` §6 | T65, T26 |
| T75 | Événements de ville | `13` §7 | T65, T68 |
| T76 | Vigilance du quartier | `13` §4 n° 17-18, §5 | T21, T43 |
| T77 | Spectateur retardé | `13` §4 n° 16 | — |
| T78 | Lisibilité (remplacée par T86) | `15` §5 | T66 |

### Vague H — Sortir à tout moment et écran propre (T79 à T93, `14` `15` `16`) — couches 2 et 3

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T79 | Données de sortie (CSV, aires, garages, cabines) | `14` §7, §11 | T14, T65 |
| T80 | Fourgon : appel, route, arrivée, attente | `14` §2-3 | T79, T45 |
| T81 | Montée, fuite, arrêt par la police, passagers clandestins | `14` §4-5 | T80 |
| T82 | Trappe et clé de trappe | `14` §6.2 | T79, T48 |
| T83 | Navette (remplace les départs fixes) | `14` §6.1 | T79 |
| T84 | Cabines et émission d'appel | `14` §3 | T65, T80 |
| T85 | Essais d'extraction | `14` §10-11 | T80 à T84 |
| T86 | Règle d'écran et essai de couverture | `15` §5 | — |
| T87 | Poignet (spectre) ; remplace T66 à l'écran | `15` §3.2 | T65, T86 |
| T88 | Téléphone (appel, minuterie) | `15` §3.2 | T80, T86 |
| T89 | Carte papier, boussole et mini-carte discrètes | `15` §3.1 | T86 |
| T90 | Appareils en main | `15` §3.3 | T61, T62 |
| T91 | Révélation par le niveau (tableau décidé, à brancher) | `16` §3 | T86 |
| T92 | Mutateurs de partie (couche 3) | `16` §5 | T68 |
| ~~T93~~ | Balancer : retiré par le créateur le 02/01/2027 | — | — |

### Vague E — Essai

| N° | Tâche | Lire | Dépend |
|---|---|---|---|
| T46 | Essai global (rejoue aussi T57 et T70) | `07` §3, vague E | toutes les vagues |
| T57 | Essai global des accès | `09` | T47 à T56 |

## Ordre décidé (20/12) : par couches, pas par vagues

Les vagues rangent les tâches par sujet ; **l'ordre de construction suit les couches** de `Docs/GDD-COMPLET/16-…` §4 :

- **Couche 1 (noyau)** : T12, T14, T22, T23, T26, T27 à T31, T36, T37, T47 à T49, T60, T65, T86, T91.
- **Porte 1** : partie de 45 min jouée et **notée sur 20** par Ahrmad. ~~Rien de la couche 2 avant.~~ **(changé le 25/12 : cette note ne bloque plus rien ; graphismes d'abord, `TASKS/TG1-graphismes-ville.md`, puis couche 2)**
- **Couche 2 (relief)** : T79 à T81, T83, T85, T13, T15 à T21, T24, T25, T61 à T64, T66, T87 à T89, T32 à T35, T38 à T45, T50 à T56.
- **Porte 2** : partie de 45 min + essais réseau verts ; moins d'un voleur sur quatre sorti avant 20:00.
- **Couche 3 (éclat)** : T82, T84, T67 à T76, T90, T77, T92 ; essais globaux T46, T57, T70.

Détail : `Docs/GDD-COMPLET/00-LISEZMOI.md` §8. **T65** (données de la Signature) passe avant **T61** et **T62**.

**Ajout du 01/01** : T131 (unités jouables SWAT et armée, `Docs/GDD-COMPLET/23-UNITES-JOUABLES.md`), après la porte 1. T111 à T130 sont réservés au document 22.
