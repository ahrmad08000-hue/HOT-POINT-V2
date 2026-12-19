# 08 — LES CONTRADICTIONS, RECONSTRUITES (19/12/2026)

> **Demande d'Ahrmad (19/12, 21:10)** : reconstruire chaque contradiction pour que le jeu ait **un vrai sens, complexe et agréable**.
> **Statut** : propositions, **sauf les 10 points validés par Ahrmad le 19/12 à 21:44** (R3 · R4 égalité = police · R8 annonces radio · R10 · R13 ; voir §3). Aucune règle déjà validée par Ahrmad n'est modifiée. **Aucun mur n'est ajouté.**
> **Vérifié le 19/12** dans le dépôt `HOT-POINT-V2` (branche `agent/claude/TM3-ville-neuve`, commit `92ccf7f`) : `GAME_DESIGN.md`, `Data/*.csv`, `TASKS/PRODUCTION-AAA/00_VISION.md`.

## 0. La règle de départage (la même pour les 15 cas)

Quand deux textes se contredisent, on garde, dans cet ordre :

1. **La décision datée d'Ahrmad la plus récente.**
2. Sinon, **la valeur construite dans `Data/`** (c'est ce qui a été essayé).
3. Sinon, **la règle la plus logique** pour le sens du jeu (« être logique, comme dans la vraie vie »).

Puis on **enrichit** : une contradiction bien tranchée devient une **idée de jeu**, pas seulement une correction.

## 1. Vue d'ensemble

| # | Sujet | Écart trouvé | Décision | Type |
|---|---|---|---|---|
| R1 | Niveau maximum | 30 (CSV) contre 100 (proposition du 07/11) | **30 niveaux + Légende** ; « Rang » affiché | Enrichi |
| R2 | Nombre de compétences | 42, 48 ou 64 | **64** + **Savoir-faire** (sans points) | Enrichi |
| R3 | Points par niveau | 1 (CSV) contre 3 | **3** | Tranché |
| R4 | Victoire | « à définir » contre un compteur | **Trois victoires emboîtées** | Enrichi |
| R5 | Menottes et plaquage | 4 s / 5 s (texte) contre 8 s / 10 s (CSV) | **Durées selon l'état de la cible** | Enrichi |
| R6 | Voiture de départ | « à côté de ma voiture » contre « sans voiture » | **À côté de ta voiture, avec ta clé** | Enrichi |
| R7 | Vies du voleur | 4 vies contre pas de vies | **Pas de vies** (10/12) ; policier 2 vies | Tranché |
| R8 | Chronos SWAT et armée | 20:00 / 30:00 contre 40:00 / 44:00 | **40:00 et 44:00** ; vagues = idée | Tranché |
| R9 | Cibles des militaires | voleurs et policiers contre voleurs seuls | **Voleurs seuls** (16/11) | Tranché |
| R10 | Nombre de policiers | 7 fixes contre « voleurs + 2 » | **min (7 ; voleurs + 2)** | Enrichi |
| R11 | Nombre de lieux | 20 contre 13 | **13 grands lieux** | Tranché |
| R12 | Protection du débutant | niveau ≤ 3 contre « niveau 16 » | **Niveau ≤ 3** ; « 16 » retiré | Tranché |
| R13 | Police débloquée | niveau 5 contre 12 | **12 ou 5 par l'Académie** : deux voies | Enrichi |
| R14 | Ménage des documents | `RPG_Engine`, ancien dépôt, 4 vies | Liste de corrections | Tranché |
| R15 | Zone du point chaud | Texte `GAME_DESIGN.md` §5 : zone **dès le palier 3** ; `Data/Chaleur.csv` : zone **dès le palier 1** (300 m / 60 s) | **Le CSV** (c'est ce qui a été essayé) ; le texte est corrigé (`11` §1.3) | Tranché (CSV) |

---

## R1 — Niveau maximum : 30 ou 100 ?

**Vérifié** : `Progression.csv` : `niveau_max` 30 ; `reputation_palier_xp` 10 000 après le niveau 30. La proposition du 07/11 parlait de 100 niveaux (jamais validée).

**Décision** : **30 niveaux** (c'est ce qui est construit) **+ Légende** (un palier tous les 10 000 XP). Le **Rang** affiché = niveau (1 à 30), puis **Légende I, II, III…** Le « 100 » de la vieille proposition disparaît : une échelle de 100 sans contenu est un **mur de corvée**, pas un but.

**Le sens (l'enrichissement)** : après le niveau 30, un criminel n'est **pas plus fort** à la balle ; il est **plus large**. Chaque palier de Légende donne :
- **+2 points de compétence** (`06` §6) ;
- **+1 place de Trousseau** (jusqu'à **+4**, `09` §6) : plus de relations, plus de clés ;
- l'**insigne** et le titre (`01` §4.2).

**Les 3 questions** : *Abus* : farmer l'XP pour la Légende → un palier = 10 000 XP, et rien n'augmente les dégâts. *Perdant* : personne n'est écrasé (aucun gain de tir). *Identité* : oui, c'est la « puissance » d'un vrai parrain : des moyens, pas des super-pouvoirs.
**`Data/`** : aucune valeur ne change. Ajouter `trousseau_places_par_legende` = 1 (plafond +4).

---

## R2 — Combien de compétences ? 42, 48 ou 64 ?

**Vérifié** : `GAME_DESIGN.md` §7 : **3 spécialités par camp** (voleur : crochetage, conduite, force ; policier : enquête, poursuite, intervention). `94_INVENTAIRE` : 42 (3 × 7 × 2). La proposition du 07/11 : 48 (3 × 8 × 2). Ce GDD : 64 (4 × 8 × 2).

**Décision** : **64, définitif** : **4 branches par carrière** (les 3 d'Ahrmad **+ RÉSEAU** pour le voleur, **+ FLAIR** pour le policier), **8 compétences par branche** (`06`). Le 42 et le 48 sont d'anciens décomptes ; ils sont **retirés** du dépôt (ménage R14).

**Le sens (l'enrichissement) : le Savoir-faire.** Dans la vraie vie, **on devient meilleur en faisant**. Chaque **famille d'objets** a un Savoir-faire qui monte **à l'usage**, **sans point à dépenser** :

| Savoir-faire | Familles concernées | Rang 1 (10 usages) | Rang 2 (40) | Rang 3 (120) |
|---|---|---|---|---|
| **Crochetage** | crochets, serrures à clé | −5 % de temps | −10 % ; moins de rayures | −15 % ; **silence** (aucune trace) |
| **Force** | pied-de-biche, hache, charge | −5 % de bruit | −10 % | −15 % |
| **Feu et métal** | disqueuse, perceuse, thermite | −5 % de temps | −10 % | −15 % |
| **Électronique** | brouilleur, scanner, drone, cloneur | +5 % de durée | +10 % | +15 % |
| **Armes à feu** | toutes | −5 % de recul | −10 % | −15 % |
| **Mêlée** | toutes | +5 % de vitesse | +10 % | +15 % |
| **Soins** | pansements, trousses | −5 % de durée | −10 % | −15 % |
| **Déguisement** | tenues | +10 % de durée de la ruse | +20 % | +30 % |
| **Écoute** | écouteurs, radio, scanner | +5 m d'écoute | +10 m | +15 m |
| **Code** | digicodes, molettes | −1 chiffre à deviner | — | **+1 essai** |

Les effets restent dans les écarts de **5 à 30 %** (`06` principe de réglage). Un Savoir-faire **ne remplace pas** une compétence : il la **prolonge**. Il **se garde** après « Partir et revenir ».
**Les 3 questions** : *Abus* : répéter 120 fois un geste inutile → le compteur ne monte que pour un **usage réel** (une serrure qui s'ouvre, un soin qui soigne). *Perdant* : aucun écart de force ; seulement du confort. *Identité* : oui, « un vrai perceur perce plus vite ».
**`Data/`** : `SavoirFaire.csv` 🆕 (10 lignes × 3 rangs).

---

## R3 — Points de compétence : 1 ou 3 par niveau ?

**Vérifié** : `Progression.csv` : `points_par_niveau` = 1. Avec 1 point, le niveau 30 donne **29 points** sur 272 (11 %) : aucune identité (calcul dans `06` §1).

**Décision** : **3 points par niveau** de 2 à 30 (**87 points**), **+2** par palier de Légende, **+1** par Légende gardée. **Validé par Ahrmad le 19/12 (21:44)** : c'est le seul changement de **valeur** du CSV qu'il devait accepter.
**Le sens** : le niveau 30 donne **une identité** (« je suis perceur »), la Légende donne **la polyvalence**.
**`Data/`** : `Progression.csv` : `points_par_niveau` **1 → 3** (après « validé »).

---

## R4 — La victoire : « à définir » ou un compteur ?

**Vérifié** : `GAME_DESIGN.md` §16 (tableau « À décider », ligne « Victoire d'équipe ») : « critères de victoire à définir ». `00_VISION` (n° 10) : un **compteur unique** : dollars extraits contre dollars saisis + 500 $ par arrestation. `Progression.csv` : `victoire_bonus_pct` 20.

**Décision : trois victoires emboîtées.** On peut **gagner** à un niveau et **perdre** à un autre : c'est ce qui crée de la complexité et du **sens**.

| Niveau | Qui gagne | Condition | Récompense | Où |
|---|---|---|---|---|
| **La partie** | un camp | Voleurs : **extrait > saisi + 500 $ par arrestation confirmée** ✅ ; sinon police. **Égalité : police** (le voleur doit **battre** la police) 🟡 | **+20 % d'XP** ✅ pour le camp gagnant | `Partie` ✅ |
| **Le Plan** | un joueur ou une équipe | Plan choisi au salon (`01` §6) | XP, notoriété, titre | `01` §6 |
| **La carrière** | un joueur, sur des semaines | Mobile atteint (`01` §2) | Palier du mobile, rang | `01` §2 |

Le **bilan** de fin dit les deux premiers à la fois :

| Partie | Plan | Bilan affiché |
|---|---|---|
| Gagnée | Réussi | **Victoire pleine** |
| Gagnée | Raté | **Victoire amère** : « Vous avez gagné, pas comme prévu » |
| Perdue | Réussi | **Défaite honorable** : on garde la **récompense du Plan** (ex. « La cavale ») |
| Perdue | Raté | **Défaite** |

Côté **police** : la partie se mesure au même compteur ; le **Mérite** (`01` §11) joue le rôle du Plan.
**Les 3 questions** : *Abus* : extraire un petit butin pour « gagner » → le compteur compare des **dollars**, pas des extractions. *Perdant* : il garde son Plan réussi, son XP de temps ✅ (`temps_xp_par_min` 10). *Identité* : oui, **l'argent** est le but du voleur, **la liberté** celui de ses alliés.
**`Data/`** : aucun changement ; `Partie.csv` gagne `egalite_vainqueur` = `POLICE` 🆕.

---

## R5 — Menottes et plaquage : 4 s ou 8 s ? 5 s ou 10 s ?

**Vérifié** : `Menottes.csv` : `menottes_s` **8**, `delivrance_s` 5, `se_rendre_s` 3, `plaquage_au_sol_s` **10**, `plaquage_protection_s` 5. `GAME_DESIGN.md` §8 : menotter **4 s**, plaqué au sol **5 s**. `00_VISION` : menottes **8 s**.

**Décision : la durée dépend de l'état de la cible.** Les deux chiffres sont vrais, chacun dans son cas :

| État de la cible | Durée pour menotter | Pourquoi |
|---|---|---|
| **Debout, libre** | Pas de menottes sans **immobiliser** d'abord (plaquer, taser…) : c'est déjà la séquence ✅ (`02` §4.1 : plaquage, puis menottes) | Réel : on ne menotte pas quelqu'un qui bouge |
| **Rendu** (agenouillé, X tenu 3 s ✅) | **2 s** | Il coopère |
| **Immobilisé** (taser, bean-bag) | **4 s** | Il est ralenti |
| **Plaqué au sol** (10 s au sol ✅) | **4 s** | Il est au sol |
| **À terre** (santé 0) | **8 s** (le CSV ✅) | Il est inconscient : plus long et délicat |
| **Avec un coéquipier qui le tient** | **−2 s** | Travail d'équipe |

Un coup ou une balle sur le policier **annule** (✅). Compétences (`06`) : « Menottes rapides » −20 %. **Pourquoi** : le plaquage devient un vrai **choix** (rapide mais risqué), la reddition est **récompensée**, et l'équipe de police **gagne à coopérer**.
**Les 3 questions** : *Abus* : plaquer en boucle → l'endurance ✅ et `plaquage_protection_s` ✅ 5 s l'en empêchent. *Perdant* : le voleur plaqué a **10 s** et ses alliés peuvent intervenir. *Identité* : oui, « arrêter vivant ».
**`Data/`** : `Menottes.csv` : ajouter `menottes_rendu_s` 2, `menottes_immobilise_s` 4, `menottes_plaque_s` 4, `menottes_assiste_bonus_s` 2. **À régler à l'essai** (note sur 20 d'Ahrmad).

---

## R6 — La voiture de départ

**Vérifié** : `GAME_DESIGN.md` §3 : « Le joueur apparaît **à pied, à côté de la voiture qu'il a choisie au salon** (créateur, 12/11) » et §7 : « le garage : une voiture par partie, sa voiture de départ ». Une ancienne note disait « les voleurs n'ont pas de voiture au départ ».

**Décision** : la **décision du créateur du 12/11** gagne. La vieille note est **retirée**.
**Le sens (l'enrichissement) : ta voiture est à toi.** Elle est **fermée** et sa **clé de contact** est dans ton **Trousseau** (`09` §6). Conséquences :
- l'ouvrir avec ta clé : **aucune alarme, aucune chaleur** (ce n'est pas un vol) ;
- si tu **perds** ta clé (arrêté, tué), la voiture reste fermée : les autres l'ouvrent comme n'importe quelle voiture garée (**E 2 s, alarme** ✅, ou **crochet voiture** 4 s ✅) ;
- une voiture **volée** pendant la partie n'est jamais gardée ✅.
**Les 3 questions** : *Abus* : aucun (la clé est unique, `09`). *Perdant* : il a toujours **les autres voitures** de la carte ✅. *Identité* : oui, « ma voiture, ma clé ».
**`Data/`** : aucun changement.

---

## R7 — Les vies du voleur

**Vérifié** : `Partie.csv` : `vies` = **4** (créateur 15/11) **et** `vies_voleur` = **1** (créateur 10/12). `GAME_DESIGN.md` §9 bis (10/12) : **le voleur n'a pas de vies** ; le policier a **2 vies**. `00_VISION` n° 7 dit encore 4 vies.

**Décision** : la décision du **10/12** (la plus récente) gagne. **Voleur** : une seule vie, puis **spectateur en attente de réanimation** (médecin clandestin). **Policier** : **2 vies**. La ligne `vies` = 4 est **retirée**.
**`Data/`** : `Partie.csv` : supprimer `vies` ; ajouter `vies_policier` = 2 ; garder `vies_voleur` = 1. Corriger `00_VISION` n° 7.

---

## R8 — Chronos SWAT et armée

**Vérifié** : `GAME_DESIGN.md` §1 et §3 : SWAT aux **paliers 3 et 4**, assaut à **40:00**, militaires à **44:00**. `00_VISION` n° 8 : « SWAT à 20:00, armée à 30:00 ». Le Projet range les vagues de 20:00 / 30:00 parmi les **idées proposées, pas écrites comme règles**.

**Décision** : **40:00 et 44:00** (le GDD) sont la règle. Les vagues de 20:00 et 30:00 restent une **idée** (question pour Ahrmad, `07` §7).
**Enrichissement léger (🆕, sans force nouvelle)** : à **20:00** et **30:00**, la radio de la police annonce **« préfecture : plan renfort »** puis **« hélicoptère en route »** (`02` §2.5). C'est de l'**information**, pas des policiers en plus : les voleurs au **scanner radio** (`03` §I) **voient l'escalade venir**. Pilier du jeu : « la ville répond, lisiblement ».
**`Data/`** : `Partie.csv` : corriger `00_VISION` ; ajouter les 2 annonces dans `PartieMoments.csv` (🆕).

---

## R9 — Qui arrêtent les militaires ?

**Vérifié** : `GAME_DESIGN.md` §1 : « arrêtent tout joueur qu'ils atteignent ». La décision du **16/11** (selon le Projet) : **voleurs seulement**. Le Projet précise : arrêtent à moins de 3 m pendant 2 s, ne tirent pas, invincibles.

**Décision** : **voleurs seuls** (16/11, plus récente). Les policiers sont **ignorés** : l'armée et la police **bouclent ensemble** la ville (logique : l'armée vient en renfort de la police, pas contre elle). `GAME_DESIGN.md` §1 est corrigé après « validé ».

---

## R10 — Combien de policiers ?

**Vérifié** : `Police.csv` : `places_police` = **7**. `GAME_DESIGN.md` §3 : 7 voleurs et 7 policiers au plus. §14 : « police totale = voleurs + 2 » (**hypothèse** à tester).

**Décision** : **les deux sont vrais**. 7 est le **plafond**. La police **engagée** = **min (7 ; voleurs + 2)**. Avec 3 voleurs : 5 policiers ; avec 7 voleurs : 7. Les places sans joueur sont tenues par des **policiers IA à pied** ✅.
**Pourquoi** : 7 IA contre 2 voleurs seraient **injustes** ; la formule garde la tension quand le serveur est vide.
**Les 3 questions** : *Abus* : aucun (le chiffre vient du serveur). *Perdant* : il rencontre une police **proportionnée**. *Identité* : oui, « la ville répond à ce que tu fais ».
**`Data/`** : `Police.csv` : ajouter `police_engagee_plus` = 2 (🆕). **À régler à l'essai.**

---

## R11 — Combien de lieux ?

**Vérifié** : `GAME_DESIGN.md` §2 : « 20 lieux » (vieux texte, carte de 4,8 km²) ; §4 : **13 lieux** (carte recalculée). `Data/Lieux.csv` : 27 lignes (21 sur `L_VilleNeuve` et 6 de prototype) : grands lieux, commerces, **4 extractions**, **2 planques**.
**Décision** : **13 grands lieux** + pharmacies + commerces de quartier ; « 20 » est supprimé. Les **grands coups** (musée, porte-conteneurs, fourgon blindé, banque centrale, bijouterie, concession, relais radio, scellés, villa, yacht) sont des **événements** ou des **lieux** de ces 13 (`09` §13).

---

## R12 — Protection du débutant

**Vérifié** : `GAME_DESIGN.md` §7 (décision du 07/11) : le **sac** d'un bandit de **niveau 3 ou moins** ne peut pas être pris. « Niveau 16 pour prendre un sac » : jamais confirmé.
**Décision** : **niveau ≤ 3** (décidé ✅). « 16 » est **retiré**. **Extension logique** : le **Trousseau** d'un débutant ≤ 3 n'est pas prenable non plus (même esprit : un nouveau n'a pas à perdre ses clés dès la première partie).

---

## R13 — Police débloquée au niveau 5 ou 12 ?

**Vérifié** : `Progression.csv` : `niveau_deblocage_police` = **12**. Le Projet garde « niveau 5 : oui ou non » parmi les choix en attente d'Ahrmad.
**Décision : deux voies** (même philosophie que les serrures, `09` : jamais une seule porte).
1. **Niveau 12** du voleur (le CSV ✅, automatique).
2. **Niveau 5** + **l'examen de l'Académie** : un parcours au **Champ d'essai** (`05` P11, 4 épreuves : sommation, plaquage, relevé d'indices, radio), **sans récompense** ✅ ; le réussir ouvre le policier **dès le niveau 5**.
**Pourquoi** : on garde les 12 niveaux pour qui veut « connaître les règles avant » ✅, et on laisse le joueur **pressé** apprendre vite. **Aucun mur**.
**`Data/`** : `Progression.csv` : ajouter `niveau_academie` = 5 (🆕).

---

## R14 — Ménage des documents (à faire par Claude Code, sans toucher aux règles)

| Où | Quoi |
|---|---|
| `ARCHITECTURE.md` ligne 107 ; `README.md` | `RPG_Engine` → nom actuel du joueur à pied (en cours de remplacement, §18) |
| Description du Projet | `ahrmad41-hub/hot-point` → `ahrmad08000-hue/HOT-POINT-V2` |
| `TASKS/PRODUCTION-AAA/00_VISION.md` | n° 7 (4 vies), n° 8 (20:00 / 30:00), après « validé » |
| `GAME_DESIGN.md` §1 | militaires : « voleurs seuls » (R9) |
| `GAME_DESIGN.md` §2 | « 20 lieux » → 13 (R11) |
| `GAME_DESIGN.md` §16 | « victoire à définir » → R4 |
| `Docs/Propositions/Progression-niveaux-competences.md` | marqué « remplacé » (R1 à R3) |
| `94_INVENTAIRE` | « 42 compétences » → 64 (R2) |

---

## R15 — Zone du point chaud : dès le palier 1 ou dès le palier 3 ? (ajoutée le 19/12 soir, `11`)

**Vérifié** : `Data/Chaleur.csv` donne une zone **à chaque palier** : P1 **300 m / 60 s** (autour du dernier délit), P2 **150 m / 30 s**, P3 **50 m / 10 s**, P4 **10 m / 5 s**. Le texte de `GAME_DESIGN.md` §5 dit que la zone n'apparaît **qu'à partir du palier 3**.
**Décision** : **le CSV** (règle 2 de départage : la valeur construite). Le texte de §5 est **corrigé** par T63 (`07`). **Raison** : au palier 1, la zone est **large et vieille** (300 m, 60 s) : la police sait **où chercher**, pas **où tu es** ; c'est conforme à « la police n'apprend jamais rien par magie ».
**`Data/`** : aucun changement.

---

## 2. Ce que ça change dans `Data/` (récapitulatif)

| Fichier | Changement | Contradiction |
|---|---|---|
| `Progression.csv` | `points_par_niveau` 1 → **3** ; + `niveau_academie` 5 | R3, R13 |
| `Partie.csv` | − `vies` ; + `vies_policier` 2 ; + `egalite_vainqueur` POLICE | R7, R4 |
| `PartieMoments.csv` | + 2 annonces radio (20:00, 30:00) | R8 |
| `Menottes.csv` | + 4 colonnes (rendu, immobilisé, plaqué, assisté) | R5 |
| `Police.csv` | + `police_engagee_plus` 2 | R10 |
| `SavoirFaire.csv` 🆕 | 10 familles × 3 rangs | R2 |
| (`Trousseau`, voir `09`) | + `trousseau_places_par_legende` 1 | R1 |

## 3. Ce qui reste à Ahrmad (rien n'est tranché à sa place sur ce qu'il a décidé)

**Validé par Ahrmad le 19/12 (21:44)** : points par niveau **3** (R3) · égalité = **police** (R4) · police engagée **min (7 ; voleurs + 2)** (R10) · police au niveau **12, ou 5 par l'Académie** (R13) · **annonces radio** de 20:00 et 30:00, **information seulement** (R8).
**Refusé en pratique** : les **vagues SWAT** de 20:00 et 30:00 (idée du 15/11) : **pas de force en plus** à ces moments (R8 reste 40:00 et 44:00).
**Choix déjà en attente au Projet** : extraction « à tout moment » (B) · gestes Mixamo · note sur 20 du nouveau joueur.
