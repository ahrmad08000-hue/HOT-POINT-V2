# DA2 — La ville refaite secteur par secteur (28/12)

> **À coller dans la prochaine session**
> Reprends DA2 dans `D:\Hot Point\HotPoint`. Lis `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, puis cette fiche. Ne construis rien avant le oui du créateur sur le plan et la version de croquis.

**Statut** : plan et croquis présentés le 28/12, **en attente du créateur**. Rien n'est changé dans le jeu.

> **28/12, 18 h 30** : la charte `DA3-charte-fortnite-robrun.md` écarte City Sample Buildings (photoréaliste). Décision 5 ci-dessous suspendue ; le reste tient.

## Sa demande (28/12)

- Palette **B** retenue (béton, verre bleuté, brique sombre), lot 1 de `DA1`.
- Immeubles « quasiment tous les mêmes », en lignes droites : chacun doit avoir sa taille et sa forme, comme dans la vraie vie ; la ville doit avoir du relief.
- Immeubles, arbres et végétation jugés « très médiocres » : manque de détails et de cohérence.
- Couper la carte en 6, travailler **un secteur jusqu'à la perfection**, puis le suivant ; la qualité avant la vitesse.
- Liberté de choisir un meilleur style ou de meilleures méthodes.

## Constat (mesuré dans `Data/VilleNeuve/Batiments_VilleNeuve.csv`)

1 028 immeubles ; **853 (83 %) sont du même modèle** (`CENTRE_ILOT_FERME`) ; 80 % des immeubles du centre font 11,5 à 19 m ; chaque immeuble est une boîte rectangulaire alignée sur la rue ; sol plat hors colline de la basilique et des villas.

## Décisions

1. **Six quartiers, pas six carrés** : les limites suivent les rues et les quartiers existants (`Quartiers.csv`), pour ne couper aucun immeuble et ne pas voir de raccord. Chaque quartier a son caractère. Plan : `Docs/Style/da1_secteurs/plan_secteurs.jpg`.

| N° | Secteur | Immeubles |
|---|---|---|
| 1 | Les Halles (essai de la méthode : petit et central) | 120 |
| 2 | Centre et plage | 356 |
| 3 | Gare | 245 |
| 4 | Vieille ville et colline | 197 |
| 5 | Faubourg du Port | 97 |
| 6 | Port, entrepôts, parc de l'Arc (bascule vers le désert) | 13 |

2. **Volumes** : croquis des Halles sur les vraies emprises, `Docs/Style/da1_secteurs/croquis_halles.jpg`. Version conseillée : **2** (3 à 8 étages, quelques tours de 8 à 15, retraits, angles coupés, toits occupés).
3. **« Relief »** compris comme hauteurs et formes. Des rues en pente referaient routes, chemins de la police et conduite : seulement s'il le demande.
4. **Rues inchangées** (conduite notée 20/20, police, trafic). Les lieux à braquer gardent leurs portes.
5. **Immeubles** : pièces **City Sample Buildings** d'Epic (gratuites sur Fab, plus de 2 000 modules modernes et classiques, licence réservée à Unreal) assemblées par notre programme sur des emprises variées. Écartés : notre kit actuel (c'est l'effet jugé médiocre), un pack payant (dépense). Sur le PC, `A_trier/packs_du_1411/Deko_MatrixDemo` n'en a que les accessoires (enseignes, stores), pas les murs. **À vérifier avant de s'engager** : taille du téléchargement, images par seconde, rendu avec la palette B.
6. **Arbres et végétation** : 3 choix notés à présenter (pas encore cherchés).

## Un secteur est fini quand

- deux voisins n'ont jamais la même forme, la même hauteur et la même façade (contrôle par programme) ;
- les photos de rue, à hauteur de joueur, obtiennent **15/20** d'un agent neuf **et** du créateur ;
- conformément au [plan DA4 du 29 décembre](DA4-plan-graphique.md), les FPS seront optimisés à 80–90 % de construction globale du jeu. Aucun seuil de cadence ne bloque la validation visuelle des secteurs entre-temps. La cible historique reste de 60 images/s à 3440 × 1440.
- les portes des lieux s'ouvrent, la police atteint tout, essais automatiques verts, une vraie partie jouée.

## Étapes du secteur 1

- [ ] Créateur : oui au plan, version de croquis, ajout de City Sample Buildings à sa bibliothèque Fab.
- [ ] Essai à part (projet de test, le jeu n'est pas touché) : un pâté d'immeubles, mesure et photos.
- [ ] Générateur de volumes (emprises découpées, retraits, hauteurs, toits) pour les Halles.
- [ ] Pose dans la ville, devantures et enseignes, puis arbres et végétation, puis mobilier.
- [ ] Contrôles ci-dessus, note du créateur.

Codex travaille dans le même dossier (`TC4-sensations.md`) : ne committer que ses fichiers, un seul Unreal à la fois.

## Source

- https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5 (lu le 28/12 : gratuit ; taille et versions d'Unreal non affichées)

## Méthode des Halles (28/12, soir) — version 2 retenue (décision du chef : le créateur a demandé de faire la carte sans attendre)

Skills utilisés : ue-assets, unreal-pcg-python (lus en début de session) ; règles appliquées : une pièce = un maillage Nanite
instancié (kit), une seule matière ; générateur au hasard mais reproductible (graine), contrôlé par programme.

1. **Volumes** (`Tools/ville_neuve/moderne.py`, sans Blender ni Unreal) : parcelles de 9 à 28 m de large ; 3 à 8 niveaux, au plus une
   tour (9 à 15) par îlot, en retrait sur un socle ; un immeuble d'angle unique à chaque coin d'îlot, à pan coupé ; retraits en haut
   (1 à 2 niveaux) et en façade (0 à 1,5 m) : finie la ligne droite ; deux voisins jamais du même nombre de niveaux ni du même style.
2. **Façades** (`Tools/facades/kit_moderne.py`) : quatre styles (verre, béton, brique sombre, métal), rez-de-chaussée vitré, bords et
   corniches épais, toits occupés (local d'ascenseur, réservoir, climatiseurs). Matière `M_FAC_Stylise` (peinte, sans photo).
3. **Intégration** : `blender/batiments.py` garde pour ces immeubles le toit, le noyau plein, les vitres cassables et la ligne de
   `Batiments_VilleNeuve.csv` (style MODERNE, donc ni l'ancien kit ni les anciennes corniches) ; `construire.py` pose les instances.
4. **Preuve** : essai du générateur, aperçu Blender à hauteur de joueur regardé, puis photos en jeu.

## Les Halles posées dans le jeu (28/12, soir)

- **Fait** : 119 immeubles pareils remplacés par 109 immeubles modernes tous différents (façades vitrées, béton, brique, métal ;
  angles à pan coupé ; retraits en hauteur ; une tour au plus par îlot). Marché couvert gardé.
- **Ne jamais lancer `tout_construire.ps1` pour l'instant** : la ville du jeu vient de l'atelier du 25/12 puis de retouches faites
  directement dans la carte (cathédrale, arbres, raccords, balcons ôtés). Une reconstruction complète les effacerait, et le
  générateur seul ne redonne pas les mêmes immeubles. Un secteur se remplace **seul** :
  1. `maquette.py` puis `exporter.py -- fbx` (Blender ; garder à part les CSV écrits, puis remettre ceux du dépôt) ;
  2. `python -I -B -X utf8 Tools/ville_neuve/halles_donnees.py <dossier des CSV neufs>` ;
  3. `poser_halles.py` dans l'éditeur sans fenêtre avec `-EnablePlugins=GeometryScripting` (`HALLES_ESSAI=1` compte sans rien changer) ;
  4. chemins de la police : `navigation.py` (`calculer`, `verifier`, `enregistrer`), dans un éditeur qui a fini de charger.
- **Contrôles** : essais du générateur et du plan verts ; vitres cassables 7/7 ; chemins de la police : 429 points de rue des
  Halles sur les chemins (un seul non relié, au coin `ILE_OUEST` 72 ; 6), 3 départs reliés ; relevé : 0 trou, 20 défauts, **aucun à
  moins de 30 m des Halles** (ailleurs en ville, le relevé finit ROUGE). Photos en jeu regardées :
  `Saved/Claude/TM3/photos_jeu/9x_halles_*.png`.
- **Pas fait** : vitrines sans intérieur (on voit un mur derrière le verre) ; relief ; arbres et buissons d'un seul modèle ou
  deux ; image de la carte (touche M) pas redessinée ; aucun essai à deux joueurs, aucune mesure d'images par seconde.
- **Verrous** : les fichiers de `Content/VilleNeuve` sont verrouillés (`git lfs lock`) à notre nom pour la durée de la refonte des six
  secteurs ; les libérer (`git lfs unlock`) après la fusion dans `main`.

## Incohérences corrigées (28/12, nuit) — « un gros bloc vert, un bâtiment posé au milieu »

Demande : corriger et chercher d'autres incohérences, se critiquer. Trouvées en photo, puis corrigées :

1. **Le bloc vert** (marché provisoire sans porte ni fenêtre) → vraie halle ouverte sur quatre côtés (`VN_Marche` : fonte, zinc,
   charpente, étals, horloges, « LES HALLES »), distributeurs adossés à deux murets.
2. **Place et cours nues** → 8 600 m² de jardins bordés à allées inégales, arbres, buissons (`SM_NAT_Buisson_*`), massifs, bancs.
3. **Mur gris géant au bout du lac** (bord de carte) → barrage (`VN_Barrage_Amont`).
4. **Arrières et murs sur la place sans fenêtres** → fenêtres partout où aucun voisin ne cache le mur (`moderne.expose`).
5. **Boutiques sans nom** → 256 enseignes de métiers, aucune marque (`VN_Enseignes`) ; auvents baissés sous l'enseigne.
6. **Façades presque noires à l'ombre** → teintes sombres éclaircies (saturation inchangée).

- Fabrication : `blender/marche.py` (pièces), `poser_marche.py` (pose, relançable) ; façades seules : `HALLES_PIECES=1` sur
  `poser_halles.py`. Les 109 immeubles sont les mêmes (emprises comparées ; `maquette.py` doit lire les CSV d'avant `ce7842531`).
- **Contrôles** : essais Python verts ; casse 7/7 ; chemins de la police recalculés, 3 départs reliés ; 474 points (rues et
  marché) tous sur les chemins, 3 coupés du reste (`ILE_OUEST` 72 ; 6, déjà là, et deux recoins du marché : -180 ; 52 et -188 ; 91).
  Photos regardées (`photos_jeu.py 82,83,84,9`).
- **Vu et laissé** : un immeuble blanc moderne seul parmi les anciens du quartier ouest (vers -430 ; 175, secteur suivant) ; voitures
  violette et turquoise trop vives (avec les voitures) ; intérieurs des boutiques.

## Les images cibles DA3 dans le jeu (28/12, nuit) — « moins d'arbres, et le jeu comme les images »

- **Arbres** : en ville, un arbre tous les 19 m le long des rues (14 m ailleurs), environ 700 retirés ; des palmiers (un sur trois,
  puis un platane sur deux aux avenues du secteur). `eclaircir_arbres.py`, à relancer après `poser_marche.py`.
- **Comme l'image de la rue** : boutiques éclairées avec un intérieur par métier (`blender/boutiques.py`), verre clair, terrasses
  de café, 871 balcons de verre, pergolas, plantes, stores beiges (`blender/balcons.py`), pierre crème et brique claire
  (`moderne.py`), lampadaires fins, voitures aux couleurs sobres (`Tools/nature/importer_lampadaire.py`), piste cyclable rouge et
  bande hachurée sur les avenues (`VN_Pistes`).
- **Corrigé au passage** : une centaine de vitrines modernes ne se cassaient pas et d'anciennes lignes cassaient du vide
  (`vitres_halles.py`, à relancer après un changement d'immeubles). La tour et la grue d'essai, plantées seules dans la forêt
  derrière le barrage, ont été retirées.
- **Contrôles** : essais du plan et des immeubles verts ; casse 7/7 ; chemins de la police recalculés, 474 points des Halles
  tous sur les chemins, les 3 mêmes coupés qu'avant. Photos regardées : 81, 84, 90, 91, 94, 96, 99.
- **Pas fait** : personnages de l'image 2 (aucun modèle dans le projet) ; intérieurs peu profonds (26 cm), meubles en formes
  simples de près ; aucun essai à deux joueurs, aucune mesure d'images par seconde.


## Boutiques des Halles : profondeur, 60 % ouvertes, vraies vitres (28/12, nuit) — méthode

Demande : environ 60 % des boutiques exploitables, intérieurs profonds visibles par des vitrines transparentes, vitres qui
cassent naturellement et restent transparentes. Skills ouverts : `destruction` (vitre intacte = une instance, cachée à la casse,
remplacée par des éclats de la réserve ; dents de verre gardées au cadre), `ue-networking` (le serveur décide la casse ; les
éclats et l'instance cachée sont faits sur chaque machine d'après la liste répliquée, qui vaut aussi pour un arrivant).

- **Une boutique** = 2 à 4 travées d'une même façade, une enseigne. 60 % sont ouvertes : porte, pièce de 6 m, vendeur, caisse à
  voler ou braquer (`AHotPointCommerce`, tout par les tables) ; les autres gardent une pièce profonde, porte fermée.
- **Butin petit** (8 à 20 pièces la caisse, 900 s de fermeture) : braquer la rue entière rapporte peu et fait monter la chaleur.
  Le perdant (police) reçoit des alarmes groupées, faciles à rejoindre. Identité : « tout peut être volé ».
- **Perf** : vendeur créé seulement quand un joueur est à moins de 60 m ; décor des pièces fondu en un maillage.
- **Verre** : casse par balle, coude (E) ou voiture (déjà là) ; la vitre disparaît, éclats transparents, dents au cadre ; rebord
  de 30 cm, on entre par la vitrine cassée.
- **Pas compris** : les fenêtres des étages restent opaques.

### Fait (28/12, nuit)

- 180 boutiques dans les Halles (2 à 4 travées, une enseigne) ; **108 ouvertes (60 %)**, dont 61 d'alimentation ; 60 halls d'immeuble.
- Scripts, dans l'ordre après un changement des immeubles : `boutiques_plan.py` (portes, `boutiques.json`), `vitres_halles.py`,
  `boutiques_donnees.py`, `Tools/commerces/fouille.py`, `blender/marche.py` (pièces `VN_Salles` solides et `VN_Boutiques` décor,
  `salles.py`), puis dans l'éditeur `importer.py` (FAC_SEULES=M_RDC_Porte_Boutique), `poser_halles.py` (HALLES_PIECES=1),
  `poser_marche.py` (MARCHE_PIECES=1).
- Types `ECHOPPE` / `ECHOPPE_VIVRES` (le type `BOUTIQUE` existait déjà pour autre chose) ; colonne `proximite_m` de Commerces.csv.
- Verre : la vitre transparente (instance `SM_FAC_Vitre`) est cachée à la casse sur chaque machine, dents au cadre, éclats
  triangulaires transparents qui tombent ; 24 éclats par vitrine ; commande d'essai `HotPoint.Casse.Vitre x y z`.
- Comptoir des échoppes : en bois, dans le décor (`salles.py`) ; `CAISSE_HABIT` à « - » (le comptoir du pack était rose).
  Vendeurs sans l'ouvrier casqué.
- **Essais (29/12)** : TM3.Casse 7/7, S13, T06a, T06s verts (T03 : comptes de lignes mis à jour : 136 lieux, 20 types, 61 butins) ;
  `DT_Lieux`, `DT_Butin`, `DT_TypesLieux`, `DT_SacObjets` refaites d'après les CSV (la dernière était en retard depuis T38).
  Entrées : 108 échoppes sur 108 accessibles depuis la rue ; rues des Halles : 474 points, les 3 mêmes coupés qu'avant.
- Vitrines (vraie partie, 2 boutiques) : intacte, le personnage reste dehors ; cassée, il entre à pied.
- **Pas vérifié** : un braquage d'échoppe joué à la main, le jeu à deux, les images par seconde.
