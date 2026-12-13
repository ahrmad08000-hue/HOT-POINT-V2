# TM3i — Des bâtiments où l'on entre (les intérieurs)

| Champ | Valeur |
| --- | --- |
| Statut | **étapes 1 et 2 faites** (06/11/2026, soir), relues par un agent neuf (17 points, tous corrigés) ; **le créateur a répondu aux 4 questions** (06/11, §10 : style A, bar-tabac témoin, vitrines qui se brisent, au moins 90 et 75 images/s). Les étapes 3 à 12 attendent les décisions générales 1 et 8 du plan (session d'origine), les réponses D1 à D10 et le tour d'Unreal donné par la coordinatrice. **07/11** : packs du créateur répartis lieu par lieu (§2 bis) ; règles du QG du 07/11 reprises (grimper, menacer l'employé, dispositifs : §4 ; pharmacie, lieu de soins, en vague 2 : L4) ; le bar-tabac témoin a ses 21 objets de pack (`Mobilier_Interieurs.csv`) et le vérificateur contrôle « menacer l'employé » (VERT 85/85, base et miroir ; 12 essais Python). **Tour d'Unreal accordé** par la coordinatrice (07/11, environ 1 h 30 avec une compilation, en 4e position : elle prévient ; compilation avec `-DisableAdaptiveUnity`, seulement nos fichiers C++, rien enregistré dans `L_VilleNeuve`) |
| Agent | Claude Code, ordinateur d'Ahrmad, session « interieurs » (lancée par la session d'origine « Nouvelle map de jeu ») |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide : qui ouvre ou ferme une porte ou un rideau, ce qui est allumé, qui est « dedans ». Murs, sols et meubles : décor identique sur chaque machine (aucune donnée réseau). Essais : 2 joueurs simulés (50 ms par sens, 1 % de pertes), serveur dédié simulé, client tricheur, joueur qui arrive en cours de partie, charge à 15 joueurs (§9) |
| Branche | Tout sur `agent/claude/TM3-ville-neuve` par `Tools/ville_neuve/enregistrer.py --seulement=… --pousser` : depuis la fusion d194f68f, la branche TM3 contient la conduite, `main` et la ville neuve, et compile seule (coordinatrice, 06/11). `Source/HotPoint/Ville/Interieurs` est dans les `CHEMINS` ; `/Game/Interieurs` est toujours cuit (D11, commit 32fa0521) |
| Dépend de | Décisions générales du plan (`TASKS/JEU-COMPLET.md` §7) : **1** (la ville neuve devient-elle la carte ?), **8** (intérieurs : A, B ou C), **6** (horaires : lumière et rideau ouvert ou fermé), **5** (bars, bars-tabacs et commissariat dans le lot J1), **4** (gérant pendant un vol : places des PNJ), **7** (gardes postés). Puis les questions du §10. Travail des autres : TM3f (navigation de la ville, carte-tm3), TM3h (places des nouveaux lieux, carte-tm3), T06a (fouille), T07b (police IA qui poursuit, Ibrahim) |
| Étude | `TASKS/JEU-interieurs.md` (jeux appréciés, tailles réelles, méthode Unreal 5.8 vérifiée dans les en-têtes). Les numéros **C1 à C16** renvoient à son tableau des chiffres retenus (§6) |
| Croquis | `Tools/interieurs/croquis/croquis_interieurs.html` : 4 styles (A Midi chaleureux, B Riviera années 60, C Moderne clair, D Béton et néon) sur le même bar-tabac, de jour et de nuit, et son plan de jeu aux cotes de C1 à C13 |
| Budget prévu | Étapes 1-2 : une séance. Vagues : environ une séance par type d'intérieur pour le modèle, plus les essais ; estimation de cette fiche, à ajuster après le premier lot complet |

## Tableau de suivi (règle `TASKS/_CYCLE_COMPLET.md`)

Colonnes = les 12 étapes : 1 se renseigner, 2 fiche, 3 données, 4 serveur, 5 contenu, 6 interface, 7 deux camps et PNJ, 8 liens, 9 essais, 10 essai du créateur, 11 revue « rien ne manque », 12 clôture.
✅ fait (preuve) ; ⏳ en cours ; ❓ question posée au créateur (date) ; ⬜ pas commencé. Preuve des ✅ des colonnes 1 et 2 : `TASKS/JEU-interieurs.md` et cette fiche (06/11), relues par un agent neuf (journal du 06/11). Les 4 questions du 06/11 ont leur réponse (§10) : plus aucune case ❓.

| Élément | Vague | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| L1 Supérette | 2 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L2 Café (bar) | 2 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L3 Bar-tabac (intérieur témoin, Q2 = A) | 2 | ✅ | ✅ | ✅ `Data/Interieurs/Interieurs.csv`, fichiers d'échange écrits par `Tools/interieurs/ecrire_donnees.py` (06/11), mobilier des packs (07/11) | ⬜ | ⏳ modèle Blender style A ; 5 objets de pack aux tailles réelles ; coque importée, carte d'essai `L_Interieurs_Essai` et 8 photos (tour d'Unreal du 07/11) ; `verifier.py` VERT 77/77 | ⬜ | ⬜ | ⬜ | ⏳ 13 essais Python verts | ⬜ | ⬜ | ⬜ |
| L4 Pharmacie, lieu de soins (07/11) | 2 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L5 Boulangerie et snack (2 plans) | 2 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L6 Boutique de la station-service | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L7 Restaurant rapide (salle et guichet) | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L8 Hypermarché (l'avant) | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L9 Banque : hall et guichets | 3 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L10 Banque : salle des coffres | 3 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L11 Agence bancaire (oui du créateur, 06/11) | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L12 Banque internationale : rez-de-chaussée | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L13 Bijouterie | 3 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L14 Armurerie | 3 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L15 Boutique de tenues | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L16 Maison | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L17 Villa du collectionneur (salon, chambre) | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L18 Entrepôt et bureau du port | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L19 Planque | 2 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L20 Commissariat : hall et couloir | 1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L21 Commissariat : vestiaire et armoire | 1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L22 Commissariat : cour et départ des voitures | 1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L23 Commissariat : cellules | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L24 Commissariat : salle des scellés | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L25 Commissariat : place de réparation (cour) | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L26 Yacht : salon et coffre | 1 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L27 Concession : salle d'exposition | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| L28 Garage | 4 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S1 Coques ouvertes et échange avec la carte | toutes | ✅ | ✅ | ⏳ (demandes D1 à D4) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S2 Portes, entrées et rideaux de fer | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S3 Éclairage intérieur, jour et nuit | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S4 Vitrines vues de la rue, faux intérieurs des bâtiments fermés | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S5 La police voit dedans | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S6 Navigation des PNJ et de la police dedans | toutes | ✅ | ✅ | ⏳ (demande D5) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S7 Volume « dedans » | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S8 Repères des objets de jeu | toutes | ✅ | ✅ | ⏳ (demandes D6 à D8) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S9 Sons d'intérieur | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S10 Coût en images par seconde | toutes | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S11 Variantes (les lieux d'un même type ne se ressemblent pas) | toutes | ✅ | ✅ | ⏳ tirage du miroir par lieu (`disposition.py`) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S12 Les 4 vagues et les croquis avant chaque vague | — | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |
| S14 Tous les bâtiments servent : niveau d'entrée de chaque bâtiment, 4 immeubles de bureaux vitrés (demande du créateur, 07/11) | 3 | ✅ | ✅ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⏳ (D16, D17) | ⬜ | ⬜ | ⬜ | ⬜ |
| S13 Couvertures, arme du gérant, fuite et riposte des PNJ | toutes | ✅ | ✅ | ⏳ (demandes D12, D13) | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ | ⬜ |

## Objectif

On entre dans les lieux de la ville neuve : on y vole, on y achète, la police y entre et voit dedans depuis la rue, les PNJ y travaillent, de jour comme de nuit, en gardant au moins 90 images/s de moyenne et 75 au pire 1 % (choix du créateur, 06/11). Chaque type de lieu a **un intérieur simple**, fait par programme comme la ville, dans le style choisi sur croquis.

## Ce que veut le créateur (mot pour mot)

- 06/11 : « Comme il n'y a pas de vrai magasin, on pourrait rentrer et voler ou acheter à manger des vrais ; il n'y a pas de vraie banque, des vrais bâtiments exploitables, ce sont juste des décors. »
- 06/11 : « Il manque, je pense, énormément de trucs comme banque, comme le poste de police, comme des distributeurs ; faut des PNJ qui gèrent des bars ou des bars-tabacs, afin qu'ils soient cambriolés. »
- 04/11 (règle de tout le visuel, `STYLE.md` §8) : voir 3 ou 4 croquis de styles différents **avant** de construire.
- 06/11 (règles) : chaque élément fait son cycle complet ; aucun chiffre au hasard ; se renseigner avant de faire.

## Ce qui existe aujourd'hui (relu le 06/11)

- **Bâtiments** : une seule couche `VN_Batiments`, coupée en tuiles de 550 m, un maillage fusionné par tuile (`Tools/ville_neuve/blender/batiments.py` l.1542 ; `sol.py` l.29 ; `exporter.py` l.100-105 ; `construire.py` l.887-888, l.923-946). **Aucun objet par bâtiment**, aucune ouverture : un mur est un quadrilatère plein (`batiments.py` l.120-138) ; vitrine et porte sont **peintes** (`facades.py` l.212-222).
- **Lieux** : `Data/VilleNeuve/Lieux_VilleNeuve.csv` (32 lignes : position, lacet, longueur, largeur). Emprises : supérette 12 × 8 m, maison 10 × 8, armurerie 10 × 6, bijouterie 10 × 8, boutique 12 × 8, planque 8 × 8, banque 20 × 15, entrepôt 30 × 20, commissariat 30 × 20 (13 m, 4 niveaux, aucune porte même peinte : `facades.py` l.512-517), banque internationale 30 × 25 (112 m). Station, restaurant rapide, concession : `Reperes_VilleNeuve.csv`. Bars, bars-tabacs, pharmacies : pas encore placés (TM3h).
- **Yacht** : modèle BlendSwap de 26,9 × 6,7 × 10 m sans intérieur ni porte ; 6 instances solides (`Data/VilleNeuve/Objets3D/bs_yacht/objet.json` l.44, l.60 ; `Marine_VilleNeuve.csv` l.28-33) ; `PASSERELLE_YACHT` est la seule entrée. Mesure du modèle (`objet.glb`, lu le 06/11) : superstructure (`yacht_cabine`) de 18,6 m de long, 5,2 m de large, de 3,1 m à 9,4 m au-dessus du bas de la coque (deux niveaux) ; banquettes (`yacht_coussins`) à une extrémité, de −12,9 à −10,6 m.
- **Porte de jeu** : `AHotPointPorte` (`Source/HotPoint/Player/HotPointPorte.h` l.15-59) : battant à charnière, `bOuverte` répliqué, le serveur ouvre et ferme sur E ; `porte_angle_deg` 100 et `porte_duree_s` 0,6 dans `Data/Joueur.csv`.
- **Joueur** (`Data/Joueur.csv`) : yeux à 165 cm, capsule de 34 cm de rayon et 90 cm de demi-hauteur (1,80 m), portée E de 200 cm dans un cône de 40°, course à 6 m/s.
- **Dedans / dehors** : `EstDehors()` vaut toujours vrai (`Source/HotPoint/Weapons/HotPointArmes.h` l.55) ; la fouille écrit `HotPointLieuxGeometrie::EstDedans` (`TASKS/JEU-fouille.md` l.273).
- **Navigation** : la police IA marche sur un maillage construit au départ du serveur (`Police/HotPointPolice.cpp` l.63-103) ; **la ville neuve n'en a aucun** (TM3f).
- **Nuit** : `HotPointCiel` règle le paramètre `Nuit` (`VilleNeuve/HotPointCiel.cpp` l.432-434) ; une fenêtre sur 3,7 environ s'allume (`M_VN_Vitres`, `construire.py` l.582-619) ; aucune vraie lumière posée.
- **Objets d'intérieur du projet** : pièces de City Streets (`Content/CityStreets/Meshes/Architecture/Interiors` : portes et cadres commerciaux, murs avec porte, sols, plafonds, bases de vitrine vitrées ; rideaux `SM_Commercial_Shutters_3m/4m/6m` ; faux intérieurs `SM_ShopRoom01/02` ; néons `SM_FluorescentLightOn/Off` ; caméras `SM_DomeCam`), porte `BP_DoorFrame` (`LevelPrototyping`). Aucun comptoir, rayon, caisse ni coffre. Le reste : `Saved/Claude/Ressources/interieurs.md` (session ressources, 318 objets ; rien n'est acheté).
- **Images par seconde** : 97 en moyenne, 84 au pire 1 % (tour 26, `Saved/Claude/TM3/fps.txt`, `Tools/ville_neuve/mesurer_fps.py`, ombres virtuelles coupées) ; 93 et 78 au tour 22.

## Fichiers autorisés

- `TASKS/JEU-interieurs.md`, `TASKS/TM3i-interieurs.md`, une ligne par étape dans `TASKS/_JOURNAL_TM3.md`.
- `Tools/interieurs/` (programme Blender, croquis, `verifier.py`), `Data/Interieurs/`, `Content/Interieurs/` (maillages, matières, textures, et la carte d'essai `Content/Interieurs/L_Interieurs_Essai.umap`).
- Après l'accord du créateur sur cette fiche, et une fois le dossier ajouté aux `CHEMINS` par la coordinatrice : `Source/HotPoint/Ville/Interieurs/` et ses essais `Source/HotPoint/Ville/Interieurs/Tests/`.

## Fichiers interdits (on demande au propriétaire)

- `Tools/ville_neuve/`, `Data/VilleNeuve/`, `Content/VilleNeuve/`, `L_VilleNeuve.umap` : carte-tm3.
- `Source/HotPoint/Player/` (dont `HotPointPorte.*`), `Weapons/` (`EstDehors`), `Police/`, `Core/` : session conduite et Ibrahim.
- `Source/HotPoint/Crime/Lieux/`, `Data/Lieux.csv`, `Data/Butin.csv` : fouille. `Ville/Commerces/`, `Ville/Banque/`, `Commissariat/`, `Ville/Distributeurs/` et leurs CSV : leurs sessions.
- `Config/DefaultGame.ini`, `Config/DefaultEngine.ini`, `Tools/ville_neuve/enregistrer.py`, `TASKS/SESSIONS-SYSTEME.md`, `TASKS/JEU-COMPLET.md` : coordinatrice.

## 1. Partage du travail

| Qui | Fait quoi pour les intérieurs |
| --- | --- |
| **interieurs** (cette session) | La coque intérieure de chaque type (murs, sols, plafonds, comptoirs, meubles), ses variantes, ses lumières, sa navigation dedans, ses volumes « dedans », ses sons d'ambiance, les repères des objets de jeu, le coût en images par seconde, les croquis |
| **carte-tm3** | Perce la façade de chaque lieu d'après `Ouvertures.csv` ; pose nos acteurs « intérieur » ; place les nouveaux lieux (TM3h) ; navigation de la ville (TM3f) ; le yacht |
| **fouille** | Pose ses objectifs aux repères de nos intérieurs (T06b) ; lit nos volumes « dedans » (T06b-1, avec Ibrahim pour `EstDehors`). Accord du 06/11 (§3) |
| **commerces** | Ce qu'il faut dans chaque commerce (caisse, comptoir, stock, bouton d'alarme, places du gérant et des clients), nombre de commerces, horaires (décision 6), alcool et tabac montrés ou non |
| **banque** | Guichets, salle des coffres, caméras, places des gardes, agences |
| **commissariat** | Hall, couloir, vestiaire (10 réapparitions), cour (10 places), cellules (5), scellés, place de réparation ; réglages dans `Data/Commissariat_Points.csv`, positions dans nos repères. Accord du 06/11 (§3) |
| **distributeurs** | Les 20 distributeurs sont dehors (façades, trottoirs) : rien dans les intérieurs (`TASKS/T06d-distributeurs.md` D2, 06/11) |
| **ressources** | Liste des objets d'intérieur (`Saved/Claude/Ressources/interieurs.md`) ; aucun achat ni téléchargement sans le « oui » du créateur |
| **pnj-civils** | Modèles des gérants et des clients (à la demande de la session commerces) |
| **arrestation** | Fourgon et prisonniers (T08d, V1) : arrivée dans la cour, sortie par le hall |
| **Ibrahim** | Police IA qui poursuit et entre (T07b) ; gardes postés (T07c) à nos repères ; `EstDehors` (T06b-1) ; un événement de tir dans `Core/` pour briser les vitrines (D10) |
| **sons** (TS3) | Sons de porte, rideau, carillon, tiroir-caisse ; nous fournissons réverbération et ambiance (S9) |
| **documents** | `GAME_DESIGN.md` §2 (l.17 « les autres bâtiments sont des façades ») après la décision 8 |
| **coordinatrice** | `JEU-COMPLET.md` l.811-822 (vagues, session de TM3i) mis d'accord avec S12 ; `CHEMINS` ; tour d'Unreal |

## 2. Méthode retenue (détail et sources : `TASKS/JEU-interieurs.md` §5)

1. **Dans le même monde, sans chargement** : l'intérieur est derrière la vraie façade ; la police voit dedans et entre en courant. Pas de carte séparée avec téléportation (`JEU-COMPLET.md` l.1049 ; reproche fait au chargement de Watch Dogs: Legion, étude [29]).
2. **Fait par programme** : un programme Blender à nous (`Tools/interieurs/blender/`, qui réutilise en lecture `Tools/ville_neuve/blender/commun.py` et `textures.py`) fabrique la coque de chaque type et ses variantes, et écrit les repères ; les petits objets viennent du gratuit du projet (City Streets) et de la liste de la session ressources (§10, règle des achats). **Packs du créateur** (`D:\Hot Point\Assette`, règle du créateur relayée le 06/11 : on les utilise, on les découpe, on les recolore ; jamais de `.rar`, de fichier texte de pack ni de recherche de provenance ; inventaire `Saved/Claude/Ressources/ASSETTE-inventaire.md`) : `Content/QAPoliceStation` (pièces de construction et mobilier de bureau gris : commissariat, bureaux, banque, recolorés au style A) et `Content/CityStreets` (78 maillages d'intérieurs, petits objets) ; le style A prime sur leurs couleurs. Depuis le 07/11, quatre packs de plus meublent les commerces, la banque et le yacht (§2 bis).
3. **Une façade ouverte par la carte** : carte-tm3 perce porte, vitrine et porte de service d'après `Ouvertures.csv`, et pose le verre.
4. **Un acteur « intérieur » par lieu** (C++, `Source/HotPoint/Ville/Interieurs/`) porte maillages, lumières, battants, rideau, volumes « dedans » et réverbération ; identique sur chaque machine, chargé seulement de près chez le client (le serveur charge tout). **Un gestionnaire unique répliqué** (modèle de la casse, `AHotPointCasseReseau`) garde l'état des portes, rideaux, lumières et vitrines ; chaque intérieur lit cet état quand il se charge. Les objets de jeu des autres sessions sont posés par le serveur à nos repères.
5. **Payer les intérieurs seulement de près** : chargement à 120 m chez le client, affichage et lumières jusqu'à 70 m, hors des maillages vus de loin (HLOD) (C11, C12), avec au moins 90 images/s de moyenne et 75 au pire 1 % (choix du créateur).
6. **Navigation** : le maillage de la ville (TM3f) couvre l'intérieur ; portes hors navigation ; un policier IA entre et sort (critère de `JEU-COMPLET.md` l.821).
7. **Intérieur témoin** (si Q2 = A) : le bar-tabac est d'abord construit sur notre carte d'essai `Content/Interieurs/L_Interieurs_Essai.umap` (une rue, un trottoir, la façade percée, un maillage de navigation), car il n'a encore ni place sur la ville neuve (TM3h) ni navigation (TM3f) ; il passe sur la ville neuve dès que la carte place les bars-tabacs.

## 2 bis. Les packs du 07/11, lieu par lieu

Message de la coordinatrice (07/11) : packs du créateur copiés dans `Content` : `StorePropsCollection` (supérette : rayons, frigos, caisses, comptoirs, mobilier de cuisine et de bureau, réserve, outils, environ 120 produits), `ModularBank` (la banque entière), `Vendors_And_Customers` (animations de gérant et de clients, comptoir, tabourets, tables, plats), `BankHeistBundlePack` (porte de chambre forte, alarme, caméra, liasses, chariot, grille) et `ATM_Cashmachines` (distributeurs : session distributeurs, dehors). Règle du créateur pour ses packs (inchangée, 07/11) : on les utilise, on les découpe, on les recolore ; jamais de `.rar`, de fichier texte de pack, de lien ni de recherche de provenance.

**Méthode** :
1. **La coque reste à nous** (sol, murs, plafond, comptoirs sur mesure, lambris : maillage Blender au style A), **sauf la banque et le commissariat** : le kit `ModularBank` a tout l'intérieur de la banque (murs `SM_Wall*`, sols `SM_Floor1`, `2`, plafonds `SM_Ceiling`, `SM_WoodCeiling1`, `2`, colonnes `SM_Column*`, `SM_Arc`, escaliers `SM_Stairs1` à `3`, portes `SM_Wall_Lobby_Doors`, `SM_Wall_Doors1`, `2`, toilettes ; session banque, 07/11) et `QAPoliceStation` les pièces du commissariat (§2) : leur coque est assemblée de pièces du pack par le même programme (lignes de `Mobilier_Interieurs.csv`), en prenant la carte du pack `ModularBank/Level/BankBuild` comme **modèle d'assemblage, pas comme copie** ; **le mobilier vient des packs**, posé par programme : `disposition.py` (`PACKS`) dit quel objet prend la place de quelle boîte du plan ; `ecrire_donnees.py` écrit `Data/Interieurs/Mobilier_Interieurs.csv` (§3), que lit l'acteur « intérieur ». Les boîtes du plan restent la référence des tailles (vérificateur, navigation, rendu Blender).
2. **Tailles réelles** (tour d'Unreal) : un script Python de l'éditeur lit chaque maillage choisi (boîte englobante, pivot, face avant, triangles, Nanite) et écrit `Data/Interieurs/Tailles_Objets.csv` ; le vérificateur compare à la place (10 cm de jeu au plus) ; on corrige le plan, **jamais l'objet** (aucune déformation d'une chaise ou d'un rayon). Le programme Blender n'exporte alors plus ces boîtes dans la coque.
3. **Couleurs du style A** : matière de remplacement par emplacement (nos matières `TM3i_*`, faites dans `Content/Interieurs/Materiaux`) ; les textures d'un pack ne restent que sur les produits, après contrôle.
4. **Aucune marque** (`GAME_DESIGN.md` §13) : chaque produit, logo ou texte d'un pack est regardé sur photo au tour d'Unreal avant d'être posé. Les panneaux en anglais de `ModularBank` (`MI_Signs*` : « Accounting », « Director », « Queue », « WC »…) sont remplacés par nos panneaux en français ; son logo (`SM_Bank_Logo`, `T_BankLogos_*`) n'est gardé que s'il n'est celui d'aucune vraie banque.
5. **Miroir** (S11) : seule la coque est retournée (échelle −1 sur Y de son maillage) ; les objets des packs sont posés d'après leurs lignes, positions et lacets déjà en miroir, et **jamais retournés** (sinon leurs étiquettes se liraient à l'envers). Un objet non symétrique (comptoir en L) aura une ligne par variante.
6. **Ni la logique ni les lumières des packs ne sont reprises** (lumières : les 63 lumières à ombres de la carte `BankBuild` font tomber le jeu de 123 à 12 images/s, mesure du 07/11, L9) : leurs Blueprints (`BP_VaultDoor`, `BP_Alarm`, `BP_SecurityCamera`, `BP_DoorGate`, `BP_HackingArea`, `BP_Gas`, `BP_GameMode`, `BP_PlayerCharacter`, `BP_HUD`…) ne sont pas posés : chez nous le serveur décide (gestionnaire répliqué, S2) ; on prend leurs maillages, matières, sons et effets.
7. **Coût** : un même objet répété dans un intérieur (tabourets, chaises, rayons) est un seul composant à instances ; le coût se mesure au témoin (C9 : 90 et 75 images/s).
8. **Rien qui a l'air d'un butin sans en être un** (carte vivante, rappel de la session banque du 07/11 : rien de posé ne doit être inutile) : pas de lingots ni de tableaux dans la banque ; tableaux seulement à la villa (le tableau volable de L17), lingots seulement au coffre du yacht (L26), liasses seulement là où elles sont du butin (session argent-sac).
9. **Exclus** : `SM_Forklift` (un véhicule ; le transpalette à main `SM_ManualForklift` reste permis) ; `SM_Ashtray` et `SM_Cigarette` (aucune cigarette consommée) ; `SM_Beer` et `SM_Wine` dans les cafés et bars-tabacs (ni alcool consommé ; décisions du créateur relayées par la session commerces le 06/11 ; pour la supérette, l'avis de la session commerces) ; le lance-roquettes (`SM_RocketLauncher_GunCase`) à l'armurerie. Les animations de `Vendors_And_Customers` (squelette du mannequin UE4) sont aux sessions pnj-civils et commerces, qui les reciblent ; nos repères `COMPTOIR`, `CLIENT_n`, `FILE_1`, `TABLE_ASSIETTE` sont leurs places. `SM_CigarettePackage1` et `_2` : seulement si leurs paquets n'ont aucune marque ; sinon nos cartouches sans marque (Blender) restent.

| Lieu | Objets des packs (sous `/Game/`) | Ce qui manque encore |
| --- | --- | --- |
| L1 Supérette, L6 boutique de station, L8 hypermarché | `StorePropsCollection` : rayons `SM_Shelving1` à `8`, comptoirs `SM_Counter_2` à `5`, caisse `SM_CashRegister`, frigos `SM_Refrigerator1` à `3`, congélateurs `SM_StoreFreezer1`, `2`, `SM_Freezer3`, `4`, produits de `GroceryPack`, réserve `SM_WarehouseShelfSingle`, `SM_WarehouseShelfDouble`, cartons `SM_SmallBox1` à `4`, bureau `SM_OfficeTable`, `SM_OfficeChair`, `SM_Locker`, caméras `SM_CCTV_Camera` | portique de sortie de l'hypermarché (Blender) ; étiquettes des produits à contrôler |
| L2 Café, L3 Bar-tabac | `Vendors_And_Customers` : `StaticMesh_BarStool`, `StaticMesh_Bar_Table`, `StaticMesh_Chair`, `StaticMesh_KitchenTable_Small` ; `StorePropsCollection` : `SM_Table1`, `SM_Chair1` à `3`, `SM_Stool1`, `2`, banquette `SM_BenchChair`, percolateur `SM_CoffeeMachine`, tasses `SM_Cup1`, `SM_CashRegister`, `SM_CCTV_Camera`, suspensions `SM_PendantLamp` (recolorées en laiton) ; étui `SM_Pistol_GunCase` (`ModernGunsBundle`) pour `ARME_GERANT` | suspensions en laiton du style « Midi » (à défaut : `SM_PendantLamp` recolorée) |
| L4 Pharmacie | `StorePropsCollection` : rayons `SM_Shelving*` et comptoirs `SM_Counter_*` repeints en blanc et vert, cartons `SM_SmallBox1` à `4` (boîtes de soins sans marque), `SM_CashRegister`, `SM_CCTV_Camera` (pied de la caméra tournante), réserve `SM_WarehouseShelfSingle` | détecteur de mouvement à voyant rouge (petit maillage Blender à nous) ; croix générique en façade (carte-tm3) |
| L5 Boulangerie, snack | `SM_Bread1`, `SM_Bread2`, `SM_Baguette`, vitrine réfrigérée `SM_CounterFreezer`, `SM_Display1` ; snack : `StaticMesh_Burger`, `StaticMesh_PizzaSlice`, `StaticMesh_Plate`, tables `StaticMesh_KitchenTable_*` | four du fournil (décor Blender) |
| L7 Restaurant rapide | `StaticMesh_CashierCounter`, ustensiles de `Vendors_And_Customers` (`StaticMesh_FryingPan`, `StaticMesh_Wok`, `StaticMesh_BigPot_*`) | friteuse, menus lumineux (Blender) |
| L9, L11, L12 Banque, agence, banque internationale | `ModularBank` : la coque entière (méthode 1) ; mur des guichets à barreaux, numérotés 1 et 2 (`SM_Lobby_Wall1`, `SM_LobbyWall2`, `SM_Lobby_Railing` ; `SM_Large_Table1`, `2` sont des tables de réunion : bureau du directeur), cordons de file `SM_Rope_Border*`, `SM_Sofa`, `SM_Coffee_Table`, `SM_Carpet`, bureau du directeur (`SM_File_Cabinet_Drawer` : le tiroir au code, session banque), portes (maillages de `BP_Doors_Small`) ; façade `SM_Ext_*` (15 pièces) au choix des sessions carte-tm3 et banque ; `BankHeistBundlePack` : grille `SM_FenceDoor` dans `SM_FenceDoorFramme` (`GRILLE_AVANT`), maillage de l'alarme ; pièces de `QAPoliceStation` déjà retenues (L9) ; **ni lingots ni tableaux** (méthode 8) | panneaux en français (à nous : les textures `T_Director_D`, `T_Vault_D`, `T_Queue_D`… et `MI_Signs*` du pack sont en anglais) |
| L10 Salle des coffres | porte du coffre : **la porte ronde à roue `SM_VaultDoor` dans `SM_WallDoorVault`** (décidé avec la session banque le 07/11, TB1 B19, commit 96f469ee) (`BankHeistBundlePack` : 3,1 × 2,5 m, 6 000 triangles, lisible de loin, « la porte ronde qui pivote »), recolorée dans le métal sombre et le laiton de la banque ; autre choix : `SM_Safe_Doors` dans `SM_Safe_Frame` (`ModularBank` : 3,4 × 3,1 m et cadre de 6 × 3,7 m, 25 000 triangles, juste sous le plafond de 3,90 m) ; coffres : `SM_Vault_Box` est un mur de 3 × 3 m d'environ 30 petits coffres d'une seule pièce : les 6 coffres de jeu sont 6 cases avec une petite porte à part devant (session banque) ; `SM_VaultTable` ; pas de lingots (méthode 8) ; liasses de `ModularBank` (`SM_Money_Pack1`…) seulement comme butin (session argent-sac) | boîtier à code, perceuse (déjà demandés par la session banque) |
| L13 Bijouterie | `SM_Display1`, `SM_PendantDisplay2`, `ModularBank` `SM_Display` (vitrines à éclairer) | présentoirs à bijoux (fichier des demandes) |
| L14 Armurerie | `SM_StorageShelvingWeapon` (`QAPoliceStation`), étuis `SM_*_GunCase` (`ModernGunsBundle`), comptoir vitré `SM_Display1` | rien de sûr avant les photos |
| L16 Maison, L17 Villa | cuisine `SM_Table1`, `SM_Chair1` ; villa : `SM_Sofa`, `SM_Coffee_Table`, `SM_Vase1`, `SM_Vase2`, `SM_Carpet` (`ModularBank`) ; le tableau volable (8 kg) : un seul de `SM_Painting1` à `5`, repeint en tableau inventé | lit, buffet, canapé de maison (fichier des demandes, V1) |
| L18 Entrepôt | `SM_WarehouseShelfDouble`, `SM_WarehouseShelfSingle`, `SM_SmallBox1` à `4`, `SM_ManualForklift`, palettes `SM_WoodenPallet` (`CityStreets`), bureau du gardien `SM_OfficeTable`, `SM_OfficeChair` | rien |
| L19 Planque | établi `SM_MetalTable`, `SM_Toolbox`, `SM_StepLadder` | rien |
| L26 Yacht | `SM_Sofa`, `SM_Coffee_Table`, `SM_Vase1`, `SM_Vase2`, `SM_Carpet` (pas de tableau : méthode 8) ; les 3 caisses de lingots : `SM_Gold_Box1`, `SM_Gold_Box2` | boiseries vernies, petit bar, coffre de yacht (fichier des demandes) |
| L28 Garage | `SM_MetalTable`, `SM_Toolbox`, `SM_Wrench`, `SM_Tire1`, `SM_StepLadder` | pont élévateur, cabine de peinture (fichier des demandes) |
| L20 à L25 Commissariat | `QAPoliceStation`, déjà retenu (§2), installé et vérifié par la session commissariat le 07/11 (915 objets, 16 textures repeintes : drapeaux tricolores, « POLICE », plaques en français, « SORTIE », marques effacées ; T08c E18) : vestiaire `BP_LockerRooms`, armoire `BP_StorageShelvingWeapon_section`, cellules `BP_Cell` et `BP_DoorCell` (on en prend les maillages, méthode 6) ; pièges : `SM_BoxBigC` a un « С » cyrillique dans son nom (le charger par le registre), `SM_Rubik_sCube` devient `SM_CubeCasseTete` | rien de neuf |

**Tour d'Unreal du 07/11** (§11) : tailles réelles relevées ; seuls 5 objets gardés au bar-tabac (tabourets, caisse, percolateur, caméra, étui de l'arme), le reste trop grand pour sa place (§10, décisions). **Avant, le 07/11, sans Unreal** : le bar-tabac témoin avait ses **21 objets de pack** à la place de leurs boîtes (3 tabourets, 3 tables, 6 chaises, percolateur, caisse, bureau, 4 suspensions, caméra, étui de l'arme du gérant) ; `Mobilier_Interieurs.csv` écrit ; le vérificateur contrôle que chaque maillage est dans `Content` (§11). Reste au tour d'Unreal : tailles réelles, photos de contrôle (marques, couleurs), matières de remplacement, pose par l'acteur.

## 3. Échange avec les autres sessions

- **Repère commun** (accord avec la fouille le 06/11, repris par le commissariat) : origine au **centre du lieu** (position de `Lieux_VilleNeuve.csv`), **x vers la façade avant** (le lieu « regarde » sa route, `lacet_deg`), **y vers la droite en regardant la rue depuis l'intérieur**, z vers le haut (repère d'Unreal), en mètres. Exemple : une porte à `y = +3,0` sur la face `AVANT` est à 3 m à droite du centre pour qui sort du lieu, donc à 3 m à **gauche** pour qui regarde la façade depuis le trottoir.
- **`Data/Interieurs/Interieurs.csv`** (à nous) : une ligne par type et variante : `type`, `variante`, `longueur_m`, `largeur_m`, `hauteur_sous_plafond_m`, `style`, `maillage` (chemin dans `Content/Interieurs`), `vague`, `distance_affichage_m`, `lumieres`, `lumiere_ombre` (0 ou 1).
- **`Data/Interieurs/Lieux_Interieurs.csv`** (à nous, lu par carte-tm3) : `lieu`, `type_lieu`, `carte`, `miroir` (1 : variante en miroir, échelle −1 sur Y du maillage de la coque, S11 ; le mobilier des packs n'est jamais retourné, §2 bis), `maillage`.
- **`Data/Interieurs/Ouvertures.csv`** (à nous, lu par carte-tm3) : **une ligne par lieu et par ouverture, miroir appliqué** (06/11, comme les repères) : `lieu`, `type_lieu`, `ouverture` (nom), `genre` (`PORTE_AVANT`, `VITRINE`, `PORTE_SERVICE`, `RIDEAU`, `PORTE_GARAGE`), `face` (`AVANT` = +x, `ARRIERE` = −x, `DROITE` = +y, `GAUCHE` = −y, dans le repère commun), `centre_m` (milieu de l'ouverture le long de sa face : y pour `AVANT` et `ARRIERE`, x pour `DROITE` et `GAUCHE`), `largeur_m`, `hauteur_m`, `allege_m`, `verre` (0 ou 1). Ces fichiers (et `Mobilier_Interieurs.csv`, ci-dessous) sont écrits par `Tools/interieurs/ecrire_donnees.py` depuis les plans, jamais à la main.
- **`Data/Interieurs/Reperes_Interieurs.csv`** (à nous, lu par les autres sessions) : une ligne par lieu et par repère, variante et miroir appliqués : `lieu` (`Name` de `Lieux_VilleNeuve.csv`), `type_lieu`, `nom`, `x_m`, `y_m`, `z_m`, `lacet_deg`, `notes`. Noms : ceux des sessions qui les lisent (accords ci-dessous) : commerces (L1 à L8), banque (L9 à L12), commissariat (L20 à L25), et les objectifs de la fouille (`CAISSE`, `COFFRE`, `RESERVE`, `COFFRE_BUREAU`, `PORTE`). 1,5 m libres devant chaque objectif (portée E de 2 m dans un cône de 40° ; objectif gris de 0,8 × 0,6 × 1,0 m, hypothèse de la fouille).
- **`Data/Interieurs/Volumes_Interieurs.csv`** (à nous, lu par la fouille) : `carte`, `lieu`, `type_lieu`, `boite`, `x_m`, `y_m`, `z_m`, `longueur_m`, `largeur_m`, `hauteur_m`, `lacet_deg`, `dedans` (1 ou 0) (`x_m`, `y_m` : milieu de la boîte dans le repère du lieu ; **`z_m` : son sol**, elle monte jusqu'à `z_m + hauteur_m`, comme les lieux et le mobilier ; `longueur_m` le long de son lacet, `largeur_m` en travers ; accord avec la fouille, 07/11), seulement pour les lieux dont le « dedans » n'est pas la boîte simple de la fouille (longueur × largeur × hauteur du type, `Data/TypesLieux.csv` de la fouille, prise de `batiments.py` `LIEUX` : commerces 4,6 m, maison 6,0 m, entrepôt 11 m, banque 16 m, commissariat 13 m, planque 3,6 m). Quand un lieu a des lignes ici, **seules les boîtes à `dedans` = 1 sont « dedans »** ; les boîtes à 0 sont des zones nommées qui ne comptent pas comme « dedans » (le hall du commissariat si le créateur prend A ou B à la question 5.3 de la session commissariat ; 1 s'il prend C). Les noms de boîtes servent aussi de zones aux autres sessions (banque : `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES`). La colonne `carte` sert aussi à la boîte grise du commissariat sur le quartier (J2) : couloir réservé et vestiaire « dedans » ; le hall à `dedans` = 0 (réponse 5.3 A du créateur, 06/11 : hall public) ; boîte de 30 × 20 m, cour de 30 × 12 m derrière (jamais listée) ; tailles des pièces données par la session commissariat.
- **`Data/Interieurs/Mobilier_Interieurs.csv`** (à nous, lu par notre acteur « intérieur », 07/11) : `lieu`, `type_lieu`, `objet` (nom de la place dans le plan), `maillage` (chemin `/Game/…` d'un pack), `x_m`, `y_m`, `z_m` (milieu du bas de la place), `lacet_deg` (face avant de l'objet), `place_dx_m`, `place_dy_m`, `place_dz_m` (taille de la place, axes du lieu), `matiere` (matière du style A qui remplace celle du pack ; vide : celle du pack), `notes` (autre choix). Miroir appliqué aux positions et aux lacets, jamais à l'objet. **`Data/Interieurs/Tailles_Objets.csv`** (à nous, écrit au tour d'Unreal par un script de l'éditeur) : `maillage`, taille réelle, pivot, face avant, triangles, Nanite, `marque_verifiee` (0 ou 1).
- **Accords du 06/11** :
  - **fouille** : repère commun et les deux fichiers (`TASKS/T06a-lieux-fouille-butin.md`, Partage, E11, E16) ; elle ne lit que les lignes dont le `nom` est un objectif ; hauteur par défaut d'un lieu : celle de son type (`Data/TypesLieux.csv`).
  - **commerces** (D6, 06/11) : noms communs à tous les petits commerces : `COMPTOIR` (place du gérant, face à l'entrée), `CAISSE`, `BOUTON_ALARME` (sous le comptoir, côté gérant), `PRESENTOIR_1..4` (un par aliment acheté, à portée de main du client : on y achète et on y vole à l'étalage), `CLIENT_1`, `CLIENT_2` (au comptoir), `FILE_1`, `PORTE_ENTREE`, `PORTE_SERVICE`, `BUREAU`, `COFFRE_BUREAU`, `RIDEAU`, `PANNEAU` (horaires, sur la porte) ; 1 gérant, 2 clients au comptoir et 1 en file ; en plus selon le type : L1 à L8.
  - **banque** (D7, 06/11) : noms de L9 à L12 (`GUICHET`, `CAISSE_GUICHET`, `PLACE_GUICHETIER`, `BOUTON_ALARME`, `PLACE_CLIENT`, `GARDE_n`, `CAMERA_*`, `PORTE_AVANT`, `GRILLE_AVANT`, `PORTE_PRIVEE`, `BUREAU_DIRECTEUR`, `PORTE_COFFRES`, `BOITIER_CODE`, `COFFRE_INDIVIDUEL_n`, `PORTE_SERVICE`, `LECTEUR_BADGE`, `ACCUEIL`, `COFFRET_ELECTRIQUE`) ; volumes `ZONE_HALL`, `ZONE_PRIVEE`, `ZONE_COFFRES` ; détail : note partagée `banque-demandes.md`, fiche `TASKS/TB1-banque.md` B19, B22, B23.
  - **arrestation** (06/11, fiche T08a P1 à P3) : le fourgon finit à `ARRIVEE_FOURGON` ; peine finie : sortie à `SORTIE_PRISONNIER` (hall) par la porte réservée, sens cellules → hall ; après un sauvetage : sortie par la porte du bloc, côté cour.
  - **distributeurs** (06/11) : rien dans les intérieurs.
  - **carte-tm3** (06/11) : d'accord sur le principe de D1 à D5 et sur le repère commun ; travail après l'essai du créateur de 19 h (note partagée `carte-demandes-recues.md`).
  - **commissariat** : positions de `COMMISSARIAT_1` lues dans nos repères (une seule source) ; noms : `COMPTOIR_ACCUEIL`, `AGENT_ACCUEIL`, `PORTE_RESERVEE_POLICE`, `CAMERA_COULOIR`, `REAPPARITION_POLICE_1..10`, `ARMOIRE_MUNITIONS`, `PORTE_VESTIAIRE_COUR`, `PLACE_VOITURE_1..10`, `CELLULE_1..5`, `PORTE_BLOC`, `POINT_PIRATAGE_BLOC`, `ARRIVEE_FOURGON`, `SORTIE_PRISONNIER`, `SCELLES`, `PORTE_SCELLES_ARRIERE`, `CAMERA_SCELLES_1..3`, `AFFICHAGE_SCELLES`, `PLACE_REPARATION` ; son `Data/Commissariat_Points.csv` garde les réglages par nom et la boîte grise du quartier.
- **Pose** : `construire.py` (carte-tm3) pose un acteur « intérieur » à la position et au lacet de chaque lieu (`Lieux_VilleNeuve.csv` ; `Reperes_VilleNeuve.csv` pour station, restaurant, concession), avec son type et sa variante, « chargé par zone » dans la partition « Interieurs », hors HLOD (étude §5). `Tools/interieurs/verifier.py` refuse (rouge) un intérieur plus grand que l'emprise de son lieu, avant toute construction.

### Demandes aux autres sessions (suivi)

| N° | Quoi | À qui | Envoyée | Réponse |
| --- | --- | --- | --- | --- |
| D1 | Lire `Ouvertures.csv` et percer les façades des lieux ; poser le verre | carte-tm3 | 06/11 | accord de principe (06/11) ; travail ⏳ |
| D2 | Poser l'acteur « intérieur » de chaque lieu (partition « Interieurs », hors HLOD) | carte-tm3 | 06/11 | accord de principe (06/11) ; travail ⏳ |
| D3 | Yacht à quai seulement : porte de 1,10 × 2,20 m du salon sur le pont des banquettes, superstructure vide sur 8 m de ce côté (L26) ; le pont latéral de 0,5 m ne sert pas (chemin par le pont des banquettes) | carte-tm3 | 06/11 | accord de principe (06/11) ; travail ⏳ |
| D4 | Commissariat : réserver la cour de 30 × 12 m et la percer côté rue ; restaurant rapide : bornes devant les baies (L7) ; vues de jour et de nuit des vitrines dans `photos.py` (S4) | carte-tm3 | 06/11 | cour ✅ (commit 67c34ab2, 06/11) ; bornes et vues ⏳ |
| D5 | Navigation de la ville (TM3f) passant par les portes des lieux, agent de 34 cm et 1,80 m (C15) | carte-tm3 | 06/11 | accord de principe (06/11) ; travail ⏳ |
| D6 | Liste de ce qu'il faut dans chaque commerce (objets, places du gérant et des clients, caméras) | commerces | 06/11 | ✅ 06/11 (§3, L1 à L8) |
| D7 | Liste pour la banque, l'agence, la banque internationale | banque | 06/11 | ✅ 06/11 (§3, L9 à L12) |
| D8 | Sortie du prisonnier libéré par le hall (exception du serveur à la porte réservée) ; `ARRIVEE_FOURGON`, `SORTIE_PRISONNIER` | commissariat, arrestation | 06/11 | ✅ 06/11 (commissariat T08c E12 ; arrestation T08a P1 à P3) |
| D9 | `JEU-COMPLET.md` l.811-822 : vagues complétées (S12) et session « interieurs » au lieu de carte-tm3 ; `Source/HotPoint/Ville/Interieurs` dans les `CHEMINS` | coordinatrice | 06/11 (note partagée `interieurs-TM3i.md`) | ✅ 06/11 (`JEU-COMPLET.md` mis à jour, `CHEMINS`) |
| D10 | Un événement de tir dans `Core/` (tireur, départ, arrivée du tir) pour briser les vitrines (S4) | Ibrahim, par le créateur | 06/11 (au créateur) | remplacée le 07/11 : le tir et les coups appellent `FrapperVitre` de la casse (TM3e, « Vitres cassables » §9) |
| D18 | Nos vitrines intérieures dans le catalogue de la casse : la casse lit `Data/Interieurs/Vitres_Interieurs.csv` (ligne `VITRE_VITRINE`) | casse (TM3e) | 07/11 (note partagée) | ⏳ |
| D12 | Couvertures, arme du gérant, fuite et riposte : chances et armes du gérant, repères `COUVERTURE_n` et `ARME_GERANT` dans chaque commerce (S13) | commerces | 06/11 | ✅ 06/11 (`ARME_GERANT` partout ; 2 couvertures au moins par commerce, une par allée dans la grande surface ; fuite d'accord) |
| D13 | Même chose pour la banque : couvertures des gardes et des guichetiers, riposte (S13) | banque | 06/11 | ✅ 06/11 (guichetiers jamais armés ; couvertures des gardes et des joueurs ; fuite des clients par l'avant) |
| D14 | Pharmacie et dispositifs (07/11) : `RAYON` objectif de fouille ; pour un lieu à intérieur, positions des dispositifs de `Data/Dispositifs.csv` lues par nom dans `Reperes_Interieurs.csv` (une seule source, comme le commissariat ; colonne `repere`) : `CAMERA`, `CAMERA_TOURNANTE`, `DETECTEUR`, `LASER_n`, `PORTE_RESERVE`, `BOITIER_CODE`, `COFFRET_ELECTRIQUE`, `BOITIER_LIGNE` | fouille (T06a) | 07/11 | ✅ 07/11 (`RAYON` : fouille E23 ; noms tels quels, colonne `repere` de `Data/Dispositifs.csv`, vide = coordonnées de la fouille pour les lieux gris ; T06a E21 et « Les données ») |
| D15 | `JEU-COMPLET.md` l.821-826 : TM3i-2 reçoit la pharmacie (lieu de soins, décision du créateur du 07/11), la boulangerie et le snack (S12), retirés de TM3i-4 | coordinatrice | 07/11 | ✅ 07/11 (commit fc0e996) |
| D16 | Police IA dans les bâtiments (S14) : ouvrir les portes (`AHotPointPorte`), monter les escaliers, entrer pièce par pièce, sur le maillage de navigation de TM3f | Ibrahim, par le créateur (dit à la coordinatrice) | 07/11 | ⏳ |
| D17 | Pour chaque bâtiment : position de sa porte d'entrée et son type (profil) ; choix des 4 immeubles de bureaux vitrés (2 affaires, 1 centre, 1 zone commerciale), avec cage d'escalier et toit accessible ; portes à percer d'après `Ouvertures.csv` | carte-tm3 | 07/11 (note partagée `interieurs-TM3i.md`) | ✅ 07/11 (commit f129e2b) : `Data/VilleNeuve/Batiments_VilleNeuve.csv`, 699 bâtiments (`usage`, `rdc` : BOUTIQUE 354, MAISON 145, HALL 135, LIEU 47, ENTREPOT 16, PARKING 2 ; place, lacet de la façade, taille, niveaux, `porte_x_m`, `porte_y_m`, `porte_lacet_deg`) ; tours `TOUR_BUREAUX_1` (Centre), `_2` (Commerces), `_3`, `_4` (Affaires) de 30 × 24 m sur 11 niveaux, édicule d'escalier sur le toit (repère `TOUR_BUREAUX_n_TOIT`, z 44,1 m) ; `PARKING_1` et `_2` déjà ouverts (rampes) : pas d'intérieur ; nous perçons les portes dans `Ouvertures.csv` dès que le kit du bâtiment existe |
| D11 | Ajouter `Content/Interieurs` à la cuisson (maillages chargés par chemin depuis `Interieurs.csv`) | coordinatrice | 06/11 | ✅ 06/11 (`Config/DefaultGame.ini`, `+DirectoriesToAlwaysCook=(Path="/Game/Interieurs")`, commit 32fa0521 ; `Data/` part déjà dans le paquet) |

## 4. Règles communes à tous les intérieurs

- **Gabarits** (C5) : les emprises de la carte quand elles existent ; pour les nouveaux types, des surfaces réelles françaises (étude §4). À la première personne, rien d'étroit : passages de C3, portes de C2, plafond de C1.
- **Sorties** (C6) : au moins 2 dans chaque commerce et grand lieu (porte de devant, porte de service) ; seules les pièces privées (bureau, réserve, salle du coffre, cellule) n'ont qu'une porte.
- **Zones** (C8) : un avant public vu de la rue, un arrière privé lisible par le décor (porte « Privé », sol différent).
- **Le comptoir face à la vitrine** : de la rue, on voit la caisse et la personne derrière (S5).
- **Lumière** : allumé quand c'est ouvert, veilleuse quand c'est fermé (S3, décision 6) ; ouvert ou fermé se lit de la rue (lumière, rideau), comme la bijouterie de Jailbreak (étude [37]).
- **Aucune marque ni enseigne réelle**, aucun symbole religieux ou politique ; produits aux couleurs inventées ; `GAME_DESIGN.md` §13.
- **Style** : celui choisi sur croquis (Q1), accordé à la ville, aux personnages et aux voitures (`STYLE.md` §1, §3) ; bleu et orange réservés aux camps (`STYLE.md` §4).
- **Le serveur décide** de tout état qui change ; un client ne peut rien ouvrir de loin ni passer à travers un mur ou le verre.
- **Grimper, s'accroupir, ramper** (`GAME_DESIGN.md` §3, décision du créateur du 07/11) : un joueur passe par-dessus un comptoir (1,05 m) ou un présentoir bas (obstacles jusqu'à 2,5 m) ; les policiers IA ne grimpent ni ne rampent : **chaque comptoir garde son passage à son bout** (chemin principal de 2,00 m, C3, contrôlé par `verifier.py`), et aucune sortie ne s'atteint seulement en grimpant. Un joueur accroupi derrière un comptoir est à couvert (S13).
- **Menacer l'employé** (`GAME_DESIGN.md` §4, 07/11) : dans chaque lieu à employé, `COMPTOIR` est à **8 m au plus de l'entrée et vu depuis elle** (yeux du bandit à 1,65 m, torse de l'employé à 1,40 m), contrôlé par `verifier.py` (bar-tabac : 7,0 m). Menacé 6 s, l'employé donne la clé ou le code de la réserve (pharmacie) ou du coffre : repères `PORTE_RESERVE`, `BOITIER_CODE`, `COFFRE_BUREAU`. Réponse du créateur du 07/11 à la contradiction relevée ce jour-là (« Vrai criminel gagne », `GAME_DESIGN.md` §4) : menacer est un braquage (`BRAQUAGE_GERANT`) ; l'employé peut être frappé, blessé ou tué, et blessé ou tué avant 6 s il ne donne ni clé ni code. Nos plans n'en changent pas : sa couverture et sa fuite restent (S13).
- **Dispositifs de surveillance** (`GAME_DESIGN.md` §4, 07/11 ; `Docs/Propositions/Dispositifs-de-surveillance.md`) : chaque dispositif d'un lieu a son repère chez nous : `CAMERA` (fixe), `CAMERA_TOURNANTE` (balaie 90° en 8 s), `DETECTEUR` (cône de 90° sur 8 m, voyant rouge visible, limité à sa pièce par des murs pleins), `LASER_n` (hauteur notée : on passe accroupi ou en rampant), `PORTE_RESERVE` et `BOITIER_CODE` (porte à code), `COFFRET_ELECTRIQUE` (dehors, sur la façade arrière : il coupe caméras, lasers et détecteurs), `BOITIER_LIGNE` (dehors, gros lieux : coupé, il retarde l'alerte ; fouille E21) ; délais et parades : `Data/Dispositifs.csv` (session fouille, D14). Nombres par lieu : supérette 1, pharmacie 3, armurerie 4, bijouterie 5, hypermarché 3, entrepôt 3, banque 7, banque internationale 8, yacht 7.
- **Se cacher** (07/11) : arbres, buissons, conteneurs et bennes sont dehors ; aucune cachette dans les intérieurs (la cabine d'essayage de L15 ne cache que le changement de tenue).

## 5. Les intérieurs, un par un

Pour chaque lieu : **Dedans**, **Bandit**, **Police**, **PNJ**, **Voit et entend**, **Si ça rate**, **Chiffres**, **Place**, **Liens**, **Essais propres**. Ce qu'on y vole, les montants, les réactions du gérant, les alarmes : fiches des sessions commerces, banque, commissariat, fouille (`JEU-COMPLET.md` §3, §4) ; ici, l'espace qui les rend possibles. Les essais communs (§9) valent pour tous ; « comme Lx » reprend tout le champ de Lx.

### L1 — Supérette (vague 2)
- **Dedans** : entrée vitrée ; 3 rayons parallèles à la vitrine ; frigos au fond ; comptoir et caisse près de l'entrée, face à la rue ; réserve et bureau (coffre) au fond ; porte de service à l'arrière ou sur le côté.
- **Bandit** : force la caisse (ouvert) ou crochète la porte de service (fermé), passe par la réserve vers le coffre ; sort par l'une des deux portes ; achète à manger aux heures d'ouverture (fonction de jeu : session commerces).
- **Police** : voit la caisse depuis la rue ; entre par l'avant, peut tenir la sortie de service.
- **PNJ** : caissier ou caissière ; 2 clients au comptoir et 1 en file (session commerces) ; le gérant fuit par la porte de service (décision 4).
- **Repères** (commerces) : les noms communs (§3) + `RESERVE` (point de fouille) ; présentoirs : canette, croissant, barre, sandwich ; pas de caméra.
- **Voit et entend** : rayons de produits inventés, néons ; carillon de porte (TS3) ; réverbération de petite salle (S9).
- **Si ça rate** : bandit coincé entre les rayons → chaque rayon se contourne par les deux bouts, passages de C3 ; un policier IA bloqué → l'essai de navigation est rouge.
- **Chiffres** : C1 (3,40 m), C2, C3, C5 (emprise 12 × 8 m), C6.
- **Place** : `SUPERETTE_1` à `_6` (COMMERCES ×3, CITE ×2, VILLAS ×1).
- **Liens** : fouille (objectifs), commerces (gérant, horaires, acheter), piste (`ALARME_LIEU`, `TEMOIN`), argent-sac (butin).
- **Essais propres** : un policier IA entre par l'avant et sort par la porte de service ; chaque point de la salle est à moins de C3 d'un passage.

### L2 — Café (le « bar » du plan) (vague 2)
- **Dedans** : salle, comptoir le long d'un mur, tables et tabourets ; bureau avec la recette au fond ; terrasse dehors (mobilier de la carte) ; porte de service.
- **Bandit** : ouvert, la caisse du comptoir ; fermé, le coffre du bureau (`JEU-COMPLET.md` §3) ; acheter à manger aux présentoirs.
- **Police** : voit le comptoir à travers la vitrine ; deux portes à tenir.
- **PNJ** : barman au comptoir, serveur (`CIVIL_14`) entre salle et terrasse, clients assis (Smart Objects, `JEU-COMPLET.md` §8).
- **Repères** (commerces) : les noms communs (§3) ; présentoirs : café, croissant, sandwich ; `TABLE_ASSIETTE` (repas mangé sur place) ; `TERRASSE_SORTIE` (passage du serveur vers la terrasse) ; pas de caméra.
- **Voit et entend** : un café : ni alcool ni cigarette consommés, aucune marque (décision du créateur relayée par la session commerces, 06/11) ; percolateur, tasses, sirops, lumière dorée, brouhaha (S9).
- **Si ça rate** : tables qui bloquent la course → couloir de 2,00 m (C3) entre l'entrée, le comptoir et la porte de service.
- **Chiffres** : C1, C2, C3, C5 (12 × 9 m, emprise des lieux `BAR` de carte-tm3, 08/11 ; avant : 10 × 7,5 m), C6.
- **Place** : **3 cafés** (décision du créateur relayée par la session commerces, 06/11) ; positions par carte-tm3 (TM3h).
- **Liens** : commerces, pnj-civils, piste, horaires.
- **Essais propres** : avec 4 clients assis, un policier IA traverse la salle sans les heurter.

### L3 — Bar-tabac (vague 2 ; intérieur témoin si Q2 = A)
- **Dedans** : celui des croquis : comptoir droit face à la vitrine, avec un passage de 2,00 m à son bout vers l'arrière ; présentoir de tabac et jeux à gratter derrière ; tables près de la vitrine ; bureau et coffre dans un coin, sa porte donnant derrière le comptoir ; porte de service vers la ruelle ; une caméra.
- **Bandit** : caisse (ouvert), coffre du bureau (fermé), stock de cartouches sans marque.
- **Police** : voit le comptoir et la caisse ; la caméra note la tenue (`CAMERA_LIEU`).
- **PNJ** : buraliste ; clients au comptoir et aux tables.
- **Repères** (commerces) : les noms communs (§3) + `STOCK` (derrière le comptoir, cartouches) + `CAMERA` (au plafond, vers le comptoir et l'entrée) + `CAMERA_ENTREE` (au-dessus de l'entrée, vers la rue) + `ENREGISTREUR` (dans le bureau) (session commerces, T06c O12, 06/11) ; ruban de police, fleurs et autocollant « vidéoprotection » : posés par la session commerces depuis `PORTE_ENTREE` ; présentoirs : café, canette, barre, sandwich ; `TERRASSE_SORTIE`.
- **Voit et entend** : le tabac ne se voit qu'en **cartouches sans marque** derrière le comptoir ; ni alcool ni cigarette consommés (décision du créateur relayée par la session commerces, 06/11) ; carotte de tabac en enseigne (forme seule, carte-tm3) ; carillon, brouhaha (S9).
- **Si ça rate** : bouton d'alarme à portée du bandit → derrière le comptoir, côté gérant (`BOUTON_ALARME`).
- **Chiffres** : C1, C2, C3, C5 (12 × 9 m murs compris, l'emprise de carte-tm3, 08/11 ; avant : 10 × 7,5 m), C6, C13 (allège 0,30 m). **Plan du 08/11** : ouvertures sur la façade avant et à l'arrière seulement (les côtés peuvent être mitoyens : plus de vitrine latérale, porte de service à l'arrière, derrière le comptoir) ; les 1,25 m de chaque bout de façade restent pleins (distributeurs muraux de carte-tm3, à 5,35 m du milieu) ; gérant à 7,6 m de l'entrée (menacer l'employé).
- **Place** : **4 bars-tabacs** (décision du créateur relayée par la session commerces, 06/11) ; TM3h.
- **Liens** : commerces (tabac, décision 4), piste (`CAMERA_LIEU`), distributeurs (un en façade possible).
- **Mobilier** (07/11) : 21 objets des packs à la place de leurs boîtes (§2 bis), `Mobilier_Interieurs.csv` ; dispositif : la caméra fixe (`CAMERA`), comme la supérette.
- **Essais propres** : toutes les mesures de S1 à S10 s'y font d'abord (intérieur témoin, Q2).

### L4 — Pharmacie, lieu de soins (vague 2 depuis le 07/11)
- **Pourquoi la vague 2** : décision du créateur du 07/11 (`GAME_DESIGN.md` §4 « La pharmacie, lieu de soins » : « il faudra créer un nouveau bâtiment, une pharmacie, où le soin pourra être trouvé ») : c'est là qu'un bandit trouve ses **soins** (pansements, autoinjecteurs, trousses, doses de relevage, `GAME_DESIGN.md` §6) ; la police se soigne à l'armoire du commissariat. Son mobilier est déjà dans les packs (§2 bis).
- **Dedans** : salle de vente (rayons bas devant, comptoir long à 2 postes, étagères derrière), **réserve fermée par une porte à code**, porte de service ; croix générique en façade (carte-tm3). Ouverte de 9 h à 20 h (lumière et rideau, S3).
- **Bandit** : **3 points de fouille** : `CAISSE` (100-200 pièces), `RAYON` (pansements, autoinjecteurs), `RESERVE` (trousses, doses). Ouverte : caisse et rayon, devant le pharmacien (menacé 6 s, il donne le code de la réserve) ; fermée : on crochète (petit lieu, pas d'alarme), réserve pleine ; stock refait après 15 min (session fouille).
- **Police** : comme L1 ; ne s'y sert pas. **PNJ** : pharmacien ou pharmacienne (témoin : il appelle la police s'il voit un délit), clients.
- **Dispositifs** (3) : `CAMERA_TOURNANTE` dans la salle ; le pharmacien-témoin (`COMPTOIR`) ; `DETECTEUR` dans la réserve (on passe accroupi, à 1,8 m/s au plus) avec `PORTE_RESERVE` et `BOITIER_CODE` ; `COFFRET_ELECTRIQUE` dehors (il coupe la caméra et le détecteur).
- **Repères** (commerces, fouille) : les noms communs (§3) + `RAYON`, `RESERVE`, `PORTE_RESERVE`, `BOITIER_CODE`, `CAMERA_TOURNANTE`, `DETECTEUR`, `COFFRET_ELECTRIQUE` ; un présentoir : pansements.
- **Voit et entend** : lumière blanche, propre ; boîtes sans marque aux couleurs inventées, **aucune drogue ni médicament réel** (`GAME_DESIGN.md` §13) ; carillon.
- **Si ça rate** : comme L1 ; le détecteur voit le bandit depuis la salle → son cône est limité à la réserve (murs pleins), contrôlé par le vérificateur quand le plan sera fait.
- **Chiffres** : C1, C2, C3, C5 (13 × 10 m murs compris, emprise de carte-tm3, 08/11), C6. **Place** : **3 pharmacies** (centre, cité, résidentiel : `GAME_DESIGN.md` §4) ; TM3h. **Liens** : commerces, fouille (`Butin.csv`, `Dispositifs.csv`), piste, soins.
- **Essais propres** : comme L1 ; un bandit accroupi traverse la réserve sans déclencher le détecteur, debout il le déclenche (le serveur décide) ; le code donné par le pharmacien menacé ouvre la porte de la réserve.

### L5 — Boulangerie et snack (vague 2 ; 2 plans du même gabarit)
- **Dedans** : boulangerie : vitrine réfrigérée et comptoir juste derrière la porte, fournil au fond ; snack : comptoir, cuisine au fond, quelques tables ; porte de service dans les deux. C'est aussi le modèle des **petits commerces des îlots** dont une vitrine sur dix est « ouverte » (`TASKS/TM3-fonctions-elements.md` l.80).
- **Bandit** : casse-vitrine ou caisse (20-80, `JEU-COMPLET.md` §3) ; acheter à manger (session commerces).
- **Police** : voit tout depuis la porte. **PNJ** : commerçant ou commerçante ; clients (noms communs).
- **Repères** (commerces) : les noms communs (§3) ; boulangerie : présentoirs café, croissant, sandwich, pizza (vitrine) ; snack : canette, sandwich, pizza, et `TABLE_ASSIETTE` ; pas de caméra.
- **Voit et entend** : pains et plats en vitrine ; four ou friteuse (son d'ambiance, S9).
- **Si ça rate** : 2 joueurs et le gérant bloqués → 2,00 m entre la porte et le comptoir (C3).
- **Chiffres** : C1, C2, C3, C5 (10 × 9 m murs compris, emprise de carte-tm3, 08/11 ; `SNACK_3` : baraque de plain-pied, 3,2 m sous le toit), C6. **Place** : **8 boulangeries et 3 snacks** (décision du créateur relayée par la session commerces, 06/11) ; îlots du centre et TM3h (carte-tm3). **Liens** : commerces (acheter à manger), piste.
- **Pourquoi la vague 2** : demande de la session commerces (06/11) : on achète à manger dès les premiers commerces.
- **Essais propres** : 2 joueurs et le gérant dans la boutique sans blocage.

### L6 — Boutique de la station-service (vague 4)
- **Dedans** : petite supérette ; comptoir face aux pompes.
- **Repères** (commerces) : les noms communs (§3) + `CAMERA` ; présentoirs : café, canette, barre, sandwich.
- **Bandit, Police, PNJ, Voit et entend, Si ça rate, Essais** : comme L1 (caissier ou caissière de station).
- **Chiffres** : C1, C2, C3, C5 (8 × 5 m), C6. **Place** : **2 stations** (décision du créateur relayée par la session commerces, 06/11) : `STATION` et une seconde placée par carte-tm3 (TM3h). **Liens** : commerces (V1, niveau 2), piste (`CAMERA_LIEU`).

### L7 — Restaurant rapide : cuisine et guichet (vague 4)
- **Dedans** : cuisine et comptoir derrière le **guichet du service au volant** (`batiments.py` l.1122 : 20 × 13 m, auvent existant) ; la salle est un décor vu par les grandes baies, sans client à pied (session commerces) ; porte de service.
- **Bandit** : force la caisse du guichet sans descendre de voiture (`JEU-COMPLET.md` §3).
- **Police** : voit la cuisine par les baies. **PNJ** : équipier au guichet ; clients en voiture dans la file ; l'équipier fuit par la porte de service.
- **Repères** (commerces) : `GUICHET` (fenêtre du drive, côté conducteur), `CAISSE`, `BOUTON_ALARME`, `PORTE_SERVICE` ; pas de présentoir (le menu se prend au guichet).
- **Voit et entend** : menus lumineux inventés, friteuse (S9).
- **Si ça rate** : une voiture entre dans la salle → bornes devant les baies (D4) ; guichet hors de portée → guichet à la hauteur d'une portière (C4).
- **Chiffres** : C1, C2, C4, C5. **Place** : `RESTAURANT`. **Liens** : commerces (V1, niveau 2), conduite.
- **Essais propres** : depuis le siège d'une voiture garée au guichet, le joueur atteint la caisse (portée E de 200 cm).

### L8 — Hypermarché : l'avant (vague 4)
- **Dedans** : seulement l'**avant** de la grande surface : ligne de caisses, accueil avec le coffre de la recette, 4 allées de rayons ; le fond reste fermé (mur de réserve).
- **Bandit** : accueil et caisses (`JEU-COMPLET.md` §3) ; plusieurs sorties.
- **Police** : un policier IA posté à l'entrée (décision 7) ; caméras. **PNJ** : caissiers, clients (dans le plafond de 60 civils, `JEU-COMPLET.md` §4).
- **Repères** (commerces) : `ACCUEIL`, `COFFRE_BUREAU` (recette), `CAISSE_1..4` (une caisse au bout de chaque allée), un ou deux `CLIENT` par caisse, `PRESENTOIR_1..4`, `PORTIQUE` (sortie), `POSTE_POLICIER` (entrée), `CAMERA_1..4`, `PORTE_SERVICE`.
- **Voit et entend** : grande salle claire, annonces de magasin (S9, réverbération de hall).
- **Si ça rate** : coût trop fort (grande salle, beaucoup de lumières) → C11, C12, puis le budget (90 et 75).
- **Chiffres** : C1, C3, C5 (largeur de la façade du bâtiment de la carte, profondeur des caisses, de l'accueil et de 4 allées), C6. **Place** : **3 grandes surfaces braquables** (décision du créateur relayée par la session commerces, 06/11). **Liens** : commerces, gardes (T07c).
- **Essais propres** : coût mesuré avec le nombre de clients de la session commerces.

### L9 — Banque : hall et guichets (vague 3)
- **Dedans** : entrée par une double porte vitrée (sas **décoratif**, rien qui bloque), grille la nuit ; hall avec 2 guichets vitrés ; porte « Réservé au personnel » (`PORTE_PRIVEE`, pas fermée à clé) vers le bureau du directeur et le couloir **coudé** de la salle des coffres ; porte de service fermée à clé la nuit, toujours ouvrable de l'intérieur ; sortie de secours ; coffret électrique dehors, sur la façade arrière (session banque).
- **Bandit** : aucun point de fouille dans le hall : les 6 points de `BANQUE_1` sont les 6 coffres individuels de la salle des coffres (L10) ; tiroir du bureau du directeur (objet de la banque).
- **Police** : **6 gardes, tous dans le hall** (le créateur veut au moins 4 vigiles, 07/11, relayé par la session banque ; avant : 4 gardes, 06/11) : `GARDE_1` et `GARDE_2` policiers IA postés, `GARDE_3` à `GARDE_6` vigiles, face à l'entrée et aux guichets ; voit le hall de la rue. **PNJ** : 2 guichetiers, 3 clients ; vide la nuit (comme la banque de GTA V, étude [8]).
- **Banque fournie par le créateur** (arrivée le 07/11 : `Content/ModularBank`, `Content/BankHeistBundlePack`) : on l'intègre seulement (règle de ses packs) ; son kit fait la coque et le mobilier de L9 à L12 (§2 bis, méthode 1), assemblé par notre programme sur le modèle de sa carte `BankBuild`, avec **les mêmes repères** (session banque, 07/11, `TASKS/TB1-banque.md` B19) ; ni lingots ni tableaux ; panneaux refaits en français. Le plan détaillé de L9 et L10 se fait après les photos du tour d'Unreal. **Taille : la banque entière** (réponse du créateur à QB9, 07/11 : « Entière », relayée par la session banque) : L9 et L10 suivent le plan de la carte modèle `BankBuild` (44,3 × 40,6 m sur 24 m, 1 838 objets, 149 maillages différents, aucun avec Nanite : photos et mesures de la session banque, `Saved/Claude/Banque/photos/`), avec les repères de la session banque posés dans ce plan (guichets 1 et 2, bureau du directeur, couloir, salle des coffres, `GARDE_1` à `GARDE_6`, zones) ; carte-tm3 agrandit le terrain de `BANQUE_1` à environ 45 × 42 m (demande de la session banque), ce qui permet au vérificateur d'accepter l'intérieur. **Condition : 90 images/s de moyenne et 75 au pire 1 %** (C9) ; méthode pour la tenir : un composant à instances par maillage (149 au lieu de 1 838 objets), Nanite activé sur les maillages du pack (`FMeshNaniteSettings::bEnabled`, `E\Source\Runtime\Engine\Classes\Engine\EngineTypes.h` l.3280-3286 ; `UStaticMesh::NaniteSettings`, `Classes\Engine\StaticMesh.h` l.746 ; réglage du maillage, permis par la règle des packs), l'intérieur chargé à 120 m seulement (C12), la façade dans les maillages vus de loin de la carte ; mesure avec `mesurer_fps.py`. Si elle ne tient pas, on le dit à la session banque, qui en reparle au créateur. **Mesure du 07/11** (tour d'Unreal, `Tools/interieurs/unreal/mesurer_banque.py`, `BankBuild` chargée en mémoire à `BANQUE_1` dans `L_VilleNeuve`, 3440 × 1440, sans rien enregistrer ; `Saved/Claude/TM3i/unreal/fps_banque*.txt`) : ville seule au même endroit **127** images/s de moyenne et **105** au pire 1 % ; banque telle que livrée **12 et 9** dedans, **42 et 39** dans la rue : la carte du pack a **63 lumières, toutes avec ombres** (dont un 2e soleil) ; ces lumières éteintes : **123 et 107** dedans, **116 et 106** dehors, soit à peine plus que la ville seule, sans Nanite ni instances. **Décision** : la condition 90/75 tient ; **aucune lumière du pack n'est reprise** (ni ses lumières ni son soleil) ; la banque est éclairée par les nôtres, sans ombre, coupées à 60-70 m (C11, C12) ; les instances et Nanite restent en réserve. **Pose des repères** : règles de pose de la session banque par pièce du pack (`TASKS/TB1-banque.md` B19, « Où poser les repères dans le plan de `BankBuild` », 07/11 : guichets 1 et 2 du mur `SM_Lobby_Wall*`, file des cordons, gardes, porte privée, bureau au panneau du directeur, porte ronde à la place de `SM_Safe_Frame`, boîtier à 1 m à droite et 1,4 m du sol, 6 cases du mur de coffres entre 1,0 et 1,6 m, porte de service, coffret dehors à 3 m, 2 caméras, zones, 11 couvertures) ; **une seule lecture du pack** : au tour d'Unreal, un script de l'éditeur écrit la liste des objets de `BankBuild` (maillage, position, lacet, taille) dans `Saved/Claude/TM3i/bankbuild_objets.csv` ; un plan Python (`disposition.py`, `banque()`) en tire la coque (lignes de `Mobilier_Interieurs.csv`) et applique ces règles pour écrire les repères ; le vérificateur contrôle chemins, objectifs et couvertures ; la session banque relit les positions. Enseigne : « BANK » (choix du créateur relayé par la session banque) ; panneaux intérieurs en français. Pièces déjà là (`Content/QAPoliceStation`, session banque) : `BP_WallWindowInnerA/B` (cloisons vitrées des guichets), `BP_DoorSteel` (porte de service, et porte de la salle des coffres en attendant mieux), `SM_ButtonEmergency` (bouton d'alarme), `SM_CCTV` (caméras) ; la porte ronde et les coffres sont maintenant dans les packs (L10) ; le boîtier à code et la perceuse restent demandés à la session ressources.
- **Repères** (banque) : `PORTE_AVANT`, `GRILLE_AVANT`, `GUICHET` ×2, `CAISSE_GUICHET` ×2, `PLACE_GUICHETIER` ×2, `BOUTON_ALARME` ×2, `PLACE_CLIENT` ×3, `GARDE_1` à `GARDE_6`, `CAMERA_HALL`, `PORTE_PRIVEE`, `BUREAU_DIRECTEUR`, `PORTE_SERVICE`, `COFFRET_ELECTRIQUE` ; volumes `ZONE_HALL`, `ZONE_PRIVEE`.
- **Voit et entend** : version chic du style A (marbre clair, laiton) ; réverbération de hall.
- **Si ça rate** : la salle des coffres vue de la rue → couloir coudé ; il laisse aussi à la police le temps d'entrer pendant le perçage (session banque).
- **Chiffres** : C1 (hauteurs de `BankBuild`, mesurées au tour d'Unreal ; 3,90 m au moins), C2, C3, C5 (44,3 × 40,6 m, plan de `BankBuild`, QB9 du créateur, 07/11 ; avant : 20 × 15 m), C6 (3 sorties). **Place** : `BANQUE_1` (CENTRE), terrain agrandi par carte-tm3. **Liens** : banque (TB1), piste (`CAMERA_LIEU`, `VU_VIGILE`, `TRACEUR_SAC`).
- **Essais propres** : le garde posté voit l'entrée et les guichets ; de la rue, la salle des coffres est invisible ; la porte de service s'ouvre toujours de l'intérieur.

### L10 — Banque : salle des coffres (vague 3)
- **Dedans** : porte de chambre forte avec boîtier à code, mur de 6 coffres individuels ; une seule entrée (pièce privée).
- **Bandit** : perce la porte (160 s, choix du créateur transmis par la session banque) puis ouvre les coffres (durées : session banque).
- **Police** : entre par le couloir ; aucune règle ne permet d'enfermer un joueur : la porte reste ouverte une fois forcée, jusqu'à la recharge.
- **PNJ** : aucun.
- **Repères** (banque) : `PORTE_COFFRES`, `BOITIER_CODE`, `CAMERA_COFFRES`, `COFFRE_INDIVIDUEL_1..6` ; volume `ZONE_COFFRES`.
- **Voit et entend** : la porte ronde qui pivote ; perceuse, alarme (session banque, TS3).
- **Si ça rate** : la porte se referme sur un joueur → le serveur ne referme jamais une porte occupée (S2).
- **Chiffres** : C1, C2, C5. **Place** : derrière le hall de `BANQUE_1`. **Liens** : banque, argent-sac (sacs).
- **Essais propres** : porte forcée vue ouverte par l'autre joueur et par un joueur arrivé après.

### L11 — Agence bancaire (vague 4 ; le créateur a dit oui aux 2 agences, en V1, 06/11)
- **Dedans** : petit hall, 1 guichet, bureau, porte du coffre avec boîtier, 3 coffres, porte de service, coffret électrique ; distributeurs en façade (dehors).
- **Bandit** : les 3 coffres. **Police** : pas de garde ; une caméra. **PNJ** : 1 guichetier, 2 clients.
- **Repères** (banque) : `GUICHET`, `CAISSE_GUICHET`, `PLACE_GUICHETIER`, `PLACE_CLIENT` ×2, `CAMERA_HALL`, `BUREAU_DIRECTEUR`, `PORTE_COFFRES`, `BOITIER_CODE`, `COFFRE_INDIVIDUEL_1..3`, `PORTE_SERVICE`, `COFFRET_ELECTRIQUE`.
- **Voit et entend, Si ça rate, Essais** : comme L9, en petit.
- **Chiffres** : C1, C2, C3, C5 (10 × 9 m), C6. **Place** : 2 agences, COMMERCES et RESIDENTIEL (session banque ; positions par carte-tm3). **Liens** : banque.

### L12 — Banque internationale : rez-de-chaussée (vague 4)
- **Dedans** : hall, accueil, ascenseurs fermés (décor), couloir de service, bureau, salle du coffre (porte avec boîtier, 8 coffres) ; porte de service à lecteur de badge (`JEU-COMPLET.md` §3) ; coffret électrique.
- **Bandit** : vole le badge sur un civil (grands coups), passe la porte de service, va au coffre.
- **Police** : 2 gardes postés (décision 7) ; 4 caméras. **PNJ** : 1 employé à l'accueil, 3 clients.
- **Repères** (banque) : `ACCUEIL`, `PLACE_CLIENT` ×3, `GARDE_1`, `GARDE_2`, `CAMERA_HALL_1`, `CAMERA_HALL_2`, `CAMERA_COULOIR`, `CAMERA_COFFRES`, `PORTE_SERVICE`, `LECTEUR_BADGE`, `COFFRET_ELECTRIQUE`, `BUREAU_DIRECTEUR`, `PORTE_COFFRES`, `BOITIER_CODE`, `COFFRE_INDIVIDUEL_1..8`.
- **Voit et entend** : hall haut et vitré, réverbération de hall.
- **Si ça rate** : badge refusé → la porte reste fermée, alarme seulement si forcée (session banque).
- **Chiffres** : C1, C2, C3, C5 (30 × 25 m), C6 (3 sorties). **Place** : `BANQUE_INTERNATIONALE_1` (AFFAIRES). **Liens** : banque, grands coups, piste.
- **Essais propres** : la porte de service refuse un joueur sans badge (client tricheur compris).

### L13 — Bijouterie (vague 3)
- **Dedans** : vitrines basses au centre et le long des murs, comptoir, petit coffre au fond, porte de service, sas d'entrée.
- **Bandit** : casse-vitrine (Maj + E 3 s) ou porte (10 s) (`JEU-COMPLET.md` §3).
- **Police** : voit les vitrines de la rue ; caméras. **PNJ** : bijoutier ou bijoutière.
- **Voit et entend** : vitrines éclairées, version chic du style ; verre qui se brise (TS3).
- **Si ça rate** : vitrines qui gênent la fuite → passages de C3 tout autour.
- **Chiffres** : C1, C2, C3, C5 (10 × 8 m), C6. **Place** : `BIJOUTERIE_1` (CENTRE), `_2` (AFFAIRES). **Liens** : fouille, piste (`TRACEUR_SAC`), casse (effet de verre, modèle de TM3e).
- **Essais propres** : une vitrine cassée est vue cassée par tous, puis réparée à la recharge.

### L14 — Armurerie (vague 3)
- **Dedans** : comptoir avec vitre de protection, râteliers d'armes derrière (Modern Guns Bundle, aucune marque), présentoir de munitions, réserve, porte de service.
- **Bandit** : `Butin.csv` l.10-15 (armes, munitions).
- **Police** : voit le comptoir de la rue, entre par l'avant. **PNJ** : armurier derrière sa vitre.
- **Voit et entend** : râteliers éclairés ; réverbération de petite salle.
- **Si ça rate** : comme L1.
- **Chiffres** : C1, C2, C3, C5 (10 × 6 m), C6. **Place** : `ARMURERIE_1` à `_3`. **Liens** : fouille, armes (2 au plus), piste.
- **Essais propres** : comme L1.

### L15 — Boutique de tenues (vague 4)
- **Dedans** : portants, 2 cabines d'essayage, miroir, comptoir ; Binco et Discount Store de GTA V partagent un même intérieur (étude [86]).
- **Bandit** : change de tenue dans une cabine (`GAME_DESIGN.md` §4 point 5 ; +1/3 de barre d'oubli, `JEU-COMPLET.md` §3) : la cabine cache le joueur pendant le changement.
- **Police** : rien de spécial ; voit la salle de la rue, pas l'intérieur des cabines.
- **PNJ** : vendeur ou vendeuse (`JEU-COMPLET.md` §3).
- **Voit et entend** : vitrine de mannequins, musique douce (S9).
- **Si ça rate** : un policier voit le changement → la cabine bloque la vue (rideau opaque, collision de vue).
- **Chiffres** : C1, C2, C3, C5 (12 × 8 m), C6. **Place** : `BOUTIQUE_1`. **Liens** : argent-sac (achats, V1), piste (tenue signalée).
- **Essais propres** : un policier IA dans la salle ne voit pas le joueur dans une cabine fermée.

### L16 — Maison (vague 4)
- **Dedans** : entrée, séjour et cuisine, une chambre ; porte d'entrée et porte du jardin ; rez-de-chaussée seulement.
- **Bandit** : 3 points de fouille (`Lieux_VilleNeuve.csv`) ; crocheter (E 6 s) ou forcer (Maj + E 2 s).
- **Police** : voit par les fenêtres du rez-de-chaussée. **PNJ** : voisins dehors (témoins), personne dedans.
- **Voit et entend** : meubles du style ; lampe allumée la nuit (S3).
- **Si ça rate** : comme L1 (deux portes, passages de C3).
- **Chiffres** : C1 (2,80 m), C2, C3, C5 (10 × 8 m), C6. **Place** : `MAISON_1` à `_4`. **Liens** : fouille, piste (`TEMOIN`).
- **Essais propres** : comme L1.

### L17 — Villa du collectionneur : salon et chambre (vague 4)
- **Dedans** : salon avec le tableau inventé (8 kg, à deux mains), chambre avec un coffre (`TASKS/TM3-fonctions-elements.md` l.305-309) ; 2 caméras (TMF l.306).
- **Bandit** : décroche le tableau, le porte à deux mains vers une voiture ; ouvre le coffre.
- **Police** : un gardien (policier IA posté, décision 7). **PNJ** : aucun.
- **Voit et entend** : version chic du style ; alarme (session grands coups).
- **Si ça rate** : le tableau ne passe pas une porte → portes de C2 (1,40 m pour celle du salon).
- **Chiffres** : C1, C2, C3, C5, C6. **Place** : `MAISON_5` (VILLAS). **Liens** : grands coups, argent-sac (porter à deux mains), piste.
- **Essais propres** : le tableau porté passe du salon à la rue sans bloquer.

### L18 — Entrepôt et bureau du port (vague 4)
- **Dedans** : hangar à racks de palettes et cartons, bureau vitré du gardien, porte basculante, porte de service.
- **Bandit** : 5 points de fouille (`JEU-COMPLET.md` §3), le manifeste du cargo.
- **Police** : gardien posté (policier IA). **PNJ** : aucun.
- **Voit et entend** : grand volume sombre, néons hauts ; réverbération de hangar (S9).
- **Si ça rate** : racks qui cachent tout → la police voit le long des allées (S5).
- **Chiffres** : C1 (8,0 m), C2, C3, C5 (30 × 20 m), C6. **Place** : `ENTREPOT_1`, `_2` (PORT). **Liens** : fouille, grands coups, piste.
- **Essais propres** : un garde posté au bureau voit les allées principales.

### L19 — Planque (vague 2)
- **Dedans** : garage simple avec une porte basculante pour **une** voiture (comme une planque à un garage de GTA San Andreas, étude [91]) et une porte à pied ; la mise à l'abri s'y fait (10 s sans être vu, `GAME_DESIGN.md` §10).
- **Bandit** : entre à pied ou en voiture, ferme la porte (E), met à l'abri ; réserve de planque (argent-sac).
- **Police** : peut entrer (une planque n'est pas invincible, `GAME_DESIGN.md` l.152) ; « sans être vu » = aucun policier n'a de vue sur le bandit (S5).
- **PNJ** : aucun.
- **Voit et entend** : établi, lampe ; porte basculante (TS3).
- **Si ça rate** : la police voit par la porte ouverte → le bandit la ferme lui-même (E) ; un policier peut la rouvrir (pas de fermeture automatique).
- **Chiffres** : C1, C2 (porte de garage), C5 (8 × 8 m). **Place** : `PLANQUE_1` à `_6`. **Liens** : arrestation (mise à l'abri, T08a), argent-sac (réserve), piste (dernier point chaud).
- **Essais propres** : une voiture entre et ressort ; la mise à l'abri est refusée si un policier voit le bandit par la porte.

### L20 — Commissariat : hall et couloir (vague 1)
- **Besoins de la session commissariat** (06/11, `TASKS/T08c-commissariat.md` E1 à E16) : hall public, comptoir et agent d'accueil, porte « Réservé à la police » vers le couloir, caméra dans le couloir ; en V1, le total des scellés affiché au comptoir.
- **Dedans** : hall d'environ 120 m² (C5), comptoir, bancs ; porte réservée (zone privée, C8) vers un couloir qui mène au vestiaire, aux cellules et aux scellés ; rez-de-chaussée seulement.
- **Bandit** : entre dans le hall (lieu public, comme l'accueil du commissariat de GTA V, étude [10] ; « dehors » pour la règle de l'arme, réponse 5.3 A du créateur) ; il peut braquer l'agent d'accueil, qui lui ouvre alors la porte réservée (5.8 A) ; au-delà de la porte réservée, il est un intrus vu par la caméra du couloir (`CAMERA_LIEU`). Un **prisonnier libéré** sort des cellules **par le hall** (`T08c` E12) : le serveur le laisse passer la porte réservée dans ce sens-là (D8).
- **Police** : traverse librement ; part en voiture par le vestiaire et la cour (L21).
- **PNJ** : agent d'accueil (pack Modular_Police), immobile ; braqué, il ouvre la porte réservée (5.8 A).
- **Voit et entend** : enseigne « POLICE » (déjà posée) ; style choisi avec des touches de D (Q1).
- **Si ça rate** : bandits qui campent le hall → la police réapparaît au vestiaire, qui sort sur la cour.
- **Chiffres** : C1 (3,00 m), C2, C5, C8. **Place** : `COMMISSARIAT_1` (COMMERCES) ; porte du hall à percer (D1). **Liens** : commissariat (T08c), arrestation (sortie du prisonnier), piste.
- **Essais propres** : la porte réservée refuse un bandit (client tricheur compris), **sauf quand l'agent d'accueil braqué l'ouvre** (réponse 5.8 A du créateur, 06/11 ; le serveur décide, le code du commissariat commande la porte) ; elle laisse sortir un prisonnier libéré ; un bandit derrière elle est vu par la caméra.

### L21 — Commissariat : vestiaire et armoire (vague 1)
- **Dedans** : **10 points de réapparition** (un par place de police, `GAME_DESIGN.md` §3), casiers, armoire à munitions, **porte directe sur la cour** (session commissariat).
- **Police** : réapparaît (30 s, `JEU-COMPLET.md` §3), se réarme, sort sur la cour. **Bandit** : n'entre pas (porte réservée). **PNJ** : aucun.
- **Voit et entend** : casiers, néons ; porte qui claque (TS3).
- **Si ça rate** : deux policiers réapparaissent au même point → 10 points distincts.
- **Chiffres** : C1, C2, C5. **Liens** : commissariat, armes, conduite.
- **Essais propres** : les 10 points sont sur le sol navigable, sans se chevaucher ; un policier atteint une voiture de la cour en passant une seule porte.

### L22 — Commissariat : cour et départ des voitures (vague 1)
- **Faite par carte-tm3** (commit 67c34ab2, 06/11) : cour de 30 × 12 m contre le mur latéral nord-est de `COMMISSARIAT_1` ; repères dans `Data/VilleNeuve/Reperes_VilleNeuve.csv` : `COMMISSARIAT_1_COUR`, `_COUR_ENTREE`, `_COUR_MUR_BATIMENT` (milieu du mur du bâtiment dans la cour : notre `PORTE_VESTIAIRE_COUR` s'y place) et `_PLACE_1` à `_PLACE_10` (places de 2,6 × 5,2 m). **Source unique** : `ecrire_donnees.py` recopie ces positions dans `Reperes_Interieurs.csv` sous les noms `PLACE_VOITURE_1` à `_10`, converties dans le repère du lieu (x = (P − centre) · avant, y = (P − centre) · droite, avec avant = (cos lacet, sin lacet) et droite = (−sin lacet, cos lacet) dans le repère de la carte) ; jamais calculées à part.
- **Dedans** : cour **ouverte sur la rue, sans portail** (réponse 5.2 A du créateur, 06/11), de 30 × 12 m (session commissariat), **10 places** de 3 m de large ; murs bas ; barrières Vauban déjà posées ; arrivée du fourgon (`ARRIVEE_FOURGON`, V1).
- **Police** : prend une voiture et sort directement sur la rue. **Bandit** : la cour est dehors ; en V1, un allié y pirate la porte du bloc des cellules (L23). **PNJ** : aucun.
- **Voit et entend** : voitures de police alignées ; dehors (pas de réverbération).
- **Si ça rate** : une voiture garée bloque les autres → chaque place sort directement sur l'allée.
- **Chiffres** : C2 (la plus large carrosserie sort sans toucher), C5. **Place** : derrière le bâtiment (D4). **Liens** : commissariat, conduite, arrestation (fourgon).
- **Pourquoi la vague 1** : le commissariat du J2 a besoin du départ des voitures (`JEU-COMPLET.md` §3, ligne « Commissariat » ; décision 5).
- **Essais propres** : 10 voitures garées, chacune sort sans en déplacer une autre.

### L23 — Commissariat : cellules (vague 4)
- **Dedans** : bloc de **5 cellules à barreaux** (une par bandit), couloir ; **porte de bloc** donnant sur la cour, qu'un allié pirate en 10 s (session commissariat).
- **Bandit** : arrive en cellule par un fondu depuis le fourgon (`ARRIVEE_FOURGON`, dans la cour) ; en cellule 90 s au plus (`GAME_DESIGN.md` §9) ; peine finie, il sort au hall (`SORTIE_PRISONNIER`, L20) ; après un sauvetage, les libérés sortent par la porte du bloc, côté cour (fiche T08a P1 à P3). **Police** : peut garder la porte du bloc ; voit dans les cellules. **PNJ** : aucun.
- **Voit et entend** : barreaux, minuteur (interface d'Ibrahim) ; alarme du piratage.
- **Si ça rate** : piratage interrompu → la barre repart de zéro (session commissariat).
- **Chiffres** : C1, C2, C5. **Liens** : prison (T08d, V1), arrestation, commissariat.
- **Essais propres** : la porte du bloc s'atteint depuis la cour ; un joueur en cellule voit le couloir.

### L24 — Commissariat : salle des scellés (vague 4)
- **Dedans** : au fond, racks et casiers ; **porte arrière blindée** (crochetage 15 s, pas de forçage) ; **3 caméras** ; la police réapparaît à quelques mètres (TMF l.300). Objets (08/11) : boîtes de scellés `SM_Evidence_Box_1` à `_5` (corps et couvercle) et sachets `SM_Evidence_Package_1` à `_3` du pack `Content/Crime_Scenes` (catalogue `Saved/Claude/Ressources/Packs_0811/Crime_Scenes.md`), sur les racks du poste de police ; aucun cadavre ni sac mortuaire dans nos intérieurs (ils restent aux scènes de crime des sessions commerces et piste).
- **Bandit** : entre par la porte arrière, reprend le butin saisi (grand coup, niveau 9).
- **Police** : alarme de tout le commissariat ; arrive par le couloir. **PNJ** : aucun.
- **Voit et entend** : sacs et caisses étiquetés (inventés) ; alarme (TS3).
- **Si ça rate** : crochetage vu par une caméra → alarme (session commissariat).
- **Chiffres** : C1, C2, C5, C6 (deux accès : couloir et porte arrière). **Liens** : grands coups, argent-sac (plafond de 5 000), piste.
- **Essais propres** : la porte arrière refuse un forçage ; les 3 caméras couvrent toute la salle.

### L25 — Commissariat : place de réparation dans la cour (vague 4)
- **Dedans** : une place marquée dans la cour (L22) ; réparer prend 30 s (`JEU-COMPLET.md` §3), comme le garage de GTA V où l'on répare en entrant (étude [88]).
- **Police** : y gare sa voiture abîmée et attend. **Bandit** : n'y gagne rien. **PNJ** : aucun.
- **Voit et entend** : marquage au sol, outils ; bruit d'atelier (TS3).
- **Si ça rate** : une voiture y reste garée → la place se libère quand la voiture repart.
- **Chiffres** : C2, C5. **Liens** : commissariat (V1), T02h (moteur cassé). La fourrière s'ajoute ici seulement si le créateur répond oui à la question de la session commissariat.
- **Essais propres** : une voiture de police abîmée est réparée en 30 s, vue réparée par l'autre joueur.

### L26 — Yacht : salon et coffre (vague 1)
- **Dedans** : un salon de **8 × 4,6 m, 2,4 m sous plafond**, dans la superstructure du yacht à quai, du côté des banquettes, au niveau du pont principal (mesure du modèle : superstructure de 18,6 × 5,2 m, deux niveaux) ; le coffre (3 caisses de lingots, `YACHT_QUAI`) ; une porte de 1,10 m sur le pont des banquettes. GTA Online a aussi un salon et une passerelle de commandement où l'on entre (étude [90]).
- **Bandit** : discret, diversion ou en force (`TASKS/TM3-fonctions-elements.md` l.198-246).
- **Police** : un vigile et une caméra dans le salon (TMF l.205-207), policiers IA postés (décision 7). **PNJ** : le milliardaire (civil).
- **Voit et entend** : version chic du style (bois verni, lin) ; clapotis (S9).
- **Si ça rate** : la superstructure n'est pas vide → carte-tm3 fait une variante du modèle pour le yacht à quai (D3) ; le salon est notre maillage, posé dedans.
- **Chiffres** : C2, C5 (salon mesuré), C15 (2,4 m > 1,80 m de l'agent). **Place** : seulement le yacht à quai. Les yachts au mouillage (coffre de bord, V1 si le créateur dit oui) reprennent ce salon. **Liens** : grands coups (T06f), carte-tm3, piste.
- **Essais propres** : `verifier_yacht.py` (carte-tm3) étendu : on marche de la passerelle au coffre.

### L27 — Concession : salle d'exposition (vague 4)
- **Dedans** : hall vitré avec **1 voiture d'exposition** à traceur (`JEU-COMPLET.md` §3 ; carrosseries du projet, aucune voiture 3D faite ici), bureau du vendeur, grande porte de sortie ; la salle d'exposition de GTA Online s'ouvre à pied (étude [89]).
- **Bandit** : vole la voiture d'exposition et sort par la grande porte (traceur).
- **Police** : voit le hall de la rue ; signal du traceur (session piste). **PNJ** : vendeur ou vendeuse.
- **Voit et entend** : hall clair, sol brillant ; réverbération de hall.
- **Si ça rate** : la voiture ne passe pas la porte → C2 (la plus large carrosserie sort sans toucher).
- **Chiffres** : C1 (8,0 m), C2, C5. **Place** : `CONCESSION`. **Liens** : grands coups, conduite, carrosseries, piste (`TRACEUR_VOITURE`).
- **Essais propres** : la voiture d'exposition sort de la salle sans toucher.

### L28 — Garage (vague 4)
- **Dedans** : atelier avec pont élévateur, porte basculante, cabine de peinture ; on entre en voiture, comme à Los Santos Customs de GTA V (étude [88]).
- **Bandit** : repeindre (30 s), enlever un traceur (10 s) (`JEU-COMPLET.md` §3). **PNJ** : garagiste.
- **Police** : voit l'atelier par la porte ouverte ; dans GTA V, la porte ne s'ouvre pas si la police a vu le joueur (étude [88]) : la règle de chez nous passe par la piste (une description de voiture qui ne correspond plus, `GAME_DESIGN.md` §5).
- **Voit et entend** : outils, cabine éclairée ; pistolet à peinture (TS3).
- **Si ça rate** : la voiture ne passe pas → C2.
- **Chiffres** : C1 (8,0 m), C2, C5. **Place** : ACTIVITES (carte-tm3, TM3h). **Liens** : argent-sac (garage payant : question de la session argent-sac), piste.
- **Essais propres** : une voiture entre, est repeinte, ressort ; l'autre joueur voit la nouvelle couleur.

### Lieux sans intérieur, et pourquoi

| Lieu | Pourquoi pas d'intérieur |
| --- | --- |
| Église | Aucun vol ni cachette dedans (TMF l.359) ; elle ne fait que sonner |
| Porte-conteneurs et conteneurs | Le coup se joue sur le quai : on ouvre un conteneur (objet, TMF), pas un bâtiment |
| Yachts au mouillage | Même modèle que le yacht à quai : ils reprennent le salon de L26 si le créateur dit oui (V1) |
| Postes de secours, relais radio, château d'eau, grues | Le jeu s'y passe dehors (sauveteur, sabotage, guet) |
| Distributeurs de billets | Les 20 sont dehors, sur les façades ou les trottoirs (session distributeurs, 06/11) |
| Points d'extraction | Lieux dehors (port, plage, col, tunnel) |
| Étages des immeubles et des tours | Faux intérieurs derrière les fenêtres (S4) ; depuis le 07/11, le niveau d'entrée de chaque bâtiment a un intérieur en kit, et 4 immeubles de bureaux vitrés ont 2 plateaux et un toit accessible (S14) |

## 6. Les éléments de système

### S1 — Coques ouvertes et échange avec la carte
- **Quoi** : chaque lieu reçoit une façade percée et notre intérieur, au même endroit et au même lacet.
- **Comment** : format du §3 ; demandes D1, D2 (carte-tm3) ; `Tools/interieurs/verifier.py` contrôle avant toute construction que chaque intérieur, murs compris, tient dans l'emprise de son lieu et que ses ouvertures tombent sur une face extérieure.
- **Bandit, police, PNJ** : entrent par les ouvertures percées.
- **Voit et entend** : de vraies portes et vitrines au lieu des peintures.
- **Si ça rate** : intérieur plus grand que l'emprise → rouge ; carte-tm3 agrandit l'emprise ou nous prenons l'autre plan du type.
- **Essais** : relevé VERT de la carte (`Tools/ville_neuve/verifier.py`) avec les intérieurs ; aucun mur extérieur ne traverse un intérieur (tirs de contrôle).

### S2 — Portes, entrées et rideaux de fer
- **Quoi** : porte d'entrée, de service, de bureau, de chambre forte, de cellule, de garage, porte réservée, rideau de fer.
- **Comment** : battants portés par l'acteur intérieur ; état (fermée, ouverte, verrouillée) dans le gestionnaire unique répliqué ; réglages de `AHotPointPorte` (angle 100°, 0,6 s) ; rideau de fer à translation (`SM_Commercial_Shutters_*`) ; porte verrouillée quand le lieu est fermé (crocheter ou forcer : fouille).
- **Comment on ouvre** (C10) : la porte d'entrée d'un commerce ouvert s'ouvre seule à l'approche (joueur, PNJ, policier : la même règle que celle dont la navigation a besoin) ; fermé, verrouillée ; portes de service, bureaux, maisons : touche E ; portes réservées : refus du serveur selon le camp (exception : prisonnier libéré, L20).
- **Voit et entend** : rideau baissé = fermé (lisible de la rue) ; portes et rideau (TS3).
- **Si ça rate** : porte qui se referme sur quelqu'un → jamais fermée si un joueur ou un PNJ est dans son arc ; le rideau de fer ne baisse que s'il n'y a plus personne dedans, joueur ou gérant (règle de la session commerces) ; porte qui coupe la navigation → hors navigation (S6).
- **Chiffres** : C2, C10.
- **Essais** : état vu par l'autre joueur ; rattrapé par un joueur arrivé après ; client qui ouvre de loin ou une porte réservée : refusé.

### S3 — Éclairage intérieur, jour et nuit
- **Quoi** : chaque intérieur éclaire sa salle ; la nuit, il se voit de la rue quand c'est ouvert ; veilleuse quand c'est fermé.
- **Comment** : 2 à 4 lumières rectangulaires sans ombre par lieu, affichées jusqu'à 70 m avec fondu de 60 à 70 m (comme les maillages : un commerce ouvert ne paraît jamais éteint tant qu'on voit dedans) (C11, C12) ; plafonniers émissifs ; le paramètre `Nuit` et l'état « ouvert » répliqué choisissent plein ou veilleuse.
- **Voit** : flaques de lumière (croquis, bouton « Nuit »).
- **Si ça rate** : trop sombre la nuit → l'éclairage se règle dans `Interieurs.csv` d'après l'essai du créateur ; trop cher → C11, puis le budget (90 et 75).
- **Essais** : intensité lue à midi et à minuit sur chaque type ; coût mesuré de nuit avec tous les commerces ouverts.

### S4 — Vitrines vues de la rue, faux intérieurs des bâtiments fermés
- **Quoi** : vrai verre devant les vrais intérieurs ; faux intérieur (image en relief derrière la vitre) pour les rez-de-chaussée et fenêtres où l'on n'entre pas.
- **Comment** : une matière de verre translucide simple (C13) ; ailleurs, la fonction `InteriorCubemap` du moteur dans `M_VN_Vitres` (carte-tm3), avec nos cubemaps faites dans Blender ; sur les vrais lieux, une plaque de faux intérieur visible seulement au-delà de 60 m (C12).
- **Balles** (choix du créateur, 06/11 : « Elles se brisent ») : la balle traverse et la vitrine se brise ; elle est réparée à la recharge du lieu. Méthode : à chaque tir, le serveur teste aussi le segment du tir contre les boîtes des vitrines de l'intérieur ; touchée, la vitrine passe « brisée » dans le gestionnaire répliqué (effet de verre sur le modèle de la casse, TM3e) ; il faut pour cela un événement de tir dans `Core/` (tireur, départ, arrivée), demandé à Ibrahim par le créateur (D10).
- **Une seule règle avec la casse** (session casse, 07/11, `TASKS/TM3e-casse.md`, « Vitres cassables » §7 ; **décision de cette session**) : toutes nos vitres cassables entrent dans **le catalogue de la casse** : mêmes chiffres (ligne `VITRE_VITRINE` de `Data/VilleNeuve/Cassables.csv`), même effet d'éclats (fonction commune de la casse), même état répliqué et même retour que le mobilier (180 s, personne à moins de 100 m), cassées par les balles, les coups et les voitures (le tir et les coups appellent `FrapperVitre`, ce qui remplace D10). Les vitres de façade de nos lieux y entrent par carte-tm3 (`Vitres.csv`, D1) ; les vitrines intérieures (bijouterie, présentoirs vitrés) par un fichier à nous, `Data/Interieurs/Vitres_Interieurs.csv` (`carte`, `lieu`, `nom`, `x_m`, `y_m`, `z_m` dans la carte, `lacet_deg`, `longueur_m`, `largeur_m`, `hauteur_m`, `ligne` = `VITRE_VITRINE`), écrit par `ecrire_donnees.py` dès que le plan de la bijouterie existe (D18). Raison : une seule liste répliquée, déjà essayée sur 37 528 objets, sert aussi le joueur qui arrive en cours de partie ; nos intérieurs sont posés au chargement à la même place sur toutes les machines (condition de la casse). Référence : dans *GTA V*, les vitrines des magasins se brisent et reviennent à la remise en état du lieu.
- **Voit** : de la rue, l'intérieur réel de près, une image de loin ; aucun faux intérieur n'a de porte ni d'enseigne qui invite à entrer (reproche fait à Cyberpunk 2077, étude [25]).
- **Si ça rate** : faux intérieur pauvre (reproche fait à Sleeping Dogs, étude [32]) → une cubemap par type de pièce, dans notre style.
- **Essais** : vues de jour et de nuit (D4).

### S5 — La police voit dedans
- **Quoi** : un policier (humain ou IA) voit à travers le verre ; un bandit dedans voit dehors.
- **Comment** : le verre bloque le passage (Pawn, Vehicle) et ignore le canal de vue `ECC_Visibility` (C14) ; la vue de la police IA (`HotPointPolicierIA.cpp` l.279-290) passe sans changement ; les balles utilisent le même canal (`HotPointArmes.cpp` l.589) et traversent donc la vitrine, qui se brise (S4, choix du créateur).
- **Bandit** : sait qu'on le voit derrière une vitrine (comme dans Watch Dogs 2, étude [27]).
- **Si ça rate** : le verre bloque la vue → faille (bandit invisible) ; essai dédié.
- **Liens** : piste (`VU_POLICIER_IA`, `VU_POLICIER_HUMAIN`), planque (L19).
- **Essais** : un policier IA dans la rue repère un bandit derrière la vitrine d'une supérette ; à travers un mur plein, non.

### S6 — Navigation des PNJ et de la police dedans
- **Quoi** : un policier IA et un PNJ entrent, vont au comptoir, sortent par chaque porte.
- **Comment** : maillage de la ville (TM3f, D5) passant par nos portes ; agent de C15 ; portes hors navigation ; porte verrouillée : zone interdite (`NavArea_Null`) tant qu'elle est verrouillée ; arrière-boutique des commerces : aucune zone spéciale (les clients ne suivent que leurs points : porte, `FILE_1`, `CLIENT_1`, `CLIENT_2` ; le gérant suit `COMPTOIR` → `PORTE_SERVICE` → dehors ; un modificateur de navigation marquerait aussi le sol et pourrait rendre l'intérieur injoignable : session commerces et fouille T06a E13, 06/11).
- **Si ça rate** : IA bloquée à la porte → l'essai « un policier IA entre et sort » est rouge (critère du plan).
- **Essais** : pour chaque type, un policier IA va de la rue à chaque repère et ressort par chaque porte.

### S7 — Volume « dedans »
- **Quoi** : dedans, sortir une arme ne rend pas recherché (`GAME_DESIGN.md` l.298, T06b-1) ; zones privées ; planque.
- **Comment** : la fouille prend la boîte du lieu (taille de `Lieux.csv`, hauteur de son type dans `Data/TypesLieux.csv` ; `TASKS/JEU-fouille.md` l.273) ; nos boîtes de `Volumes_Interieurs.csv` (`dedans` = 1) la remplacent là où l'intérieur ne remplit pas l'emprise ou la dépasse en hauteur : commissariat (la cour est dehors), hypermarché (l'avant), banque internationale (rez-de-chaussée), entrepôt, garage et concession (8 m, C1), yacht (salon) ; Ibrahim branche `EstDehors` (T06b-1).
- **Essais** : arme sortie dans la supérette, pas recherché ; sur le trottoir, recherché (essai du plan, T06b-1).

### S8 — Repères des objets de jeu
- **Quoi** : `Reperes_Interieurs.csv` donne à chaque session la place de ses objets, dans le repère commun (§3).
- **Comment** : écrit par notre programme Blender avec la coque, jamais à la main ; contenu demandé aux sessions (D6, D7, D8).
- **Essais** : chaque repère est sur le sol navigable, hors des murs, atteignable depuis la porte, avec 1,5 m libres devant chaque objectif (`verifier.py`).

### S9 — Sons d'intérieur
- **Quoi** : réverbération par intérieur (petite salle, grand hall, hangar) et fond sonore (frigos, brouhaha) ; sons ponctuels par la session sons (TS3).
- **Sons des objets** (pack du créateur `Content/Interact_Sound_Effects`, 08/11 ; catalogue `Saved/Claude/Ressources/Packs_0811/Interact_Sound_Effects.md` ; on utilise les Sound Cue, pas les WAV) : portes `Doors/Door_1` à `Door_11` (Open, Close, Force ; **un numéro par type de porte**, gardé partout : porte vitrée d'entrée, porte de service, porte blindée ; choisi à l'écoute au tour d'Unreal), chaises `Chair_Sliding_1..4_Cue`, tables `Table_Moving_1..4_Cue`, placards et tiroirs `Cabinet_Door_Open/Close_n_Cue`, frigos `Refrigerator_Door_*`, `Refrigerator_Buzzing_1_Cue` (fond sonore de la supérette), caisse `Switch_n_Cue`, vaisselle `Dishes_*` (café). Joués par l'acteur intérieur quand le gestionnaire répliqué change une porte (S2) ; les sons des gestes des joueurs restent à la session sons (TS3).
- **Comment** : un `AAudioVolume` par intérieur (C16) ; sons libres ou calculés seulement.
- **Essais** : un même son joué dedans et dehors n'a pas la même réverbération.

### S10 — Coût en images par seconde
- **Quoi** : avec tous les intérieurs, la ville garde **au moins 90 images/s de moyenne et 75 au pire 1 %** (choix du créateur, 06/11 ; 97 et 84 aujourd'hui).
- **Comment** : distances (C12), hors HLOD, lumières (C11), mesure par `mesurer_fps.py` (carte-tm3) sur 3 points fixes (rue devant la banque de nuit, dans une supérette, vue lointaine sur plusieurs lieux), avec `r.GPUCsvStatsEnabled 1`, puis à 15 joueurs (T11).
- **Si ça rate** : au-delà du budget → moins de lumières, distances plus courtes, moins d'objets, puis « Lumen Lite » (`r.Lumen.FinalGatherMethod=0`) seulement avec l'accord du créateur, car il change toute la ville ; jamais moins de lieux. Un intérieur qui apparaît en retard (chargement) → la distance de chargement augmente.
- **Essais** : mesures avant et après chaque vague, de jour et de nuit.

### S11 — Variantes
- **Quoi** : les lieux d'un même type ne sont pas des copies.
- **Comment** (C7) : **un intérieur par type, recopié** à chaque lieu (décision du créateur relayée par la session commerces, 06/11), avec pour chaque lieu un tirage du programme : miroir gauche-droite, couleurs du style, petits objets déplacés, sans changer les repères de jeu (la caisse reste face à la vitrine).
- **Essais** : deux lieux du même type ont au moins 3 différences visibles (contrôle sur les photos).

### S12 — Les 4 vagues et les croquis avant chaque vague
- **Vague 1** (J2, si la ville neuve est la carte) : yacht (salon et coffre), commissariat (hall et couloir, vestiaire et armoire, cour).
- **Vague 2** (J3) : supérette, bar (café), bar-tabac, boulangerie, snack, planque, **pharmacie** (lieu de soins, décision du créateur du 07/11).
- **Vague 3** (J3) : banque (hall, coffres), bijouterie, armurerie ; **le niveau d'entrée de chaque bâtiment et les 4 immeubles de bureaux vitrés** (S14, demande du créateur du 07/11).
- **Vague 4** (V1) : station, restaurant rapide, hypermarché, agence, banque internationale, boutique, maisons, villa, entrepôt, cellules, scellés, place de réparation, concession, garage.
- **Différences avec le plan** (`JEU-COMPLET.md` l.821-826) : vestiaire et cour passent en vague 1 (le J2 du commissariat), la planque, la boulangerie et le snack entrent en vague 2 (mise à l'abri sur la ville neuve en J3 ; acheter à manger dès les premiers commerces, demande de la session commerces), et la vague 4 reçoit tous les lieux du plan §3 qui n'avaient pas de vague ; le 07/11, la pharmacie passe en vague 2 (D15). `JEU-COMPLET.md` mis à jour par la coordinatrice (D9, 06/11) ; dit au créateur dans Q2.
- **Avant chaque vague** : 3 ou 4 croquis de la vague dans le style choisi (la question de style n'est posée qu'une fois).

### S13 — Couvertures, arme du gérant, fuite et riposte des PNJ
- **Pourquoi** : décision du créateur du 06/11 au soir, « comme un vrai criminel » (`GAME_DESIGN.md` §6 « Les civils » et §5) : tout civil et tout PNJ peut être braqué, frappé ou tué ; un vol est remarqué tout de suite ; parfois le volé frappe ou sort une arme et tire. Dans les jeux appréciés, le vendeur de GTA V peut riposter et celui d'Ammu-Nation tire au fusil à pompe (étude [1][6]) ; l'armurier de Mafia II se défend (étude [31]).
- **Quoi** :
  - **couvertures** : au moins 2 par commerce, une de chaque côté du comptoir (le comptoir pour le gérant ; un rayon ou un présentoir bas pour le joueur face à lui), plus ce que la place permet ; au moins une par allée dans la grande surface (session commerces, 06/11) : comptoirs, rayons, présentoirs bas, piliers, derrière lesquels un joueur, un garde ou un PNJ se met à l'abri ; ils arrêtent les balles (collision pleine sur le canal des tirs ; leurs vitres non : S4) ;
  - **arme du gérant** : un **étui posé derrière le comptoir, visible depuis l'entrée** (repère `ARME_GERANT` ; plein ou vide, il montre au bandit si le gérant est armé : session commerces, T06c O11, 06/11), **dans tous les commerces à comptoir** (bar-tabac, café, supérette, boulangerie, snack, pharmacie, station, guichet du drive, accueil et caisses de la grande surface, armurerie : session commerces, 06/11 ; qui riposte et à quelle fréquence : `Data/Commerces.csv`), d'où un gérant qui riposte prend son arme ; le bandit peut la prendre s'il passe derrière le comptoir ; s'il porte déjà 2 armes, elle **remplace celle qu'il a en main**, qui tombe au sol (`GAME_DESIGN.md` §6, décision du créateur du 06/11 ; pistolet et 12 munitions : session commerces, T06c O11) ;
  - **fuite** : le chemin du gérant `COMPTOIR` → `PORTE_SERVICE` → dehors, celui des clients vers `PORTE_ENTREE` ; aucun chemin de fuite ne passe devant la caisse ;
  - **riposte** : le gérant qui riposte reste derrière sa couverture (`COUVERTURE_n` le plus proche de `COMPTOIR`).
  - **banque** (session banque, 06/11, TB1 B2 à B4) : les guichetiers ne ripostent jamais et ne sont pas armés (pas d'arme cachée) ; ils s'abritent sous leur comptoir, qui compte comme leur couverture ; seuls les gardes ripostent. Couvertures : 1 par garde, à 3 m au plus de son `GARDE_n` (il ne quitte pas son poste), face à l'entrée et aux guichets (banque **6** depuis les 6 gardes du 07/11, banque internationale 2, agence 0) ; pour le siège pendant la perceuse de 160 s, **en plus** des couvertures des gardes, au moins 4 dans le hall de la banque (les 2 guichets et 2 piliers ou meubles) et 1 à l'angle du couloir coudé, soit 11 au total pour la banque (session banque, 07/11) ; rien de plus dans la salle des coffres (cul-de-sac voulu, L10) ; agence : au moins 2 dans le hall. Les clients fuient par `PORTE_AVANT`, jamais par la salle des coffres ; le chemin des guichetiers vers `PORTE_SERVICE` sert à arriver et partir. Ces nombres sont des hypothèses de la session banque, réglées à l'essai.
- **Comment** : repères `COUVERTURE_n` (position, direction protégée), `ARME_GERANT` (le vérificateur contrôle qu'on le voit depuis l'entrée, à 1,65 m), écrits par notre programme Blender avec la coque ; collision des meubles de couverture « bloque tout » ; navigation : les couvertures sont des obstacles, les chemins de fuite gardent 2,00 m (C3).
- **Bandit** : se met à couvert, vole l'arme cachée. **Police** : couvertures des deux côtés de l'entrée. **PNJ** : fuient ou ripostent selon les chances des sessions commerces, banque et civils (chiffres sourcés chez elles).
- **Voit et entend** : éclats sur les comptoirs touchés (effet, pas de dégâts du décor), vitrines qui se brisent (S4).
- **Si ça rate** : un PNJ coincé pendant sa fuite → chemin de fuite contrôlé par `verifier.py` ; une couverture qui ne protège pas (meuble trop bas) → hauteur d'au moins 1,05 m, la hauteur d'un comptoir (C4), vérifiée par un tir de contrôle.
- **Liens** : piste (violence, `GAME_DESIGN.md` §5), commerces (D12), banque (D13), pnj-civils (gestes), Ibrahim (police IA à couvert, tirs).
- **Essais** : un tir depuis l'entrée ne touche pas un PNJ accroupi derrière le comptoir ; le gérant atteint `PORTE_SERVICE` depuis `COMPTOIR` sans passer devant la caisse ; un bandit derrière le comptoir prend l'arme cachée ; s'il a déjà 2 armes, celle qu'il tenait tombe au sol, et l'autre joueur la voit tomber.

### S14 — Tous les bâtiments servent : le niveau d'entrée de chaque bâtiment, et de grands immeubles de bureaux vitrés (vague 3)
- **Pourquoi** : demande du créateur du 07/11 : « il faut des grands bâtiments vitrés où la police peut rentrer ; tous les bâtiments doivent servir à quelque chose, au minimum le 1er étage » ; décision de la coordinatrice (« Décider soi-même », 07/11) : au moins le niveau d'entrée de chaque bâtiment, quelques grands immeubles vitrés, faux intérieurs au loin, intérieurs par kit et par type.
- **Quoi** :
  1. **Chaque bâtiment** de la ville (environ 500 : 484 bâtiments et 28 lieux, fiche TM3) a son **niveau d'entrée utilisable** : porte d'entrée qui s'ouvre, pièces, **escalier fermé au-dessus** (porte palière verrouillée) ; plus aucune façade vide.
  2. **4 grands immeubles de bureaux vitrés** : `TOUR_BUREAUX_1` (Centre), `_2` (Commerces), `_3` et `_4` (Affaires), 30 × 24 m sur 11 niveaux, édicule d'escalier sur le toit (repère `TOUR_BUREAUX_n_TOIT`, z 44,1 m), posés par carte-tm3 (D17 ✅) : hall, **2 plateaux** (rez-de-chaussée et 1er étage : les deux sens de « 1er étage » sont couverts), cage d'escalier, **toit accessible** ; police et bandits y entrent.
  3. Plus loin que 120 m, et aux étages fermés : **faux intérieur** dans la matière des vitres (interior mapping ; fonction `InteriorCubemap` du moteur, vérifiée dans 5.8 : `Engine/Content/Functions/Engine_MaterialFunctions01/Cubemaps/InteriorCubemap.uasset` ; S4) ; méthode éprouvée : *Marvel's Spider-Man*, *The Matrix Awakens* (références données par la coordinatrice, 07/11).
  4. **Par kit et par type, faits par programme comme la ville** (07/11 : le kit suit la colonne `rdc` de `Data/VilleNeuve/Batiments_VilleNeuve.csv`, carte-tm3 : `BOUTIQUE` 354, `MAISON` 145, `HALL` 135, `ENTREPOT` 16 → `ATELIER` ; `LIEU` 47 = nos lieux de jeu ; `PARKING` 2 déjà ouverts, sans intérieur ; porte d'entrée à `porte_x_m`, `porte_y_m`, `porte_lacet_deg` ; une porte n'est percée dans `Ouvertures.csv` que quand le kit du bâtiment existe, pour ne jamais ouvrir sur du vide) : kits `HALL` (entrée, boîtes aux lettres, escalier fermé), `LOGEMENT` (séjour-cuisine, chambre), `BOUTIQUE` (petite boutique générique, vitrine, comptoir), `BUREAU` (plateau ouvert, postes, salle de réunion), `PARKING` (rez-de-chaussée des immeubles des affaires et de la zone commerciale), `ATELIER` (hangars). Profil de `Tools/ville_neuve/blender/batiments.py` → kit : `CENTRE` et `RESIDENTIEL` → `HALL` + `LOGEMENT` ou `BOUTIQUE` (rez-de-chaussée commerçant du centre) ; `CITE` → `HALL` + `LOGEMENT` ; `VILLAS`, `VILLAGE` → `LOGEMENT` (maison) ; `AFFAIRES` → `HALL` + `BUREAU` (+ `PARKING`) ; `COMMERCES` → `BOUTIQUE` (+ `PARKING`) ; `ACTIVITES`, `PORT` → `ATELIER`. Une fonction par kit dans `disposition.py`, gabarit tiré de l'emprise du bâtiment, tirage fixe par bâtiment (S11), contrôle par `verifier.py`, pose par carte-tm3 (`Lieux_Interieurs.csv` étendu à tous les bâtiments).
- **Bandit** : entre, se cache, fuit par l'escalier vers le toit des immeubles vitrés ; fouille légère des pièces (objets à voir avec la session fouille).
- **Police** : entre partout où le bandit entre, pièce par pièce (comme dans *Ready or Not* et *SWAT 4* ; bâtiments où l'on entre : *The Division 2*) ; les portes s'ouvrent pour tous, le serveur décide (S2).
- **PNJ** : quelques civils dans les halls et les bureaux (pnj-civils, dans le plafond des civils).
- **Chiffres et coût** :
  - densité : 699 bâtiments (`Batiments_VilleNeuve.csv`) sur environ 1,4 km² bâtis (`Saved/Claude/TM3/plan.txt`), soit environ 500 au km² ; dans le rayon de chargement de 120 m (C12) : environ 22 bâtiments en moyenne, jusqu'à 50 au centre ;
  - un niveau d'entrée en kit : 50 à 150 objets, tous en instances (un composant à instances par pièce de kit et par cellule de chargement), Nanite sur les pièces du kit ; **aucune lumière dynamique** dans les intérieurs génériques : plafonniers lumineux par la matière et jour par les vitres (Lumen) ; seuls les lieux de jeu ont leurs 2 à 4 lumières sans ombre (C11) ;
  - **budget** : tous les intérieurs génériques chargés coûtent au plus **1,5 ms** de carte graphique et **300 appels de dessin** de plus, pour garder **90 images/s de moyenne et 75 au pire 1 %** (C9, C20) ; repère mesuré le 07/11 : la banque entière (1 980 objets, sans Nanite ni instances, sans ses lumières) ne coûte qu'environ 0,3 ms (L9) ;
  - faux intérieurs : pas de géométrie, une texture de plus par pixel de vitre.
- **Navigation** : le maillage de navigation de la ville (TM3f, D5) couvre les niveaux d'entrée, les escaliers, les plateaux et les toits des immeubles vitrés (agent de 34 cm ; marches de 17 cm, sous la marche maximale du personnage) ; les portes restent hors navigation et s'ouvrent devant la police IA : **la police IA d'Ibrahim a besoin de navigation à l'intérieur** (D16 : ouvrir les portes `AHotPointPorte`, monter les escaliers, entrer pièce par pièce).
- **Si ça rate** : coût trop fort → chargement à 80 m pour les génériques, moins d'objets par kit, puis faux intérieur au rez-de-chaussée des bâtiments sans rôle de jeu ; un bandit caché sans fin → la police entre partout, et la piste le retrouve (S5).
- **Liens** : carte-tm3 (portes, types, 4 immeubles vitrés, D17), fouille, pnj-civils, Ibrahim (D16), S4 (faux intérieurs), S6 (navigation), S11 (variantes).
- **Essais** : un policier IA entre dans un hall et monte l'escalier d'un immeuble vitré jusqu'au toit ; deux bâtiments voisins du même type ne se ressemblent pas (S11) ; coût mesuré dans une rue du centre, tous les intérieurs chargés : 90 et 75 au moins.

## 7. Liens avec le reste du jeu

- **Chaleur et recherché** : dedans, sortir une arme ne rend pas recherché (S7) ; les délits faits dedans sont ceux de la fouille et des commerces.
- **Arrestation et saisie** : plaquer dans un intérieur demande de la place (C3) ; aucune porte n'enferme un joueur ; le prisonnier libéré sort par le hall (L20).
- **Argent et sac** : le sac se porte dedans comme dehors ; les objets lourds passent les portes (C2).
- **Sauvegarde** : les états temporaires des portes, rideaux, lumières et vitrines reviennent à l'état initial au rechargement du lieu, selon les règles de cycle et de recharge de `GAME_DESIGN.md` §2 et §4. Aucun état décoratif supplémentaire n'est ajouté au profil joueur ; une éventuelle persistance du propriétaire ou de l'état économique d'un lieu reste gérée par le système de commerce.
- **Réapparition et recharge** : à la fin de la recharge du lieu (10 min, `GAME_DESIGN.md` §4), portes refermées, vitrines réparées, rideau relevé si c'est ouvert.
- **Heure du jeu** : ouvert ou fermé (décision 6) : lumière, rideau, porte verrouillée.

## 8. Ce qui reste fermé à l'étage

Les étages de tous les bâtiments restent fermés (faux intérieurs, S4) : seuls les rez-de-chaussée des lieux s'ouvrent, comme les intérieurs utiles de GTA V et de Red Dead Redemption 2 (étude §2).

## 9. Essais communs à chaque intérieur (étape 9)

- **Solo** : le joueur entre, fait le tour, sort par chaque porte, sans rester coincé (tirs de contrôle dans tout le sol navigable) ; un policier IA entre et sort (S6).
- **Réseau à 2 joueurs simulés** (50 ms par sens, 1 % de pertes) : l'invité voit porte, rideau, lumière et vitrine dans l'état décidé par le serveur.
- **Serveur dédié simulé** (modèle `HotPoint.TP1.ServeurDedie`) : collision et navigation des intérieurs existent sur le serveur sans écran.
- **Client tricheur** : ouvrir une porte verrouillée, réservée ou de loin, traverser un mur ou le verre : refusé par le serveur.
- **Joueur qui arrive en cours de partie** : il reçoit l'état des portes, rideaux, lumières et vitrines.
- **Charge à 15 joueurs** : 15 joueurs simulés dans la rue la plus chargée en commerces, de nuit, dans le budget (90 et 75) (S10).
- Noms : `HotPoint.TM3i.<Element>.<Essai>`, dans `Source/HotPoint/Ville/Interieurs/Tests/`.

## 10. Réponses du créateur (06/11, aux 4 questions posées en une fois)

- **Q1 — Le style des intérieurs** : « A Midi chaleureux » (recommandé) : tomettes, enduit crème, bois, zinc, lumière dorée pour tous ; touches de D (carreaux, néons, rideau de fer) pour la Cité Nord, le port et le commissariat ; version chic de A (marbre clair, laiton) pour la banque, la bijouterie et le yacht.
- **Q2 — Par quoi commencer** : « Bar-tabac témoin » (recommandé) : le bar-tabac des croquis d'abord, sur notre carte d'essai, puis l'ordre du plan, avec les vagues complétées (S12).
- **Q3 — Les balles et les vitrines** : « Elles se brisent » (recommandé) : vitrine brisée, réparée à la recharge (S4, D10).
- **Q4 — Le budget d'images par seconde** : « Au moins 90 et 75 » (recommandé) (S10).

**Règle des achats** (pas une question) : cette session n'achète rien ; elle fait avec le gratuit du projet et de la bibliothèque du créateur, et si un intérieur montre un manque, elle demande l'achat précis (nom, site, prix). Les packs conseillés par la session ressources (sa « vague 1 » : supérette, bar-tabac, banque, distributeur, commissariat, gestes, 119,23 € HT ; promotion de QA Police Station jusqu'au 08/11 à 5 h 59) restent sa question au créateur.

**Décisions générales du plan qui bloquent ce système** (posées par la session d'origine) : **1, 8, 6, 5, 4, 7** (voir l'en-tête). Questions d'autres sessions qui changent un intérieur : alcool et tabac montrés au bar (commerces), nombre d'hypermarchés braquables (commerces), agences bancaires (banque), fourrière et hall « dehors » (commissariat, 5.3 et 5.5), garage payant (argent-sac), yachts au mouillage (grands coups).

**Décider soi-même** (règle du créateur du 07/11, relayée par la coordinatrice ; `SESSIONS-SYSTEME`, « Décider soi-même », commit 909b034) : « prendre les meilleures décisions… prendre des exemples des vrais jeux existants… Je te laisse gérer tout ça. Sauf pour des questions très importantes. » Cette session tranche ses questions d'après de vrais jeux appréciés et les décisions déjà écrites, note ici la décision, la raison et la référence, et le dit au créateur en une ligne ; elle lui montre toujours 3 ou 4 croquis par vague ; exceptions : ses garde-fous, l'identité du jeu, une de ses décisions à défaire, ses essais de sensation.

| Date | Décision prise par la session | Raison | Référence |
| --- | --- | --- | --- |
| 07/11 | Bar-tabac : tables, chaises, bureau et suspensions restent les nôtres ; des packs, seulement tabourets, caisse, percolateur, caméra et étui de l'arme | Tailles réelles relevées dans Unreal : table de 95 × 160 cm, chaise de 64 × 59 cm, bureau de 153 × 91 cm, suspension de 2,18 m (pendrait à 1,22 m du sol) ; C19 interdit de déformer | C19 ; tailles réelles de l'étude §4 (bistrot : tables rondes de 60 à 70 cm) |
| 07/11 | Banque entière : aucune lumière du pack, les nôtres sans ombre | Mesure : 63 lumières à ombres = 12 images/s dedans ; sans elles 123 et 107 (ville seule 127 et 105) | C9, C11 ; éclairage de lieux de *GTA V* et de *Payday 2* : quelques sources, pas une ombre par lampe (étude §5) |
| 07/11 | Les bars-tabacs, cafés, pharmacies, boulangeries et snacks prennent l'emprise de carte-tm3, murs compris (12 × 9, 13 × 10, 10 × 9 m) ; plans à refaire à ces tailles ; rien n'est écrit pour un lieu dont l'emprise diffère de son plan | Un intérieur doit remplir son bâtiment (façade percée à la bonne place) ; carte-tm3 a déjà posé les commerces | Accord avec carte-tm3 (commit b1c994c) |
| 07/11 | Porte du coffre : `SM_VaultDoor` (ronde, à roue) | Lisible de loin, 4 fois moins de triangles, tient sous 3,90 m | Accord avec la session banque (TB1 B19) ; la porte ronde de chambre forte des braquages de *Payday 2* et *GTA Online* |

## 11. Avancement : le bar-tabac témoin (06/11 au soir, réponse Q2 du créateur : « Oui, maintenant »)

- **Plan du 08/11** : refait à l'emprise de carte-tm3, **12 × 9 m** murs compris (L3) ; vérificateur VERT 77/77 (plan et miroir), 14 essais verts (dont : bouts de façade libres) ; fichiers d'échange écrits pour `TABAC_ESSAI_1` et **`TABAC_1` à `_4`** (20 ouvertures, 145 repères, 35 objets de pack) : carte-tm3 peut percer les façades des 4 bars-tabacs (D1) ; coque réexportée (11 286 faces), à réimporter au prochain tour d'Unreal (file d'attente `FILE-UNREAL.md`, ligne 7).
- **Plan** (`Tools/interieurs/disposition.py`, pur Python) : coque de 10 × 7,5 m murs compris (murs de 0,20 m), plafond 3,40 m, entrée de 1,40 m, porte de service de 1,10 m sur la ruelle, vitrines à 0,30 m du sol, comptoir face à la vitrine avec 2,05 m de passage au bout et 2,08 m derrière, bureau et coffre dans le coin, 2 couvertures (comptoir, présentoir des journaux), étui de l'arme du gérant visible depuis l'entrée, 29 repères (noms des sessions commerces et fouille, S13), 4 lumières, 4 battants. Variante en miroir par lieu (tirage fixe sur le nom).
- **Vérificateur** (`Tools/interieurs/verifier.py`) : **VERT 85/85** (07/11) pour le plan et son miroir (plafond C1, portes C2, chemin principal de 2,00 m C3, chaque repère atteignable par l'agent de 34 cm, 1,5 m libres devant chaque objectif, couvertures, fuite du gérant derrière le comptoir, arme du gérant visible depuis l'entrée, employé tenu en joue depuis l'entrée à 7,0 m (8 m au plus, 07/11), maillage de chaque objet de pack présent, débattement des portes) ; plan dessiné : `Saved/Claude/TM3i/verif_TABAC_base.svg`.
- **Essais** (`Tools/interieurs/test_interieurs.py`) : 12 verts, dont 5 qui prouvent que le vérificateur refuse un passage trop étroit, un meuble dans le débattement d'une porte, un objectif gêné, un étui d'arme caché et un employé hors de portée de menace ; un essai contrôle le mobilier des packs (un objet par place, miroir, maillages présents).
- **Modèle** (`Tools/interieurs/blender/interieur.py`, Blender 5.2 sans écran, outils communs de la carte en lecture) : style A (tomettes en relief à teinte variée, enduit crème, lambris, bois miel, zinc, laiton), tables rondes, tabourets et chaises à pieds, cartouches et tasses de couleurs inventées, 8 226 faces ; exports `Saved/Claude/TM3i/blender/fbx/SM_Int_Tabac.fbx` et 2 battants (`SM_Int_Battant_Vitre_070`, `SM_Int_Battant_Plein_110`) ; vues `Saved/Claude/TM3i/blender/vues/TABAC_coupe.png` et `TABAC_entree.png` (rendu au processeur quand la carte graphique est réservée).
- **Données** : `Data/Interieurs/Interieurs.csv` (tous les types, gabarits C5, plafonds C1) ; `Lieux_Interieurs.csv`, `Ouvertures.csv`, `Reperes_Interieurs.csv`, `Volumes_Interieurs.csv` écrits pour `TABAC_ESSAI_1` (carte d'essai).
- **Mobilier des packs** (07/11, §2 bis) : 21 objets à la place de leurs boîtes ; `Data/Interieurs/Mobilier_Interieurs.csv` écrit pour `TABAC_ESSAI_1` ; au tour d'Unreal, tailles réelles (`Tailles_Objets.csv`), photos de contrôle et matières du style A.
- **Incident** : un premier rendu de 10 s s'est fait sur la carte graphique pendant la réservation de la session personnages (21 h 03) ; elle est prévenue ; le programme rend désormais au processeur dès que le fichier de réservation existe.
- **Tour d'Unreal du 07/11** (accordé par la coordinatrice, éditeur avec écran, rien enregistré dans les packs ni dans `L_VilleNeuve`) : outils `Tools/interieurs/unreal/lancer.py`, `lire_packs.py`, `mesurer_banque.py`. (1) **Tailles réelles** des objets des packs : `Data/Interieurs/Tailles_Objets.csv` (22 maillages : taille, pivot, triangles, Nanite : aucun) ; comparaison avec les places : `Saved/Claude/TM3i/unreal/tailles_places.txt` → seuls tabourets, caisse, percolateur et caméra tiennent à 10 cm près (places retaillées à la taille réelle : caisse 55 × 48 × 61 cm écran compris, percolateur 31 × 47 × 57 cm, caméra 35 × 35 × 29 cm) ; le vérificateur contrôle désormais chaque objet de pack contre sa taille réelle (C19 ; VERT 77/77, 13 essais verts, dont un qui refuse une place trop petite). (2) **Banque** : liste des 2 004 objets de `BankBuild` (1 980 du pack, 153 maillages, 993 674 triangles au niveau 0, sous-sol des coffres à −4,5 m, distributeurs sur la façade d'entrée) : `Saved/Claude/TM3i/unreal/bankbuild_objets.csv` et `bankbuild_resume.json`, pour poser les repères de la session banque. (3) **Témoin dans Unreal** : coque importée dans `/Game/Interieurs/Tabac` (`SM_Int_Tabac`, 17 124 triangles, et les 2 battants), carte d'essai `/Game/Interieurs/L_Interieurs_Essai` (rue, soleil, ciel, coque, objets des packs, 4 lumières) ; 8 photos `Saved/Claude/TM3i/unreal/photos/tabac_*.png` : la coque tombe juste sur les objets posés par programme (même repère) ; caisse, percolateur, caméra et étui sans aucune marque. À reprendre : le programme Blender n'exporte plus les boîtes remplacées par un objet de pack (`boites_remplacees`, fait, export à refaire) ; les matières importées sont des couleurs plates, puis grises après le second import (matières du style A, `Content/Interieurs/Materiaux`, au prochain tour) ; second passage du même jour : coque réexportée sans les boîtes remplacées (16 164 triangles), 7 objets de pack posés (`tabac_*.png` refaites). **Images/s de la banque entière** : L9. **Carte** : les commerces sont posés (carte-tm3, b1c994c) avec des emprises plus grandes que nos plans (bar-tabac 12 × 9 m) ; `ecrire_donnees.py` n'écrit rien pour un lieu dont l'emprise diffère de son plan (« plan à adapter ») et connaît `BAR` → `CAFE` ; distributeurs muraux de carte-tm3 au bout de façade (5,35 m du milieu) : ce bout de mur reste libre.
- **Suite** (étapes 4 à 9, avec un tour d'Unreal demandé à la coordinatrice) : l'acteur C++ « intérieur » (`Source/HotPoint/Ville/Interieurs/`), l'import des FBX dans `/Game/Interieurs/Tabac`, la carte d'essai `L_Interieurs_Essai`, les lumières et les portes répliquées, puis les essais `HotPoint.TM3i.*` (réseau, serveur dédié, client tricheur, arrivée en cours de partie) et la mesure des images par seconde.

## Critères de fin (tous obligatoires)

- [ ] Les 41 lignes du tableau de suivi ont leurs 12 cases ✅ (ou sont retirées sur décision du créateur, avec la date).
- [ ] Les demandes D1 à D18 ont leur réponse et leur travail fait.
- [ ] `Build.bat` : code de sortie 0 ; essais `HotPoint.TM3i.*` verts, réseau compris.
- [ ] Relevé VERT de la carte avec les intérieurs ; un policier IA entre et sort de chaque type.
- [ ] Au moins 90 images/s de moyenne et 75 au pire 1 %, de jour et de nuit.
- [ ] Essai du créateur par vague : note sur 20 et une phrase.

## Rapport de l'agent (10 lignes maximum)

- Fait (06/11) : étude `TASKS/JEU-interieurs.md`, cette fiche (41 éléments), 4 croquis et leur plan ; réponses du créateur aux questions Q1 à Q4 (toutes les recommandations) ; accords avec la fouille, le commissariat et l'arrestation ; demandes D1 à D10 envoyées.
- Preuve : relecture par un agent neuf (17 points corrigés) ; enregistrement et ligne au journal du 06/11.
- Fait (07/11) : packs du créateur répartis lieu par lieu (§2 bis) ; règles du QG du 07/11 reprises (§4, pharmacie en vague 2) ; bar-tabac témoin meublé par les packs (21 objets), vérificateur VERT 85/85, 12 essais verts ; demandes D14 (fouille) et D15 (coordinatrice).
- Reste : les étapes 3 à 12, en commençant par le bar-tabac témoin, après les décisions générales 1 et 8 et le tour d'Unreal.
- Risques suivis : façades fusionnées à percer (S1, D1), navigation absente de la ville (S6, D5), superstructure du yacht (L26, D3).
