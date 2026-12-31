# DA5 — Grandes boutiques et qualité ROB RUN : ce qui manque (29/12)

**Demande du créateur (29/12, soir)** : avec du recul, les boutiques, les immeubles, les arbres et le décor autour ne vont pas ensemble. Les pièces sont trop petites. Il veut de grandes pièces détaillées, de belles matières, **moins de bâtiments et plus de qualité**, sur le modèle de ROB RUN. Cette fiche est la liste à construire **dans une autre session**. Rien du jeu n'a été modifié ici.

## À LIRE D'ABORD : verdict du créateur (30/12) et reprise

**Ses mots** : « il y a beaucoup d'incohérences et l'image de référence n'est pas respectée et n'est pas terminée ». La boutique n'est donc **ni finie ni validée** (aucune note ; la barre reste 16/20). J'avais annoncé l'intérieur « terminé » sans le poser à côté de l'image A : ne pas refaire cette erreur.

**La référence à respecter** (image A, choisie par lui) : `Saved/Claude/DA5/concepts/A_dehors.png` et `A_dedans.png`. **L'état actuel** : `Saved/Claude/DA5/photos/*.png` (refaites par `python -I Tools/ville_neuve/photos_fournil.py`).

### 31/12, 20 h : lumière dorée de fin d'après-midi dans toute la ville (demande : « oui, la lumière »)

Skills utilisés : ue-lighting (« corriger la scène avant les réglages » : direction du soleil avant l'étalonnage ; nom vérifié dans le moteur : `FPostProcessSettings::WhiteTemp`, `Engine/Classes/Engine/Scene.h` l.1512).

**Constat** : les planches précédentes étaient prises à 15 h 30 ; la partie commence à 18 h 30, mais l'image y change à peine. Les trois façades du Fournil regardent au nord-est (12°, 45°, 77°) et le soleil de l'après-midi est à 200-240° : **jamais au soleil**, éclairées par le seul ciel bleu. Image A, moyenne de l'image : R/V 1,13, B/V 0,80 ; jeu : 1,05 et 0,93.

**Méthode** (une mise en œuvre, mesure) : deux réglages dans `HotPointImage.h`, `HotPoint.Lumiere.SoleilTour` (direction du soleil le jour) et `HotPoint.Lumiere.Balance` (blanc de la caméra par beau temps ; nuit et pluie inchangées) ; plusieurs valeurs comparées dans un seul lancement ; la retenue va dans `Config/DefaultEngine.ini`. Cible : B/V 0,84 environ, sans virer à l'orange (26/12 : « plus naturel »).

**Résultat** (essais `Saved/Claude/DA5/lumiere/essai3`) : le soleil tourné de −150° suffit ; devant le Fournil R/V 1,14 et B/V 0,81 (image A : 1,13 et 0,80 ; avant : 1,06 et 0,93). La balance des blancs poussait à l'orange : retirée, pas de second réglage. **Retenu** : `HotPoint.Lumiere.SoleilTour=-150`. Le soleil se couche désormais côté campagne, plus sur la mer. Heure de départ inchangée (18 h 30).

**Planches** : `Saved/Claude/DA5/cote_a_cote/lumiere_doree/` et `Saved/Claude/DA5/lumiere/planche_ville_avant_apres.jpg`. **Vérifié** : 13 essais sans image verts (`TM3.Ciel`, `TG4.Image`, `DA7`, `TM3.Vitres.Reseau`). **À savoir** : la nuit tombe après 10 min de partie (journée de jeu de 2 h) ; face au soleil, la route encore mouillée au départ brille fort (elle sèche en 5 min). **Pas vérifié** : en jouant, en voiture face au soleil, images par seconde.

La ligne qui tourne le soleil est dans `HotPointCiel.cpp`, enregistrée seule : les changements de Codex dans ce fichier restent à lui.

### 31/12, nuit : le dehors d'après l'image A, et les caisses à l'endroit — à juger par le créateur

Skills utilisés : ue-assets (maillages neufs avec collision, passages vérifiés à la capsule).

**Caisses** (« la caisse n'est pas dans le bon sens ») : le côté vendeur du modèle est son flanc (+Y). Corrigé dans toutes les boutiques (`Commerces_Mobilier.csv`, `boutiques_donnees.py`) ; machine à café tournée vers le vendeur, inscription des sacs de farine vers la porte.

**Dehors** (cotes : `fournil.py` ; formes : `blender/fournil_dehors.py`) : cagettes de baguettes, miches et bâtards sous les deux vitrines ; présentoirs de pains en escalier derrière les vitres ; porte d'angle à petits carreaux (panneau fixe, passage, vantail) ; pierre chaude aux étages ; les deux angles arrondis ; enseigne dorée.

**Décisions** (les miennes) : les cagettes sont solides (abri bas pour la fuite, petites, le trottoir reste passant) ; on garde les six étages (la baisser changerait toute la ville) ; lumière dorée non touchée (réglage du ciel de toute la ville, à décider avec le reste).

**Planches** : `Saved/Claude/DA5/cote_a_cote/dehors_v2/`. **Vérifié** : `controler_fournil` vert ; `HotPoint.DA7`, `TM3.Vitres.Reseau`, `T03.Tables`, `T12.Tables` verts. **Pas vérifié** : à la main, de nuit, en voiture, images par seconde.

**Restent visibles dehors** : lumière blanche et froide (image : dorée) ; lettres de l'enseigne sans empattements ; stores raides ; ni platane, ni passants, ni lampadaire, ni halle en face ; vitrine du côté petite rue peu garnie.

**Attention** : la pierre, l'or de l'enseigne et le retrait des anciennes tables sont dans `HotPointFournil.cpp` (fichier de Codex, non enregistré) : à enregistrer avec DA7.

### 31/12, soir : salle retournée et resserrée (« adapte-le intelligemment ») — à juger par le créateur

Skills utilisés : ue-assets (mêmes paquets réimportés, collision vérifiée à la capsule) ; ue-lighting (peu de lampes mobiles, une seule avec ombre, portée d'affichage bornée).

**Décisions** (les miennes, d'après les deux images) : on entre par la porte d'angle et on voit le four au fond à gauche ; comptoir courbe à droite ; salle visible d'environ 7 à 9 m sur 9,5 m (repère de salle dans `fournil.py`, `salle(g, s)`). Le surplus passe derrière des murs : **atelier** (porte de la petite rue) et **réserve** (porte de la cour, porte de gauche, coffre), reliés entre eux ; la boutique garde sa surface totale et ses sorties. Les sandwichs restent en vente (soin du jeu) : étalage resserré dans le sens du comptoir (`HotPointCommerceObjets.cpp`, un pas par côté).

**Planches** : `Saved/Claude/DA5/cote_a_cote/salle_v5/`. **Sauvegarde d'avant** : `HorsProjet/avant_DA5_3112/`.

**Vérifié** : `controler_fournil` vert (10 trajets, 6 murs, vendeur visible des clients) ; `HotPoint.DA7` (braquage à deux sur le Fournil compris), `TM3.Vitres.Reseau`, `T03.Tables`, `T12.Tables` verts. **Pas vérifié** : en jouant à la main, de nuit, images par seconde.

**Restent visibles dedans** : vendeur d'une tenue sans rapport (image : boulangère et client) ; vitrine et murs moins garnis que l'image ; plafond à caissons moins serré ; sol en damier plus régulier ; sachets de sandwichs un peu plats. **Dehors : rien changé** (immeuble, étals, porte, rue) : c'est la suite.

**À enregistrer avec DA7** (fichiers de Codex, non suivis ou modifiés par lui, où j'ai adapté ses places) : `HotPointFournil.cpp/.h` (habillage, lampes, pénombre de la salle), `HotPointS13ReseauTest.cpp` (places du braquage d'essai). `comparer_fournil.py` s'appuie sur la caméra ajoutée par DA7 à `photos_jeu.py`.

### 31/12 : planches au même angle (remplacent le tableau du 30/12 ci-dessous, en partie périmé)

Skills utilisés : aucun (photos et comparaison seulement). `python -I Tools/ville_neuve/comparer_fournil.py <lot>` (s'appuie sur la caméra à part ajoutée par DA7 à `photos_jeu.py`). Résultat : `Saved/Claude/DA5/cote_a_cote/etat_3112/` (`planche_dehors_1.jpg`, `planche_dedans_1.jpg`, et une 2e vue de chaque). Aucun paquet Unreal écrit.

**Codex travaille sur le même sujet** ([DA7](DA7-graphismes.md), 31/12, non enregistré) : façade, enseignes, stores, poutres, comptoir ajoutés par le jeu au chargement (`HotPointFournil.cpp`). Partir de là, sans le refaire.

| Où | Écart vu sur les planches |
| --- | --- |
| Dedans | salle **en miroir** (four à droite, comptoir à gauche) |
| Dedans | environ deux fois trop large (15 m), grand sol vide, table au milieu |
| Dedans | comptoir court, droit, vitrine presque vide ; murs hauts nus |
| Dedans | lumière claire et uniforme ; damier dur ; four orange à grosses briques ; ni boulangère ni client visibles |
| Dehors | immeuble de six étages, blanc et froid, à pans plats (image : pierre chaude, angle arrondi, plus bas) |
| Dehors | pas de cagettes de pains, porte sans menuiserie, four invisible depuis la porte |
| Dehors | rue sans platanes, passants ni lampadaires ; halle absente sous cet angle |

**Ordre proposé, en attente de son accord** : 1. retourner la salle et la resserrer à environ 8 m (le reste derrière une cloison : fournil ou réserve, les deux sorties gardées), caisse et vendeur suivis dans `Data/Commerces_Mobilier.csv` ; 2. comptoir long en courbe et meubles muraux ; 3. lumière et sol ; 4. étals et porte, puis immeuble ; 5. personnages et rue. Une planche à chaque étape.

### Écarts relevés par moi en comparant (pas une liste dictée par lui : lui demander s'il en voit d'autres)

| Dehors | Image A | En jeu |
| --- | --- | --- |
| Immeuble | pierre claire ancienne, angle arrondi, volets verts, balcons en fer | tour grise moderne à bandeaux de verre : **le plus gros écart** |
| Devanture | boiserie vert sombre, enseigne dorée « LE FOURNIL DES HALLES » | montants beiges, panneaux blancs vides, aucune enseigne dehors |
| Stores | toile rayée vert et crème | dalles blanches plates |
| Étals | cagettes de pains sur le trottoir | rien |
| Rue | platanes, passants, lampadaires, halle en vue | palmiers, rue vide, poubelle seule, grande dalle nue |
| À côté | façade continue | passage éclairé comme une pièce vide, porte noire |

| Dedans | Image A | En jeu |
| --- | --- | --- |
| Volume | resserré, chaleureux | très grand, sol vide au milieu |
| Comptoir | long, en courbe, vitrine pleine sur plusieurs niveaux | droit, court, vitrine peu remplie |
| Murs | meubles hauts chargés des deux côtés, plantes, cadres, ardoises | grands pans nus, un seul meuble au fond |
| Plafond | caissons serrés, bois sombre | poutres espacées sur fond clair |
| Lumière | sombre et dorée, ombres marquées, le four ressort | claire et uniforme |
| Sol | tomettes en losanges, motif doux | damier régulier très contrasté |
| Four | maçonné dans l'angle, dôme à petites briques | posé seul contre un mur, grosses briques |
| Personnes | boulangère, vendeuse, clients | un seul vendeur tiré au hasard par le jeu (tenue sans rapport), aucun client |
| Objets du jeu | — | sachets « BREAD » rouges et pains en papier posés par le jeu, un à cheval sur le bord du comptoir |

**Ordre conseillé** : (1) immeuble d'angle et devanture (sans eux rien ne ressemble à l'image) ; (2) volume, comptoir et murs de la salle ; (3) lumière et sol ; (4) vendeuse, boulangère, clients ; (5) à chaque étape, **une planche image A / photo côte à côte, même angle**, montrée au créateur avant de continuer.

### Ce qui est fait et enregistré (à garder ou à refaire)

- Commits `e0315e40b` (volumes), `4c4361295` (matières, lumière), `61029c8f7` (objets des packs), `f53f804a7` (four, pains, décor, lampes).
- Chaîne : `blender/fournil_blocs.py` et `blender/fournil_decor.py` (Blender sans fenêtre, `BLENDER_USER_EXTENSIONS` d'abord), puis `python -I Tools/ville_neuve/lancer_unreal.py poser_fournil --rendu`, puis `controler_fournil` (sans `--rendu`), puis les photos. Cotes dans `fournil.py`, objets dans `objets_fournil.py`, matières dans `matieres_fournil.py`.
- Vérifié : passage à pied vert (`CONTROLE OK`). Essais réseau verts au 29/12 sur l'état des matières, **pas relancés depuis**. Jamais vérifié : deux joueurs dans la boutique, braquage joué dedans, nuit, images par seconde.
- `photos_jeu.py` (toute la ville) photographie vers 90 cm du sol au lieu de la hauteur des yeux : corrigé pour le Fournil seulement.

**Références (sur le PC, hors Git)** : `Saved/Claude/Style/references_robrun/` (6 images), `Saved/Claude/DA5/comparaison.jpg` (côte à côte), `Saved/Claude/DA5/recul/` (nos boutiques à 9 m et 20 m). Style : [DA3](DA3-charte-fortnite-robrun.md). Secteurs : [DA2](DA2-ville-par-secteurs.md). Travail de Codex : [DA4](DA4-plan-graphique.md).

## Verdict, face à ROB RUN (mon avis, à partir des images)

| Point | Note /20 | Ce qui se voit |
| --- | --- | --- |
| Taille des pièces | 6 | 8,5 × 6 m, plafond 3,45 m : des vitrines profondes, pas des lieux |
| Détail et objets | 6 | une dizaine de formes, bouteilles et boîtes en cubes, miroirs en rectangles |
| Matières | 6 | aplats beiges et bruns ; ni bois, ni carrelage, ni marbre, ni métal |
| Lumière | 7 | tout est éclairé pareil ; pas d'ombres, pas de coins chauds |
| Vie | 4 | un vendeur immobile, aucun client |
| Façade de boutique | 9 | enseigne et store posés sur un immeuble qui ne leur ressemble pas |
| Décor autour | 10 | palmiers et platanes mêlés, arbres devant les vitrines, grande route vide |

## Les bonnes questions, et mes réponses

**Comment obtenir ces graphismes ?** Pas en retouchant 108 boutiques d'un coup. **Une seule boutique témoin, finie à fond**, comparée aux images ROB RUN, notée par le créateur. Ensuite on recopie la recette.

**Qu'est-ce qui fait la qualité chez eux ?** De grandes salles, beaucoup d'objets placés avec une histoire (argent sur le comptoir, sacs, plantes), 3 ou 4 belles matières par pièce, une lumière chaude avec des zones d'ombre, des gens qui bougent, une pièce maîtresse qu'on retient (table de roulette, logo doré).

**Comment garder la cohérence ?** Une seule matière mère et la palette DA3, les mêmes arrondis, la même densité de détail, une seule recette de lumière, et la scène témoin (tout nouvel objet photographié à côté d'un personnage, d'une voiture et d'un immeuble). Les packs installés sont réalistes à textures photo : **on repeint des copies**, jamais tels quels.

**Et avec du recul ?** Une boutique se juge à 2 m, à 10 m et à 20 m. La façade, l'immeuble au-dessus et la rue se dessinent **ensemble**, pas l'un après l'autre.

## Décision proposée (à confirmer par le créateur)

**12 grandes boutiques aux Halles à la place des 108 échoppes** : supérette, boulangerie, café-bistrot, tabac-presse, pharmacie, boucherie, coiffeur-barbier, fleuriste, librairie, quincaillerie, restaurant, primeur-poissonnerie. Elle remplace la règle « 60 % des boutiques ouvertes » du 28/12. Les autres devantures : rideau baissé ou vitrine peu profonde, sans entrée.

- **Taille** : 12 à 16 m de large, 12 m de fond (les immeubles font 14 m), plafond 4 m si le rez-de-chaussée le permet (à mesurer). Trois à quatre fois la surface d'aujourd'hui.
- **Jeu** : deux sorties (rue et porte arrière sur cour) pour qu'un voleur ne soit pas coincé et que la police n'ait pas qu'une porte à tenir. Butin à remonter puisqu'il y a moins de cibles (`Tools/economie/simuler.py`), sans gonfler le total d'une partie.
- **Immeubles** : là où une grande boutique s'installe, réunir 2 ou 3 immeubles étroits en un seul, mieux dessiné.

## Liste des manques

« Pack » = présent dans `Content/`, à repeindre sur copie. « À créer » = **3 choix notés /20 au créateur avant** (règle du projet). Aucun achat sans son « oui ».

### A. La pièce

| Manque | Faire | Source |
| --- | --- | --- |
| Surface et plafond | nouvelles pièces 12-16 × 12 m ; relever le plafond | `boutiques_plan.py` (`PROFONDEUR` = 6), `salles.py` (`H` = 3,45) |
| Découpage | entrée, salle, comptoir, arrière-boutique avec coffre, porte arrière | à dessiner par métier |
| Volume | poteaux, poutres ou faux plafond, niche, une marche, cloison basse | à créer |
| Menuiseries | encadrements, plinthes, corniches, porte vitrée avec poignée | à créer |

### B. Les matières

| Manque | Faire | Source |
| --- | --- | --- |
| Matière mère peinte | une seule, avec variations (usure, arêtes claires, ombres de creux) | à créer |
| Sols | parquet, carreaux, damier, terrazzo, marbre | à créer (textures peintes) |
| Murs | enduit, lambris, brique peinte, faïence, papier peint | à créer |
| Bandes de détails | une planche commune (moulures, joints, métal) | à créer |
| Vie sur les surfaces | affiches, ardoises, étiquettes de prix, traces au sol | à créer (décalques) |

### C. La lumière

| Manque | Faire |
| --- | --- |
| Lumière modelée | par boutique : une chaude principale, 3 à 6 accents, des coins sombres ; ombre sur 1 ou 2 |
| Pièces en un seul gros objet (`VN_Salles`) | **murs, sols et plafonds séparés**, un jeu par boutique : la lumière d'Unreal les traite mal en un seul bloc (à vérifier sur la boutique témoin) |
| Réglages coupés | `r.Shadow.Virtual.Enable=0` (plantages depuis le 23/10) et `r.Lumen.TraceMeshSDFs=0` : les essayer sur la seule boutique témoin, les laisser coupés si ça plante ou rame |
| Nuit | intérieurs chauds mais pas orange uni ; fenêtres des étages avec rideaux et pièces suggérées, pas jaune ou noir uni |

### D. Objets par métier

| Métier | Ce que nos packs donnent | Manque (pièce maîtresse en gras) |
| --- | --- | --- |
| Supérette | `StorePropsCollection` : rayons, frigos, congélateurs, épicerie, caisses | chariots peints, **mur de frigos** éclairé |
| Primeur-poissonnerie | `StorePropsCollection` : fruits, légumes, poissons | **étal à glace**, balances, ardoises |
| Boucherie | `StorePropsCollection` : viandes | **vitrine réfrigérée**, crochets, billot |
| Boulangerie | pains | **four à bois**, vitrine à gâteaux |
| Café-bistrot | `HQ_ResidentialHouse` : tables, chaises ; bouteilles et machine à café | **comptoir en zinc**, banquettes, percolateur |
| Restaurant | `HQ_ResidentialHouse` : cuisine, tables | nappes, cuisine ouverte avec **passe** |
| Tabac-presse | paquets, livres | **présentoir à journaux**, jeux à gratter inventés |
| Pharmacie | peu | **croix verte**, tiroirs, rayons blancs |
| Coiffeur-barbier | miroirs, lavabos (peu) | **fauteuils de barbier**, bacs, poteau tournant |
| Fleuriste | pots (`Mega_Street_Props_Pack`) | **bouquets et seaux de fleurs** |
| Librairie | livres, étagères | **grande bibliothèque**, échelle, fauteuil |
| Quincaillerie | outils (`StorePropsCollection`, entrepôt) | **mur d'outils**, pots de peinture |
| Banque, bijouterie, armurerie | `ModularBank`, `Commerces`, `Gun_Shop` | refaire au même niveau, après les boutiques |

Dans toutes : plantes, tapis, horloge, caméras, extincteur, cartons, sac, panneau « sortie », argent et objets à voler visibles (dorés, DA3).

### E. La vie

| Manque | Faire | Source |
| --- | --- | --- |
| Clients | 2 à 4 par boutique ouverte, qui regardent, paient, fuient à la vue d'une arme | `Vendors_And_Customers/Animations` (Customer) |
| Vendeurs | gestes du métier, pas un piquet | idem (Cashier, Bartender, Chef, Salesman, Server) |
| Tenues | tablier, blouse, tenue du métier ; pas la même personne partout | à créer (3 choix) |
| Personnages au style | rappel : 3 choix jamais tranchés (packs, à partir d'une image, retoucher les actuels) | décision du créateur |
| Ambiance sonore | clochette de porte, four, frigo, rue ; aucune voix | `Audio`, `Sons` |

### F. La façade et l'immeuble

- Rez-de-chaussée haut, vitrage du sol au linteau, porte large, seuil, **un auvent ou un porche**, grande enseigne avec nom et logo inventés (pas « BOULANGERIE » tout court).
- L'immeuble au-dessus reprend une couleur ou une matière de la boutique ; une corniche marque la jonction.
- Moins de trames identiques : retraits, angles arrondis, loggias, toits différents. Pas deux voisins de la même famille.
- Fenêtres avec encadrements épais et rideaux ou volets, pas des carrés noirs.

### G. La rue et le décor autour

- **Une seule essence d'arbre par rue** : platanes aux Halles, palmiers réservés au front de mer. Aucun arbre à moins de 6 m devant une entrée ou une enseigne. Tronc du palmier à refaire (dents de scie).
- Terrasses avec parasols, étals débordants, vélos, scooters, caisses de livraison, jardinières, lampadaires réguliers, bancs tournés vers quelque chose (pas au milieu d'un angle).
- Trottoirs : bordures, grilles, reprises, deux revêtements. Chaussée plus étroite à l'œil : stationnement, piste, marquages. La partie voirie de DA4 (1C) reste à finir.
- Piétons : plus nombreux devant les boutiques.
- Voitures : **plus tard** (demande du 28/12). Noté au passage : la petite citadine verte a des taches blanches sur le toit.

## Ordre de construction (autre session)

1. **Trois images** d'une grande boutique témoin (boulangerie ou café à l'angle face au marché), au créateur ; il choisit.
2. Gabarit en blocs gris dans le jeu : taille, sorties, circulation. Vérifier à pied, à deux.
3. Matière mère, sols, murs ; puis lumière.
4. Objets, pièce maîtresse, clients et vendeur.
5. Façade, immeuble au-dessus, rue devant (arbres, terrasse, trottoir).
6. Photos à 2, 10 et 20 m, jour et nuit, à côté des images ROB RUN. **Note du créateur : 16/20 au moins** avant de recopier.
7. Recette écrite, puis les 11 autres, une par une.

**Une boutique est finie quand** : 150 m² au moins ; 4 matières au moins ; 40 objets au moins dont une pièce maîtresse ; 2 sorties ; des clients et un vendeur qui bougent ; 3 lumières dont une avec ombre ; une façade et un nom à elle ; essai réseau vert (vitres, braquage) ; photos regardées.

## Étape 1 : trois images proposées (29/12, soir) — le créateur a choisi A, le Fournil

Planche : `Saved/Claude/DA5/concepts/planche_boutique_temoin.jpg` (hors Git). Images ElevenLabs `gpt-image-2`, 552 crédits de l'abonnement (ChatGPT était à sa limite), 0 €. Faites à partir d'un texte, sans notre capture : la rue n'est pas exactement la nôtre et le rendu est plus réaliste que ne sera le jeu.

| Choix | Ma note | Pour | Contre |
| --- | --- | --- | --- |
| A · Le Fournil des Halles (boulangerie, four à bois) | 17 | claire, chaude, une pièce maîtresse qu'on retient, pains dans nos packs, vert pétrole du marché | immeuble ancien au-dessus |
| B · Café du Cadran (bistrot, zinc, horloge) | 14 | belle, rappelle l'horloge du marché | sombre (un personnage en noir s'y perd), moulures et chaises très fines à refaire |
| C · Maison Braise (moderne, hotte cuivre) | 16 | la plus proche de ROB RUN, volumes simples, immeuble moderne | grise et sombre, moins « marché » |

Possible aussi : la salle de A sous l'immeuble moderne de C.

**Relevé pour le gabarit** : rez-de-chaussée de 4,5 m (`Tools/ville_neuve/moderne.py`, `RDC`), donc un plafond de 4 m passe. L'immeuble d'angle du café témoin (emprise 40) a des côtés de 12,2 m, 6,7 m (pan coupé) et 19,1 m et porte `HALLES_B042`, `B040` et `B039` : les réunir ; la profondeur de 12 m reste à vérifier au gabarit.

## Étape 2 : le gabarit (29/12, soir)

Skills utilisés : ue-assets (sol, murs, plafond en pièces séparées ; collision sur la géométrie ; pas de gros maillage fusionné à la main).

- **Place** : immeuble d'angle 40, face au marché. Salle d'environ 160 m² (15 m de devant, 10,5 m de fond), arrière-boutique de 2,4 m, plafond 4 m. Plan et mesures : `Tools/ville_neuve/fournil.py` (seule source des cotes).
- **Sorties** : les trois portes de rue des anciennes façades, plus la porte de l'arrière-boutique sur la cour.
- **Passage vers la rue** : la cour de l'îlot était fermée de tous côtés, la porte arrière aurait été un piège. Un passage de 3,2 m est ouvert à côté de la boulangerie (une vitrine retirée, un panneau de cour retiré).
- **Commerces** : `HALLES_B042` devient « Le Fournil des Halles » ; `HALLES_B039` et `HALLES_B040` disparaissent des tables (106 échoppes au lieu de 108). Caisse et vendeur le long du mur de droite, comme sur l'image A (lignes propres au lieu dans `Data/Commerces_Mobilier.csv`).
- Le décor de café de DA4 à `HALLES_B042` est retiré de la carte (le script et le fichier restent).
- Reste à faire avant livraison d'un jeu construit : refaire les tables `DT_*` d'après les CSV.
- **Outils** : `blender/fournil_blocs.py` (blocs), `poser_fournil.py` (pose), `controler_fournil.py` (passage à pied), `photos_fournil.py` (8 photos dans `Saved/Claude/DA5/photos/`).
- **Vérifié (29/12)** : 8 trajets libres à la taille du joueur (4 portes, comptoir, arrière-boutique, cour, passage) ; 4 murs qui doivent arrêter arrêtent ; vendeur visible depuis la place des clients ; 8 photos regardées ; `T03.Tables` et `T12.Tables` verts.
- **À deux joueurs** (`S13.Reseau`, `S13.ServeurDedie`, `S13.Tricheur`, `TM3.Vitres.Reseau`) : aucune vérification en échec, mais les quatre essais sortent rouges à cause d'erreurs des menus (`WB_SingleSettingBar`, `WB_ColorPicker`), sans rapport avec la boutique. Ces essais se jouent sur des cartes d'essai : **aucun braquage n'a été joué dans le Fournil même**.
- **Pas vérifié** : deux joueurs dans le Fournil, images de nuit, images par seconde.
- **Vu aux photos, pour l'étape façade** : les baies de la façade de gauche au-delà de la boutique montrent un mur nu ; la borne ronde du trottoir masque la boutique vue d'en face.

## Étape 3 : matières et lumière (29/12, soir)

Skills utilisés : ue-lighting (réglages de rendu du projet lus d'abord ; ombre sur une seule lumière, la principale).

- **Direction** : l'image A choisie par le créateur (carreaux terre cuite et crème, poutres et lambris de chêne, enduit crème) et la charte DA3 (une matière mère, aucune photo collée). Aucune texture fabriquée ni achetée.
- **Matière mère** `M_VN_Peinte` (`Tools/ville_neuve/matieres_fournil.py`) : motifs calculés (enduit, damier, lames, briques, marbre, uni), relief aux joints ; copies `MI_VN_F_*`. Elle resservira aux autres boutiques.
- **Forme** : lambris, chambranles, corniche, plafond à poutres croisées, cinq suspensions (`VN_Fournil_Boiseries`, `VN_Fournil_Suspensions`) ; pierre grise au sol du passage.
- **Lumière** : une principale chaude avec ombre sur la table, deux spots sur le comptoir, accents à l'entrée et au four.
- **Pièges** : réimporter par-dessus garde les anciennes matières (la pose recrée les pièces) ; dans un contrôle sans fenêtre, attendre chaque maillage avant de tester la solidité.
- **Vérifié** : contrôle à pied vert (8 trajets, 4 murs, vendeur visible) ; photos de jour regardées.
- **Restent en blocs** (étape 4) : four et sa bouche, vitrine à gâteaux, pains, sacs, coffre. **Pas vérifié** : nuit, deux joueurs dans la boutique, images par seconde.

## Étape 4 : les objets (29/12, nuit)

Skills utilisés : ue-assets (copies, instances, pas de Nanite sur des objets légers).

- **Copies repeintes** des packs dans `Content/VilleNeuve/Objets/Fournil` (originaux intacts) : baguettes, sacs de farine et de café, pots, corbeilles, assiettes, tasses, cafetière, table et chaises, plantes. 331 poses dans un seul acteur `VN_Fournil_Objets` (`Tools/ville_neuve/objets_fournil.py`).
- **Garni** : rayons du fond, étagères du vendeur, vitrine à deux étages, comptoir, table, devanture, sacs près du four, une table de café.
- **Écarté** : les pains emballés des packs (sachets d'usine), paniers en plastique, bacs.
- **Pièges** : une matière posée sur des instances doit l'autoriser (`used_with_instanced_static_meshes`), sinon gris à carreaux en jeu ; `?:` sur deux valeurs à la fois ne compile pas pour les maillages Nanite ; `photos_jeu.py` place les yeux 160 cm au-dessus du joueur au lieu de 68 : **toutes ses photos sont prises vers 90 cm du sol** (corrigé pour le Fournil seulement).
- **Vérifié** : contrôle à pied vert (8 trajets, 4 murs, vendeur visible) ; photos de jour regardées, à hauteur des yeux.
- **Restent** : le four (encore en blocs), pains ronds et viennoiseries (absents des packs), coffre en bloc. **Pas vérifié** : clients en partie, nuit, deux joueurs dans la boutique, images par seconde.

## Étape 4 bis : le four et le décor modelés (30/12)

Le créateur a choisi « fabrique-le, avec Blender, pour le meilleur résultat » (choix A).

- **`Tools/ville_neuve/blender/fournil_decor.py`** (repère de la boutique) : four en dôme (briques une à une, bouche à claveaux, feu, niche à bois, conduit, pelle), coffre-fort à volant, ardoises « Nos pains » et « Viennoiseries », lettrage « Le Fournil des Halles », horloge, abat-jour ronds ; objets : miche, bâtard, croissant, pain au chocolat, chausson, brioche, tarte, corbeille d'osier, sac « Farine », paquet, plateau.
- **Matières** : motif 6 (flamme qui vacille), motif 7 (taches en volume). Une projection à plat sur un objet rond y faisait des veines de bois : tout ce qui est rond passe en motif 7.
- **Aperçus** : faces arrière masquées (`use_backface_culling`), sinon une face à l'envers passe en aperçu et disparaît en jeu. La boutique est un repère en miroir : le texte d'un mur s'oriente avec `h x r`.
- **Pièges** : `poser_fournil` se lance avec `--rendu` (la matière mère se recompile) ; les sacs derrière le four ne se voyaient de nulle part.
- **Restent** : clients dans la salle, photos de nuit, façade, immeuble et rue (étape 5). **Pas vérifié** : deux joueurs dans la boutique, images par seconde.

## Précautions pour la session qui construit

- **Codex travaille dans le même dossier** : regarder `git status` et la file (`D:\Hot Point\HorsProjet\FILE-UNREAL.md`) avant tout ; ne toucher aucun fichier non enregistré qui n'est pas à soi.
- Le café témoin `HALLES_B042` porte le décor de Codex (`blender/da4.py`) : le refaire avec la nouvelle pièce, ne pas l'écraser sans le reprendre.
- Ne pas lancer `tout_construire.ps1`. Verrouiller les fichiers Unreal (LFS). Tables `DT_Lieux`, `DT_Butin`, `DT_TypesLieux` à refaire après les CSV.
- Images par seconde : optimisation reportée (DA4), mais noter ce qui ralentit.

## Sources de méthode

- [Ville stylisée en kit modulaire (80.lv)](https://80.lv/articles/creating-a-stylized-barcelona-environment-using-a-modular-architecture-kit/) : modules, matières répétables, planches de détails.
- [Kit modulaire et matière mère (80.lv)](https://80.lv/articles/see-how-to-set-up-a-space-station-modular-environment-with-maya-unreal-engine-5) : une seule planche de détails se répète trop sans matière mère.
- [Lumen, guide de performance (Epic)](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine) et [détails techniques](https://dev.epicgames.com/documentation/ja-jp/unreal-engine/lumen-technical-details-in-unreal-engine) : intérieurs en éléments séparés (citation relevée sur un forum, à confirmer sur la page).
