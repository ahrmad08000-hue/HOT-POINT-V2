# TC1 — Les voitures du dossier MODELES_3D (carrosseries détaillées)

| Champ | Valeur |
| --- | --- |
| Statut | **11/11 (sous-session S2 voitures-police)** : mise d'accord avec les règles du 11/11 faite (section ci-dessous) ; les 20 voitures jouables nettoyées (logos réels retirés), importées dans Unreal et montées dans le jeu (peinture, version préparée, livrée et feux de police décidés par le serveur) ; PACK_CONDUITE branché (peintures, textures, pièces, équipement de police, gyrophares et halos du plugin) ; essais et photos : voir « Rapport du 11/11 » ; restent les éléments des autres sessions (circulation, voitures garées, dégâts) et l'essai du créateur |
| Agent | Claude Code d'Ahrmad, session dédiée **voitures-3d** (06-08/11), puis sous-session **S2 voitures-police** (11/11, `TASKS/SOUS-SESSIONS-ASSETS-1111.md`) |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout ; la physique et le mouvement ne changent pas. **Valeurs répliquées (11/11)** : la voiture du paquet `NomVoiture` et le type `TypeVoiture` (existants) donnent la carrosserie ; **une valeur nouvelle** `Habillage` (`FHotPointHabillageVoiture`, `Vehicles/Habillage/HotPointHabillage.h` : 1 octet de peinture, 1 octet d'état : version préparée ; OnRep sur chaque machine) ; une RPC du conducteur, `ServeurDemanderHabillage`, toujours refusée (essai du tricheur) ; **gyrophares** : lus sur chaque machine de l'état de la sirène de S1 (`GyropharesVoulus`, décision de la coordinatrice du 11/11 : un seul état de sirène) ; l'état des morceaux abîmés appartient à T02h et à la casse (E9). Feux stop : déduits sur chaque machine de la vitesse répliquée (E10), rien de neuf. **Serveur dédié** : aucun maillage, aucune texture, aucun son de TC1 chargés ; les collisions restent les boîtes d'aujourd'hui (voiture : boîte du paquet ; voitures garées : boîtes de `voitures.py`, E5) |
| Branche | branche TM3 (une seule branche, règle de la session d'origine du 06/11) ; enregistrement par `Tools/ville_neuve/enregistrer.py --seulement=…` (chemins ajoutés par la session d'origine le 06/11) |
| Dépend de | les réponses du créateur (fin de fiche) ; T02h (moteur cassé, épave) et casse-objets (vitres, portes) pour E8 et E9 ; commissariat (cour, E4) ; carte-tm3 (places des voitures garées, E5) ; pnj-civils / TM2 (circulation, E6) ; ressources et conduite (sons, E13) ; piste (description de la voiture, E2) ; décision générale 1 de `TASKS/JEU-COMPLET.md` §7 (la carte du jeu complet) |
| Budget prévu | 0 $ (aucun achat ; Blender et Unreal déjà sur le PC ; son d'alarme demandé en CC0) ; envoi Git LFS seulement après le « oui » du créateur (question 6) |

## Objectif

Les voitures du jeu ont des carrosseries belles et détaillées pour les 10 voitures de police, les 10 voitures des bandits, les voitures garées et la circulation. Toutes les marques, logos, plaques, emblèmes, inscriptions et noms visibles sont fictifs et créés pour POINT CHAUD. Les véhicules peuvent partager un système de conduite ou utiliser des comportements distincts ; le serveur décide des règles multijoueurs.

## Mise d'accord avec les règles du 11/11 (S2)

Règles lues : `GAME_DESIGN.md` §1, §3, §6 (« Véhicules »), §8, §9, §12, §13, §17 ; `Docs/Propositions/Voitures-deblocage.md`. Ce qui change dans cette fiche :

| Règle du 11/11 | Effet sur TC1 |
| --- | --- |
| 7 policiers au plus (§3), places vides tenues par des policiers IA **à pied** | Les 10 voitures de police restent (choix du créateur) ; la cour (E4) garde une place par modèle, 10 places : le policier choisit son modèle. Aucune voiture pour la police IA. |
| Carte remise à zéro à chaque partie (§1), rien gardé (§12) | E19 : les 10 voitures rares sont tirées **à chaque partie** (et non « à chaque journée de jeu »). La peinture et la version de chaque voiture sont tirées par le serveur à son apparition : rien n'est sauvegardé. |
| Marques, logos, plaques, inscriptions : tout fictif (§13) | Les logos d'origine ne sont plus gardés (la réponse du 06/11 « laisse-les » est remplacée par la règle du 11/11) : `nettoyer.py` les retire (E12, méthode plus bas) ; plaques inventées ; noms inventés (aucun nom de constructeur, ni dans les peintures). |
| Aucune personnalisation de performances en garage sans décision du créateur (§6, l.281) | Le tuning du pack (`DVK_TuningParts.csv`, 2 077 pièces ; 377 jeux de `GAMEPLAY_A`) n'est **pas** appliqué à la conduite : seules les pièces **visibles** (planche B) servent, en version « préparée ». |
| Déblocage (proposition `Voitures-deblocage.md`, non validée) | Rien n'est verrouillé dans le code ; le serveur décide de l'habillage, donc une récompense visuelle (livrée du modèle, plaque dorée : idées 1, 5, 8) pourra passer par lui sans changer le réseau. |
| Moteur cassé décidé par le serveur (§6, T02h) | Inchangé : TC1 ne touche ni aux points de vie ni à la conduite ; la caisse abîmée (E9) attend T02h. |
| Sirène : un policier au volant (§6) ; gyrophare en version 1 | Partage avec S1 (sons, 11/11) : la **sirène** (état répliqué, touche G, son) est dans `UHotPointSonVoiture` (S1) ; les **gyrophares** (rampe, optiques, spots, halos) sont ici et **lisent la sirène de S1** (`AHotPointVoiture::GyropharesVoulus`, une ligne posée par S1 à son tour ; décision de la coordinatrice du 11/11 : un seul état, celui de S1, qui refuse un bandit au volant). |
| Bus, camions, camping-cars exclus ; circulation non volable | Inchangé (E6, E20) ; la circulation est la sous-session S3. |

## Travail du 11/11 (S2) : méthode, décisions, références

**Se renseigner (10 jeux, étape 1 des éléments E7, E10, E11, E14, E15 et de la police)** : *GTA V / GTA Online* (police, sirène sur une touche, peintures d'usine tirées, préparation visible), *Forza Horizon 5* (roues, peintures à vernis et paillettes, kits « Forza Aero »), *Need for Speed Heat* et *Unbound* (police de nuit, gyrophares très lisibles, voitures préparées), *NFS Hot Pursuit Remastered* (police en voitures de sport : livrées marquées et banalisées, rampe sur le toit), *The Crew Motorfest*, *CarX Street* (référence du créateur : préparation visuelle), *Gran Turismo 7* (peintures), *Watch Dogs 2* et *Mafia Definitive Edition* (polices de ville lisibles), *Driver San Francisco* (gyrophares en alternance). Ce qu'on en garde : la police se reconnaît de loin (couleur, rampe, éclats bleus en alternance) ; la sirène s'allume d'une touche par le conducteur ; les peintures sont des teintes d'usine sobres ; la préparation se voit (pare-chocs, aileron, bas de caisse) sans changer la conduite ; les roues tournent et braquent comme la physique.

**Chaîne (E1), sans écran** : `Tools/voitures_3d/lot_voitures.py` → Blender (`blender/nettoyer.py`) pour chaque voiture : logos retirés, plaque inventée, pièces de préparation en morceaux `KIT_*`, équipement de police, pivots des roues, portes (charnière avant), capot (bord arrière), coffre (bord avant), export `<Nom>.glb` (contrôle) et `<Nom>_UE.glb` (chaque morceau ramené à son pivot) ; gros plans `logos.png` (8 vues, `blender/controle_logos.py`) ; puis Unreal sans écran (`lancer_unreal_tc1.py importer_voitures`) : import glTF par Interchange (un maillage par morceau, Nanite sauf vitres), peinture du jeu sur les matières de caisse, optiques de police, ensemble visuel `DA_<Nom>` du plugin DVKPresentation.

**Décisions (règle « Décider soi-même »)**

1. **Logos réels retirés automatiquement, puis contrôlés à l'œil** (8 vues par voiture) : objets et matières au nom de logo, d'emblème, d'autocollant ou de marque ; faces de logo sur la tôle (matière ou texture au nom de marque, moins de 0,25 m²) ; petites pièces plates non peintes (0,8 à 45 cm, moins de 22 cm de large et 2,5 cm d'épaisseur ; îlots reliés à 4 mm près pour les emblèmes « en miettes ») hors habitacle, échappement, essuie-glaces et **hors feux** (un rayon venu de l'extérieur qui touche d'abord un verre ou un feu garde la pièce) ; lettres en relief couleur caisse de moins de 10 cm. Les marques peintes dans la texture de caisse disparaissent en jeu : la caisse prend la peinture du jeu, sans texture. Référence : *GTA V* et *NFS* gardent des silhouettes reconnaissables mais sans aucun badge réel.
2. **Une seule matière de peinture pour toutes les voitures** (`M_PeintureVoiture`, vernis ClearCoat, paillettes) réglée par voiture par les données de primitive : 90 peintures dans `Data/Peintures.csv` (512 peintures du pack, filtrées : doublons, couleurs interdites hors police, sans couleur), **noms inventés** (« Rouge Braise »), familles de couleur pour les signalements (E2). Finitions communes du pack (chrome, caméléon, carbone) non prises : ni texture ni graphe dans le pack, et trop voyantes pour se fondre dans la circulation (*GTA Online* les réserve aux voitures de collection). Référence : *Forza Horizon 5* (une matière de peinture paramétrée).
3. **Version préparée tirée par le serveur une fois sur deux** pour les 10 voitures des bandits (Q1 C du créateur) : morceaux `KIT_X` montrés à la place de `X`. Référence : *CarX Street*, *NFS Heat*.
4. **Police** : livrée (patrouille et classique : caisse bleue #1F4FB8, portes blanches, « POLICE » en relief ; intercepteur : toute bleue, « POLICE » blanc ; banalisée : anthracite, sans inscription, gyrophare posé sur le toit seulement feux allumés) ; **rampe = celle de la voiture de police du dossier** (`MODELES_3D/Police/Vehicule_Police.glb`, ses pièces hautes : boîtier, optiques, pieds), mise à la longueur `longueur_feux_m` de chaque voiture ; **gyrophare** du dossier pour la classique et la banalisée. Lumière **bleue #3A7BFF** (`STYLE.md` §4) : optiques en alternance gauche et droite à la cadence du motif de `police.csv` (simple 2 Hz, double 2,5, triple 3, quadruple 3,5, stroboscope 6) ; gyrophares du plugin (2 spots dos à dos qui tournent à 540 °/s, valeurs lues du pack) **sans ombre** (coût à 14 joueurs) ; 4 halos (avant et arrière) en double éclat alterné. La voiture de police du dossier elle-même (une berline) n'est **pas** ajoutée aux 20 : sa livrée et sa plaque d'origine (inscriptions réelles) sont peintes dans sa texture, et le créateur a choisi 20 voitures. Références : *NFS Hot Pursuit Remastered*, *GTA V*, *Driver San Francisco*.
5. **Préréglages de physique** : `DVK_CarPresets_plugin_ready.csv` du pack comparé à `Plugins/DriftVehicleKit/DVK_CarPresets.csv` pour les 20 voitures (noms du pack → `car_xxx` par `top20.csv`) : 53 à 63 colonnes diffèrent par voiture (masse, rapports, couple, freins, ressorts…). **Décision : on garde celui du projet**, qui est celui du pack plus nos corrections (`Plugins/DriftVehicleKit/POINT_CHAUD.md` ; freins de la RX-7 FD et de la S2000 déjà relevés : 2 650 et 2 500 N·m contre 2 000 dans le fichier du pack) ; de plus la conduite en service est la conduite neuve (les préréglages ne servent qu'à la conduite du paquet, touche F7) : changer la sensation est l'affaire d'un essai du créateur, pas d'un fichier.
6. **Serveur dédié** : aucune voiture détaillée, aucun maillage ni texture ni son ; l'habillage (2 octets répliqués) y est gardé.
7. **Règle du créateur du 11/11, 16 h** (« ses assets sont déjà fonctionnels ») : plus de photos ni de planches de contrôle des voitures ; les essais portent sur notre code. Les gros plans `logos.png` faits avant 16 h restent comme trace du retrait des logos (règle §13).

## Les 59 voitures restantes de MODELES_3D (demande de la coordinatrice du 11/11 : tout asset utile sert)

**Décision (S2, 11/11)** : 44 prises, 15 écartées. Même chaîne que les 20 (`lot_voitures.py --autres` : logos retirés, plaques et noms
inventés), textures à 1 024 px au plus (poids du dépôt, mémoire : ce sont des voitures vues moins longtemps). Chacune roule avec **ses
propres réglages** du plugin (sa voiture du paquet : `Tools/dvk/car_rename_map.json` ; noms gardés retrouvés par le nombre de triangles des
fiches du pack ; la Civic Edition prend ceux de sa jumelle `car_012`).

| Rôle | Voitures | Données | Référence |
| --- | --- | --- | --- |
| **Voitures rares à voler** (E19) : 31 | Volute Spirale, Violane Polka, Garrick Doyen, Garrick Tonnerre, Garrick Orage, Volute Grelot, Volute Saccade, Volute Étincelle, Embrun Pépin, Embrun Météore, Kestrane Rafale, Volute Brise, Volute Zéphyr, Volute Alizé, Volute Tourbillon, Volute Toupie, Garrick Bélier, Garrick Taureau, Kestrane Glissade, Kestrane Virage, Kestrane Éclair, Kestrane Foudre, Kestrane Notable, Kestrane Dérive, Garrick Ranch, Garrick Étalon, Garrick Comète, Embrun Bourrasque, Embrun Ornière, Embrun Gravier, Embrun Ravine | `Data/CarrosseriesRares.csv` (camp `rare`, lu par `HotPointCarrosserie` avec les 20) ; peintures d'usine du pack (`Data/Peintures.csv`) ; voiture détaillée `DA_<Nom>` (comme les 20, sans version préparée) | *GTA Online* « Exotic Exports » (liste renouvelée, voitures recherchées) ; *Forza Horizon* (collection, « carnet de vol » de `Voitures-deblocage.md`) |
| **Voitures légères** (E5 garées, E6 circulation de S3) : 12 | Volute Pastille, Volute Bille, Volute Moka, Embrun Boîtier (citadines), Kestrane Escale, Garrick Prélat, Embrun Ricochet, Embrun Sillage (berlines), Kestrane Cabotage, Kestrane Remous, Embrun Caravelle, Volute Galet (breaks, monospace, petit 4×4) ; Embrun Sillage et Kestrane Remous remplacent le mini-camion et le camion-snack de la planche D | `Data/CarrosseriesLegeres.csv` (contrat de S3 : `modele` d'un seul tenant, `roue_modele`, cotes, `type_garee`, `teintes=COMMUNES`) ; `SM_<Nom>_Caisse` et `SM_<Nom>_Roue` dans `Content/Vehicules/Modeles3D/Legeres/` ; matières `M_CirculationCaisse` (teinte 0-2, saleté 3) et `M_CirculationFeux` (stop 4, clignotants 5-6, phares 7) ; 4 niveaux de détail, sans Nanite (vitres translucides : on voit le conducteur) | *GTA V* (circulation variée par silhouettes courantes, couleurs communes), *Watch Dogs 2* |
| **Scooter de décor** (E20) : 1 | Scooter Frelon | même tableau que les légères (sans roue à part, sans teinte) | décor statique (V1) |

**Écartées (15)** : bus (Mitsubishi Aero Star), semi-remorque, 2 camions Isuzu, camion-snack, mini-camion, 2 camping-cars, petit
utilitaire Acty, camion décoré : exclus de la V1 (`GAME_DESIGN.md` §6) ; la Crown de police du dossier : livrée et plaque à inscriptions
réelles peintes dans sa texture (§13) ; 3 variantes de la caisse de l'Embrun Frisson et une 2e 180SX : doublons, rien de plus pour le joueur.
**Pièces (~3 400)** : celles des 10 voitures de bandits servent déjà (version préparée) ; les autres (pièces des rares et des écartées) ne
sont pas prises : sans tuning de performance (GD §6, l.281) et sans garage, elles n'ajoutent rien de visible en partie ; elles serviront si
le créateur décide d'une personnalisation (version 1).

## Tableau de suivi (`TASKS/_CYCLE_COMPLET.md`)

Colonnes : 1 se renseigner · 2 fiche · 3 données · 4 serveur · 5 contenu · 6 interface · 7 deux camps et PNJ · 8 liens · 9 essais automatiques · 10 essai du créateur · 11 revue « rien ne manque » · 12 clôture. Étape 1 marquée ⏳ : la comparaison avec les jeux appréciés n'est pas encore faite pour cet élément (ce qui manque est écrit dans l'élément, ligne « À se renseigner »).

| Élément | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| E1 Chaîne d'import (dossier → Blender → Unreal) | ✅ étude §2, §4 | ✅ | ✅ `Data/Carrosseries.csv` (nom, modele3d) | ✅ rien côté serveur (dédié : rien de chargé) | ✅ 20 voitures (`Content/Vehicules/Modeles3D`, 11/11) | · (aucune) | ✅ police et bandits | ✅ plugin DVKPresentation, carrosseries | ✅ 11/11 `TC1.Import` | · | · | · |
| E2 Les 10 voitures des bandits | ✅ étude §2, §3.1 | ✅ Q1 C, Q7 A (06/11) | ✅ `Data/Peintures.csv` | ✅ habillage tiré par le serveur | ✅ 10 voitures, d'origine et préparées | · (aucune) | ✅ | ⏳ piste (familles de couleur prêtes) | ✅ 11/11 `TC1.Voiture`, `TC1.Reseau` | ⏳ | · | · |
| E3 Les 10 voitures de police (livrées, rampe) | ✅ étude §3.3, 10 jeux (11/11) | ✅ Q2 A (06/11) ; livrées 11/11 | ✅ `Data/CarrosseriesPolice.csv` | ✅ livrée décidée par le serveur ; gyrophares lus de la sirène de S1 | ✅ 10 voitures, rampe et gyrophare du dossier, « POLICE » en relief | · | ✅ | ✅ sirène S1 (`GyropharesVoulus`, à son tour), T08c (cour) | ✅ 11/11 `TC1.Voiture`, `TC1.Reseau`, `TC1.ServeurDedie` | ⏳ | · | · |
| E4 Les 10 voitures de police garées dans la cour | ✅ étude §3.4, fiche T08c | ✅ Q2 A (06/11) ; fournies par TC1 (session d'origine) | · | · | · | · | · | · | · | · | · | · |
| E5 Les voitures garées de la ville | ✅ étude §3.4, §5 | ✅ Q3 A (06/11) | · | · | ⏳ planche D | · | · | · | · | · | · | · |
| E6 Les voitures de la circulation | ✅ étude §3.4, §5 | ✅ Q3 A (06/11) | · | · | ⏳ planche D | · | · | · | · | · | · | · |
| E7 Les roues visibles | ✅ 10 jeux (11/11) | ✅ | ✅ pivots dans `DA_<Nom>` | ✅ rien de neuf (vitesse et braquage répliqués) | ✅ roues et étriers du modèle, tournent et braquent | · | ✅ | ✅ conduite neuve et du paquet | ✅ 11/11 | · | · | · |
| E8 Les vitres | ✅ étude §3.2 | ✅ | ✅ morceaux `*_VITRE` | · (casse-objets) | ✅ vitres à part, sans Nanite | · | ✅ | ⏳ casse-objets (bris) | ✅ 11/11 `TC1.Import` | · | · | · |
| E9 Portes, capot, coffre, pare-chocs séparés ; caisse abîmée | ✅ étude §3.2 | ✅ | · | · | · | · | · | · | · | · | · | · |
| E10 Phares, feux, rampe, alarme | ✅ 10 jeux (11/11) | ✅ | ✅ motifs de `police.csv` | ✅ gyrophares d'après la sirène de S1 ; phares et feux stop déduits sur chaque machine | ✅ phares la nuit, feux stop, rampe et optiques bleues, halos, spots | · | ✅ | ⏳ alarme d'une voiture volée (T04) | ✅ 11/11 `TC1.Voiture` | ⏳ | · | · |
| E11 Les peintures | ✅ étude §2, §5 ; 10 jeux (11/11) | ✅ Q1 C (06/11) | ✅ 90 peintures, noms inventés | ✅ couleur tirée par le serveur, demande d'un client refusée | ✅ `M_PeintureVoiture` (vernis, paillettes) | · | ✅ livrées police | ✅ piste (familles) | ✅ 11/11 `TC1.Donnees`, `TC1.Reseau` | ⏳ | · | · |
| E12 Marques, logos, plaques et noms | ✅ règle du 11/11 | ✅ | ✅ noms inventés (voitures, peintures) | · | ✅ logos retirés, plaques inventées (contrôle 8 vues : `Saved/Claude/TC1/propres/<Nom>/logos.png`) | · | ✅ | · | ✅ 11/11 `TC1.Donnees` | ⏳ | · | · |
| E13 Les sons de la voiture | ✅ étude §2, §3.5 | ✅ Q4 C (06/11) | · | · | · | · | · | · | · | · | · | · |
| E14 Les pièces de préparation | ✅ 10 jeux (11/11) | ✅ Q1 C (06/11) ; tuning de performance non pris (GD §6) | ✅ morceaux `KIT_*` | ✅ version tirée par le serveur | ✅ 10 bandits | · | ✅ | · | ✅ 11/11 `TC1.Voiture` | ⏳ | · | · |
| E15 L'intérieur (vues de l'habitacle) | ⏳ | ✅ | · | · | · | · | · | · | · | · | · | · |
| E16 Images par seconde (Nanite, niveaux de détail) | ✅ étude §5 | ✅ | · | ✅ dédié : rien de chargé | ✅ Nanite sauf vitres, gyrophares sans ombre | · | · | · | ✅ 11/11 tour de la ville à 14 joueurs : avec la circulation (S3) | · | · | · |
| E17 Rangement des fichiers lourds | ✅ étude §5 | ✅ Q6 A (06/11) | · | · | ✅ Git LFS : 1,1 Go pour les 20 voitures (mesuré le 11/11, poussé) | · | · | · | ✅ | · | · | · |
| E18 La voiture garée qui devient conduisible (vol) | ✅ étude §2, TM3 fonctions | ✅ | · | · | · | · | · | · | · | · | · | · |
| E19 Les voitures rares (37 voitures détaillées de plus) | ✅ GTA Online « Exotic Exports » [38] | ✅ décidé par la session, validé par la coordinatrice (07/11) | · | · | · | · | · | · | · | · | · | · |
| E20 Scooters décoratifs | Décor statique uniquement | Camping-cars exclus |

## Planches de choix (montrées au créateur le 06/11 au soir)

Tout logo, nom, emblème, inscription ou marquage réel présent dans un modèle ou une texture doit être remplacé par une création fictive avant import ; appliquer E12.

| Planche | Ce qu'elle montre |
| --- | --- |
| **A — Bandits d'origine** | Les 10 voitures des bandits choisies par le créateur, peinture d'usine (sans bleu vif ni orange vif) ; tous les logos et noms réels sont remplacés par l'identité fictive du jeu ; plaques selon E12 |
| **B — Bandits préparées** | Les mêmes, avec les pièces du dossier : pare-chocs, aileron, bas de caisse (1 à 4 pièces selon la voiture), peintes comme la caisse |
| **C — Police** | Les voitures de police peuvent être marquées ou banalisées ; marques, logos, noms, insignes et marquages exclusivement fictifs. |
| **D — Circulation et voitures garées** | 12 modèles légers de voitures particulières (25 000 à 120 000 triangles) : citadines, compactes, berlines, breaks, monospaces et petits SUV ; aucune camionnette, aucun mini-camion et aucun camion-snack. Les deux modèles utilitaires de la sélection initiale sont remplacés par deux voitures particulières légères choisies dans l'inventaire ; couleurs courantes (teinte posée sur la texture). Marques, logos, noms et plaques exclusivement fictifs selon E12 |

**Pistes de remplacement des deux utilitaires (non sélectionnées, pas encore importées)** : choisir deux silhouettes de voitures particulières compactes dans l'inventaire, avec une cible de 25 000 à 120 000 triangles et des textures légères. Les fichiers `Honda_N_One.glb`, `Honda_NBOX.glb` et `Honda_Civic_VI.glb` ne sont que des pistes de géométrie, pas des identités de véhicules autorisées : avant toute importation, supprimer ou remplacer les noms de fabricants, emblèmes, logos, plaques, inscriptions, marquages et références visuelles réelles par des créations fictives POINT CHAUD. Si une silhouette reste immédiatement reconnaissable comme un modèle réel, la styliser ou choisir une autre carrosserie. Le choix final se fait après rendu comparatif sous quatre angles ; les 12 types de stationnement restent inchangés.

Les marques, logos, emblèmes, inscriptions et noms réels présents sur les modèles sont retirés ou remplacés par des créations fictives propres à POINT CHAUD. Aucun logo réel n'est conservé.

## Les éléments

Pour chaque élément : ce que font le bandit, la police et les PNJ ; ce que voit et entend chaque joueur ; ce qui se passe si ça rate ; les chiffres ; la place sur la carte ; les liens ; les essais. Les numéros entre crochets renvoient aux sources de l'étude `TASKS/JEU-voitures-3d.md`.

**Liens communs à tous les éléments** (GD §12, T06s, T08c) : **sauvegarde** : rien de TC1 n'est sauvegardé (GD §12 : rien n'est sauvegardé dans le jeu complet ; une voiture revient intacte à son point de départ) ; **argent et sac** : le coffre d'une voiture est un rangement (T06s, question 6, choix B ; yacht : 2 caisses de lingots par coffre, GD l.249) : TC1 fournit le nœud `TRUNK` du modèle comme point d'accroche du coffre, la capacité reste à T06s ; **arrestation et saisie** : une voiture saisie revient vide à son point de départ au bout de 3 min (T08c, question 5.5 A) ; **recharge** : retour à la place de départ au bout de 3 min sans joueur à 150 m (T08c E7) ; **heure du jeu** : phares (E10).

**Essais communs** (sauf mention contraire) : solo ; réseau à 2 joueurs simulés (50 ms par sens, 1 % de pertes) ; serveur dédié simulé ; un client tricheur qui demande une autre carrosserie, une autre couleur ou un autre état est refusé ; un joueur arrivé en cours de partie voit l'état du moment.

### E1 — Chaîne d'import

- **Quoi** : un outil, une voiture à la fois : Blender sans écran nettoie le `.glb` (normales recalculées, plaques remplacées par des plaques inventées, morceaux regroupés et nommés, matières regroupées en 12 familles, textures réduites, repère tourné : X vers l'avant), puis Unreal importe le `.glb` propre (Interchange glTF, Nanite sur les morceaux opaques) dans `Content/Vehicules/Modeles3D/<NomInventé>/`. Méthode et en-têtes : étude §4.
- **Bandit, police, PNJ** : noms, insignes, marquages, noms d'unités et identifiants exclusivement fictifs.
- **Si ça rate** : une voiture qui ne s'importe pas garde la carrosserie d'aujourd'hui (`Data/Carrosseries.csv`) et un message d'avertissement (jamais d'erreur bloquante) ; l'interrupteur `-HotPointSansCarrosserie` (T02r) remet la boîte partout.
- **Chiffres** : échelle 1 (empattement du modèle = celui de sa voiture du paquet à 0,4 % près pour 19 voitures sur 20, 1,1 % pour la dernière : étude §2).
- **Règles apprises sur les planches** (outil `Tools/voitures_3d/blender/rendu_planche.py`, repris tel quel dans la chaîne) :
  - les normales du fichier sont effacées et recalculées (sinon la voiture est noire) ;
  - les noms de nœuds sont presque uniformes : `DOOR_R`, mais aussi `DOOR_R1` ou `Door_R` (Kestrane Vigie) ; l'outil accepte ces variantes ;
  - la matière de caisse ne se trouve pas toujours par son nom (`MI_Z432_Livery`, `MI_GulfBlue_GT40`, `MI_400Z_Bodypaint`) : c'est aussi la matière qui couvre la plus grande surface du capot, des portes et des ailes ;
  - une pièce de préparation se peint comme la caisse (sa matière la plus étendue, hors carbone, noir, verre, chrome) ;
  - le sens des faces n'est pas sûr : tout ce qui se pose sur la tôle (texte, autocollant) se tourne vers l'extérieur d'après le côté de la voiture, pas d'après la face touchée.
- **Fait le 08/11 (sans Unreal)** : outil `Tools/voitures_3d/blender/nettoyer.py` ; première voiture, la Volute Boucle (`Saved/Claude/TC1/propres/Volute_Boucle/`, hors Git) : 27 morceaux (caisse, 2 portes, capot, coffre, 2 pare-chocs, aileron, phares, feux, intérieur, volant, 4 roues, 4 étriers, et leurs vitres à part), 264 575 triangles, `.glb` propre de 18,1 Mo ; essieux du modèle à 1 mm de ceux de la voiture du paquet (`car_046`) ; plaque inventée « ZF-365-PN » ; contrôle en image sous 4 angles : `Data/Voitures3D/Planches/Controle_Volute_Boucle.jpg`.
- **Décisions de la session (08/11, règle « Décider soi-même »)** :
  - **Matières** : le plafond de 12 est impossible sans refaire les textures en atlas (la Volute Boucle a 18 matières à textures différentes). On garde les matières du modèle, on fusionne celles sans texture qui sont identiques (32 → 29) et on **mesure** leur coût (E16) au lieu d'imposer un plafond.
  - **Textures** : intérieur, dessous, freins et pneus réduits à 1024 px ; extérieur et phares gardés en 2048 ; estimation de la Volute Boucle en mémoire vidéo : 26 à 32 Mo. Plafond retenu : **32 Mo pour les 20 voitures jouables** (voitures vues de près, à 5 m de la caméra), **16 Mo pour les voitures légères** [21] ; vérifié par la mesure au premier import (E16).
  - **Volant à droite** : les voitures japonaises du dossier gardent leur volant à droite (colonne `volant_cote` de la fiche de chaque voiture), comme dans *Forza Horizon* et *Gran Turismo*, où les sportives japonaises importées restent à conduite à droite ; le geste du conducteur (E18) et la vue de l'habitacle (E15) suivent ce côté.
- **Essais** : `HotPoint.TC1.Import` (chaque ligne de `Data/Voitures3D/Voitures3D.csv` a ses morceaux, aucune matière manquante, au plus 12 matières, aucune normale nulle, Nanite actif sur les morceaux opaques) ; contrôle en image de chaque `.glb` propre (4 angles et gros plans) avant Unreal.

### E2 — Les 10 voitures des bandits

- **Les voitures** (choix du créateur, `D:\Maestro\Selection_Voitures\Top20\top20.csv`) : Volute Boucle, Volute Vrille, Volute Rebond, Violane Tremolo, Violane Riff, Violane Toccata, Kestrane Alibi, Garrick Boucan, Garrick Fournaise, Embrun Frisson.
- **Bandit** : il vole la voiture et la conduit ; il la reconnaît de loin à sa silhouette et à sa couleur. **Police** : elle la repère, la poursuit, la percute. **PNJ** : un témoin la signale par sa description (piste T04b, GD §5 : la voiture est une information du système complet de signalements).
- **Ce que voit et entend chaque joueur** : la même carrosserie, la même version (d'origine ou préparée) et la même couleur sur tous les écrans (choix du serveur, répliqué) ; le son du moteur (E13).
- **Si ça rate** : carrosserie absente → celle d'aujourd'hui (E1).
- **Chiffres** : 177 000 à 527 000 triangles par voiture, en Nanite (morceaux rigides) ; 12 matières au plus [12] [23] ; ≤ 16 Mo de textures [21] (étude §5). Taille : 2 voitures dépassent de peu la règle des 15 % de GD l.198 (question 7).
- **Description pour la piste** : `Voitures3D.csv` a une colonne `categorie` (sportive, muscle, classique, citadine, berline, break, monospace, utilitaire) et chaque peinture un `nom_couleur` (rouge, jaune, verte, violette, noire, blanche, grise) : un signalement dit « sportive rouge ». Format convenu avec la session piste avant l'étape 3 (message à lui envoyer à l'étape 3).
- **Place sur la carte** : là où les voitures des bandits apparaissent aujourd'hui (rien ne change).
- **Liens** : chaleur et recherché (vol : `VOL_VOITURE`, alarme, E10) ; traceur des sportives et muscles en version 1 (GD l.117) ; communs (plus haut).
- **Essais** : `HotPoint.TC1.Carrosseries.Reseau` : chaque voiture vue avec la même carrosserie, la même version et la même couleur chez l'hôte, l'invité et le joueur arrivé en cours de partie ; un client qui demande une autre carrosserie est refusé ; aucun maillage chargé sur le serveur dédié.

### E3 — Les 10 voitures de police

- **Les voitures** : Kestrane Verdict, Embrun Fauve, Garrick Molosse, Volute Schuss (intercepteurs) ; Kestrane Vigie, Kestrane Cordon, Embrun Furet, Volute Quadrille, Violane Fanfare (patrouille) ; Embrun Masque (intercepteur de police marqué).
- **Police** : elle les conduit et allume la sirène (T02i). **Bandit** : il reconnaît une voiture de police d'un coup d'œil (base bleue #1F4FB8, rampe) ; il peut en **voler** une (GD l.59 ; T08c E6 : E maintenu 2 s, alarme `ALARME_VOITURE`, acte `VOL_VOITURE_POLICE`) ; au volant, il ne peut pas allumer la sirène (GD l.208 : c'est « un policier au volant ») ni la rampe. **PNJ** : la circulation dégage le passage quand la sirène sonne (TM2).
- **Ce que voit et entend chaque joueur** : livrée bleue identifiable, texte « POLICE » sur les portes et équipements lumineux visibles en service selon les règles de la police.
- **La rampe du jeu** (décision de la session, 07/11) : la vraie rampe lumineuse de `D:\Hot Point\Assette\MyProject2` (`lightBar_01_trans`, optiques `M_BlueSirenLight`), repeinte en bleu, remplace la rampe faite ici pour les planches ; MyProject2 se copie dans `Content/` à mon tour d'Unreal, hors Git comme les autres packs. Raison : un modèle détaillé, accordé aux carrosseries détaillées.
- **Si ça rate** : livrée absente → peinture bleue unie ; rampe absente → la rampe faite ici (planche C), puis toit nu.
- **Chiffres** : couleurs de `STYLE.md` §4 (#1F4FB8 caisse, #3A7BFF optiques) ; longueur de rampe par voiture : `longueur_feux_m` de `D:\Maestro\Selection_Voitures\Police\police.csv` (0,75 à 0,92 m, plan de la session carrosseries), posée en avant du sommet du toit (trouvé par rayons verticaux, planche C).
- **Place sur la carte** : départ au commissariat (T08c E6), cour (E4).
- **Liens** : sirène (T02i), effets (T02q), moteur cassé (T02h), réparation au commissariat (version 1, GD l.203), coffre de la voiture de police (T08c E5) ; communs.
- **Essais** : comme E2 ; voitures de police marquées ou banalisées autorisées ; équipements et commandes validés selon les droits du camp et les règles serveur.

### E4 — Les 10 voitures de police garées dans la cour

- **Quoi** : les 10 modèles de E3, garés dans la cour du commissariat (30 × 12 m, 10 places de 2,6 m, fiche T08c E8 l.206), prêts au départ ; vitres translucides (ce sont des voitures jouables, E8).
- **Police** : elle en prend une (T08c E6). **Bandit** : il voit la cour pleine ou vide (combien de policiers sont partis) ; il peut en voler une (E3). **PNJ** : aucun.
- **Ce que voit et entend chaque joueur** : les mêmes voitures aux mêmes places ; une voiture prise quitte sa place chez tous ; l'alarme si un bandit en vole une (E10).
- **Si ça rate** : la cour garde ses places vides ; le départ des voitures (T08c) n'en dépend pas.
- **Chiffres** : 10 places (GD §3 : 10 policiers au plus) ; toutes tiennent dans 2,6 m de large (2,21 m au plus, rétroviseurs compris, inventaire).
- **Place sur la carte** : cour du commissariat ; places posées par carte-tm3 et commissariat. **Tranché par la session d'origine (06/11, vers 22 h 40)** : TC1 fournit les 10 voitures de police de la cour, avec le même modèle que la voiture de police jouable (la session carrosseries refuse les messages ; le créateur a confié MODELES_3D à TC1 ; une voiture garée doit ressembler à celle qu'on conduit) ; le commissariat corrige T08c l.432. Leur allure (livrée, modèles du top 20) reste au créateur : question 2.
- **Liens** : retour à sa place au bout de 3 min sans joueur à 150 m, épave comprise (T08c E7 l.180, GD l.203) ; réparation au commissariat (version 1) ; communs.
- **Essais** : la cour vue pareille chez tous et chez le joueur arrivé en cours de partie ; une voiture prise disparaît de sa place chez tous ; un client qui « remet » une voiture à sa place est refusé ; retour au bout de 3 min.

### E5 — Les voitures garées de la ville

- **Quoi** : les 3 569 voitures garées de la ville neuve (`Data/VilleNeuve/VoituresGarees_VilleNeuve.csv`, 12 types : `CITADINE_1-4`, `BERLINE_1-4`, `BREAK_1-4`) utilisent uniquement des modèles de voitures particulières légères de la planche D. La correspondance sera établie pour les 12 types avec les modèles retenus après exclusion du mini-camion et du camion-snack ; les variantes de couleur peuvent réutiliser un même modèle. Le fichier `Data/Voitures3D/Voitures3D.csv` porte la correspondance (`type_garee`), jamais le fichier de carte-tm3.
- **Contrôle de taille** : chaque modèle ≤ 2,6 m de large et ≤ 5,2 m de long (écarts mesurés des parkings, T08c l.206) : les 11 modèles font 1,76 à 2,25 m de large et 3,30 à 4,93 m de long (inventaire) ; l'outil refuse un modèle hors de ces bornes.
- **Bandit** : il peut en **voler** une (GD l.49 : E maintenu 2 s, alarme, recherché) : elle devient conduisible (E18). **Police** : la voiture garée est un couvert. **PNJ** : aucun.
- **Ce que voit et entend chaque joueur** : des voitures particulières variées, de couleurs courantes, avec des marques et emblèmes fictifs créés pour POINT CHAUD ; vitres teintées opaques.
- **Si ça rate** : les maillages d'aujourd'hui.
- **Chiffres** : instances Nanite de 11 maillages ; couleur par instance (`UInstancedStaticMeshComponent::SetCustomDataValue`, `InstancedStaticMeshComponent.h:323`, `NumCustomDataFloats` l.181) ; **répartition des couleurs** d'après les voitures vendues dans le monde en 2025 (Axalta [37]) : blanc 29 %, noir 23 %, gris 22 %, argent 7 % ; le bleu (6 %) est interdit hors police (`STYLE.md` §4) et passe au gris ; les 13 % restants à parts égales entre rouge, bordeaux, vert, beige et jaune ; ≤ 16 Mo de textures par modèle [21].
- **Collisions** : inchangées : les boîtes solides de `voitures.py` (TM3 fonctions l.174 ; GD l.237 : les voitures restent solides) ; les maillages de TC1 n'ont pas de collision et ne sont pas chargés sur le serveur dédié.
- **Liens** : coffre d'une voiture garée (T06s, question 6, choix B) ; vol (E18) ; communs.
- **Essais** : images par seconde mesurées sur le tour de la ville neuve, avant et après (`CsvProfile`), à 14 joueurs simulés plus la circulation ; la même couleur par place chez tous (tirage par le numéro de place, sans réseau).

### E6 — Les voitures de la circulation

- **Quoi** : 12 modèles légers de voitures particulières, sans utilitaire ni camion, roulant avec l'IA de circulation (TM2, session pnj-civils), roues qui tournent, vitres translucides (on voit le conducteur PNJ de TM2). Ces voitures ne sont pas volables et ne donnent pas accès au poste conducteur.
- **Bandit** : il les évite ou les percute. **Police** : idem ; la circulation lui laisse le passage. **PNJ** : les conducteurs (TM2).
- **Si ça rate** : la circulation garde ses formes d'aujourd'hui.
- **Chiffres** : nombre de voitures et distance d'apparition : TM2 ; 12 modèles chargés à la fois (Matrix : 13 [27]) ; ≤ 16 Mo de textures [21].
- **Liens** : délits de la route et vol d'une voiture de la circulation : version 1 (GD §16) ; communs.
- **Essais** : ceux de TM2 ; TC1 ajoute : chaque modèle de circulation a ses 4 roues, ses vitres et ses feux ; aucun maillage sur le serveur dédié.

### E7 — Les roues visibles

- **Quoi** : les roues du modèle (jante, pneu, disque ; étrier à part) remplacent les cylindres : elles tournent et braquent comme `Roue0-3` aujourd'hui (`USceneComponent::SetRelativeRotation`, `Source/Runtime/Engine/Classes/Components/SceneComponent.h:447`) ; l'étrier braque mais ne tourne pas.
- **Bandit et police** : ils voient les roues braquer et patiner (fumée de T02q). **PNJ** : les voitures de la circulation ont leurs roues qui tournent.
- **Ce que voit chaque joueur** : de vraies jantes ; la fumée et les traces partent du pneu visible (T02q).
- **Chiffres** : position de chaque roue lue dans le modèle (colonnes de `Voitures3D.csv`) ; la physique garde ses roues (voie du paquet).
- **Si ça rate** : les roues d'aujourd'hui.
- **À se renseigner** (étape 1) : comment GTA V, Forza et CarX montrent la roue au braquage et à la crevaison (pneu à plat : GTA V [14]) ; à faire avant l'étape 3.
- **Essais** : `HotPoint.TC1.Roues` : écart entre la roue visible et l'attache physique ≤ 1,1 % de l'empattement en long (pire écart mesuré, étude §2) ; braquage visible de même signe que la physique ; même rotation chez tous.

### E8 — Les vitres

- **Quoi** : vitres à part (pare-brise, lunette, vitres de porte). **Translucides** sur les 20 voitures jouables (conduites ou dans la cour) et sur la circulation ; **opaques teintées** sur les 3 569 voitures garées.
- **Bandit et police** : une balle ou un choc casse une vitre (casse-objets ; T02h : « vitres cassées » avant la panne) ; TC1 fournit les morceaux et leur nom, la casse décide quand ils se brisent. **PNJ** : le conducteur de la circulation se voit derrière la vitre.
- **Si ça rate** : vitre absente → verre d'origine.
- **Après la panne** : l'épave garde ses vitres cassées pendant ses 3 min (GD l.203), puis la voiture revient intacte.
- **Essais** : chaque voiture a ses vitres en morceaux nommés (`HotPoint.TC1.Import`) ; une vitre cassée par le serveur se voit cassée chez tous, y compris chez le joueur arrivé après ; un client qui casse une vitre de lui-même est refusé.

### E9 — Portes, capot, coffre, pare-chocs séparés ; caisse abîmée

- **Quoi** : morceaux à part, à leur pivot (charnière), pour les dégâts visibles avant la panne (GD §6 : « carrosserie abîmée ») : pare-chocs qui pend puis tombe, capot entrouvert et fumant, porte qui bat ; et sur toutes les voitures (même les modèles légers, qui n'ont pas de portes à part) une **matière abîmée** (rayures, salissures, tôle froissée : textures de MyProject2 `CrumpleCarMetal_Hi_Normal`, couche `MLI_Grunge_Dirt_01`, matières `*_Fractured`) montée par un réglage de la matière (`UMaterialInstanceDynamic::SetScalarParameterValue`, `Source/Runtime/Engine/Public/Materials/MaterialInstanceDynamic.h:24`).
- **Bandit et police** : ils voient l'état de la voiture adverse et savent qu'elle est près de la panne. **PNJ** : aucun.
- **Chiffres** : 3 états visibles avant la panne (T02h : intacte, abîmée, au bord de la panne) ; seuils de points de vie : T02h.
- **Après la panne** : l'épave (GD l.203) garde ses morceaux tombés et son état « au bord de la panne », fume (T02h), reste 3 min comme obstacle, puis revient intacte à son point de départ.
- **Si ça rate** : la caisse reste entière (la fumée de T02h prévient seule).
- **Liens** : T02h (Ibrahim), casse-objets (comment ça tombe) ; communs.
- **Essais** : un état décidé par le serveur se voit pareil chez tous, y compris chez le joueur arrivé après ; un client qui envoie un faux état est refusé.

### E10 — Phares, feux, rampe, alarme

- **Quoi** : phares et feux arrière lumineux du modèle (matières lumineuses du dossier, intensité lue dans le fichier : extension `KHR_materials_emissive_strength`) ; allumés quand l'horloge commune dit « nuit » (`HotPointHorloge`, propriété de la session commerces) ; **sans lumière projetée dans la configuration actuelle** (la route est éclairée par les lampadaires, `STYLE.md` §5) pour maîtriser le coût à 14 joueurs ; toute évolution doit être décidée après mesure du rendu final ; **feux stop** quand la voiture ralentit (déduit de la vitesse répliquée sur chaque machine) ; **alarme d'une voiture volée** (GD l.111 : 0 s, 30 m, une fois) : phares et clignotants qui clignotent ; rampe de police éteinte (E3).
- **Bandit** : ses phares suivent l'heure du jeu, comme ceux de tout le monde (aucune touche supplémentaire nécessaire pour l'allumage des phares). **Police** : elle voit clignoter une voiture qu'on vole. **PNJ** : la circulation allume ses phares la nuit.
- **Si ça rate** : phares éteints ; l'alarme reste un appel radio (T04b).
- **À se renseigner** (étape 1) : comment les jeux appréciés allument phares et feux (NFS Heat : textures de jour et de nuit [24]) et ce que coûtent des phares qui éclairent ; à faire avant l'étape 3.
- **Essais** : allumage à l'heure de la nuit, pareil chez tous ; alarme visible chez tous et chez le joueur arrivé pendant qu'elle sonne ; un client qui allume l'alarme d'une autre voiture est refusé.

### E11 — Les peintures

- **Quoi** : peintures d'usine du dossier (`Peintures/couleurs.csv`, 512 peintures pour 60 voitures ; **19 des 20 voitures en ont** : seule l'Embrun Masque n'en a pas, elle est peinte en police) ; pour les modèles légers, répartition de E5 ; police : bleu #1F4FB8 et blanc.
- **Couleurs interdites hors police** (`STYLE.md` §4), seuils mesurés en teinte, saturation, valeur : **bleu** = teinte 180 à 255° et saturation > 0,35 ; **orange vif** = teinte 15 à 40° et saturation > 0,5 (fonction `famille` de `Tools/voitures_3d/planches_choix.py`).
- **Serveur** : il tire la couleur à l'apparition de la voiture et la réplique (`CouleurChoisie`, en-tête de fiche) ; la machine la pose par donnée de primitive (`SetCustomPrimitiveDataVector4`, `PrimitiveComponent.h:1203`, méthode de T02r).
- **Si ça rate** : couleur par défaut de la ligne.
- **Essais** : la même couleur chez tous et chez le joueur arrivé après ; un client qui demande une autre couleur est refusé ; aucune voiture de bandit ou de circulation dans les plages interdites.

### E12 — Marques, logos, plaques et noms

Toutes les marques automobiles, tous les logos, noms de constructeurs, emblèmes, inscriptions et plaques visibles sont fictifs et créés pour POINT CHAUD.

- **Identité visuelle** : marques, logos, emblèmes, inscriptions de constructeur et noms de modèles exclusivement fictifs et créés pour POINT CHAUD ; remplacer tout élément réel présent dans les fichiers sources.
- **Plaques** : toutes les plaques, y compris celles peintes dans les textures, sont remplacées par des plaques fictives au format inventé inspiré du format français, sans région, logo ni numéro réel.
- **Noms** : noms de modèles, constructeurs, gammes, fichiers et identifiants inventés. Les noms déjà inscrits dans `Data/Carrosseries.csv` sont conservés uniquement s'ils sont fictifs ; sinon ils sont remplacés.
- **Bandit, police, PNJ** : noms, insignes, marquages, noms d'unités et identifiants exclusivement fictifs.
- **Si ça rate** : si la plaque fictive ne peut pas être créée, masquer la plaque ; ne jamais conserver la plaque réelle d'origine.
- **Essais** : chaque voiture détaillée et chaque modèle léger n'affiche aucun logo, nom de marque, emblème, inscription ou plaque réelle ; contrôle en image de chaque voiture sous 4 angles avant import.

### E13 — Les sons de la voiture

- **Quoi** : le dossier a 30 moteurs enregistrés régime par régime (en charge, sans charge, intérieur, extérieur), 9 jeux d'échappement, turbo, pétarades, embrayage, freins, dérapages, chocs, portes, klaxons et une sirène de police (étude §2). **Une seule décision, celle du créateur (question 4)** ; la conduite et la session ressources branchent ensuite ce qu'il a choisi.
- **Bandit et police** : ils entendent arriver une voiture et reconnaissent un moteur de sportive d'un moteur de citadine. **PNJ** : la circulation a des boucles simples (méthode de GTA V [31]).
- **Ce qu'entend chaque joueur** : le moteur de chaque voiture ; le klaxon (GD §6) ; l'effet de passage (Doppler, GD l.209 : `USoundNodeDoppler`, `Source/Runtime/Engine/Classes/Sound/SoundNodeDoppler.h:18`) ; le **moteur qui tousse** avant la panne (GD l.200, T02h) : pétarades et ratés du dossier (`Petarades/`) ; l'**alarme** d'une voiture volée (E10) : **aucun son d'alarme dans le dossier** → demandé au créateur (fichier `DEMANDES-ASSETS.txt`, 3 propositions CC0, 06/11).
- **Chiffres** : distances : couches proche, moyenne et lointaine comme GTA V [31], réglées dans l'atténuation (`FSoundAttenuationSettings`, `Source/Runtime/Engine/Classes/Sound/SoundAttenuation.h:148` ; `FalloffDistance`, `Engine/Attenuation.h:95`) avec les distances de la base de conduite actuelle, à confirmer pendant l'essai d'intégration ; alarme : 30 m (GD l.111).
- **Si ça rate** : le son calculé d'aujourd'hui.
- **Essais** : chaque voiture jouable a son jeu de sons (ligne de `Voitures3D.csv`) ; le même son chez tous pour une même voiture ; aucun son chargé sur un serveur dédié.

### E14 — Les pièces de préparation

- **Quoi** : version « préparée » des voitures des bandits (planche B), avec les pièces du dossier, déjà à leur place dans le repère de la voiture (pare-chocs avant du S15 à 1 cm près ; le pare-chocs « Vertex » est 7 cm plus large de chaque côté que celui d'origine, mesuré).
- **Bandit** : il vole une voiture préparée ou d'origine selon le tirage du serveur (si Q1 = C). **Police et PNJ** : ils voient la même version que lui.
- **Physique** : la boîte de choc, la masse et les roues physiques restent celles du paquet : les pièces sont visuelles.
- **Si ça rate** : version d'origine.
- **À se renseigner** (étape 1) : la place de la préparation dans les jeux appréciés (CarX Street, NFS Heat, GTA V : pièces visibles, coût, effet ou non sur la conduite) ; à faire avant l'étape 3.
- **Essais** : même boîte de choc, même masse et mêmes roues physiques avec et sans pièces ; la version tirée par le serveur est la même chez tous et chez le joueur arrivé après ; un client qui demande l'autre version est refusé.

### E15 — L'intérieur

- **Quoi** : volant, sièges, tableau de bord et aiguilles du modèle, pour les vues de l'habitacle de T02q (« tableau de bord », « yeux ») ; vu de l'extérieur à travers les vitres translucides.
- **Bandit et police** : le conducteur voit son volant tourner et ses aiguilles bouger dans les vues intérieures ; les autres voient un intérieur à travers les vitres. **PNJ** : aucun.
- **Si ça rate** : intérieur sans aiguilles qui bougent.
- **À se renseigner** (étape 1) : ce que les jeux appréciés montrent de l'habitacle (GTA V limite la déformation pour la vue intérieure [16]) ; à faire avant l'étape 3.
- **Essais** : la caméra des vues intérieures ne traverse aucun morceau ; le volant tourne dans le même sens que les roues.

### E16 — Images par seconde

- **Quoi** : tous les morceaux opaques en Nanite (rigides, jamais déformés) ; vitres translucides en niveaux de détail aux seuils 0,30 / 0,15 / 0,07 / 0,035 (distances de GTA V : 15, 30, 65, 130 m [1]) ; 12 matières au plus ; ≤ 16 Mo de textures par voiture [21] (étude §5).
- **Seuil** : celui de la ville neuve (≥ 90 images/s en moyenne, ≥ 75 au pire 1 %, fiche TM3i), mesuré avant et après sur le tour de la ville neuve, à 14 joueurs simulés plus la circulation.
- **Si ça rate** (sous le seuil), dans cet ordre, en mesurant après chaque pas : textures de l'intérieur et du dessous en 512 ; vitres opaques sur la circulation ; intérieur caché au-delà de 15 m ; 8 modèles de circulation au lieu de 12 (bas de la fourchette de la recherche, étude §3.4) ; si le seuil n'est toujours pas tenu, question au créateur avec les mesures.
- **Essais** : `CsvProfile` sur le tour ; `HotPoint.TC1.Dedie` : un serveur dédié ne charge aucun maillage, texture ni son de TC1.

### E17 — Rangement des fichiers lourds

- **Quoi** : les fichiers `.uasset` des voitures (estimation, étude §5 : environ 50 à 80 Mo par voiture détaillée, 1 à 1,6 Go pour les 20, 150 Mo pour les 12 légères ; plus 0,3 à 0,8 Go de sons si Q4 = A ou C : les familles moteur et échappement du dossier font 0,8 Go) ; les `.glb` et `.wav` bruts restent hors Git, dans le dossier du créateur. Pour comparer : la branche porte aujourd'hui 0,81 Go dans Git LFS (`git lfs ls-files -s`, mesuré le 06/11).
- **Question** : Q6.
- **Essais** : taille réelle mesurée à la première voiture (`git lfs ls-files -s`) et reportée ici avant l'envoi.

### E18 — La voiture garée qui devient conduisible (vol)

- **Quoi** : quand un joueur approche, une vraie voiture remplace la boîte garée (`TASKS/TM3-fonctions-elements.md` l.174 : 60 m, 30 au plus sur le serveur ; ce système appartient à carte-tm3 et à la conduite). TC1 fournit, pour chacun des 11 modèles garés : le maillage (roues à part, vitres séparées par leur matière), sa **voiture du paquet** pour la conduite (la plus proche en empattement, voie et rayon de roue, mesurée par `Tools/voitures_3d/inventaire.py` : Volute Pastille → `Cotes_Phantom_Coupe`, Volute Bille → `car_013`, Volute Moka → `car_042`, Embrun Boîtier → `car_014`, Embrun Ricochet → `car_048`, Kestrane Escale → `car_043`, Garrick Prélat → `car_058`, Volute Galet → `car_057`, Kestrane Cabotage → `car_049`, Embrun Caravelle → `car_038`, Garrick Brouette → `car_004` ; écart d'empattement de 0 à 2,5 cm, le pire pour Embrun Ricochet), et **garde sa couleur** au remplacement (même numéro de peinture que l'instance).
- **Bandit** : il vole la voiture (E maintenu 2 s, alarme, recherché, GD l.49). **Police** : l'alarme et l'appel radio. **PNJ** : un témoin peut signaler la voiture (E2, description).
- **Ce que voit chaque joueur** : la même voiture, de la même couleur, avant et après le remplacement (aucun saut visible).
- **Dégâts** : ces modèles n'ont pas de portes à part : leur état se voit par la matière abîmée, les vitres et la fumée (E8, E9).
- **Gestes du voleur** (casser la vitre ou forcer la portière pendant les 2 s, monter, conducteur au volant) : aucun pack fourni n'en a ; demandés au créateur le 07/11 (`DEMANDES-ASSETS.txt`, partie voitures-3d, 3 propositions ; recommandé : *Car Interaction Animset Vol 01*, 109 animations sur Manny). Sans eux, le personnage se cache en montant, comme aujourd'hui.
- **Si ça rate** : la boîte reste jusqu'à ce que le système de vol et de remplacement de véhicule soit opérationnel.
- **Essais** : couleur identique avant et après le remplacement chez tous ; le remplacement décidé par le serveur seulement.

### E19 — Les voitures rares (décision de la session, 07/11, règle « Décider soi-même »)

- **Décision** : les 37 autres voitures détaillées du dossier (dont Impreza, Lancer, RX-8, 350Z et 370Z, Miata, pick-up, muscle cars, GT ; liste : `Data/Voitures3D/Inventaire_Vehicules.csv`) deviennent des **voitures rares** : **10 garées à la fois** dans la ville, à des places tirées dans une liste de lieux (beaux quartiers, port, zone commerciale), **renouvelées à chaque partie** (carte remise à zéro, `GAME_DESIGN.md` §1, règle du 11/11). **Raison** : un but de vol de plus, sans toucher à la conduite. **Jeu de référence** : *GTA Online*, « Exotic Exports » : une liste de 10 voitures, renouvelée chaque jour, à trouver dans la ville et à livrer au port, payée selon leur état [38].
- **Bandit** : il lit la liste du jour à la casse auto, repère une voiture rare (silhouette, peinture d'usine) et la vole comme toute voiture garée (E18 : E maintenu 2 s, alarme, recherché). **Police** : l'alarme et l'appel radio. **PNJ** : un témoin peut la signaler (E2, description).
- **Ce que voit chaque joueur** : la même voiture rare, de la même couleur, aux mêmes places (tirage par le serveur, répliqué).
- **Conduite** : chacune roule avec la voiture du paquet la plus proche en empattement, voie et rayon de roue (mesure de `Tools/voitures_3d/inventaire.py`) ; la physique ne change pas.
- **Si ça rate** : la place reste une voiture garée ordinaire (E5).
- **Chiffres** : 10 à la fois [38], sur environ 30 places ; même budget que les 20 jouables (Nanite, 12 matières, ≤ 16 Mo de textures [21]).
- **Tranché par la coordinatrice (07/11)** : voitures rares validées. **Prix** : fixés par argent-sac (receleur BL1). À chaque partie, la casse auto (une des 3 filières du receleur) publie la liste des 10 voitures rares du jour, que seuls les bandits voient ; la voiture livrée est payée « valeur d'une voiture ordinaire × prime de rareté × état », avec la cote du jour ; une voiture au moteur cassé ne se livre pas (elle doit rouler jusqu'à la casse, règle du moteur cassé). Référence : *GTA Online*, « Exotic Exports », paiement selon l'état [38]. **Places** : environ **30 places pour 10 voitures** (beaux quartiers, port, zone commerciale), pour qu'on ne les trouve pas toujours au même endroit ; carte-tm3 les pose (prévenue par la coordinatrice).
- **Liens** : receleur et argent (argent-sac) ; liste du jour vue par les bandits seulement (interface du receleur, argent-sac) ; sauvegarde : rien (GD §12).
- **Essais** : 10 voitures rares exactement, les mêmes chez tous et chez le joueur arrivé après ; renouvellement à chaque partie ; un client qui en fait apparaître une est refusé ; images par seconde (E16) avec les 10.
- **Fait (12/11, S2)** : les 31 voitures rares (`Data/CarrosseriesRares.csv`) sur les 30 places `PLACE_VOITURE_RARE_1..30` posées par la carte (S9 :
  13 allées de villas, 4 concession, 4 port de plaisance, 3 tours de bureaux, 4 zone commerciale, 2 résidentiel). `UHotPointVoituresRares`
  (`Source/HotPoint/Vehicles/Habillage/HotPointVoituresRares.*`, sous-système du monde) : au début de chaque partie sur `L_VilleNeuve`, le
  serveur seul tire **10 places** (une par famille d'abord, puis une deuxième : chaque quartier a la sienne, et on ne les trouve pas
  toujours au même endroit), 10 voitures toutes différentes, une peinture tirée parmi les siennes ; garées (`bGaree`, type `CIVILE_SPORT` :
  vol ordinaire E18, alarme, recherché) ; les invités les reçoivent par la réplication de la voiture (et un joueur arrivé après aussi).
  Réglages : `Data/VoituresRares.csv` (nombre, type de place, type de voiture, graine, hauteur de pose) ; console `HotPoint.VoituresRares`
  (0 jamais, 1 sauf essais automatiques, 2 toujours). Essais : `HotPoint.TC1.RaresPlaces` (données et tirage sur 300 parties),
  `.RaresReseau` (hôte + 2 invités, 50 ms, 1 % : mêmes voitures et peintures, invité refusé, deuxième pose refusée, retrait vu partout),
  `.RaresServeurDedie`, `.RaresVille` (`L_VilleNeuve` : pose seule, 10 voitures, sur leurs places et sur le sol). Pour argent-sac
  (receleur, liste du jour de la casse auto) : `UHotPointVoituresRares::Get(Monde)->GetVoitures()` et `GetPlacesOccupees()` côté serveur.

### E20 — Scooters décoratifs

- **Scooters** : les scooters garés de la carte (`SCOOTER`, `TASKS/TM3-fonctions-elements.md`) restent des éléments de décor statiques. Aucun vol, aucune interaction, aucun conducteur et aucune conduite deux-roues dans la V1 ; la conduite des deux-roues nécessitera une tâche complète distincte.
- **Camping-cars, bus et camions** : totalement exclus de la V1. Aucun modèle, emplacement dédié, apparition, conducteur PNJ, circulation, vol, interaction ou conduite ne doit être prévu.
- **Liens** : carte-tm3 conserve uniquement les emplacements des scooters décoratifs ; TM2 ne crée que les voitures particulières légères de circulation.
- **Essais** : les scooters restent statiques et sans interaction ; aucun camping-car, bus ou camion n'apparaît.

### E21 — Les gestes des joueurs autour des voitures (demande de la coordinatrice, 12/11)

- **Source** : `Content/CarInteractAnimations_VOL1` (26 animations sur le mannequin d'Unreal 4, pack du créateur, hors Git : intégré
  seulement). Reciblées sur Manny par la méthode des blessés (IRAP) : `Tools/pnj/recibler_pack.py` (`PNJ_PACK=CIA`, contrôles v2 :
  angles des segments, bassin, enfoncement), copies dans `/Game/Animations/Reciblees/CIA`. Nos copies sont mesurées
  (`Tools/voitures_3d/unreal/mesurer_gestes.py` : durée, mouvement racine, trajet du bassin, de la tête et des mains) pour les poser sur
  nos voitures (portière du conducteur d'après la caisse et le volant de chaque voiture détaillée).
- **Méthode éprouvée** (celle de S5 pour les blessés, `UHotPointBlessure`) : le serveur décide d'un état répliqué (geste, voiture, instant
  du serveur) ; chaque machine qui affiche (jamais un serveur dédié) joue un montage dynamique sur le créneau `DefaultSlot`
  (`UAnimInstance::PlaySlotAnimationAsDynamicMontage`, `Engine/Classes/Animation/AnimInstance.h` l.591), décalé de l'heure du serveur :
  un joueur arrivé après voit le geste où il en est. Branchement sans toucher au personnage : les événements `OnMonte` et `OnDescendu`
  (`UHotPointEvenements`) et le maintien de E sur la voiture (`DebutMaintien`, `FinMaintien` de `IHotPointInteractif`).
- **Monter** (voiture libre, ou vol réussi) : la règle ne change pas, le joueur a le volant tout de suite (la fuite reste vive : priorité
  du créateur à la conduite). On voit une **doublure** (copie du corps : pièces, peau, corpulence) à la portière du conducteur jouer
  l'entrée accélérée (≈ 1 s), attachée à la voiture ; elle s'efface à la fin ou dès que la voiture dépasse 10 km/h. Référence : *GTA V*
  (on voit monter), raccourci comme dans les jeux d'action rapides.
- **Descendre** : le joueur est posé à la place de sortie comme avant et joue la fin de la sortie (se redresser, fermer la portière) ;
  le geste s'arrête s'il court. Rien pour un saut en marche.
- **Forcer** (E maintenu sur une voiture garée ou rare) : le geste de forçage en boucle, tourné vers la portière, jusqu'à la fin du
  maintien (réussi ou non).
- **Sortir un conducteur** (**décision S2, 12/11**) : E maintenu 1,5 s contre la portière d'une voiture arrêtée (moins de 7 km/h)
  conduite par un joueur de l'autre camp : l'attaquant ouvre de force, le conducteur est sorti (il joue la sortie accélérée) ; un
  bandit prend le volant (vol de voiture : recherché), un policier non (le suspect est dehors, à arrêter). Jamais un coéquipier.
  **Raison** : une voiture arrêtée (moteur cassé, bloquée) n'est plus une forteresse ; c'est la fin naturelle d'une poursuite.
  **Référence** : *GTA V* et *GTA Online* (sortir un conducteur de sa voiture), limité ici à l'arrêt pour rester juste en réseau.
- **Fait (12/11, S2 ; tour de compilation R6)** : `UHotPointGestesVoiture` (composant ajouté par le serveur, état répliqué : geste, voiture, heure du
  serveur) + `UHotPointGestesVoitureSysteme` (branché sur `OnMonte` / `OnDescendu`) + doublure `AHotPointDoublureGeste` pour « monter »
  (`Source/HotPoint/Vehicles/Habillage/HotPointGestesVoiture.*`) ; `AHotPointVoiture` : `DebutMaintien`, `FinMaintien` (forcer / ouvrir de force),
  « E maintenu — Sortir le conducteur » (voiture arrêtée, adversaire, 1,5 s), vol si l'attaquant est un bandit. Données : `Data/GestesVoiture.csv`
  (9 lignes, faite par `Tools/voitures_3d/gestes_csv.py` d'après la mesure de nos copies) et `Data/GestesVoiture_Reglages.csv`. Animations :
  `Content/Animations/Reciblees/CIA` (26 copies sur Manny ; mouvement racine activé sur les gestes joués par le personnage lui-même).
  **Contrôles v2 du reciblage (critères fixés avant, non changés)** : 5 animations témoins, **toutes rouges de peu** : enfoncement des pieds 2,2 cm
  (limite 2,0) sur 4, dos 9,4° (limite 5°) sur « forcer » ; avant-bras 8 à 10° (limite 12°) ; cuisses et bras 0°. À juger à l'œil par le créateur.
  **Essais verts** : `HotPoint.TC1.GestesDonnees`, `.GestesReseau` (hôte + 2 invités, 50 ms, 1 % : forcer, monter avec doublure effacée,
  descendre, sortir un conducteur dans les deux sens, invité refusé), `.GestesServeurDedie` (rien de joué sur le serveur). **Pas vérifié** : le rendu
  (doublure bien posée sur le siège de chaque voiture, gestes à droite, joueur arrivé en cours de geste) : à regarder avec écran.
- **Voitures rares sur la carte (12/11)** : compilation entière verte (2 passes, code 0) ; `HotPoint.TC1.*` **14/14** (dont RaresPlaces,
  RaresReseau, RaresServeurDedie, RaresVille sur `L_VilleNeuve`) et `HotPoint.Carrosseries.*` 3/3 verts. Les places de S9 sont passées de 6 à 7
  familles pendant le tour : les essais suivent maintenant le nombre de familles de la carte. À refaire quand la carte passe à 2 km² (S9 donnera les nouvelles places).
- **Plus tard** (E15) : le conducteur visible au volant (attente, volant à gauche et à droite, klaxon, regard en arrière, mort au
  volant) et les passagers (portières avant droite et arrière). Écartées : radio et levier de vitesse (ni radio ni boîte manuelle en V1).
- **Essais prévus** : données (gestes et animations présents), réseau (hôte + 2 invités, 50 ms, 1 % : même geste chez tous, invité qui
  demande un geste refusé, joueur arrivé après), dédié (rien de joué sur le serveur), sortir un conducteur (arrêtée seulement, autre camp
  seulement, bandit au volant, policier non).

### E22 — Alléger nos voitures (calage du style, 12/11 soir : « option 0 », 3 voitures témoins)

- **Outil** : `Tools/voitures_3d/blender/alleger.py` (Blender sans écran, ≈ 2 min par voiture). Garde les morceaux, leurs noms et leurs pivots (l'ensemble visuel et les gestes les lisent). **Budget 39 000 triangles** (40 000 au `STYLE.md` §10) : roues 1 600 de jante + un **pneu refait propre** (profil arrondi, 640 triangles ; réduire le pneu d'origine le rendait bosselé), intérieur 1 200, ouvrants 1 000 à 1 800, optiques 900, pare-chocs 2 400, étriers retirés, la caisse prend le reste (9 000 à 15 000). **Matériaux** : `Car_Paint` (la peinture : la matière de caisse, remplacée par `M_PeintureVoiture` dans le jeu), `Glass`, `Detail` (le reste, couleurs d'origine cuites dans les sommets, aucune texture) + **deux matériaux de feux** (`Light_Front` blanc chaud, `Light_Rear` rouge, émissifs : les phares la nuit et les feux stop du jeu en ont besoin) = **3 + 2**. Normales lissées par l'angle (35°).
- **Mesures** (`Saved/Claude/TC1/legers/<Nom>/<Nom>_mesures.json`) : Kestrane Verdict 406 956 → **38 063** triangles, 27 → 5 matériaux, 34,8 → 2,5 Mo ; Volute Quadrille 293 792 → **38 643**, 21 → 5, 28,3 → 2,3 Mo ; Garrick Étalon 373 063 → **38 678**, 22 → 4 (pas de feux arrière séparés), 34,7 → 4,7 Mo. Planches avant/après : `Saved/Claude/TC1/legers/planche_avant_apres.png` (3 voitures, avant et après, même lumière), `planche_couleurs.png` (3 peintures vives : rouge, jaune, vert), `planche_police.png` (livrée noir et blanc de la Verdict : caisse noire, portes blanches, par nœud comme le jeu le fait déjà).
- **Verdict honnête** (images vues) : **Verdict et Quadrille** : très proches de l'original, formes nettes, pneus ronds, peinture franche ; la livrée noir et blanc se lit comme celle de *ROB RUN*. **Étalon** : correct de loin, **mauvais de près** : les jantes donnent des pointes (réduction des rayons), le bas du pare-chocs arrière est froissé, des filets noirs suivent les joints de panneaux. Défauts connus, non corrigés : (1) jantes à refaire comme les pneus (disque et rayons propres) ; (2) caisses de plus de 60 000 triangles : la réduction en une passe abîme les angles ; il faudra réduire par morceaux ou garder plus de triangles à la caisse ; (3) petite pointe de rétroviseur sur Quadrille ; (4) les chromes deviennent gris (une couleur par sommet, pas de métal).
- **Validé par le créateur (12/11 soir : « Parfait, je valide les voitures »)**, puis fait : (1) l'outil refait : sommets confondus fusionnés et UV retirées avant la réduction (le glTF coupe les sommets à chaque arête vive : la réduction froissait la tôle et laissait des filets noirs), **roues refaites propres** (pneu arrondi + jante à disque, moyeu et 7 rayons, ≈ 1 100 triangles), réduction répétée jusqu'au but, remaillage par blocs pour l'intérieur et le volant (morceaux détachés), tôles toujours en peinture, **barre de police moitié gauche rouge, moitié droite bleue** (`Rampe_Optique_Rouge`) ; l'Étalon est maintenant propre de près (planche `essai_etalon.png`) ; (2) **les 20 voitures jouables** (`Tools/voitures_3d/lot_alleger.py`, 28 s) : de 187 000 à 407 000 → **36 100 à 38 300 triangles**, 4 à 7 matériaux (3 + feux + barre), 1,5 à 2,1 Mo chacune (35 Mo avant) ; planche `Saved/Claude/TC1/legers/planche_20.png` (police en noir et blanc, bandits en couleurs vives) ; (3) **import dans Unreal** (`TC1_PROPRES=legers`, `importer_voitures.py` : matériau `M_VoitureDetail` à couleurs de sommets, `MI_FeuPolice_Rouge`, anciens maillages et textures retirés ; 20/20 complètes, 40 min parce que l'effacement des anciennes copies est lent) ; mêmes noms de voiture et de morceaux, mêmes sons (S1) ; (4) **police en noir et blanc** : `Data/Peintures.csv` (« Noir Police » + « Blanc Police »), portes blanches pour toute la police sauf la banalisée (`PortesBlanches`, `HotPointHabillage.h`).
- **Défauts connus (images)** : sur les bandits à pièces de tuning (Alibi, Frisson, Toccata, Boucle), la planche montre les pièces d'origine ET les pièces « préparées » superposées (le rendu Blender ne cache pas les `KIT_*`) : dans le jeu, une seule des deux versions est visible ; les décapotables (Boucan, Rebond) montrent un intérieur grossier ; les chromes deviennent gris ; la barre de police dans le jeu clignote encore bleu seulement (la couleur de balise du plugin est unique) : alterner rouge et bleu demande une petite modification de `DVKPresentation` (à décider). **Pas encore fait** : les 31 rares et les 12 légères (étape 7, demande du chef) ; l'essai du créateur dans `Tools\Essayer_poursuite.bat`.


- **Incident de l'essai du créateur (12/11, 22 h 50 : voiture en pièces, caisse noire) et correction (23 h 25)** : quatre causes,
  trouvées dans le journal et dans les fichiers, toutes corrigées : (1) le fichier pour Unreal (`_UE.glb`) gardait la position de chaque
  pièce ; Unreal la cuit dans le maillage et l'ensemble visuel ajoute le pivot de la fiche : décalage doublé (roues, portière, aileron à côté)
  → export « pièces à l'origine » comme `nettoyer.py`, vérifié pièce par pièce contre l'ancien fichier ; (2) un Unreal ouvert pendant mon
  import de 21 h 35 gardait les fichiers de la Verdict et des matières : enregistrement refusé (« MoveFile was unable », « MESH NEEDS TO BE
  REBUILT ») → import fait sans aucun Unreal ouvert, ligne bloquante dans la file ; (3) la réduction retournait des faces (taches noires sur
  la caisse) → faces remises dans le même sens (`recalc_face_normals`) ; (4) la Verdict de départ portait la livrée noire de police → hors
  service, une voiture de police prend sa première peinture d'usine (`AppliquerHabillage`), et la police a 3 peintures vives (rouge, jaune, vert).
  **Preuve à l'écran** (vrai lanceur `Tools\Essayer_poursuite.bat`, mode photo de S17) : `Saved/Claude/TC1/retour_createur/s2_preuve_1_voiture.png`
  et `s2_preuve_4_apres.png` (Kestrane Verdict rouge, entière, barre rouge et bleue). Essais : `HotPoint.TC1.*` 14/14 et
  `HotPoint.Carrosseries.*` 3/3 verts (`Saved/Claude/TC1/essais_final`). **Leçon** : un changement de maillage se prouve dans le vrai
  lanceur avant d'être annoncé ; jamais d'import pendant qu'un Unreal tourne.
- **Preuve pour les 20 voitures dans le jeu (12/11, 23 h 45)** : `HotPoint.TC1.PlancheJeu` (nouvel essai, avec rendu : `Tools/lancer_tests.ps1 -Editeur`) pose les 20 voitures sur un sol de vitrine, la police en livrée noir et blanc, chaque bandit en peinture vive, vérifie que les 20 sont montées (≥ 10 morceaux visibles) et que les halos et gyrophares de police alternent rouge et bleu, et prend 4 photos : `Saved/Claude/TC1/planche_jeu/planche_1.png` à `planche_4.png`. **Barre rouge et bleue** : la couleur de balise du plugin est unique ; `UHotPointVisuel3D::Monter` recolore sans toucher au plugin les halos (pairs rouges, impairs bleus) et, des deux spots dos à dos de chaque gyrophare, l'un en rouge, l'autre en bleu ; la barre elle-même (`MI_FeuPolice_Rouge`) alterne gauche rouge, droite bleue. **5e cause trouvée par ces photos** : `recalc_face_normals` retournait d'un bloc des tôles ouvertes (capot, coffre, portes, aileron : invisibles de l'extérieur) sur 7 voitures (Vrille, Furet, Boucan, Molosse, Cordon, Rebond, Schuss) → remises face au dehors d'après le centre de la voiture, 20 voitures réimportées sans aucun enregistrement refusé. Essais : `HotPoint.TC1.*` 15/15, `Carrosseries.*` 3/3 (`Saved/Claude/TC1/essais_final2`).

### E23 — Les 20 voitures jouables pour le salon et la boutique (12/11 soir)

Règle du créateur (`GAME_DESIGN.md` §7, point 6) : la voiture se choisit au salon, chaque voiture a un niveau requis et un prix, s'achète à la boutique et reste au garage ; une voiture de départ gratuite ; les rares se volent et ne se gardent pas. S2 fournit `Data/VoituresJouables.csv` (`Tools/voitures_3d/jouables_csv.py`) : identifiant, nom, camp, catégorie (debutante, sport, haute_performance, supercar), rang, ch, vitesse maximale, 0 à 100, masse, transmission, turbo, peintures, livrée ; et le point d'entrée pour faire apparaître un joueur avec sa voiture (`ChoisirVoiture` + `DefinirHabillage` + `MonterDans`), dans la note à S14 (`s2-voitures-pour-s14-salon.md`). **Alerte** : 180 à 930 ch (0 à 100 de 7,1 à 2,8 s) : si les prix suivent la puissance, l'argent achète la vitesse (contre `Docs/Propositions/Voitures-deblocage.md`) ; à trancher par le chef (rapprocher les voitures par catégorie avec S17, ou accepter).

## Fichiers de la session

- Les miens : `TASKS/JEU-voitures-3d.md`, `TASKS/TC1-voitures-3d.md`, `Tools/voitures_3d/`, `Data/Voitures3D/`, `Content/Vehicules/Modeles3D/`.
- À demander : `Source/HotPoint/Vehicles/Voiture/HotPointCarrosserie.*` et `HotPointVoiture.*` (branche conduite : session d'origine) pour lire `Voitures3D.csv`, poser les roues du modèle, les morceaux et `CouleurChoisie` ; `Data/VilleNeuve/VoituresGarees_VilleNeuve.csv` (carte-tm3) pour la correspondance des types.

## Interfaces utilisées ou fournies

- **Utilisées** : `Data/Carrosseries.csv` et `HotPointCarrosserie::Pour` / `PlacementPoursuite` (`HotPointCarrosserie.h`) ; `CarrosserieChoisie` et `Peindre()` (`HotPointVoiture.h`) ; `Roue0-3` (T02q) ; horloge commune `HotPointHorloge` ; état des dégâts de T02h et de la casse ; `Plugins/DriftVehicleKit/DVK_CarGeometry.csv`.
- **Fournies** : `Data/Voitures3D/Voitures3D.csv` (une ligne par voiture : maillages des morceaux, roues, couleurs permises avec `nom_couleur`, `categorie`, livrée, `type_garee`, voiture du paquet, jeu de sons) ; maillages et matières dans `Content/Vehicules/Modeles3D/` ; nœud `TRUNK` (coffre) pour T06s.

## Critères de fin (tous obligatoires)

- [ ] Les réponses du créateur aux 7 questions, recopiées ici
- [ ] Les 20 éléments ont leurs 12 cases ✅
- [ ] Compilation complète avec `-DisableAdaptiveUnity` : code de sortie 0 (règle de la session d'origine)
- [ ] Essais `HotPoint.TC1.*` verts (solo, réseau, dédié, tricheur, arrivée en cours de partie)
- [ ] Images par seconde au seuil (E16), mesure jointe
- [ ] Planche finale de chaque voiture (4 angles), plaques inventées posées
- [ ] Essai du créateur : note sur 20 et une phrase

## Questions au créateur (en une seule fois, 06/11 au soir)

**Réponses du créateur (06/11, vers 23 h, mot pour mot)** : « non laisse les comme ca cest des logo invinté pour les autre oui as tu vue les son et les autre model ici ;C:\Users\Ahramd\Desktop\MODELES_3D ». Cette ancienne réponse concernait les logos identifiés à l'époque comme fictifs ; la règle actuelle exige que tout logo ou marquage réel soit remplacé par une création fictive avant import. Pour les 7 questions, ses recommandations : Q1 C, Q2 A, Q3 A, Q4 C, Q5 A, Q6 A, Q7 A.

1. **Voitures des bandits** (planches A et B) : A — d'origine ; B — préparées (pièces du dossier) ; C — les deux, le serveur tire l'une ou l'autre à l'apparition. **Recommandation : C** (plus de variété, aucun coût sur la conduite ; ta référence CarX Street pour les préparées).
2. **Police** : véhicules marqués ou banalisés autorisés ; apparence définie par la direction artistique et les règles de jeu.
3. **Circulation et voitures garées** (planche D) : A — 12 modèles légers de voitures particulières pour la circulation et les voitures garées ; B — les mêmes plus des voitures détaillées du dossier (plus de variété, plus lourd pour 3 569 voitures garées). **Choix du créateur : A** ; deux modèles utilitaires initiaux sont remplacés par deux voitures particulières légères de l'inventaire.
4. **Sons de moteur** : A — les sons du dossier pour toutes les voitures ; B — garder le son calculé de la conduite ; C — les sons du dossier pour les 20 voitures jouables, des boucles simples pour la circulation (méthode de GTA V). Ces sons viennent de ton dossier ; **Recommandation : C** ; la conduite et la session ressources les branchent.
5. **Plaques** : A — plaques inventées (format français, sans région ni logo) ; B — pas de plaque. **Recommandation : A** (plus vrai ; une plaque pourra servir aux signalements).
6. **Rangement des voitures dans Git** (environ 1,2 à 1,8 Go, plus 0,3 à 0,8 Go de sons selon Q4 ; la branche porte aujourd'hui 0,81 Go dans Git LFS) : A — Git LFS (Ibrahim les reçoit avec le reste) ; B — hors Git, comme les autres packs (copie à la main chez Ibrahim). Je ne peux pas lire ton quota GitHub : il se lit dans GitHub, Paramètres, Facturation, Git LFS ; aucune dépense sans ton accord écrit. **Recommandation : A** si ton quota couvre environ 3,5 Go au total ; sinon B.
7. **Taille** : la règle « 15 % près de la S15 » (GD l.198) est dépassée de peu par 2 de tes voitures, mesurées rétroviseurs compris : Violane Tremolo (16,4 % plus étroite) et Violane Riff (15,8 % plus étroite) ; la conduite reste celle de leur propre voiture du paquet. A — les garder (la règle accepte ces 2 exceptions) ; B — les remplacer par 2 autres voitures du dossier. **Recommandation : A** (tu les as choisies ; l'écart est d'environ 1 %).

**Décision générale qui bloque TC1** (posée par la session d'origine, `TASKS/JEU-COMPLET.md` §7) : la 1 (la carte du jeu complet : où poser les voitures garées). La question « qui pose les voitures de la cour » (fiche T08c, E6) reste à la session d'origine ; l'origine des voitures de la cour est tranchée (E4).

## Rapport du 11/11 (S2 voitures-police)

- **Fait** : les 20 voitures jouables de MODELES_3D nettoyées (logos, emblèmes, inscriptions et marques retirés ; plaques et noms inventés ; pièces de préparation ; rampe et gyrophare de la voiture de police du dossier ; inscriptions « POLICE » en relief) ; importées dans Unreal (`Content/Vehicules/Modeles3D/<Nom>/`, 1,1 Go en Git LFS, Nanite sauf vitres) ; ensembles visuels `DA_<Nom>` du plugin DVKPresentation (morceaux à leur pivot, roues, étriers, ouvrants, gyrophares, halos) ; dans le jeu, `UHotPointVisuel3D` (sous-classe du composant visuel du plugin) remplace la carrosserie simple et les cylindres : peinture (`M_PeintureVoiture`, 90 peintures), version préparée, livrées et gyrophares de police, roues qui tournent et braquent, phares la nuit et feux stop ; le serveur décide de tout (`Habillage`, 2 octets : peinture et version) ; rien sur un serveur dédié.
- **Code** : `Source/HotPoint/Vehicles/Habillage/` (`HotPointHabillage.*` : tableaux ; `HotPointVisuel3D.*` : la voiture à l'écran ; essais `Tests/HotPointTC1Test.cpp`), `HotPointVoiture.*` (habillage, `PoserCaisse3D`, roues, phares), `HotPointCarrosserie.*` (colonnes `nom`, `modele3d`), `HotPointCarrosseriesTest.cpp` (voiture détaillée).
- **Outils** : `Tools/voitures_3d/lot_voitures.py`, `blender/nettoyer.py`, `blender/controle_logos.py`, `peintures.py`, `lancer_unreal_tc1.py`, `unreal/importer_voitures.py`.
- **Partage** : sirène (état, touche G, son, refus d'un bandit) à S1 (`UHotPointSonVoiture`), qui pose à son tour la ligne de `GyropharesVoulus` ; circulation et voitures garées : S3 et carte ; caisse abîmée (E9) : T02h ; cour (E4) : T08c.
- **Essais (11/11, tour d'Unreal n° 14)** : compilation entière verte (`-DisableAdaptiveUnity`, code 0) ; `HotPoint.TC1.Donnees`, `.Import`, `.Voiture`, `.Reseau` (hôte + 2 invités, 50 ms, 1 % de pertes : même voiture, peinture et version chez tous ; un invité au volant qui demande une autre peinture est refusé ; voiture répliquée après coup = état du moment, comme pour un joueur arrivé en cours de partie), `.ServeurDedie` (rien de monté sur le serveur) : **5/5 verts** ; `HotPoint.Carrosseries.*` 3/3 verts ; non-régression `HotPoint.T02p.Reseau` et `HotPoint.T02t.Reseau` verts. Journal : `Saved/Claude/TC1/essais/tests.log`. Défauts trouvés par les essais et corrigés au même tour : matières de peinture et de police non posées à l'import (la liste des emplacements rendue par Python est une copie : `set_material`), roues d'un modèle rangées sous les mauvais nœuds (regroupées par leur place), un noir très sombre pris pour un orange interdit. Gros plans du retrait des logos (faits avant la règle de 16 h) : `Saved/Claude/TC1/propres/<Nom>/logos.png`.
- **Les 44 autres (11/11, soir ; section « Les 59 voitures restantes »)** : nettoyées par la même chaîne (`lot_voitures.py --autres`,
  5 en parallèle, 2 min). Deux défauts de l'outil trouvés et corrigés : les roues d'un modèle en triangles tous détachés faisaient de
  « séparer les morceaux détachés » des dizaines de milliers d'objets (Garrick Étalon bloqué 15 min, pile d'appels relevée) → îlots de
  sommets calculés par l'outil (reliés par une arête ou au même endroit à 0,1 mm), puis 3 séparations par sélection ; un morceau vidé
  par le retrait d'un logo (Volute Toupie) → retiré. Le scooter, rangé de travers dans son fichier, prend un quart de tour
  (`tourner_deg`). Tableaux : `Data/CarrosseriesRares.csv` (31, lu par `HotPointCarrosserie` avec les 20 : même voiture du paquet,
  voiture détaillée seule, sans carrosserie simple), `Data/CarrosseriesLegeres.csv` (12 + scooter, contrat de S3), `Data/Peintures.csv`
  (285 peintures ; aucune bleue ni orange vif hors police). Essais ajoutés : `HotPoint.TC1.Rares` (chacune devient la voiture, nom
  inventé et unique, peintures, voiture détaillée montée, pas de version préparée), `HotPoint.TC1.Legeres` (maillages importés aux
  cotes du tableau à 2 cm, avant +X, roue d'axe Y centrée de son rayon, sans Nanite, 4 niveaux de détail, matières de la circulation),
  `HotPoint.Carrosseries.Tableau` (53 lignes, 31 rares, cotes = celles du paquet).
- **Tour d'Unreal n° 29 (11/11, 19 h 35 - 19 h 50)** : les 44 importées (31 rares dans `Content/Vehicules/Modeles3D/<Nom>/` avec leur
  `DA_<Nom>` ; 12 légères et le scooter dans `Content/Vehicules/Modeles3D/Legeres/<Nom>/Caisse` et `/Roue`, matières
  `M_CirculationCaisse` et `M_CirculationFeux` dans `Content/Vehicules/Materiaux`) ; brouillon copié dans `Source/` (une seule condition
  ajoutée dans `HotPointVoiture.cpp`, fichier commun avec S1, par remplacement) ; compilation entière verte (`-DisableAdaptiveUnity`,
  code 0) ; `HotPoint.TC1.*` **7/7 verts** (Donnees, Import, Voiture, Rares, Legeres, Reseau, ServeurDedie), `HotPoint.Carrosseries.*`
  **3/3 verts**, non-régression `HotPoint.T02p.Reseau` et `HotPoint.T02t.Reseau` verts. Journaux : `Saved/Claude/TC1/essais29/`,
  `essais29_nonreg/`. Défauts trouvés par l'import et les essais, corrigés au même tour : (1) le premier correctif des roues laissait le nom
  « ROUE_AVG » à l'objet de travail, la vraie roue avant gauche devenait « ROUE_AVG.001 » (Garrick Étalon, Volute Toupie sans roue avant
  gauche) → nom neutre ; (2) une peinture nommée « Car Paint » (avec une espace) n'était pas reconnue, ni par l'outil Blender ni par
  l'import (Unreal écrit « Car_Paint ») → espace acceptée des deux côtés (Kestrane Remous) ; (3) deux modèles d'un seul tenant sans
  peinture nommée (Embrun Caravelle, Embrun Pépin) → à défaut, la matière qui couvre la plus grande surface de la caisse (hors verre,
  feux, pneus, intérieur, plaque). **Décision** : l'essai d'une rare demande la caisse et 4 roues (au moins 5 morceaux) et non 10 : une
  rare peut être un modèle simple (Embrun Pépin : 7 morceaux), comme les voitures de collection simples des jeux de vol (*GTA Online*,
  voitures à livrer) ; la peinture, les roues et le réseau restent vérifiés. Reste un avertissement voulu : Kestrane Cabotage n'a pas de
  feux séparés (`M_CirculationFeux`), ses feux ne s'allument donc pas dans la circulation (rien de cassé).
- **Reste** : l'essai du créateur (note sur 20) ; E5, E6, E18, E19 (voitures légères, garées, rares : avec la carte et la circulation) ; E9 (dégâts, T02h) ; E13 (sons, S1) ; E15 (aiguilles et volant qui tournent) ; E16 au tour complet de la ville à 14 joueurs avec la circulation.

## Rapport de l'agent

- Fait : inventaire et étude des modèles ; E19 voitures rares conservé ; E20 limité aux scooters décoratifs ; camping-cars, bus et camions exclus ; identité fictive obligatoire pour tous les véhicules.
- Preuve : `Data/Voitures3D/Inventaire_Vehicules.csv`, `Data/Voitures3D/Inventaire_Resume.md`, `Saved/Claude/TC1/planches/`, `Saved/Claude/TC1/essai/n_all.png` (essai des normales).
- Reste : l'étape 1 des éléments E7, E10, E14, E15 (comparaison avec les jeux appréciés, avant l'étape 3) ; puis les étapes 3 à 12, à mon tour d'Unreal.
- Risques : budget de 16 Mo de textures exigeant pour des modèles de 25 à 80 Mo de textures aujourd'hui ; mémoire vidéo si 15 voitures différentes sont à l'écran ; Nanite sur des morceaux qui bougent à vérifier à la première voiture.
- Budget consommé : 0 $.

### E24 — Voitures du pack Vehicles_Vol1 (13/11 nuit, demande du chef) — PAUSE 13/11 00:30
- **Fait** (hors Unreal, rien d'importé) : les 5 voitures du pack extraites en pièces (`Tools/voitures_3d/unreal/extraire_vol1.py`, matières lues par `lire_materiaux_vol1.py`) puis assemblées dans le repère du jeu par `Tools/voitures_3d/blender/assembler_vol1.py` : avant +X, sol à 0, mises à l'empattement de leur ligne DVK libre, pièces au pivot (portes avant, roues AVG/AVD/ARG/ARD, vitres parentées aux portes). Contrôle à l'écran (Blender, vues de côté et de dessus) : formes, roues et barre rouge (gauche) / bleue (droite) bien placées. Noms fictifs choisis : Kestrane_Sentinelle (police, ligne car_059, barre rouge et bleue sur le toit, 37 k triangles), Embrun_Pavois (berline, car_049), Embrun_Fiacre (taxi, même caisse + enseigne, car_058), Violane_Randonnee (break, car_038), Volute_Sautille (3 portes, car_043). Glb et fiches dans `Saved/Claude/TC1/legers/<Nom>/`.
- **Importeur prêt, jamais lancé** : `Tools/voitures_3d/unreal/importer_vol1.py` (réutilise `importer_voitures.py`, qui reconnaît maintenant `fiche["pack"]` et donne aux emplacements les matières d'usine du pack, par nom). Commande : `TC1_PROPRES=legers TC1_SANS_EFFACER=1 TC1_VOITURES=Kestrane_Sentinelle python -I Tools/voitures_3d/lancer_unreal_tc1.py importer_vol1` (un seul Unreal : l'import verrouille les fichiers).
- **Reste / prochaine étape** : (1) importer la police puis la voir à l'écran (preuve avant « prêt ») ; (2) marques et plaques : les carrosseries du pack portent des emblèmes et plaques **cuits dans leurs textures 4k** (la police : « POLICE » et « 911 EMGENCY » sur les portes) : à effacer ou remplacer par des motifs fictifs (repérer leurs zones d'UV dans les textures exportées) ; (3) couleur des civiles : matière `M_CarrosseriePack` (texture du pack × couleur de primitive, masque de couleur du pack) pour garder les phares peints et varier la peinture sans compiler ; (4) lignes `Data/Carrosseries*.csv`, `Peintures.csv` ; (5) tests TC1 ; (6) puis CitySampleVehicles (vehicle13 = berline de police à rampe ; squelettes à extraire en pièces).
- Risques : textures 4k du pack (mémoire à 14 joueurs : à réduire à 2k à l'import) ; vitres translucides du pack plus chères que les nôtres ; carrosseries ressemblant à des modèles réels (formes) : aucune marque lisible une fois les textures nettoyées.
- Budget consommé : 0 $.
- Précision du chef (13/11 00:2x) : le **fourgon** de CitySampleVehicles n'est pas exclu (seuls bus, camions et camping-cars le sont) : à garder pour plus tard comme véhicule de braquage.

### E24b — Rampe de police sur des voitures rouges (13/11 matin, retour du chef) — corrigé
- **Cause** : la rampe (nœud `RAMPE`) et les inscriptions « POLICE » (`INSCRIPTION_G/D`) sont des morceaux du modèle de police, toujours montés ; ma règle du 12/11 ne changeait que la **peinture** (d'usine hors service) et jamais ces morceaux. Un modèle de police pris par un bandit (lanceur d'essai, voitures de la rue) restait donc rouge avec rampe et « POLICE ». Ce n'est pas la barre rouge et bleue de R32b elle-même (elle n'a fait que la recolorer).
- **Correction** : `UHotPointVisuel3D::DefinirService(bool)` (Vehicles/Habillage/HotPointVisuel3D.*) cache `RAMPE*` et `INSCRIPTION*` hors service ; `AHotPointVoiture::AppliquerHabillage` l'appelle avec « police en service » (modèle de police **et** `EstPolice()`).
- **Preuve** : essai `HotPoint.TC1.PlancheJeu` vert (vérifie, pour chaque voiture à rampe, rampe visible seulement en service ; police volée par un bandit : plus de rampe ni de « POLICE » ; remise en service : rampe revenue) ; captures du vrai lanceur : voitures rouges sans rampe ni « POLICE » (`Saved/Claude/S2/s2_rampe_1.png`, `_2.png`, Essayer_ville_neuve) ; police IA noire à rampe rouge et bleue (`Saved/Claude/S2/s2_poursuite_1.png`, Essayer_poursuite). Compilations vertes 09:01 et 09:05.

### E24c — Vehicles_Vol1 intégré (13/11, midi) — fait et vu à l'écran
- **Fait** : 5 voitures assemblées (`Tools/voitures_3d/blender/assembler_vol1.py`), importées avec les matières d'usine du pack (`Tools/voitures_3d/unreal/importer_vol1.py`, qui s'appuie sur `importer_voitures.py` : matières du pack reconnues par leur nom, copies Blender « .001 » comprises) : **Kestrane_Sentinelle** (police noir et blanc, ligne car_059, camp police, ajoutée à `CarrosseriesPolice.csv`, en tête de `PoliceCommissariat.csv` : accord du chef, note à S10), et 4 civiles de camp « civil » dans `Carrosseries.csv` : **Embrun_Pavois** (berline, car_049), **Embrun_Fiacre** (taxi jaune, car_058), **Violane_Randonnee** (break, car_038), **Volute_Sautille** (3 portes, car_043). Paint : instances `MI_<nom>_Peinture` du pack (couleur « Base Color Multiplier », masque de couleur du pack) : Pavois rouge, Randonnée bleue, Sautille verte, taxi jaune d'usine. Noms et plaques fictifs (le pack porte des fichiers à nom de marque réelle : jamais repris).
- **Plaques et inscriptions** : `Tools/voitures_3d/blender/plaques_texture.py` remplace les plaques « MATTER » de la texture des berlines par des plaques inventées (RB-194-ER devant, SY-935-QC derrière), efface une pastille rouge sous la plaque et les « 911 EMERGENCY » de la police (« POLICE » et les numéros d'unité restent) ; textures en 2048 (le pack est en 4096), importées dans `/Game/Vehicules/Modeles3D/<nom>/Textures`. Les textures du break et de la 3 portes n'ont pas de plaque lisible.
- **Rampe de la police** : barre rouge (gauche) et bleue (droite) à moi sur le toit, en plus de la barre intégrée à la texture ; hors service de police elle est cachée (E24b).
- **Preuve** : essai `HotPoint.TC1.PlancheJeu` avec `HOTPOINT_PLANCHE_EXTRA="car_049:civil,car_058:civil,car_038:civil,car_043:civil,car_059:police"` (nouvelle variable de l'essai : planche d'autres voitures) : `Saved/Claude/S2/s2_vol1_planche_5b.png` ; vrai lanceur (Essayer_ville_neuve, joueur posé près du commissariat, `Saved/Claude/S2/photos_cour.py`) : la Sentinelle garée au commissariat avec « POLICE » : `Saved/Claude/S2/photos_cour/s2_cour_i.png`.
- **Pas fait / à savoir** : aucune des 4 civiles n'est encore posée par un système du jeu (circulation S3, voitures garées S9, boutique S14 : elles sont dans `Carrosseries.csv`, camp « civil », `TypeVoiture` hors BANDIT/POLICE) ; textures 2048 + pack en 4096 pour les autres textures du pack (mémoire de textures à surveiller à 14 joueurs).

### E24d — Les 31 rares réimportées allégées (13/11 après-midi, défaut vu par le chef) — importées, à voir à l'écran
- **Défaut** (capture de S15, `Saved/Claude/S15/toon/toon_voiture_gros_plan.jpg`) : une rare garée (roadster jaune et noir) sans capot (moteur à nu) et à pare-brise blanc opaque. **Cause** : seules les 20 voitures jouables avaient été allégées (faces dans le même sens, matière de vitre « Glass » du jeu) ; les 31 rares étaient restées les voitures propres brutes de l'import du 12/11 (tôles ouvertes retournées, vitre du fichier d'origine opaque).
- **Correction** : `lot_alleger.py --seulement=<les 31 noms de CarrosseriesRares.csv>` (31 voitures en 80 s, 36 000 à 38 000 triangles chacune), puis `TC1_PROPRES=legers TC1_GROUPE=autres python -I Tools/voitures_3d/lancer_unreal_tc1.py importer_voitures` avec `TC1_VOITURES=<les 31>` (le `lot_autres.json` copié dans `Saved/Claude/TC1/legers/`) : 31 voitures complètes, 0 erreur ; les anciens maillages bruts (≈ 35 Mo par voiture) sont effacés à l'import. Reste : voir une rare garée dans le vrai lanceur (même rue que la capture de S15) et relancer HotPoint.TC1.Rares*.
- **Légères** (12, pour les voitures garées de S9) : « taches blanches sur un pare-brise » vues sur la capture de S15 : même famille de cause probable (vitre translucide du fichier d'origine) ; à regarder à l'écran avant toute retouche (les chemins de `Legeres/` ne changent pas : S9 en dépend).

### E25 — CitySampleVehicles (13/11) — assemblées et déclarées, import à finir
- Les 9 véhicules sont des maillages **statiques** (la caisse sans roues, les 4 roues à part, les vitres, la rampe) : `extraire_citysample.py` (FBX et rôle de chaque matière dans `infos.json` ; les FBX des squelettiques plantent en NullRHI : lancer avec `--ecran`) puis `assembler_city.py` (repère du jeu, peinture du jeu sur la matière « carPaint », détails plats en couleur de sommet, vitres, phares et feux, barre de police rouge et bleue en miroir, portes blanches de la livrée par zone) et `lignes_city.py` (lignes de physique clonées + géométrie mesurée, `Carrosseries.csv`, `CarrosseriesPolice.csv`, `Peintures.csv`).
- Voitures : **Kestrane_Rempart** (berline de police à rampe, vehicle13, car_060), civiles car_061 à car_066 : Volute_Fanal (monospace), Embrun_Ambassade (berline), Garrick_Alcove (4x4), Violane_Sprint (coupé), Kestrane_Mirador, Embrun_Horizon (taxi). Fourgon (01) et camion (04) laissés de côté (fourgon : plus tard, véhicule de braquage, consigne du chef).
- Le piège : `mesh.materials.clear()` remet tous les indices de matière des faces à 0 (la berline sortait toute noire) : indices gardés avant et reposés après.
- **Reste** : import des 6 civiles (la police est importée), photos dans le vrai lanceur, essais TC1/Carrosseries (comptes à jour : 65 carrosseries dont 10 civiles).
