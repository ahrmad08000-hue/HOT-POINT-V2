# Relevé des générations ElevenLabs (session Production)

> **Verdict du créateur sur le son (15/11, 23 h 20)** : « Aucune voix humaine, faut juste des messages à l'écran, comme un flash info. […] Toutes les musiques que tu as proposées, hormis partie trouvée, ne sont pas bonnes. » Donc : **les 50 voix ne servent pas** (gardées dans `Saved/`, rien n'est effacé) ; **seul `J_PARTIE_TROUVEE_3s.mp3` est gardé** ; la musique repart de zéro chez le chef (socle P). **La session Production ne génère plus aucun son ni aucune musique.** Les images (titre, chargements, cinématiques) restent valables.

> Accord du créateur, 15/11 (mots transmis tels quels au chef) : « Il y a un abonnement Eleven Labs qui est pris, l'utiliser, même s'il est à sec, je l'accorde. » Règles du chef : jusqu'au bout des crédits du mois, jamais au-delà (`current_overage` à 0), `estimate_only` avant chaque lot, une image par commande, aucune reprise « pour voir », musique **pas maintenant** (recherche en cours), toute vidéo sur devis d'abord. Commande d'origine : `07_interface-son-sensation.md` B11.
> Fichiers (lourds, hors Git) : `Saved/Claude/PRODUCTION-AAA/elevenlabs/images/` et `.../voix/`. Flux ElevenLabs : images `Xr34VVZ3X4O2DTGm5wrf`, annonces `qA2wo3MAL82TGP4E6Cbl`, voix du lot 2 `lzHIFjfRwDvnbcmX49qF`.

## Crédits

| Moment | Crédits utilisés (compteur du mois) | Reste | Dépassement |
| --- | --- | --- | --- |
| Avant (15/11, 21 h 50) | 7 244 / 39 274 | 32 030 | 0 |
| Après lot 1 et voix du lot 2 (22 h 05) | 11 279 / 39 274 | **27 995** | **0** |
| **Dépensé ici** | **4 035** (images 1 665, annonces 397, voix du lot 2 1 973) | | |
| Après les 20 images des cinématiques (22 h 20) | 16 329 / 39 274 (dont environ 1 350 dépensés par le chef entre-temps) | **22 945** | **0** |
| **Dépensé ici en tout** | **7 735** (images 5 365, voix 2 370) | | |

Prix constatés : **185 crédits par image** (gpt-image-2, 16:9, 1280 × 720, qualité moyenne) ; **1 crédit par caractère** de voix (eleven_v4) : l'hypothèse de la fiche 07 est donc **vérifiée**.

## Lot 1 — écran titre, chargements, annonces des vagues (fait)

**Images** : bloc de style de `Docs/Style/salon_maquette_1511/style_reference/PROMPT_STYLE.md` (partie « ART DIRECTION » mot pour mot) en tête de chaque commande. **Écart voulu** : les parties « INTERFACE » et « TOP BAR » du bloc sont retirées, car ce sont des **fonds sans aucun texte** : le jeu pose lui-même le titre, l'astuce et la barre (B11 : le service écrit mal, et l'astuce change toutes les 8 s). Bas de l'image laissé sombre pour la bande d'interface. Modèle suivi : `Docs/Style/chargement_1511/chargement_essai_1.png` (le chef).

| Fichier (`images/`) | Pour | Défauts vus (regardée par moi) |
| --- | --- | --- |
| `TITRE_ville_crepuscule.png` | écran titre | aucun : ville basse, dôme, fleuve, ponts, halle, port à grues, marina ; un peu plus « réaliste » que dessin animé |
| `CHG_VOLEUR_1_equipe_ruelle.png` | chargement voleur | voiture sans logo mais calandre proche d'une marque connue |
| `CHG_VOLEUR_2_toit_bijouterie.png` | chargement voleur | aucun (vitrine sans enseigne) |
| `CHG_VOLEUR_3_fuite_escalier.png` | chargement voleur | aucun |
| `CHG_POLICE_1_commissariat.png` | chargement police | SUV de police de forme proche d'un modèle réel ; rendu assez réaliste |
| `CHG_POLICE_2_suv_avenue.png` | chargement police | SUV proche d'un modèle réel ; bandes de livrée proches d'une vraie livrée française ; arc de triomphe |
| `CHG_POLICE_3_central_radio.png` | chargement police | **tours** dans la ville par la fenêtre (contraire à « ville basse, aucune tour ») |
| `CHG_SALON_1_parking_equipe.png` | retour au salon | calandre proche d'une marque connue (sans logo) |
| `CHG_SALON_2_garage_planque.png` | retour au salon | **tours** par la porte ; voiture « muscle » proche d'un modèle réel |

**À décider par le chef** : refaire `CHG_POLICE_3` et `CHG_SALON_2` sans tours (2 × 185 = 370 crédits) ; les calandres proches de vraies marques sont sans logo (à juger).

**Voix des annonces** (voix « Stephyra », femme, française, posée ; `eleven_v4` ; filtre radio à poser dans le jeu, le scanner du voleur rejoue les mêmes fichiers avec un filtre plus fort) : 12 fichiers `voix/ANN_*.mp3`, textes de `Annonces.csv` (lot 07) mot pour mot, sauf `ANN_CONVOI` dit « plus vingt-cinq pour cent » (le sous-titre garde « +25 % ») et `ANN_EXTRACTION_VOLEURS` dit « trois points, deux minutes ». Durées de 1,3 à 3,5 s. **Pas écoutées** (je n'ai pas d'oreille) : textes relus, durées cohérentes.

## Lot 2 — voix (fait) ; images des cinématiques (en attente)

**Voix** (38 fichiers dans `voix/`, une phrase par fichier pour coller aux plans) :
- **Narrateur** : voix « Kevan — Narrateur Cinématique » (homme, grave, sombre, lent) : `NAR_OUV_1` à `6` (ouverture), `NAR_DEBUT_VOLEUR_1` à `3`, `NAR_FIN_VOLEURS_VICTOIRE`, `NAR_FIN_VOLEURS_DEFAITE`, `NAR_FIN_EGALITE`.
- **Opératrice du central** : « Stephyra » : `OP_DEBUT_POLICE_1` à `3`, 17 `VX_*` du central, `VX_SCAN_PALIER_2` à `4`, `OP_FIN_POLICE_VICTOIRE`, `OP_FIN_POLICE_DEFAITE`, `OP_FIN_EGALITE`.
- Textes : ceux de la fiche 07 B11, mot pour mot. **Pas écoutées** : textes relus, durées cohérentes (1,8 à 5,3 s).

**Images des cinématiques (faites le 15/11 vers 22 h 15, accord du chef)** : 20 plans dans `Saved/Claude/PRODUCTION-AAA/elevenlabs/cinematiques/` (`CIN_OUV_1` à `6`, `CIN_DEB_VOL_1` à `3`, `CIN_DEB_POL_1` à `3`, `CIN_FIN_VOL_VICT_1` et `2`, `CIN_FIN_VOL_DEF_1` et `2`, `CIN_FIN_POL_VICT_1` et `2`, `CIN_FIN_POL_DEF_1` et `2`), **3 700 crédits** (20 × 185), une image par commande, aucune reprise. Corrections du chef appliquées au bloc de style (ajout d'un paragraphe « STYLIZATION, STRONGER ») : rendu de jeu stylisé plus net (formes simplifiées, ombrage lisse, visages de jeu), monuments inventés (église à deux dômes, porte à trois arches à toit plat), voitures inventées sans écusson, livrée de police inventée (blanc, bleu nuit, filet jaune d'or). Le premier plan a été fait seul pour vérifier le style avant les 19 autres.

| Défaut vu (regardé par moi) | Plans touchés | Gravité |
| --- | --- | --- |
| **Tours au loin**, malgré la consigne (ville basse) | `DEB_VOL_1`, `DEB_VOL_2`, `DEB_POL_1`, `FIN_VOL_DEF_1`, `FIN_VOL_DEF_2` (par la fenêtre), `FIN_POL_VICT_1`, petites dans `FIN_VOL_VICT_2` et `FIN_POL_DEF_1` | moyenne : se masque par le cadrage du travelling, ou se refait (185 l'image) |
| Basilique blanche sur la colline qui rappelle un monument réel | `DEB_VOL_3` (à droite) | moyenne : recadrer à gauche ou refaire |
| Silhouettes qui rappellent des voitures du commerce (sans logo) | `OUV_5` (fourgon), `DEB_POL_2` (voiture de police au fond), `FIN_VOL_VICT_1` (arrière de coupé), `FIN_VOL_DEF_1`, `FIN_POL_VICT_1`, `FIN_POL_DEF_1` | faible à moyenne |
| Immeubles « art déco » peu français | `FIN_VOL_DEF_1` | faible |
| Bons sans réserve | `OUV_1`, `OUV_2`, `OUV_3`, `OUV_4`, `OUV_6`, `DEB_POL_3`, `FIN_POL_VICT_2`, `FIN_POL_DEF_2` | — |

Leçon pour la suite : le modèle ajoute des tours dès qu'on dit « city » sans dire « low city of three to six storeys, no towers » dans **chaque** scène (le plan `FIN_POL_DEF_2`, qui le disait, n'en a pas).

## Lot musique (fait le 15/11 vers 22 h 55, après la validation du créateur : « Oui parfait, ça va dans le bon sens »)

Cadre du chef : famille du thème 1 (trap mélodique, « chill et motivé », du piquant au salon et au départ), modèle `eleven_music_v2_5`, instrumental, une seule prise, **plafond de 5 000 crédits**. Essais du chef gardés comme références, **non refaits** : `theme_1_chill_trap.mp3`, `salon_v2_piquant.mp3`, `depart_partie_15s.mp3` (version définitive du départ). Fichiers : `Saved/Claude/Musique_1511/`. Commande du salon : celle validée par le chef, presque mot pour mot, avec l'évolution sur deux minutes (intro douce, le rythme tombe à 0:20, pause à 1:10, retour plus fort à 1:25, fin qui rejoint le début pour boucler).

| Fichier | Durée | Crédits |
| --- | --- | --- |
| `MU_SALON_120s.mp3` | 120 s | 1 800 |
| `MU_CHARGEMENT_45s.mp3` | 45 s | 675 |
| `MU_RESULTATS_60s.mp3` | **60 s** (90 demandées) | 900 |
| `MU_REUSSITE_12s.mp3`, `MU_ECHEC_12s.mp3` | 12 s chacune | 360 |
| `J_PARTIE_TROUVEE_3s`, `J_ARRETE_3s`, `J_ELIMINE_3s` | 3 s chacun | 135 |
| `J_SWAT_4s`, `J_ARMEE_4s`, `J_EXTRACTION_REUSSIE_4s` | 4 s chacun | 180 |
| `J_FIN_PARTIE_4s` | **6 s** rendues pour 4 demandées (facturé 4 s) | 60 |
| **Total** | **304 s rendues** | **4 110** (compteur : 17 004 → 21 114) |

- **Prix** : facturé **15 crédits par seconde** (vérifié sur le compteur du compte), mais l'estimation (`estimate_only`) annonce **25 par seconde**. Pour tenir le plafond même dans ce pire cas, la boucle des résultats est passée de 90 à **60 s** (une boucle, la durée compte peu). Elle peut être rallongée plus tard (environ 450 crédits réels pour 30 s de plus).
- **Pas écoutées** : ni le chef ni moi ne pouvons écouter ; c'est le créateur qui juge.
- **Reste du mois** après ce lot : **18 160** crédits, dépassement 0.

## Pas fait

- **Musique, suite** : variantes du salon voleurs et police, pulsation de la dernière minute, radio de voiture, musique des cinématiques : après les essais du créateur.
- **Cris des policiers IA** (lot 3) : pas faits.
- **Vidéo** : aucune ; devis d'abord.
- **Écoute** des 50 voix : à faire par le chef ou le créateur.
