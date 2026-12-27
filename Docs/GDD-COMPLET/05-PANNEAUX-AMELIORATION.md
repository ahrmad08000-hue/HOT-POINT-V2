# 05 — LES PANNEAUX D'AMÉLIORATION (SALON SEULEMENT) (19/12/2026)

> Décision d'Ahrmad du 19/12 : **les panneaux d'amélioration sont au salon seulement.** En partie, **rien ne s'achète ni ne s'améliore** ✅ (règle « rien ne s'achète en partie »).
> Jeux regardés : **Tarkov** (cachette à modules, niveaux, objets et argent exigés, confiance des marchands), **Arc Raiders** (établis à 3 niveaux payés avec ce qu'on extrait), **GTA Online** (propriétés qui grandissent), **Payday 2** (arbres, prestige), **The Division 2** (base d'opérations qui s'améliore).
> Base du dépôt ✅ : lobby à **7 onglets** (JOUER · ÉQUIPEMENT · RÉSERVE · MARCHÉ · GARAGE · COMPÉTENCES · PERSONNAGE) dans `TASKS/T11-armes-lobby.md` et `Archives/…/TL2-salon-maquette.md` ; `Salon.csv`, `Boutique.csv`, `Data/Lobby/*`, `PoliceCommissariat.csv`. Style de l'interface ✅ : panneaux noirs translucides, **jaune d'or** pour l'élément choisi, argent « Propre / Sale » jamais en euros.
> Aucun mur : un panneau ne dit jamais « interdit ». Ce qu'on ne peut pas **encore** faire se montre **grisé avec la raison** (« niveau 12 requis », « manque : 2 lingots »).

## 1. Le principe en une page

Le **salon** (planque du voleur, commissariat du policier) est **un lieu qui grandit avec ta carrière**. Chaque **panneau** est un écran du salon. Chaque panneau a des **modules** à **niveaux** (1 à 3, ou 1 à 5). Pour monter un module, il faut réunir des **conditions** :

| Condition | Exemple | Source |
|---|---|---|
| **Niveau** | niveau 8 | `Progression.csv` ✅ |
| **Argent** | 600 $ propres ou sales | `Salon.csv` ✅ |
| **Objets extraits** | 2 lingots, 1 tableau | 🆕 (butin extrait et **gardé**) |
| **Confiance d'un contact** | Armurier niveau 3 | `04` §3.3 |
| **Compétence** | « Doigts de fée » rang 2 | `06` |
| **Chantier** | **2 parties jouées** (voir §2) | 🆕 |

Le tout est **décidé par le serveur** (jamais le client). Une amélioration est **permanente** ; elle ne se perd **pas** à l'arrestation ✅ (elle est au salon).

## 2. Les chantiers : la durée se compte en **parties**, pas en heures (🆕)

Tarkov fait attendre des heures réelles : **on ne copie pas** (corvée, tricherie par l'horloge). Chez nous :

- Un module en chantier demande **N parties jouées** (1 à 3). Chaque partie terminée avance **1 cran**.
- On peut avoir **2 chantiers à la fois** (3 avec la compétence **Gestionnaire**, `06`).
- Un **boost** facultatif : payer **+50 %** du coût pour finir **tout de suite**. C'est un **choix**, jamais un mur ni une obligation.
- Ça reste **hors partie** : aucune interaction avec une partie en cours.

Question à poser à Ahrmad (`07` §7) : veut-il **zéro attente** (tout instantané) ? Par défaut je propose le chantier court ci-dessus.

## 3. Carte des panneaux (14)

| N° | Panneau | Onglet (existant ✅ / nouveau 🆕) | Voleur | Police | État |
|---|---|---|---|---|---|
| P1 | Accueil | JOUER ✅ | oui | oui | ✅ |
| P2 | Réserve | RÉSERVE ✅ | oui | oui | ✅ |
| P3 | Atelier d'armes | ÉQUIPEMENT ✅ (sous-onglet) | Armurier | Quartier-maître | 🆕 |
| P4 | Infirmerie et protection | ÉQUIPEMENT ✅ (sous-onglet) | Médecin clandestin | Poste de secours | 🆕 |
| P5 | Garage | GARAGE ✅ | Mécano | Parc | 🟡 cosmétique ✅, utilitaire 🆕 |
| P6 | Planque (voleur) | PLANQUE 🆕 | oui | — | 🆕 |
| P7 | Commissariat (police) | COMMISSARIAT 🆕 | — | oui | 🟡 (armoire ✅) |
| P8 | Marché noir et blanchiment | MARCHÉ ✅ | Receleur, Blanchisseur, Faussaire | Fournisseur officiel | 🟡 |
| P9 | Carrière | CARRIÈRE 🆕 | oui | oui | 🆕 |
| P10 | Équipement et Plan du coup | ÉQUIPEMENT ✅ | oui | oui (Ordre de mission) | 🟡 |
| P11 | Champ d'essai | ESSAI 🆕 | oui | oui | 🆕 |
| P12 | Personnage | PERSONNAGE ✅ | oui | oui | ✅ |
| P13 | Compétences | COMPÉTENCES ✅ | 64 | 64 | 🟡 (`06`) |
| P14 | Contacts | CONTACTS 🆕 (sous CARRIÈRE) | oui | oui | 🆕 |

## 4. P3 — Atelier d'armes (🆕)

**Où** : sous-onglet de ÉQUIPEMENT. **Qui** : l'**Armurier** (voleur), le **Quartier-maître** (police).

| Module | Niveaux | Ce que le niveau ouvre | Conditions (exemple) |
|---|---|---|---|
| **Établi** | 1-3 | N1 : **1 mod** par arme ; N2 : **2 mods** ; N3 : **3 mods** (bouche, optique, crosse ✅ `03` §D) | N1 : niveau 5 + 400 $ ; N2 : niveau 10 + 1 200 $ + 1 objet ; N3 : niveau 15 + 3 000 $ + 2 objets |
| **Outils de précision** | 1-2 | Mods **rares** (lunette ×8, silencieux, chargeur étendu) | confiance Armurier ≥3 |
| **Atelier de calibrage** | 1-3 | Réglage de l'arme : **recul −5 %/−10 %/−15 %**, **cadence −3 %/−6 %/−9 %** (au choix, jamais les deux) | niveau 12, 18, 24 |
| **Coffre d'armes** | 1-3 | **Armes gardées** en réserve (6, 12, 20 armes) | argent propre |
| **Râtelier** (décor) | 1 | Les armes **se voient** dans la planque (cosmétique) | argent propre |

**Aucune règle d'arme n'est cassée** : 2 armes au plus ✅, mods **toujours retirables**. Le **panneau** montre **avant / après** : dégâts, recul, bruit, poids, prix.

**Les 3 questions** : abus (mods du meilleur) → chaque mod a un **coût** (bruit, poids, vision) ; perdant (tout perdre à l'arrestation) → les mods **sur l'arme** sont **perdus avec l'arme** ✅ ; les **mods en réserve** restent. Identité : oui, un criminel **s'équipe**.

## 5. P4 — Infirmerie et protection (🆕)

**Où** : sous-onglet de ÉQUIPEMENT. **Qui** : le **Médecin clandestin** (voleur), le **poste de secours** (police).

| Module | Niveaux | Ce qu'il ouvre | Conditions |
|---|---|---|---|
| **Trousse de base** | 1-3 | Départ avec **plus de soins** (2 → 3 → 4 pansements) | niveau 3 + 100 $ |
| **Pharmacie** ✅ | 1-3 | Soins avancés (trousse, perfusion, antidouleur ✅ `03` §F) | niveau 6, 12, 18 |
| **Salle de soins** | 1-3 | **Opération** hors partie : soin complet sans signalement ; **−20 %** de durée de soin en partie | confiance Médecin ≥3 |
| **Atelier de gilets** | 1-3 | **Gilets personnalisés** : couleur, motifs ; **+5/+10/+15** de protection | niveau 10, 16, 22 |
| **Rangement de casques** | 1-2 | Casque **gardé** en réserve | argent propre |
| **Formation de secours** (police) | 1-3 | **Relever** un allié **−20 %** de temps ✅ (E tenu 5 s) | grade Lieutenant |

**Pas de soin en partie** sauf les objets de soin ✅ (`Soins.csv`). Le **Médecin clandestin** ne se paie **pas** en partie ; il soigne **hors partie** (opération).

## 6. P5 — Garage (cosmétique ✅ + utilitaire 🆕)

**Qui** : le **Mécano** (voleur), le **Mécanicien du parc** (police). **Règles d'Ahrmad ✅** : tous les véhicules ont les **mêmes PV** (1000), la **conduite est gelée** (20/20). **Aucune amélioration ne touche la conduite ni les PV.** Elles touchent l'**apparence**, la **discrétion**, la **capacité**.

| Module | Niveaux | Ce qu'il ouvre | Conditions |
|---|---|---|---|
| **Atelier de peinture** ✅ (`Peintures.csv`) | 1-3 | Couleurs, motifs, **description** changée | niveau 4 |
| **Atelier de plaques** | 1-3 | **Fausses plaques** : N1 : 1 jeu ; N2 : 2 ; N3 : 3 (usage 10 min) ✅ `03` §J | niveau 6 + Faussaire ≥2 |
| **Coffre de voiture** | 1-3 | **+1/+2/+3 emplacements** de sac **dans** la voiture (pas sur toi) | niveau 8 |
| **Cache secrète** | 1-2 | **Objet caché** dans la voiture : la fouille ne le trouve pas | niveau 14 |
| **Station de lavage** | 1 | Enlève la **poussière de partie** ; change la **description** | argent propre |
| **Collection** | 1-5 | **Voitures rares** ✅ (`VoituresRares.csv`) gardées : 2, 4, 6, 8, 12 places | niveau 5, 12, 18, 24, 30 |
| **Plaque de collection** | 1 | Plaque **personnalisée** (cosmétique) | niveau 20 |
| **Parc de police** | 1-3 | Voitures de police **supplémentaires** (carrosseries ✅) | grade |

**Les 3 questions** : abus (voiture de collection en partie) → **cible** (`01` §8) ; perdant (voiture saisie) → remise en état ✅ 1 à 4 % (`19`). Identité : oui.

## 7. P6 — La planque du voleur (🆕)

**Où** : onglet PLANQUE. C'est **le sens** de la richesse (`01` §8). La planque **grandit** avec la Fortune.

### 7.1 Les 5 paliers de logement

| Palier | Logement | Fortune min. | Ce qu'il apporte |
|---|---|---|---|
| 1 | **Loft** (salon de départ ✅ : « loft en lumière dorée » de la maquette TL2) | 0 | Salon de départ ; **vitrine 4** places |
| 2 | **Penthouse** | 5 000 $ | +2 modules ; **vitrine 8** |
| 3 | **Villa** | 25 000 $ | +4 modules ; **vitrine 12** ; jardin, garage de 6 |
| 4 | **Manoir** | 80 000 $ | +6 modules ; **vitrine 16** |
| 5 | **Domaine** | 200 000 $ | Tous les modules ; **vitrine 20** ; salle des trophées |

La Fortune est **mesurée** (argent propre + sale + valeur des biens, `01` §3). **Pas de dépense obligatoire** : monter de palier est **un choix** (« Déménager »).

### 7.2 Les modules de la planque

| Module | Niveaux | Effet | Conditions | État |
|---|---|---|---|---|
| **Salle de planification** | 1-3 | Débloque les **Plans** du coup (`01` §6) : N1 : 3 plans ; N2 : 6 ; N3 : tous | niveau 5, 12, 20 | 🆕 |
| **Bureau du Fixeur** | 1-3 | **Commandes** (`01` §9) : 1, 2, 3 par jour | confiance Fixeur | 🆕 |
| **Salle des cartes** | 1-3 | **Cartes de la ville** : lieux connus, patrouilles **d'hier** (carte du jour) | niveau 8 | 🆕 |
| **Vitrine de trophées** | 1-5 | **Trophées gardés** (`03` §K) : 4, 8, 12, 16, 20 | palier de logement | 🆕 |
| **Coffre-fort** | 1-5 | **Argent propre mis de côté** (jamais perdu à l'arrestation ✅ `Butin.csv`) : 500, 2 000, 6 000, 15 000, 40 000 $ | niveau 6, 12, 18, 24, 30 | 🆕 |
| **Salle de blanchiment** | 1-3 | Le **Blanchisseur** peut travailler **chez toi** : frais 26 % → 23 % → 20 % (`19`) | niveau 10 | 🆕 |
| **Chambre forte de collection** | 1-3 | Garde **2, 4, 8 objets rares** | palier 3 | 🆕 |
| **Salle des écrans** | 1-3 | Voit les **annonces de la ville** (écrans de nouvelles : « braquage à la banque ») ; notoriété | niveau 7 | 🆕 |
| **Bar** | 1-3 | **Inviter 1, 2, 3 contacts** ; la **confiance** monte plus vite (+20 %) | niveau 5 | 🆕 |
| **Salon de jeux** | 1 | Décor (billard, écran) ; un contact y passe sans rendez-vous | niveau 6 | 🆕 |
| **Toit-terrasse** | 1-2 | Décor ; **vue de la carte** | palier 3 | 🆕 |
| **Cave** | 1-2 | **Réserve +20/+40 emplacements** (P2) | niveau 9 | 🆕 |
| **Établi** | 1-3 | **Démonter** un objet en **matières** et **fabriquer** des recettes (`10` §2, §3) : N1 : démonter + 4 recettes ; N2 : 9 ; N3 : les 14 ; Savoir-faire : −5 / −10 / −15 % de temps | niveau 7 | 🆕 |
| **Tableau à clés** | 1-2 | **+1 / +2 places de Trousseau** (`09` §6) ; garde les **doubles** de clés (3 parties) | niveau 6 | 🆕 |

### 7.3 Les coûts typiques (hypothèses)

| Niveau du module | Argent | Objets | Parties de chantier |
|---|---|---|---|
| 1 | 300 à 800 $ | 0 | 1 |
| 2 | 1 200 à 3 000 $ | 1 à 2 | 2 |
| 3 | 3 500 à 8 000 $ | 2 à 4 | 3 |
| 4-5 | 10 000 à 40 000 $ | 4 à 8 (dont **1 objet rare**) | 3 |

Les **objets** sont du **butin extrait** (`03` §K : lingots, bijoux, tableaux, disque dur…) **gardé** au lieu de vendu. **C'est le vrai dilemme** : **vendre** (argent) ou **investir** (planque, trophées). Question à Ahrmad (`07` §7) : veut-il que le butin serve de **matériau** ? Défaut proposé : **oui**, car ça donne **un sens** à chaque objet.

## 8. P7 — Le commissariat du policier (🟡 base ✅ + 🆕)

**Où** : onglet COMMISSARIAT. **Base ✅** : `PoliceCommissariat.csv`, armoire d'armes, tableau des 3 plus recherchés ✅, zones.

| Module | Niveaux | Ce qu'il ouvre | Conditions | État |
|---|---|---|---|---|
| **Armoire** ✅ | 1-5 | Armes de police ; mods police (P3) | grade | ✅ |
| **Salle de briefing** | 1-3 | **Ordres de mission** (`02` §6) : 2, 4, 8 | grade Brigadier | 🆕 |
| **Tableau d'enquête** | 1-3 | **Dossier** partagé ✅ ; N2 : **rapprochement** auto ; N3 : **rapport** ; 🆕 N2 : **relie** journal d'accès et témoins (`02` §2.4) ; N3 : **mandat en 15 s** au lieu de 20 | Lieutenant | 🟡 |
| **Salle des caméras** | 1-3 | Voir **1, 2, 3 caméras** à la fois (`02` §4.5) | Commandant | 🆕 |
| **Laboratoire** | 1-3 | **Analyse** d'indices : N1 : calibre ; N2 : **arme** ; N3 : **propriétaire connu** | Lieutenant | 🆕 |
| **Chenil** | 1-3 | **Chien** : 1, 2, 3 chiens ; compétences du chien | Capitaine | 🆕 |
| **Parc auto** | 1-3 | Voitures de police (P5) | grade | 🟡 |
| **Poste de secours** | 1-3 | Soins police (P4) | grade | 🆕 |
| **Salle d'archives** | 1-3 | **Historique** des affaires ; **primes** | Commandant | 🆕 |
| **Salle des médailles** | 1-3 | Médailles d'honneur ✅ (`01` §11) affichées | Commissaire | 🆕 |
| **Atelier du parc** | 1-2 | L'**Établi** du policier (`10` §2) : **démonter** les objets **saisis** (clés, badges, outils) en matières ; recettes de police (balise, kit de relevé) | Capitaine | 🆕 |
| **Cellules** | 1 | Décor : cellules (✅ `Source/HotPoint/Prison`) | — | 🟡 |
| **Champ de tir** | 1-3 | P11 | — | 🆕 |

Même logique que la planque : **argent propre** (**solde** du policier ✅ en argent propre) + **objets** (preuves **gardées** : trophées de police, ex. sac de lingots saisi) + **parties** de chantier.

## 9. P8 — Marché noir, receleur et blanchiment (🟡)

| Module | Niveaux | Effet | État |
|---|---|---|---|
| **Boutique** ✅ | — | Tout ce qu'on achète (`Boutique.csv`) | ✅ |
| **Receleur** | 1-5 | Objets volés payés **50/60/70/80/90 %** de leur valeur (`19`) ; **cote du jour** visible | 🟡 |
| **Marché aux enchères** | 1-3 | Mettre un objet rare **en vente** (délai : 1 partie) | 🆕 |
| **Blanchiment** ✅ | 1-3 | Argent sale → propre (frais 30 % ; 26, 23 puis 20 % avec la salle, `19`) | 🟡 |
| **Faussaire** | 1-3 | Plaques, papiers, **tenues spéciales** ; 🆕 **doubles de clés** (à partir d'une empreinte) et **badges falsifiés** (`09` §12) | 🆕 |
| **Casier de refroidissement** (Receleur) | 1-3 | Garde **2, 4, 8 objets chauds** (`10` §4 K) : après **1 partie**, ils se vendent **×1,0** au lieu de ×0,8 | 🆕 |
| **Fournisseur officiel** (police) | 1-3 | Équipement police, **argent propre** | ✅ |
| **Cote du jour** | — | Un objet **vaut ×0,8 à ×1,3** aujourd'hui (tiré du jour) | 🟡 |

**Aucun mur** : pas de limite « de nombre de ventes ». La **cote** s'effondre si tu **inondes** (×0,9 par vente identique dans la journée, retour à 1 en 24 h).

## 10. P9 — Carrière (🆕)

**Où** : onglet CARRIÈRE. C'est **l'écran du sens** (`01`).

| Zone de l'écran | Contenu |
|---|---|
| **Triangle** | FORTUNE / RÉPUTATION / POUVOIR (`01` §3) |
| **Mobile** | Le mobile choisi, ses **4 paliers** d'objectifs, **barre** de progression |
| **Rang** | Rang actuel et suivant (`01` §4) ; **Légende** (palier) ; bouton **« Partir et revenir »** (facultatif) |
| **Notoriété** | 0-100 % et son palier (`01` §5) ; **prime** actuelle |
| **Journal de carrière** | Les 30 dernières parties (`01` §10) |
| **Signatures** | Signature actuelle ; **modèles** ; coût |
| **Rivaux** | Liste (`04` §5) |
| **Titres** | Titres gagnés (cosmétique) |
| **Plans** | Historique : réussis, ratés |

**Policier** : **mérite**, grade, médailles, **mobile** (`01` §11), **affaires résolues**, **bavures** (`02` §4.2).

## 11. P10 — Équipement et Plan du coup (🟡)

Sous-écran de l'écran ÉQUIPEMENT ✅ (T11 : 5 armes en main). Ajouts 🆕 :

| Ajout | Contenu |
|---|---|
| **Plan du coup** | Choix du plan (`01` §6) **avant** de lancer ; facultatif |
| **Tableau « ce que tu risques »** ✅ | Ce qu'on perd à l'arrestation |
| **Poche sûre** ✅ | 1 ou 2 objets (`03` §L) |
| **Trousseau** 🆕 | Clés, badges, **carnet des codes** (`09` §6) : **4 places** + Légende + module **Tableau à clés** ; la **clé de ta voiture** est hors place |
| **Sac** | Choix du sac (`03` §L) |
| **Voiture de départ** | ✅ |
| **Commande en cours** | La **commande** du Fixeur à livrer |
| **Mods** | Voir P3 (aperçu) |
| **Extraction** | Choix 🟡 : **départs** ✅ ou **passeur** 🟡 (choix B d'Ahrmad en attente) |

## 12. P11 — Champ d'essai (🆕)

**Où** : onglet ESSAI 🆕. **Qui** : tous. **Pas de partie** : un **terrain vide** (cibles en carton, mannequin, voitures d'essai).

- **Tirer** avec ton arme et ses **mods** (voir **dégâts, recul, dispersion**). C'est **l'essai de sensation** voulu par Ahrmad ✅ ; la note sur 20 se prend **ici** ✅.
- **Conduire** une voiture de ta collection : sur un petit **circuit** (conduite gelée ✅).
- **Tester** un objet : herse, barrage, alarme portative.
- **Chrono** et **précision** enregistrés au profil (classement facultatif, plus tard).
- 🆕 **Académie (policier)** : un parcours de **4 épreuves** (sommation, plaquage, relevé d'indices, appel radio) ; le réussir ouvre le **policier dès le niveau 5** (au lieu de 12, `08` R13). **Aucune récompense** (ni argent ni XP) ; on peut le **refaire**. Le niveau 12 reste la **voie automatique** : aucune des deux n'est obligatoire.
- 🆕 **Serrures d'essai** : une porte de chaque **type** (`09` §4) : on **crochète**, on **écoute** un coffre à molette, on **devine** un digicode, **sans danger** ; on y apprend les **voies**.
- Proposition 🆕 : aucune récompense en argent ni en XP dans le champ d'essai (sinon on pourrait y gagner de l'XP sans risque). À valider.

## 13. P13 — Compétences (🟡 détail dans `06`)

Même écran que l'actuel (T11, onglet COMPÉTENCES) : **4 arbres** de **8 compétences** chacun (voir `06`), **points** gagnés par niveau ✅ + **points de Légende** 🆕. **Réinitialiser** : gratuit la première fois ; **coût en argent propre** ensuite (200 $ × niveau/10, **jamais bloquant**). Les compétences sont **par carrière** ✅.

## 14. P14 — Contacts (🆕)

Sous-écran de CARRIÈRE : **liste des 10 contacts** (voleur) ou **7** (police) avec **portrait**, **confiance 1 à 5**, **ce qu'ils ouvrent** ✅ (`04` §3), **dernier service**. Chaque contact **réagit** (bulle de texte, geste, ambiance sonore ; **sans voix** ✅).

## 15. Interface (conseils pour Claude Code)

- Même **grille** que l'actuel (barre d'onglets, bandeau d'argent « Propre / Sale », barre du bas, **jaune d'or** ✅).
- Un **module** = une **carte** avec : icône, niveau actuel, **prochain niveau**, **conditions** (grisées si manquantes + raison), **bouton « Améliorer »**.
- **Aperçu** avant achat (avant/après).
- **Confirmation** pour toute dépense > 1 000 $ 🆕 (au salon seulement ✅).
- **Écran large** 21:9 et **16:9** ✅ (captures à regarder avant « fait », règle d'Ahrmad ✅).
- **Pictogrammes** : SVG maison ✅ (la fiche TL2 dit que le chef les fait).
- 🎨 Images de décor : planque par palier (5), commissariat (3), contacts (17 portraits), modules (≈40 petites icônes). **Proposer 3 choix notés sur 20** avant de créer.

## 16. Les 3 questions sur les panneaux

| Règle | Abus | Perdant | Identité |
|---|---|---|---|
| Chantier en parties | Jouer vite pour finir | Ne rien perdre (le chantier avance seul) | Oui : on joue pour grandir |
| Butin comme matériau | Garder tout, ne rien vendre | Pas d'argent pour les armes | Oui : dilemme vendre/investir |
| Panneaux au salon seulement | — | Aucun achat en partie (déjà ✅) | Oui : rien ne s'achète en partie |
| Coffre-fort | Cacher tout | Plafond du niveau | Oui : sécuriser un butin |
| Réinitialiser les compétences | Changer à chaque partie | Coût en argent propre | Oui : un choix compte |
| Déménager | Coûter cher | Le palier supérieur | Oui : montrer sa richesse |

## 17. Données à créer (`Data/`)

`Panneaux.csv` (14) · `Modules.csv` (module, camp, panneau, niveau_max) · `ModulesNiveaux.csv` (module, niveau, argent, monnaie, objets, parties, niveau_joueur, contact_niveau, compétence) · `Logements.csv` (5 paliers) · `Chantiers.csv` · `Coffre.csv` · `Reinitialisation.csv` · `ChampEssai.csv` · `Academie.csv` 🆕 (4 épreuves) · `Etabli.csv` 🆕 (niveaux, recettes ouvertes, voir `10`) · `Trousseau.csv` 🆕 (places, Légende, module). **Ne pas oublier** d'ajouter les **conditions** dans le **panneau** (UI) **et** dans le **serveur** (validation).
