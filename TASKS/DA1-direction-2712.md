# DA1 — Nouvelle direction artistique : film d'action criminel moderne (27/12)

> **À coller dans la prochaine session**
> Reprends DA1 dans `D:\Hot Point\HotPoint`. Lis `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, puis cette fiche en entier. Commence au premier lot non coché. Garde les modifications des autres sessions (la conduite, `TC4-sensations.md`, travaille dans le même dossier). Ne généralise rien à la ville avant la note du créateur sur le lot 1. Aucun achat.

**Décidé par le créateur le 27/12.** Lot 0 fini le 28/12 ; **reprendre au lot 1**. La méthode de travail de TG7 est bonne et reste ; c'est l'effet artistique qui change.

## 1. Sa direction, en vingt points

| N° | Sujet | Ce qu'il veut |
|---|---|---|
| 1 | Rendu | 3D **semi-réaliste inspiré de GTA** ; la lisibilité de l'action passe avant le photoréalisme |
| 2 | Images promotionnelles | illustration numérique à **contours marqués et grain prononcé**, comme les écrans de chargement des jeux de gangsters |
| 3 | Contraste des lieux | ville côtière moderne et dense (« Looty Bay ») **contre** étendues arides et poussiéreuses |
| 4 | Palette de la ville | neutre : **gris béton, asphalte sombre, verre bleuté** |
| 5 | Palette du désert | chaude : **ocre, sable sec, jaune pâle, roche brune** |
| 6 | Lumière | contrastes forts : soleil cru du désert, ombres profondes des ruelles et des prisons |
| 7 | Accents | **orange fluo** des détenus, **doré** du butin : l'œil y va tout de suite |
| 8 | Personnages | proportions réalistes, textures épurées, reconnus vite |
| 9 | Vêtements | street-wear et tactique : blousons en cuir, masques de braqueurs, tatouages, uniformes |
| 10 | Véhicules | modernes et personnalisables : bolides de luxe et tout-terrain |
| 11 | Planques | dans le désert, brutes et bricolées : **tôle, bois, béton** |
| 12 | Cibles | banques et galeries d'art : intérieurs soignés, luxueux, détaillés |
| 13 | Caméra | troisième personne, qui montre le décor et l'équipement porté |
| 14 | Déplacements | course, sprint et saut nerveux et fluides |
| 15 | Combat | tir, couverture, rechargement : codes des jeux de tir tactiques |
| 16 | Interactions | gestes propres au crochetage, au ramassage, à la vie en cellule |
| 17 | Effets | impacts, fumée des pneus, étincelles : **sobres et lisibles** |
| 18 | Interface | minimaliste, moderne, discrète |
| 19 | Technique | textures et modèles calibrés, vitesse stable, belle distance d'affichage |
| 20 | Identité | film d'action criminel moderne, entre bac à sable arcade et survie tactique |

Images qui vont dans ce sens, déjà fournies : `D:\Hot Point\style artistique\` (surtout la grande ville moderne à palmiers). **`cible_1` à `cible_8` (13/11) ne tranchent plus la palette ni l'architecture du centre** ; elles restent bonnes pour la densité, les personnages et les lieux à braquer.

## 2. Où on en est face à cette direction

| Points | État | Écart |
|---|---|---|
| 1, 19 | TG7 : arbres, routes, relief, nuit, pluie ; 69 à 83 images/s (3440 × 1440, mesuré en milieu de TG7) | bon socle, **réutilisable tel quel** |
| 4 | façades orange, menthe, roses, jaunes ; style niçois | **le plus gros écart** ; aucune tour ni façade de verre au centre |
| 3, 5, 11 | la carte n'a **aucun désert** : montagnes vertes, parcs, plage | tout à faire |
| 6 | nuit et ruelles contrastées depuis TG7 ; jour encore doux | réglage par zone |
| 7 | rien ne réserve l'orange et le doré ; des murs orange les concurrencent | se règle avec le point 4 |
| 13 | troisième personne par défaut et touche V déjà dans les règles (`GAME_DESIGN.md`, l. 73) | à vérifier en jeu |
| 8, 9 | civils notés 7/20 (`TP2-pnj-nouvelle-generation.md`) | à reprendre |
| 10, 14, 15 | 75 voitures ; conduite et sensations suivies par `TC4-sensations.md` | **ne pas doubler ce travail** |
| 2, 12, 16, 17, 18 | en partie faits, dispersés | à relire avec cette grille |

## 3. Décisions prises pour lancer le travail

1. **Pas de nouvelle carte.** 1,5 km² déjà jouables, 34 portes, routes et police réglées : on change la peau, pas le plan. Raison : refaire la carte remettrait en cause la police, la conduite et les braquages.
2. **Ville** : centre, boulevards, port et gare deviennent modernes et neutres. La vieille ville garde sa pierre, désaturée : elle sert de repère, comme un vieux quartier dans une grande ville.
3. **Désert** : la campagne, les montagnes et les entrepôts du nord basculent vers l'ocre, avec une vraie frontière (dernière station-service, route droite, panneaux), au lieu d'une deuxième carte.
4. **Couleurs réservées** : orange fluo = détenu ; doré = butin ; bleu = police. Interdites aux murs et au mobilier.
5. **Contours et grain : images fixes seulement** (chargement, affiches, menus). En jeu, le filtre dessin animé reste éteint (`HotPoint.Rendu.Toon=0`) : sinon la lisibilité du point 1 est perdue.
6. **« Looty Bay »** : une recherche rapide n'a trouvé aucun jeu de ce nom, ce qui ne prouve pas qu'il est libre. Nom de travail ; une vraie vérification avant toute publication. La règle « aucun nom de lieu à l'écran sur la carte » reste.

**Palette de départ** (hypothèses, à régler sur photo) : béton `#9A9C9B`, béton clair `#B9B7B1`, béton foncé `#6C6F72`, asphalte `#3A3C40`, verre `#6F93A8` et `#2F4A5C` ; sable `#D9BE8C`, jaune pâle `#E3D3A0`, ocre `#C08A4A`, roche `#8A5F44` ; accents : détenu `#FF6A13`, butin `#E0A526`, police `#1F4FB8`.

## 4. Lots, dans l'ordre

Chaque lot : photos avant et après aux mêmes vues, critique par un agent neuf, vitesse mesurée (jamais sous 60 images/s), essais verts, note du créateur avant le suivant quand c'est écrit.

- [x] **Lot 0. Fermer TG7.** (28/12, §7) La liste « Reste » de `TG7-ville-credible.md`. Essais verts et chemins de la police faits le 27/12. Fini si : **vitesse remesurée sans autre jeu ouvert** (la dernière mesure est nulle), une vraie partie lancée, liste « Reste » traitée ou renvoyée à un lot.
- [ ] **Lot 1. Un carrefour témoin, trois versions.** Même vue (70 et 72), sans rien généraliser : A béton et verre ; B béton, verre et brique sombre ; C le même avec 20 % de façades actuelles désaturées. Les couleurs sont dans les nombres de chaque instance (`NB_DONNEES`, 8 par mur) : un script les change sans refaire un modèle. **Arrêt : le créateur note les trois sur 20 et choisit.**
- [ ] **Lot 2. La ville moderne.** Le kit a déjà les familles `MODERNE` (grandes baies), `CITE` (béton) et `ENTREPOT` (`Tools/facades/kit_familles.py`) : les remettre au niveau de TG7, y ajouter tour de verre, parking à étages, façade commerciale, écran publicitaire inventé. Vraies vitres bleutées avec reflet. **Reçu de TG7** : pelouse en touffes et trop claire, muret et mer de la corniche, toits à pignons nus vus du centre, faubourg du port sans étages nobles (`VN_Fac_Faubourg`, à charger à la main dans l'éditeur). **Vu le 28/12** : au point de départ des entrepôts, un long bâtiment blanc à fenêtres bleues peintes à plat ; pelouses des cités nues et lisses. Fini si : aucune façade orange, menthe ou rose vif hors de la vieille ville.
- [ ] **Lot 3. Le désert.** Matières (`M_HP_Montagne`, `M_HP_Sol` : sable, roche, terre craquelée), végétation sèche avec `feuillus.py` (buissons secs, agaves, yuccas, arbres morts), poussière au vent, clôtures, carcasses, route fendue. **Reçu de TG7** : dessous rougeâtre des montagnes au bout de la corniche. Fini si : une photo prise à la frontière montre les deux mondes.
- [ ] **Lot 4. La lumière par zone.** Soleil cru, ombres nettes et air poussiéreux au désert ; ville plus froide ; ruelles et prison à fort contraste. Réglages `HotPoint.Lumiere.*` par zone, fondus sur 150 m. Jour, soir, nuit, pluie.
- [ ] **Lot 5. Planques et cibles.** Planque du désert en tôle, bois et béton (règles de `T13-T15`) ; banque et galerie d'art en marbre, laiton et verre. Rejouer `Tools/commerces/verifier_passages.py`.
- [ ] **Lot 6. Personnages.** Tenues : cuir, masques, tatouages, uniformes, détenu orange. Suite de `TP2`. **Arrêt : trois choix notés par le créateur avant la série.**
- [ ] **Lot 7. Caméra, gestes, effets, écran.** Points 13 à 18, en accord avec `TC4` : cadrage à l'épaule, gestes de crochetage et de cellule, fumée et impacts sobres, interface allégée.
- [ ] **Lot 8. Images promotionnelles.** Écrans de chargement et affiche, contours et grain, faits d'après de vraies photos du jeu. Compter les crédits ElevenLabs avant chaque série, aucun dépassement.
- [ ] **Lot 9. Contrôle final.** Tour complet jour et nuit, partie jouée, vitesse, critique neuve : viser 15/20 (TG7 a reçu 10,5 avant sa deuxième passe).

**Lot 1, état au 28/12, 18 h** : les trois versions sont photographiées (travail de `TC4`, Codex : `Tools/graphismes/tc4_carrefour.py`, commande `HotPoint.TC4.Palette 0|A|B|C`, images `Saved/Claude/TC4/carrefour`). Planches comparatives : `Saved/Claude/DA1/carrefour/1_boulevard.jpg` et `2_rue.jpg`. Seules les couleurs changent, pas les formes (lot 2). Conseil donné au créateur : **B**. Attend sa note.

**28/12, soir : le créateur choisit B** et demande de travailler par secteur. La ville se poursuit dans `DA2-ville-par-secteurs.md` : les lots 2 à 5 ci-dessus s'y font quartier par quartier.

## 5. Risques

- **Perdre du travail** : garder chaque ancienne palette dans un fichier (retour en une commande) ; un commit par lot.
- **Ville grise et triste** : le danger du point 4. Parade : verre, enseignes, arbres et lumière portent la couleur, pas les murs.
- **Vitesse** : les reflets de verre et la poussière coûtent ; mesurer dès le lot 1.
- **Deux sessions dans le même dossier** : ne committer que ses fichiers ; compiler quand l'autre a fini.
- **Trois voitures, armes ou enseignes trop proches de vraies marques** : tout reste inventé.

## 7. Lot 0, résultats (28/12, RTX 4080, 3440 × 1440, éditeur en mode jeu)

Skill appliqué : `ue-performance` (un relevé seul, un changement à la fois ; `controle_vitesse_partie.py`).

- **Vitesse, cinq vues** (`Saved/Claude/TG4/da1lot0a`) : boulevard de jour 76, parc du bord de mer 83, cathédrale sous la pluie 70, boulevard de nuit 80, ruelle de nuit 82 images/s (p99 : 14 à 17 ms).
- **Vraie partie** par la ligne de `Tools/Jouer.bat`, joueur d'essai : titre, lobby, ville à pied, voiture volée, conduite à 102 km/h, descente, fin de partie, bilan (`Tools/joueur/controle_partie_reelle.py`, `Saved/Claude/TJ1/partie_reelle`). **69 à 83 images/s**, une saccade d'au moins 0,125 s en roulant vite, cause pas cherchée. La fin a été atteinte en avançant l'horloge ; pas de braquage, pas de réseau.
- **Piège** : WanGP (générateur de vidéos du créateur) calcule par à-coups ; pendant ce temps la même partie tombe à 43-52. Surveiller `nvidia-smi pmon` pendant toute la mesure.
- **Chaussée** : la « distance à l'axe » était bien dans les sols depuis le 26/12. Unreal retourne la deuxième coordonnée à l'import (lu : −11 pour une demi-largeur de 12 m), donc la matière prenait toute rue pour un carrefour. Corrigé dans `sols_textures.py` (`w = 1.0 - Route.y`) et `M_HP_Sol` ; compilé sans erreur, **vu en jeu le 28/12** (vues 70 et 76, `Saved/Claude/TG4/da1route4`). Première version refusée (`da1route3` : bandes floues trop fortes, deux traits noirs comme un dérapage) : bandes adoucies de moitié, un seul joint par voie. Vitesse sur un seul relevé : boulevard 65 images/s (76 puis 74 aux relevés d'avant, écart pas expliqué, **à remesurer au lot 1**), petite rue 85. Caniveau pas vu de près ; pas revu de nuit ni sous la pluie. Aucun maillage touché. Retour : `Saved/Claude/DA1/M_HP_Sol_avant.uasset`.
- **Reste de TG7** : renvoyé aux lots 2 et 3.

## 6. Attendu du créateur

Rien pour démarrer. Au lot 1 : une note sur 20 pour chacune des trois versions.
