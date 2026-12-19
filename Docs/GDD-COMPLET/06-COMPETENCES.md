# 06 — LES COMPÉTENCES (19/12/2026)

> Base : `Docs/Propositions/Progression-niveaux-competences.md` §5 (48 compétences, **jamais validées**, **jamais codées** : aucun `Competences.csv` dans `Data/`).
> Ajout de ce GDD : **16 compétences** (une branche de plus par carrière) → **64 compétences** : **RÉSEAU** (voleur : contacts, plan, notoriété) et **FLAIR** (police : les 6 sens de `02`).
> Jeux regardés : **Payday 2** (arbres à paliers, maîtrises), **Arc Raiders** (3 branches, rangs), **GTA Online** (rangs de carrière), **L.A. Noire** (points d'intuition), **Tarkov** (compétences qui montent par l'usage : la version **longue** est refusée, trop de corvée ; une version **courte** est retenue sous le nom **Savoir-faire**, §6 bis).
> Aucun mur : aucune compétence n'est **obligatoire** pour jouer et aucune n'**interdit** un élément. Une compétence **améliore** de 5 à 30 %.

> **À savoir** : « Flair » est déjà une **caractéristique de profil** de la police ✅ (`GAME_DESIGN.md` §7 : « bandits retrouvés dans une grande zone »). La **branche** FLAIR de ce GDD (compétences) la **nourrit** sans la remplacer. De même « Cavale » et « Discrétion » (caractéristiques du voleur) ressemblent aux branches CAVALE et OMBRE : même esprit, pas la même chose.

## 1. Les règles (reprises de la proposition du 07/11 ✅, ajustées pour le niveau max 30)

| Règle | Valeur | Source |
|---|---|---|
| Carrières | **2** (voleur, policier) ; compétences **par carrière** | ✅ |
| Branches | **4 par carrière** (3 existantes + 1 nouvelle) | 🆕 |
| Compétences par branche | **7 normales + 1 maîtrise** | ✅ |
| Rangs d'une compétence normale | **5**, coûts **1, 1, 2, 2, 3** (9 points) | ✅ |
| Maîtrise | **1 rang**, coût **5** | ✅ |
| **Portes** | Compétences n° 5, 6, 7 : **18 points** déjà mis dans la branche ; maîtrise : **50 points** | 🆕 (15 et 40 dans la proposition ; ajustés pour 30 niveaux) |
| Total d'une branche | 7 × 9 + 5 = **68 points** ; une carrière : **272 points** | 🆕 |
| Points par niveau | **3** de 2 à 30 = **87** | 🆕 (le CSV dit **1** ; reconstruit dans `08` R3, **validé par Ahrmad le 19/12**) |
| Points de **Légende** | **+2** par palier de Réputation (tous les 10 000 XP ✅ après 30) | 🆕 |
| Points de **Légende** (nouveau départ) | **+1** par Légende gardée (`01` §4.2) | 🆕 |
| Remise à zéro | **1re fois gratuite**, ensuite **200 $ propres × (niveau ÷ 10)**, au plus 600 $ | 🆕 (proposition : 300 $ par point) |
| Objet requis | Quand une compétence demande un objet (balise, lecteur…), **sans l'objet, pas d'effet** ; le rang reste | ✅ |
| Principe d'équilibre | Les effets restent dans des écarts de **5 à 30 %** (la proposition du 07/11 : jamais la **position exacte** de tous, jamais un tir plus fort) | ✅ conservé comme **principe de réglage**, pas comme interdiction (`00` §7) |

### À quoi ressemble une partie de points

| Niveau | Points totaux | Ce qu'on peut avoir |
|---|---|---|
| 5 | 12 | 2 compétences au rang 3 |
| 10 | 27 | 4 compétences complètes (rang 5) |
| 15 | 42 | Une branche à moitié ; porte 18 ouverte |
| 18 | 51 | **Maîtrise** d'une branche possible (50 points) |
| 30 | 87 | Une branche entière **+** une moitié de branche |
| Légende V | 87 + 10 = 97 | + 3 compétences |
| Légende XX (≈ 200 000 XP après 30) | 87 + 40 = 127 | 47 % des 272 |

**Pourquoi 3 points par niveau** : avec 1 point par niveau (CSV actuel), on aurait **29 points** à 30 : 14 % de l'arbre. Pas de choix, pas de **spécialité**. Avec 3 : le niveau 30 donne **une identité** (« je suis perceur »), la Légende donne **la polyvalence**. C'est la logique de Payday 2 (le prestige élargit). **Validé par Ahrmad le 19/12 (21:44).**

## 2. Les 64 compétences (liste complète)

**P** = porte (18 ou 50 points). **Obj** = objet requis. Le détail des 48 existantes est dans la proposition du 07/11 §5 (inchangées sauf portes). Les 16 nouvelles sont détaillées au §3 et §4.

### 2.1 Voleur

| Branche | # | Compétence | Effet (par rang) | P | État |
|---|---|---|---|---|---|
| OMBRE | 1 | Profil bas | repérage IA −6 % accroupi/rampant (max 30 %) | — | 🟡 |
| OMBRE | 2 | Doigts de fée | crochetage −5 % temps (jamais sous 3 s) | — | 🟡 |
| OMBRE | 3 | Œil de lynx | voir dispositifs à 5 m + 3 m | — | 🟡 |
| OMBRE | 4 | Fréquence | scanner radio : retard −4 s (Obj : scanner) | — | 🟡 |
| OMBRE | 5 | Faux-semblants | « se faire oublier » +5 % plus vite | 18 | 🟡 |
| OMBRE | 6 | Mains propres | chaleur des actes discrets −5 % | 18 | 🟡 |
| OMBRE | 7 | Neutralisation | couper/brouiller −10 % temps | 18 | 🟡 |
| OMBRE | M | **Fantôme** | après coup sans alerte, la tenue n'est pas transmise 60 s | 50 | 🟡 |
| BUTIN | 1 | Dos solide | +1 emplacement aux rangs 3 et 5 | — | 🟡 |
| BUTIN | 2 | Billets discrets | chaleur de l'argent porté −6 % | — | 🟡 |
| BUTIN | 3 | Mains fortes | objet lourd : vitesse +3 points | — | 🟡 |
| BUTIN | 4 | Marchand | commission du receleur −2 points | — | 🟡 |
| BUTIN | 5 | Blanchisseur | blanchiment −5 % temps | 18 | 🟡 |
| BUTIN | 6 | Flair du butin | objet le plus cher brille à 8 m + 2 m | 18 | 🟡 |
| BUTIN | 7 | Secouriste | relever un allié −0,4 s ; soins +5 % | 18 | 🟡 |
| BUTIN | M | **Chef de bande** | alliés à 15 m : crochetage −15 %, XP +10 % | 50 | 🟡 |
| CAVALE | 1 | Souffle | endurance +5 % | — | 🟡 |
| CAVALE | 2 | Pieds légers | course +1,5 % (max 7,5 %) | — | 🟡 |
| CAVALE | 3 | Agilité | franchir −10 % temps ; dégâts de saut −2 | — | 🟡 |
| CAVALE | 4 | Peau dure | santé +3 (max 115) | — | 🟡 |
| CAVALE | 5 | Second souffle | se relever seul −3 s (1 fois / 30 min) | 18 | 🟡 |
| CAVALE | 6 | Sixième sens | flèche du policier le plus proche (15 m + 4 m) | 18 | 🟡 |
| CAVALE | 7 | Tireur | rechargement −5 % ; réserve légère +6 | 18 | 🟡 |
| CAVALE | M | **Sursis** | mis à terre : debout 3 s à 1 PV (1 fois / 30 min) | 50 | 🟡 |
| **RÉSEAU** | 1 | **Charme** | confiance des contacts +6 % de gain | — | 🆕 |
| **RÉSEAU** | 2 | **Bon plan** | bonus d'XP des Plans +3 % | — | 🆕 |
| **RÉSEAU** | 3 | **Carnet d'adresses** | prix chez les contacts −2 % | — | 🆕 |
| **RÉSEAU** | 4 | **Nom qui compte** | notoriété gagnée +4 % | — | 🆕 |
| **RÉSEAU** | 5 | **Indic personnel** | rayon de patrouille montré par l'indic ÷ (1 + 0,05 par rang) | 18 | 🆕 |
| **RÉSEAU** | 6 | **Gestionnaire** | chantiers : rangs 3 et 5 : **+1 chantier** simultané | 18 | 🆕 |
| **RÉSEAU** | 7 | **Chaîne de confiance** | XP d'équipe +2 % quand 3 rôles ensemble | 18 | 🆕 |
| **RÉSEAU** | M | **Maître de la ville** | 1 fois / 30 min : un contact te rend **une faveur** (§3 M) | 50 | 🆕 |

### 2.2 Policier

| Branche | # | Compétence | Effet (par rang) | P | État |
|---|---|---|---|---|---|
| ENQUÊTE | 1 | Rapports rapides | délai des signalements −5 % | — | 🟡 |
| ENQUÊTE | 2 | Œil du limier | étiquette rouge à 50 m + 4 m | — | 🟡 |
| ENQUÊTE | 3 | Zone serrée | rayon du point chaud −4 % | — | 🟡 |
| ENQUÊTE | 4 | Lecteur de plaques | portée 20 m + 5 m (Obj : lecteur) | — | 🟡 |
| ENQUÊTE | 5 | Interrogatoire | témoin −0,4 s | 18 | 🟡 |
| ENQUÊTE | 6 | Pose de balise | balise +30 s (3 → 5 min) | 18 | 🟡 |
| ENQUÊTE | 7 | Estimation du butin | taille du sac vue à 30 m + 5 m | 18 | 🟡 |
| ENQUÊTE | M | **Profileur** | 1 fois / 20 min : prochain signalement ÷2 | 50 | 🟡 |
| POURSUITE | 1 | Souffle de flic | endurance +5 % | — | 🟡 |
| POURSUITE | 2 | Sprint | course +1,5 % | — | 🟡 |
| POURSUITE | 3 | Plaqueur | portée plaquage +0,1 m | — | 🟡 |
| POURSUITE | 4 | Herses et barrages | pose −0,2 s / −0,4 s | — | 🟡 |
| POURSUITE | 5 | Conduite de poursuite | dégâts de choc −5 % | 18 | 🟡 |
| POURSUITE | 6 | Marquage | bandit vu marqué +1 s | 18 | 🟡 |
| POURSUITE | 7 | Turbo de service | recharge turbo −5 % | 18 | 🟡 |
| POURSUITE | M | **Étau** | 2 policiers à 30 m : menottage −1 s | 50 | 🟡 |
| INTERVENTION | 1 | Menottes rapides | menotter −0,25 s | — | 🟡 |
| INTERVENTION | 2 | Gilet lourd | armure +4 | — | 🟡 |
| INTERVENTION | 3 | Tireur | rechargement −5 % ; recul −5 % | — | 🟡 |
| INTERVENTION | 4 | Secouriste | relever −0,4 s ; soins +5 % | — | 🟡 |
| INTERVENTION | 5 | Prise ferme | après plaquage raté : insensible −0,5 s | 18 | 🟡 |
| INTERVENTION | 6 | Corps à corps | couteau +2 dégâts | 18 | 🟡 |
| INTERVENTION | 7 | Réserve | réserve légère +6 | 18 | 🟡 |
| INTERVENTION | M | **Chef d'équipe** | coéquipiers à 15 m : menottage −0,5 s, soins +10 % | 50 | 🟡 |
| **FLAIR** | 1 | **Oreille fine** | portée d'écoute +5 % (`02` §2.2) | — | 🆕 |
| **FLAIR** | 2 | **Œil exercé** | **Observer** −0,1 s (1,5 s → 1,0 s min) | — | 🆕 |
| **FLAIR** | 3 | **Maître-chien** | chien dispo dès le rang 1 ; piste +10 s par rang | — | 🆕 |
| **FLAIR** | 4 | **Mémoire de scène** | carnet : indices durent +5 s par rang | — | 🆕 |
| **FLAIR** | 5 | **Recoupement** | corroboration : rayon −2 points par rang (en plus de −35 %) | 18 | 🆕 |
| **FLAIR** | 6 | **Procédure** | **sommation** −0,3 s par rang (3 s → 1,5 s) | 18 | 🆕 |
| **FLAIR** | 7 | **Radio vive** | reprise des appels radio −8 % par rang | 18 | 🆕 |
| **FLAIR** | M | **Instinct** | +1 point d'intuition ; chien : morsure **+2 s** (6 s) | 50 | 🆕 |

## 3. Détail des 8 compétences RÉSEAU (voleur) 🆕

| # | Compétence | Rang 1 | Rang 2 | Rang 3 | Rang 4 | Rang 5 | Pourquoi (réel) |
|---|---|---|---|---|---|---|---|
| 1 | **Charme** | +6 % | +12 % | +18 % | +24 % | +30 % | La confiance **se mérite** ; le charme aide |
| 2 | **Bon plan** | +3 % | +6 % | +9 % | +12 % | +15 % | Un plan bien préparé paie mieux |
| 3 | **Carnet d'adresses** | −2 % | −4 % | −6 % | −8 % | −10 % | On connaît des gens ; ils font un prix |
| 4 | **Nom qui compte** | +4 % | +8 % | +12 % | +16 % | +20 % | Un nom connu grossit plus vite |
| 5 | **Indic personnel** | rayon ×0,95 | ×0,90 | ×0,85 | ×0,80 | ×0,75 | Un indic fiable donne **une zone** plus petite |
| 6 | **Gestionnaire** | — | — | **+1 chantier** | — | **+2 chantiers** (cumul) | Un patron gère plusieurs affaires |
| 7 | **Chaîne de confiance** | +2 % | +4 % | +6 % | +8 % | +10 % d'XP d'équipe | Une bande soudée gagne plus |
| M | **Maître de la ville** | **Faveur** (voir M) | | | | | Le roi de la ville a des amis |

**M — Faveur** (1 fois toutes les 30 min **réelles de jeu** en partie) : au choix à l'**activation** (roue) : (a) **le Fixeur** te donne **60 s** de renseignement sur un lieu (dispositifs visibles à 40 m) ; (b) **le Passeur** avance l'extraction de **20 s** ; (c) **le Receleur** t'achète un objet **sur place** (prix −10 %, **sans** passer par l'extraction). **Aucun** effet ne donne la **position** des policiers ni **ne désactive** une alerte.

## 4. Détail des 8 compétences FLAIR (policier) 🆕

| # | Compétence | Rang 1 | Rang 2 | Rang 3 | Rang 4 | Rang 5 | Lien avec `02` |
|---|---|---|---|---|---|---|---|
| 1 | **Oreille fine** | +5 % | +10 % | +15 % | +20 % | +25 % | §2.2 portées d'écoute |
| 2 | **Œil exercé** | 1,4 s | 1,3 s | 1,2 s | 1,1 s | 1,0 s | §2.1 Observer |
| 3 | **Maître-chien** | chien dispo ; piste +10 s | +20 s | +30 s | +40 s | +50 s (140 s) | §2.6 chien |
| 4 | **Mémoire de scène** | +5 s | +10 s | +15 s | +20 s | +25 s | §2.4 carnet |
| 5 | **Recoupement** | −37 % | −39 % | −41 % | −43 % | −45 % de rayon | §2.6 corroboration |
| 6 | **Procédure** | 2,7 s | 2,4 s | 2,1 s | 1,8 s | 1,5 s | §4.1 sommation |
| 7 | **Radio vive** | −8 % | −16 % | −24 % | −32 % | −40 % de reprise | §2.5 appels radio |
| M | **Instinct** | +1 point d'intuition ; **morsure du chien +2 s** | | | | | §2.6 intuition |

## 5. Les rôles d'équipe et les compétences (`04` §1.4)

Un **rôle** s'affiche quand **3 compétences** de la branche liée sont au rang 3 ou plus :

| Rôle | Branche liée | Seuil |
|---|---|---|
| Cerveau | RÉSEAU | 3 compétences au rang 3 |
| Chauffeur | CAVALE | idem |
| Muscle | BUTIN | idem |
| Crocheteur | OMBRE | idem |
| Chef d'équipe (police) | INTERVENTION | idem |
| Éclaireur (police) | ENQUÊTE/FLAIR | idem |
| Maître-chien | FLAIR | Maître-chien rang 3 |
| Médecin (voleur) | BUTIN | Secouriste rang 3 |

Le rôle est **une étiquette** (profil, bilan). Il ne **limite** rien.

## 6. Comment gagner des points (🆕, au-delà du niveau)

| Source | Points |
|---|---|
| Niveau 2 à 30 | **3** par niveau |
| Légende (palier tous les 10 000 XP ✅) | **+2** |
| « Partir et revenir » (`01` §4.2) | **+1** par Légende gardée |
| Mobile : palier 4 atteint | **+1** (une seule fois par mobile) |
| Réussir un **Plan** difficile (« La cavale ») | pas de point ; **titre** |

## 6 bis. Le Savoir-faire : devenir meilleur en faisant (🆕, `08` R2)

En plus des **points** (§1), chaque **famille d'objets** a un **Savoir-faire** qui monte **à l'usage réel**, **sans point à dépenser** : **3 rangs** à **10 / 40 / 120 usages**. Les effets sont **petits** (de 5 à 15 %) et **se cumulent** avec les compétences ; **les planchers des compétences restent** (ex. crochetage jamais sous 3 s).

| Savoir-faire | Familles (`03`) | Rang 1 | Rang 2 | Rang 3 |
|---|---|---|---|---|
| **Crochetage** | crochets, serrures à clé | −5 % de temps | −10 % ; moins de rayures | −15 % ; **silence** (aucune trace de rayure, `09` §3) |
| **Force** | pied-de-biche, hache, charge | −5 % de bruit | −10 % | −15 % |
| **Feu et métal** | disqueuse, perceuse, thermite | −5 % de temps | −10 % | −15 % |
| **Électronique** | brouilleur, scanner, drone, cloneur | +5 % de durée | +10 % | +15 % |
| **Armes à feu** | toutes | −5 % de recul | −10 % | −15 % |
| **Mêlée** | toutes | +5 % de vitesse | +10 % | +15 % |
| **Soins** | pansements, trousses | −5 % de durée | −10 % | −15 % |
| **Déguisement** | tenues (`03` §M) | +10 % de durée de la ruse | +20 % | +30 % |
| **Écoute** | écouteurs, radio, scanner | +5 m | +10 m | +15 m |
| **Code** | digicodes, molettes (`09` §8) | −1 chiffre à deviner | — | **+1 essai** |

- **Usage réel seulement** : une serrure qui **s'ouvre**, un soin qui **soigne**, un tir qui **touche** ; répéter un geste **sans effet** ne compte pas.
- **Se garde** après « Partir et revenir » (`01` §4.2). **Par carrière** (le policier a ses familles : relevé, menottes, radio).
- **Aucun mur** : le Savoir-faire **prolonge** une compétence, il ne la remplace pas ni n'ouvre rien de nouveau.

## 7. Les 3 questions sur les compétences

| Règle | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| 3 points par niveau | Tout prendre en même temps | Un niveau 30 n'a **qu'une** branche entière | Oui : spécialiste d'abord |
| Remise à zéro payante | Changer de build à chaque partie | 200 $ × niveau/10 ; jamais bloquant | Oui : un choix **compte** |
| Maîtrise à 50 points | S'en tenir à une branche | Aucune autre branche | Oui : devenir **le** perceur |
| Rôles d'équipe | Faire croire qu'on joue un rôle | Un rôle n'est qu'une **étiquette** | Oui : bande logique |
| Faveur (RÉSEAU M) | L'utiliser sans arrêt | 1 fois / 30 min ; pas de position, pas d'alerte annulée | Oui : le patron a des amis |
| Instinct (FLAIR M) | Chien tout le temps | Chien fragile (`02` §2.6) | Oui : le policier a du flair |
| Savoir-faire | Répéter un geste inutile | Seul l'**usage réel** compte ; effets petits | Oui : « un vrai perceur perce plus vite » |

## 8. Réglage et essai

- **À mesurer avant de figer** : XP par heure réelle (la proposition suppose 1 500 + 100 × niveau). Courbe actuelle ✅ : 600 + 235 × (n − 1) → niveau 30 = **112 810 XP**.
- **Essai du simulateur** : un script `Tools/simulateur_progression.py` 🆕 calcule le temps (heures) pour le niveau 30 et le nombre de points, pour 3 profils de joueur (occasionnel, régulier, acharné). Résultat à mettre dans la fiche.
- **Vague 1 (prototype)** : les **4 premières compétences de chaque branche** (32), puis les portes (24), puis les maîtrises (8) ✅ (suggestion de la proposition du 07/11, gardée).
- Chaque compétence est **une ligne** de `Data/Competences.csv` + **un effet** appliqué **par le serveur** (jamais le client).

## 9. Données à créer (`Data/`)

| Table | Colonnes |
|---|---|
| `Competences.csv` | `Name, camp, branche, numero, nom, rang_max, couts, porte_points, objet_requis, effet_type, effet_par_rang, plafond, delai_min, description` (**64 lignes**) |
| `CompetencesRangs.csv` | `Name, rang, cout, effet_valeur` (≈ 280 lignes) |
| `PointsCompetence.csv` | `source, camp, points` (niveau, Légende, retour, mobile) |
| `SavoirFaire.csv` 🆕 | `Name, camp, famille, rang, usages_requis, effet_type, effet_valeur` (10 familles × 3 rangs, §6 bis) |
| `Reinitialisation.csv` | `fois, cout_base, facteur_niveau, plafond` |
| `Roles.csv` | `Name, camp, branche, seuil` |

Essai réseau : l'achat d'un rang est **décidé par le serveur** (condition de porte, de points) ; essai « tricheur » : un client qui demande un rang **sans les points** est refusé.
