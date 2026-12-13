# ROB RUN : ce que fait le jeu, et ce qu'on en tire

Analyse du QG, 07/11/2026 (le jeu est sorti le 04/11). Demande du créateur : lister les mécanismes « dans le moindre détail » pour perfectionner POINT CHAUD.

**Comment lire ce document.** Le jeu est en accès anticipé : tout peut encore changer. Beaucoup de chiffres ne sont pas publiés. Chaque fait porte un repère de source (S1 à S8, liste en §9). Les wikis de fans (S4, S5, S7) sont de qualité moyenne : plusieurs passages ressemblent à du texte généré, je ne retiens d'eux que ce qu'une autre source confirme, ou je le dis. Quand une information manque, je l'écris « non publié » et je n'invente rien.

---

## 0. En bref

- ROB RUN (Kefir) est un **bac à sable criminel gratuit en ligne** : policiers, criminels et civils sont tous de vrais joueurs, des milliers par serveur, avec bases, clans et territoires. C'est un **concurrent direct** par le thème, pas par la structure.
- **Accueil mitigé** : entre 54 % et 62 % d'avis positifs selon le jour (S1, S4, S7). Ce qui plaît : l'idée, la gratuité, l'imprévu entre joueurs. Ce qui déplaît : embuscades de débutants aux receleurs, lag, difficulté en solo, doute sur le wipe d'une semaine (S6).
- **Sur les points communs, notre système est plus fin** : chaleur et poursuite, dispositifs de surveillance, police IA qui comble les places, équilibre 5 bandits contre 10 policiers. **ROB RUN est plus large** : bases, clans, cargaisons, désert.
- **Leurs plaintes confirment trois de nos choix** : relais de dépôt tournants (contre le camping des receleurs), progression durable (contre le wipe), police IA et XP seulement aux arrestations (contre les policiers qui tirent pour tirer).
- **À prendre : 4 idées**, notes de 15 à 18/20 (§6). **À ne pas copier : 9 choses** (§5).

---

## 1. Fiche d'identité

| | |
| --- | --- |
| Éditeur et développeur | Kefir (S1) |
| Sortie | Accès anticipé Steam, **04/11/2026**, prévu 6 à 12 mois (S1). Une fiche Discord affiche « 31/12/2026 » : valeur par défaut d'une base de données, à ignorer |
| Prix | Gratuit, avec **achats en jeu** non détaillés et une roulette en monnaie virtuelle (S1) |
| Lieu | Looty Bay (ville) et un désert (S2, S3) |
| Échelle | « Des milliers de joueurs », « 5 000 autour de vous » : **phrases de vente**, non vérifiées (S5). Photo d'un wiki de fans le 05/11 : environ 11 900 joueurs en ligne (S7) |
| Avis Steam | « Mitigés » : 54 % de 1 231 avis, 56 % de 912, 59 % de 2 094, 62 % de 1 751 selon le moment de la photo (S1, S4, S7). Tendance : légère hausse, toujours « mitigés » |
| Mots-clés Steam | Extraction, bac à sable, braquage, construction de base, artisanat, voiture, tir à la troisième personne (S1) |
| Anti-triche | **Niveau noyau** (kernel) **et** Easy Anti-Cheat (S1). Des joueurs refusent les pilotes noyau ou ont des soucis après l'installation (S5) |
| Configuration | 12 Go de RAM, GTX 1050 Ti, 20 Go de disque ; recommandé 16 Go, RTX 2070 (S1) |

---

## 2. Les mécanismes de ROB RUN, un par un

### 2.1 Rôles et statut
- **Trois rôles** : Citoyen, Criminel, Policier, choisis en entrant dans la ville (S2, S3).
- **Citoyen** : exploration sûre, soins gratuits, **rien n'est perdu à la mort**, aucune arme (S3).
- **Criminel** : on met un **masque** (touche F) pour braquer. Le masque rend le joueur **cible de la police et des autres criminels**. Le retirer **n'efface pas** le statut : il faut quitter la ville et rechoisir son rôle à la visite suivante (S2, S4). Le butin doit sortir de la ville (S3).
- **Policier** : équipement et véhicule gratuits pendant le service ; ne peut tuer que des criminels (S3).
- Tout un groupe doit prendre **le même rôle** (S3). Les policiers peuvent **fermer les ponts** pour empêcher une fuite (S3).

### 2.2 Ce qu'on perd en mourant ou en se faisant arrêter

| Situation | Équipement | Sac | Source |
| --- | --- | --- | --- |
| Mort avec le masque, en ville | Perdu | Perdu | S2, S3 |
| Mort en Citoyen | Gardé | Gardé | S2, S3 |
| Mort en Policier | Seulement l'équipement fourni par le service | — | S2 |
| Reddition ou arrestation (touche Q) | Gardé | **Saisi** | S2, S3 |
| Mort dans une colonie sans police | Perdu | Perdu | S3 |
| **Mort dans le désert, quel que soit le rôle** | — | **Tout le butin** | S2 |

La règle du désert **passe avant** la protection du rôle (S2). La voiture personnelle reste intacte à la mort, avec ses modules (S3). **Montants exacts de ce qui est perdu : non publiés.**

### 2.3 Se rendre ou soudoyer
- **Se rendre** : les policiers confisquent le sac, le joueur garde l'équipement porté (S2, S5).
- **Soudoyer** : si l'agent accepte, le joueur garde tout et l'agent est payé. L'argent vient du **compte en banque**. L'agent **peut refuser** (S2, S3). Montant, chance d'accepter, délai : **non publiés** (S5).
- Une arrestation par un policier ordinaire **ne donne pas de peine** : seul le sac est saisi. Les peines viennent des « Feds » (§2.11) (S3).

### 2.4 Braquer
- **Crochets** : ouvrent portes et conteneurs sans alarme (S3).
- **Briser le verre** : déclenche l'alarme, à éviter (S3).
- **Boîtiers électriques** : coupent caméras et alarme ; détruire les caméras avant qu'elles donnent l'alerte (S3). Les désactiver **retarde l'arrivée de la police**, durée non publiée (S4).
- **Caissier** : le menacer avec une arme l'empêche de déclencher l'alarme (S2). Le tuer fait monter la **barre de recherche** plus vite (S3).
- **Pièces cachées** : demandent des **clés précises** (exemple : la station-service de Downtown a deux pièces, une clé chacune ; il faut lire la description de la clé) (S3).
- Lieux cités : commerces (bijouteries, pharmacies, galeries d'art), maisons du quartier Lorraine Hills, banques (S1, S4). Objets lourds : rangés dans des coffres, revendus aux receleurs (S4).
- **Un équipier peut tenir un rôle** : entrer, porter, couvrir (S2).

### 2.5 Notoriété
Enchaîner les braquages **dans une même visite** monte la notoriété, qui donne de **meilleures offres aux receleurs** et des bonus. Les joueurs solo et duo **commencent avec une notoriété plus haute** (S2). Échelle et valeurs : non publiées.

### 2.6 Vendre le butin
- **Receleur** : camionnette avec un symbole dollar. Paie en espèces selon la **notoriété** et la valeur (S2, S3).
- **Passeur** : achète le fret **sans l'ouvrir** (S3).
- **Centre de vente** : bonus pour les joueurs qui louent une parcelle dans le **même district** (S2, S3).
- **L'argent ne tombe pas tout seul** : il faut le **ramasser au comptoir**. Si on s'en va, il reste à terre, où il peut être volé ou saisi (S2).
- **Établi de cargaison** sur sa parcelle : ouvrir le fret rapporte plus que le vendre tel quel (patch du 04/11, aucun chiffre) (S3).

### 2.7 Argent et blanchiment
- L'argent ramassé va dans le sac et reste **exposé** jusqu'à la mise en banque (S2).
- **Seul l'argent en banque est protégé** du vol, jusqu'au prochain wipe. Retrait aux distributeurs ou auprès d'un employé (S2, S3).
- **Lenny** (le motel de départ) ne stocke que du liquide ; sans maison, il blanchit **contre commission** (taux non publié) (S2, S3).
- **Avec une base** : ouvrir un compte, acquérir un terrain et y placer une maison, installer un **bureau de blanchiment** (dans la caravane de la parcelle), le charger en liquide ; une séquence chronométrée convertit l'argent sale en crédits protégés (S3, S4).
- **Compteurs de billets** : accélèrent le blanchiment de **15 % par unité** (cumul non précisé) (S4).
- **Le blanchiment continue hors ligne** (S3).
- Taux, durées, frais : **non publiés**.

### 2.8 Base, colonie, parcelle
- On ne construit que dans une **colonie qui a un propriétaire**. On loue une parcelle libre via un panneau de location (S2, S3).
- **Titres de colonie** (wiki de fans, à prendre avec prudence) : niveau 1 de 100 000 à 200 000 $, niveau 2 à 1 000 000 $, niveau 3 à 3 000 000 $ (S4). Mais le patch du 04/11 a rendu les niveaux 1 payables en **documents**, et les niveaux 2 et 3 demandent des documents spéciaux du marché noir (S2). **Les deux sources se contredisent sur le prix.**
- **Propriétaire de colonie** : touche une part des dépenses et du blanchiment de ses locataires. Il doit **venir la chercher en personne**, et l'argent emporté n'est pas en sécurité (S2).
- **Les biens volés sont rangés en base : d'autres joueurs peuvent la cambrioler** (S2, S5).
- **Défense** : fusibles de sécurité (ralentissent les intrus), modules de défense (alertent les alliés, n'empêchent rien), réparation par le propriétaire. **Attaque** : un **décodeur**, rare, donne un accès temporaire (S2).
- Une base luxueuse **attire les intrus** (S5). Déménager emporte toute la base (S3).
- **Production en base** et **artisanat** : annoncés comme voies de jeu, fonctionnement non détaillé (S1, S2).

### 2.9 Véhicules
- **Voiture de location gratuite** à un terminal de parking, utile quand on perd la sienne (S2).
- **Voiture personnelle** : exige une parcelle avec maison ou garage ; la clé va dans le casier à clés (S2, S3). La voiture de location est alors rappelée et son coffre se vide au sol (S3).
- **Modules** : sous le capot, dans le coffre ou sous le châssis (S2).
- **Hélicoptère** : demande une base dans le quartier central, ou se trouve dans le butin (S2).
- **Crochet du marché noir** : ouvre le coffre d'une voiture, même de police, pour le contenu seulement (S2).

### 2.10 Groupes, clans, territoires
- **Groupe** : 3 joueurs au plus. **Clan** : 100 au plus (limite « non confirmée » selon S2). On peut **se faire voler par ses équipiers** (S5, S6).
- Créer un clan demande de **l'argent blanchi en banque** (S2).
- Les clans **capturent des districts du désert et des commerces de la ville** ; un clan qui tient un district touche une part des taxes des propriétaires de colonies. Le clan qui tient les **Highlands centraux** a les meilleures conditions de blanchiment : un seul par monde (S2).
- Fonctions annoncées : rôles, raids, guerres de gangs, trêves (S1).

### 2.11 Wipe hebdomadaire (« Federal Raid ») et prison
- **Tous les 7 jours** : parcelles, bases, armes et argent sont **effacés** (S1, S2).
- **Conservés** : cosmétiques, nom, tutoriel, réglages, **temps de prison accumulé** (S2).
- **Peine** (prononcée par les Feds quand ils saisissent les biens, ou si on se rend à eux depuis la carte) : **minimum 1 an, plus 1 an par tranche de 500 000 de valeur de biens saisis, maximum 40 ans par État** (S3).
- Les plus riches accumulent plus de temps de prison. **Ce temps est une statistique de progression**, pas un compte à rebours : il débloque des **tatouages**, des objets de l'« Arbre de Larry » et certaines livraisons (S2, S3).
- [Déduit] Le wipe transforme la richesse en prestige durable, et les parties repartent sur un terrain égal.

### 2.12 Police
- Se **faire engager au commissariat**, seulement **si une place est libre** (S2, S5).
- **Maximum 4 policiers à la fois** (S3). Le patch du 04-05/11 parle d'un « maximum de quatre officiers par ville » (S6). Les récompenses sont plus faibles quand il y a plus de concurrence (S3).
- Équipement standard et **véhicule de patrouille** fournis. Un niveau de **badge** plus haut donne un meilleur équipement. Les **insignes sont à usage unique** : on les trouve en ville ou on les achète au portable de commerce après recherche (S2, S3).
- **Revenus** : travail de police et saisie de contrebande (S2). Prime pour **arrestation en vie** (S4).
- **Demande de renfort** : quand les policiers manquent, y répondre donne un équipement amélioré et une prime temporaire (S2).
- **Outils** : appels d'urgence, patrouilles, **pièges de pont** (touche Alt gauche), fermeture des ponts (S3, S4).
- Un policier ne peut **saisir** que la contrebande et l'argent non récupéré (S2).

### 2.13 Désert et sortie de ville
Boucle d'extraction : on entre dans un district, on pille, on sort par un pont d'autoroute ou une frontière **avant le verrouillage fédéral** (conditions de temps non publiées) (S4). Mourir dans le désert coûte tout le butin (§2.2).

### 2.14 Changer d'État (serveur)
Pas de transfert direct : aller aux Feds, trouver un point d'évasion en prison, choisir l'État. **Perdus** : les biens de l'ancien État, le clan, les récompenses de courrier non réclamées. **Gardés** : tatouages et « BCoin » (nature de cette monnaie non précisée) (S3).

### 2.15 Progression
Menu des plans (touche H) : armes, modules, éléments de structure déblocables ; armes citées : AK-47, SCAR ; gilets pare-balles ; sacs plus grands (S4). **Aucun système d'expérience ni de niveaux décrit** : le jeu avance par l'argent, les titres de propriété et les plans (S4). Prix, capacités, niveaux de gilet : non publiés.

### 2.16 Ce qui n'est pas publié (donc à ne pas supposer)
Taux et durées du blanchiment ; capacité du sac ; montants des pertes, primes, pots-de-vin ; échelle de notoriété ; durée du retard de police quand on coupe une alarme ; règles exactes de l'alarme ; fonctionnement de la production et du transport de cargaison ; nombre de joueurs réel par serveur.

---

## 3. Ce que disent les joueurs

**Plaintes** (S6, avis Steam cités par la presse) :
- **Camping des receleurs** : plusieurs avis. Un débutant dit avoir été piégé à plusieurs reprises par trois criminels et n'a pas pu finir sa **quête d'ouverture**.
- **Lag, déconnexions, chat vocal désagréable** : signalés, sans chiffres.
- **Wipe** : doute qu'une semaine suffise pour profiter de sa progression.
- **Solo** : jugé difficile.
- **Économie** : un avis (compte d'un seul joueur, non vérifié) dit que revendre certains objets exige d'être criminel, et que des policiers ne peuvent pas revendre des biens saisis sans le devenir.
- **Policiers** : accusés de se comporter comme des criminels (l'article ne cite aucun cas précis).
- **Anti-triche niveau noyau** : refus de principe et pannes de pilotes chez certains (S5).

**Éloges** : le concept des policiers humains et des rivalités ; la gratuité ; les trahisons et embuscades « rendent le jeu intéressant » (opinion de l'auteur de S6, pas des chiffres).

**Réponse de l'éditeur** : patchs des 04 et 05/11 : pistolets de base moins chers, ajustements d'économie, **plafond de 4 policiers** (S2, S6). L'effet n'est pas encore connu.

---

## 4. Comparaison avec POINT CHAUD

| Thème | ROB RUN | POINT CHAUD (état du 07/11) | Verdict |
| --- | --- | --- | --- |
| Échelle | Milliers de joueurs (annoncé) ; netcode cité comme risque par l'éditeur (S1) | 15 par serveur, le serveur décide | **Nous** : plus sûr à tenir. Pas de comparaison de taille utile |
| Qui joue la police | 100 % joueurs, **4 au plus** | 10 places, les vides tenues par des **policiers IA** ; 2/4/6/8 par palier (§3, §5) | **Nous** : la police existe toujours. ROB RUN doit plafonner à 4 |
| Statut recherché | Masque, permanent jusqu'à quitter la ville | Automatique selon les actes ; **chaleur 0–100**, 4 paliers, zone qui rétrécit ; disparaît à chaleur 0 (§5, §8) | **Nous** : plus lisible, on peut s'en sortir |
| Poursuite | Fermer les ponts, pièges de pont, barre de recherche | Point chaud et piste, « se faire oublier », herse et barrage, relais scellables 5 min (§5, §6) | **Nous** : bien plus de profondeur |
| Dispositifs de braquage | Crochets, verre, boîtiers, caissier, clés | 17 dispositifs, 2 points de coupure, outils (`Dispositifs-de-surveillance.md`) | **Nous**, mais lui prête deux idées (§6, P1) |
| Mort / arrestation | Dépend du rôle ; sac saisi en reddition | Arrestation : le kit acheté est rendu, le sac et le gilet de police sont saisis (§6, §8) | Proche. Chez nous, on ne perd pas son kit payé |
| Pot-de-vin | Oui, depuis la banque, l'agent peut refuser | Non. « Policier corrompu » = vend des armes de police (§15, version 2) | **Pas pris** (§5) |
| Trahison entre équipiers | Possible, source de plaintes | V1 : prendre le sac d'un allié **à terre** ; inscrit au profil ; tirer sur un bandit rend recherché (§7, §8) | **Nous** : encadré dès le départ |
| Receleur | Camionnette repérable sur la carte de la ville, **camping** | Receleur et cote du jour ; **12 relais tournants, 3 ouverts, 10 min** (`Relais-cachettes-carte.md`) | **Nous**, et sa plainte n°1 le confirme |
| Argent sûr | Banque seulement | Dépôt au QG ; argent chaud/froid ; **planque non cambriolable** | **Nous** : pas de raid de base |
| Blanchiment | Bureau en base, chronométré, **continue hors ligne**, compteurs +15 % | Par tranches, 1 min pour 500 $, 3 filières dont 2 ouvertes, perquisition 20 min (§16). Risque noté : « corvée » | **Lui prête une idée** (P2) |
| Prestige durable | Temps de prison conservé au wipe ; tatouages | Casier / États de service, 6 caractéristiques, montré avec F2 (§7) | Même idée. **Nous l'avons** ; il manque des récompenses visibles (P4) |
| Progression | Argent, titres, plans ; pas de niveaux décrits | XP niveaux 1–100, 48 compétences, ~480 h par carrière (`Progression-niveaux-competences.md`) | **Nous** : objectif long clair |
| Wipe | **Hebdomadaire**, tout effacé | Progression durable ; seuls les lieux se réinitialisent (horloges à valider) | **Nous** : voir §5 |
| Débutant | Embuscades, quête d'ouverture bloquée | « Débutant limité » ; question ouverte « un débutant face à 48 h ? » (§14) | **Il confirme notre risque** (P3) |
| Bases, clans, territoires | Pilier du jeu | Aucun | Hors sujet à 15 joueurs (§5) |
| Cargaison, production | Annoncés | Aucun | Hors sujet pour la V1 |
| Argent réel | Gratuit + achats + roulette | Aucune dépense sans accord écrit du créateur | À ne pas trancher ici |
| Anti-triche | Noyau + EAC | GitHub, à choisir | Voir P5 |

---

## 5. Ce qu'on n'imite pas (et pourquoi)

1. **Le wipe hebdomadaire.** Il fait doute chez ses propres joueurs (S6). Notre but est un objectif long (niveau 100). Un wipe détruit la motivation que nous avons construite.
2. **La base cambriolable.** Elle crée de l'angoisse et du harcèlement : on perd son butin en étant absent. Notre planque reste sûre ; le risque est dehors.
3. **Clans, territoires, taxes de colonie.** À 15 joueurs (5 bandits), le serveur entier est déjà « un clan ».
4. **Le rôle verrouillé jusqu'à quitter la ville.** Le statut doit s'effacer par l'action (chaleur à 0), sinon un faux pas coûte une heure.
5. **Le Citoyen joueur.** Il coupe les joueurs en trois camps et vide le monde. Nos civils sont des IA ; les deux carrières suffisent. (Note 8/20.)
6. **Le pot-de-vin à l'arrestation.** Avec des amis dans les deux camps : faux pots-de-vin, XP truquée. Nous avons déjà « policier corrompu » (armes, §15), cadré par l'atelier 03. (Note 11/20.)
7. **L'argent qui reste au sol si on s'éloigne du comptoir.** Au receleur, c'est exactement l'endroit où on se fait camper.
8. **L'anti-triche au niveau noyau.** Refus de principe de joueurs et pannes de pilotes (S5) ; et il n'empêche pas la triche chez les autres : ARC Raiders utilise Easy Anti-Cheat et a quand même eu des mois de plaintes pour tricheurs (S8).
9. **Les achats en jeu et la roulette.** Non, tant que le créateur n'a rien écrit.

---

## 6. Propositions (à valider une par une)

> **Décision du créateur, 07/11 : « je valide ».** P1 à P5 sont retenues (P1, P3, P4 et P5 dans `GAME_DESIGN.md` §4, §7, §12, §14, §15 et `AGENTS.md` §7 ; P2 dans §16). Les chiffres restent des hypothèses à tester.

**P1. « Menacer l'employé » : une seule action, deux effets. Note 18/20.**
*Idée de ROB RUN :* menacer le caissier empêche l'alarme (S2) ; des pièces cachées demandent des clés (S3). *Version POINT CHAUD :* l'employé **tient** l'alarme **et** la clé. Arme braquée sur lui, à moins de 8 m, il ne déclenche pas l'alarme silencieuse ; au bout de **6 s**, il donne la clé ou le code de la réserve (pharmacie) ou du coffre (supérette). Si on baisse l'arme, on s'éloigne ou on tire, il appuie sur l'alarme **3 s** plus tard. (Dans ROB RUN on peut tuer le caissier ; chez nous les civils ne sont pas blessables, `GAME_DESIGN.md` §6 : cette partie est retirée.) Joueurs : oui, c'est la scène du film de braquage (Payday 2 : prendre un employé en otage ; Grand Theft Auto Online : braquage de supérette). Coût : une colonne `parade = menace` dans `Dispositifs.csv`, une interaction. Risque : un employé IA qui « ne coopère pas » fait rager ; garder des temps courts.

**P2. Blanchiment qui tourne tout seul, même hors ligne. Note 17/20.**
*Idée de ROB RUN :* séquence chronométrée qui continue hors ligne ; compteurs de billets +15 % (S3, S4). *Constat chez nous :* notre propre risque noté « corvée » (§16, 1 min pour 500 $ de présence). *Version POINT CHAUD :* on dépose une tranche dans une filière ouverte, elle rend l'argent propre au bout d'un délai (même déconnecté) ; la **perquisition de 20 min** de la police prend alors tout son sens : si elle tombe pendant l'attente, la tranche est saisie. Option : « compteur de billets » acheté avec de l'argent propre (+15 %, 3 au plus) : un but, et un endroit où dépenser. Risque : une tranche perdue hors ligne est frustrante : prévenir au départ, et plafonner la tranche (exemple 2 000 $). **À décider après l'ARRÊT J2, comme tout le blanchiment.**

**P3. Protection du débutant contre le vol de sac. Note 15/20.**
*Constat de ROB RUN :* les débutants sont piégés aux points de revente et ne finissent même pas leur quête d'ouverture (S6). *Chez nous :* la question « un débutant face à un joueur de 48 h ? » est ouverte (§14). Nos relais tournants et la règle « tirer sur un bandit rend recherché » aident déjà. *Proposition :* **le sac d'un joueur de niveau 3 ou moins ne peut pas être pris à terre par un autre bandit** (la police, elle, l'arrête normalement). Une règle, pas de zone protégée à construire. Risque : « mulet » (un ami de niveau 3 qui porte) ; la police reste libre de l'arrêter, donc le risque est faible. À tester.

**P4. Récompenses visibles pour le casier et les états de service. Note 15/20.**
*Idée de ROB RUN :* le temps de prison conservé débloque tatouages et objets (S2, S3). *Chez nous :* le profil existe (§7) mais il est caché derrière F2, sans récompense. *Proposition :* des **tatouages, brassards et plaques de voiture** offerts aux seuils du profil (exemple : « Gros coup 3 » = une plaque dorée). **Purement visuel**, aucun effet de jeu, aucun achat. Le créateur a dit que l'ego seul ne tient pas dans la durée : ceci n'est **pas** le moteur, seulement un bonus. Risque : besoin d'un ensemble de cosmétiques (STYLE.md à compléter).

**P5. Anti-triche : pas de niveau noyau (règle de principe). Pas de note.**
Le créateur a choisi un anti-triche open source de GitHub. Je propose d'écrire la règle : **aucun pilote noyau**. Notre vraie défense est le **serveur qui décide** (déjà la règle). Je ne choisis aucun logiciel sans vérifier sa licence et sans l'accord du créateur.

**Déjà couvert, rien à ajouter :**
- *Policiers qui tirent pour tirer* (plainte de S6) : chez nous, la police IA ne tire que sur un recherché « armé » ; un humain qui tire sur un « à interpeller » perd de l'Intégrité (§5) ; pas d'XP pour les tirs, seulement pour les arrestations.
- *Pièges de pont et ponts fermés* : herse, barrage et relais scellable (§6).
- *Voiture de location gratuite* : à voir avec la règle « moteur cassé » (T02h), sans urgence.

**Écartées :**
- *Série de coups qui monte la notoriété* (note 13/20) : notre plancher de chaleur punit déjà d'enchaîner ; l'ajouter donnerait deux règles qui se contredisent.
- *Peine de prison proportionnelle à la valeur saisie* (note 13/20) : 90 s de prison sont déjà courtes ; la rendre plus courte quand on est « pauvre » ne change rien au plaisir.
- *Pot-de-vin* (11/20) et *Citoyen joueur* (8/20) : voir §5.

---

## 7. Limites de cette étude

- **Trois jours de recul** : les avis et les patchs bougent chaque jour. Refaire un point dans 2 à 3 semaines.
- **Aucune partie jouée.** Tout vient de guides, d'articles et de wikis, pas de mon expérience. Le créateur pourrait l'essayer : il est gratuit.
- Les pages de wikis de fans se contredisent (prix des colonies) ou sont vagues ; j'ai marqué les cas.
- Plusieurs pages utiles (wikily.gg, gg.deals) n'ont pas pu être lues.
- Les avis Steam eux-mêmes n'ont pas été lus : seulement la note globale et des avis cités par la presse.

---

## 8. Questions pour le créateur

1. **P1** (menacer l'employé : alarme coupée + clé de la réserve) : tu valides ?
2. **P2** (blanchiment qui continue hors ligne, perquisition qui saisit la tranche) : on l'ajoute au dossier « à décider après l'ARRÊT J2 » ?
3. **P3** (sac d'un niveau 3 ou moins protégé du vol entre bandits) : oui, à tester ?
4. **P4** (tatouages, brassards, plaques en récompense du profil) : oui ? Quel ton pour les cosmétiques ?
5. **P5** (aucun pilote noyau, serveur qui décide) : je l'écris dans `AGENTS.md` ?
6. Veux-tu **essayer ROB RUN** une heure et me dire ce qui te plaît ? Un avis de joueur vaut plus que dix pages de wiki.

---

## 9. Sources (lues le 07/11/2026)

| Repère | Source | Fiabilité |
| --- | --- | --- |
| S1 | Page Steam officielle, https://store.steampowered.com/app/4262460/ROB_RUN/ | Officielle (texte de l'éditeur) |
| S2 | tposegaming.com/rob-run-guide/ | Guide, distingue écrit et déduit |
| S3 | treyexgaming.com/rob-run-beginners-guide | Guide débutant, tableaux nets, peu de chiffres de prix |
| S4 | rob-run.wiki (gameplay, progression) | Wiki de fans, passages génériques |
| S5 | rob--run.wiki (police, butin, sortie) | Wiki de fans, reprend l'aide officielle |
| S6 | crimenetgazette.com, « ROB RUN Is Absolute Criminal Chaos » | Presse spécialisée, mêle faits et opinions |
| S7 | robrunwiki.wiki | Wiki de fans, utile pour les photos de chiffres du 05/11 |
| S8 | destructoid.com, article sur les avis mitigés d'ARC Raiders (tricheurs, Easy Anti-Cheat) | Presse |
