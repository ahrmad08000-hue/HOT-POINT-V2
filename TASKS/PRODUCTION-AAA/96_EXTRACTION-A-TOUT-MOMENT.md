# 96 — S'extraire à tout moment : trois façons de faire

> **Remplacée le 20/12/2026** par `Docs/GDD-COMPLET/14-SORTIR-A-TOUT-MOMENT.md` (validé par délégation du créateur) : le choix B devient le **Fourgon du passeur**, avec la **Navette** et la **Trappe**. Cette fiche reste pour l'historique et ses chiffres de base.

> Session Production, 16/11/2026. Lu : `_SOCLE-COMMUN.md` (en entier), fiche 01 (en entier), fiche 03 (R1 à R5, (f)), fiche 05 (B1, B2, B4, B5, B11), fiche 07 (B2, B4, B6, B8), `GAME_DESIGN.md` §1 et §19, haut de `91_QUESTIONS-CREATEUR.md`, tables `tables/07/Interface/` et `tables/03/Signalements.csv`. Tout est **proposition** : le chef la présente au créateur, le QG écrit la règle.

**Ce qu'il a demandé** (question 8, 16/11) : « le joueur peut s'extraire à tout moment ; comment et de quelle façon : à déterminer ».
**Ce qui change** : aujourd'hui on ne sort qu'aux départs de 10:00, 20:00 et 30:00 (2 min), puis en continu dès 35:00, et on ne quitte la partie avec son équipement que dès 35:00 (L1). Demain : déposer son butin **ou** partir, à n'importe quelle minute.
**Recommandation** : **B, l'appel au passeur** : le voleur appelle quand il veut, la police l'apprend aussitôt, le passeur arrive en 60 s ; une commission qui baisse avec l'heure freine les sorties éclair.

Deux mots : **déposer** = le butin part, le voleur reste en ville, sac vide ; **partir** = il quitte la partie avec tout ce qu'il porte (butin au profil, équipement à la réserve, M1).

Aujourd'hui rien de l'extraction n'est construit : `UHotPointSac::ServeurExtraire` (`Source/HotPoint/Sac/HotPointSac.h`, l. 128) n'est appelé que par les essais (fiche 05, (d)) ; `AHotPointLieu::EstPlanque` (`Source/HotPoint/Crime/Lieux/HotPointLieu.cpp`, l. 596) traite un point d'extraction comme une planque. Changer la règle ne jette aucun code.

**Commun aux trois** : 9 points (3 posés, 6 à placer, lot 08) ; 30 s dans un cercle de 10 m ; compteur en pause tant qu'une force de l'ordre **debout** à moins de 30 m voit le cercle (L31) ; un groupe dans le cercle sort ensemble ; +25 % après 40:00 ; bouclage de 44:00 (voleurs seulement, §19) ; qui n'est pas sorti perd tout sauf la poche sûre (M1) ; compteur de victoire (socle D, M3).

## A. Sorties fixes, toujours ouvertes, signalées

- **Voleur** : les 9 points sont ouverts de 0:00 à 45:00, marqués sur sa carte. Il va où il veut, reste 30 s ; le fourgon ou le bateau du receleur arrive dans les 10 dernières secondes (bruit, phares, visible à 150 m). À la fin : déposer (E) ou partir (E maintenu 2 s).
- **Police** : elle voit les 9 points en permanence. Quand un voleur lance ses 30 s : flash info « Extraction en cours » avec le **point exact**, sans délai.
- **Coût et risque** : aucun prix ; le risque est le trajet vers un point que tout le monde connaît.
- **Horloge** : départs de 10:00, 20:00, 30:00, ouverture continue de 35:00 et rotation toutes les 3 min (L31) **retirés** ; 40:00 et 44:00 inchangés ; compteur inchangé.
- **Abus** : la sortie éclair (une supérette à 2:00, partir à 3:00, relancer une partie) : rien ne la freine. La police campe les 2 ou 3 points proches des lieux riches (7 forces pour 9 points).
- **Vécu** : le voleur pris au point savait où il allait ; le **coéquipier qui reste** voit son groupe fondre dès les premières minutes ; l'éliminé regarde surtout des trajets.
- **Identité** : on s'enfuit, mais la police **garde des portes** au lieu de traquer.
- **Référence** : *Hunt: Showdown* (sorties fixes au bord de la carte, ouvertes toute la partie ; durée sur place non vérifiée), *Escape from Tarkov* (sorties connues de tous). On prend : la simplicité, une carte qu'on apprend.

## B. Appel au passeur : on appelle, on tient, la police arrive

- **Voleur** : il maintient la touche du téléphone 2 s, où il veut (refusé à terre, plaqué ou menotté). Le serveur choisit le **rendez-vous** : le point d'extraction le plus proche situé à plus de 150 m de toute force de l'ordre (600 m au plus ; sinon le plus proche). Lui et son groupe le voient. Le passeur arrive en **60 s** ; puis 30 s dans le cercle ; il repart après **60 s sur place**, avec ou sans lui. À la fin : déposer ou partir.
- **Police** : à l'appel, flash info et fil écrit « Appel d'extraction : quartier X » (environ 250 m), **sans délai du central** ; les IA engagées y vont. À l'arrivée du passeur : le **point exact** sur sa carte ; voiture ou bateau visibles et audibles à 150 m.
- **Coût et risque** : 90 s au moins à tenir, police prévenue. **Commission du passeur** sur les dollars du butin (jamais l'équipement) : 20 % avant 15:00, 10 % jusqu'à 30:00, 0 % ensuite, puis +25 % après 40:00. Un appel à la fois par groupe ; passeur reparti à vide = nouvel appel 2 min plus tard.
- **Horloge** : départs de 10:00, 20:00, 30:00, 35:00 et rotation (L31) **retirés** ; dès 40:00 le passeur arrive en 30 s ; **dernier appel à 44:00** (un passeur déjà appelé vient jusqu'à 45:00) ; compteur inchangé (la commission ne compte pour personne). Un voleur parti avant 15:00 libère sa place pour un nouveau joueur (B10 de la fiche 01).
- **Abus** : appel « leurre » pour attirer la police ailleurs : permis, c'est une diversion, mais l'appel trahit le quartier de l'appelant et bloque son groupe 2 min. Sortie éclair : 20 % de commission, peu d'XP de temps, place rendue. Camper les 9 points : le rendez-vous est choisi loin des forces et montré exactement seulement à l'arrivée.
- **Vécu** : l'appel devient le moment le plus tendu de la partie, lisible (un minuteur, une flèche) ; raté, on rappelle 2 min plus tard. Le **coéquipier qui reste** couvre le cercle ; le parti peut regarder son équipe comme un éliminé et touche le bonus de victoire. L'éliminé regarde un « dernier carré » plutôt qu'un trajet.
- **Identité** : oui, au mot près : le voleur **s'enfuit** avec son passeur, la police **traque** un appel. Chaque appel donne un but aux policiers joueurs et aux IA.
- **Référence** : *The Division*, « Dark Zone » (appel d'hélicoptère annoncé à tous, attente sous le feu, corde qu'un renégat peut couper ; chiffres non vérifiés) ; *Call of Duty DMZ* (hélicoptère appelé à un point, fumée visible de loin ; non vérifié). On prend : l'appel annoncé et l'attente à tenir.

## C. Sortie payante hors des départs, risque qui monte avec le butin

- **Voleur** : les départs d'aujourd'hui restent **gratuits** (10:00, 20:00, 30:00, continu dès 35:00). Hors départ, n'importe lequel des 9 points s'ouvre pour lui s'il **paie** 25 % des dollars du butin (15 % après 20:00) ; il y reste 30 s + 5 s par tranche de 500 $ portés (75 s au plus).
- **Police** : hors départ, flash info avec le **point exact** dès le début ; +10 de chaleur pour le voleur.
- **Coût et risque** : prix et durée qui montent avec le butin. Option : une « clé du passeur » au marché noir (niveau 10, 1 500 $ sale, 1 par partie) retire le prix, pas l'alerte.
- **Horloge** : tout reste comme aujourd'hui (L1, L31) ; on ajoute la sortie payante ; compteur inchangé (le prix ne compte pour personne).
- **Abus** : le voleur riche paie et sort quand il veut : l'argent achète la sécurité ; la clé devient un passage obligé du marché noir.
- **Vécu** : le pauvre attend le départ, le riche paie ; le coéquipier qui reste choisit entre payer et attendre ; deux règles d'extraction à comprendre.
- **Identité** : gardée, mais la sortie devient un **achat** plus qu'une fuite.
- **Référence** : *Escape from Tarkov* (sortie en voiture payante, une fois par partie ; statut « Run Through » pour une sortie trop rapide ; montants et seuils non vérifiés) ; *ARC Raiders* (trappes ouvertes par une clé ; non vérifié). On prend : un prix pour sortir tôt.

## Comparaison (5 = le mieux)

| Critère | A. Sorties fixes | B. Appel au passeur | C. Sortie payante |
| --- | --- | --- | --- |
| Tension | 2 : on marche vers un point connu | **5** : 90 s à tenir, police en route | 3 : seulement hors des départs |
| Abus (5 = rien à abuser) | 2 : sorties éclair, points campés | **4** : leurre limité, commission tôt | 3 : l'argent achète la sortie |
| Police utile | 2 : elle garde des portes | **5** : chaque appel est une cible | 3 : alerte exacte hors départ |
| Simplicité | **5** : rien à apprendre | 4 : une touche, un minuteur | 2 : deux règles et un prix |
| Travail (estimation, non mesurée) | **−6 h** | +6 h | +11 h |
| Cohérence avec ce qui est décidé | 3 : suit §19, mais la police campe au lieu de traquer | **5** : garde 30 s, pause L31, +25 %, bouclage, M1 | 2 : garde les départs que §19 annonce remplacés |

## Recommandation : B, avec la commission de C et les 9 points de A

B est la seule qui garde les deux moitiés du jeu : le voleur choisit son moment, la police reçoit une cible. A rend la police inutile tant que personne ne passe à sa porte ; C fait payer la liberté que le créateur vient de donner. De C, on garde la commission qui baisse avec l'heure (seul frein à la sortie éclair) ; de A, les 9 points fixes (rendez-vous connus, pas de nouveau décor).

**Chiffres de départ, tous à régler aux essais** (table `Extraction.csv` du lot 01, une seule source, L24) :

| Réglage | Valeur | Raison |
| --- | --- | --- |
| `appel_maintien_s` | 2 | pas d'appel par erreur |
| `rdv_loin_forces_m` / `rdv_max_m` | 150 / 600 | jamais sous le nez d'un policier, jamais à l'autre bout |
| `passeur_arrivee_s` / `passeur_arrivee_convoi_s` | 60 / 30 (dès 40:00) | 1 km en voiture de police ≈ 1 min : la police peut arriver, pas camper |
| `duree_s`, `rayon_m`, `pause_forces_m` | 30, 10, 30 (inchangés) | L31 gardée |
| `passeur_attente_max_s` | 60 | une police debout en vue peut faire échouer l'appel |
| `rappel_s` | 120 | limite les leurres |
| `commission_pct` / `commission_bornes_s` | 20 / 10 / 0 ; 900 / 1800 | sortir tôt coûte, sortir tard rapporte (+25 % de `Sac.csv`) |
| `dernier_appel_s` | 2640 (44:00) | le passeur appelé arrive avant 45:00 |
| `partir_maintien_s` | 2 (inchangé) | E maintenu, comme aujourd'hui |

**Retirés** : `fenetres_s`, `fenetre_duree_s`, `continu_s`, `continu_rotation_s`, `rotation_preavis_s`, `points_ouverts`, `partir_des_s`. L'appel n'ajoute pas de chaleur (la police l'apprend déjà) ; la traque du palier 4 continue jusqu'au cercle. **Mesure à l'essai** : part des voleurs partis avant 20:00 (cible : moins d'un sur quatre) ; au-delà, monter la commission avant de toucher au reste. Variante si le créateur veut une sortie sans prix : « B sans commission » (même règle, `commission_pct` à 0).

## Ce que la recommandation change dans le dossier

- **Socle** : A (lignes 10:00, 20:00, 30:00 et 35:00), **L1** (« dès 35:00 » devient « à tout moment, par l'appel au passeur »), **L31** (rotation retirée, pause gardée). 0 h.
- **Fiche 01** : B1, B4, B6 réécrite, B10 (place rouverte si parti avant 15:00), (c), (f) `Extraction.csv`, (i) essais `Extraction` et `Convoi`, (j) n° 7 (10 → 12 h) et n° 8 (5 h, rotation remplacée par commission et dernier appel). **+2 h**.
- **Fiche 03** : R2, nouvelle source `APPEL_PASSEUR` dans `tables/03/Signalements.csv` (sans délai du central, précision au quartier, point exact à l'arrivée) ; les IA engagées y vont. **+1 h**.
- **Fiche 05** : B2 (« dès 35:00 » retiré), B11 (commission dans le circuit de l'argent), `tables/05/EconomieCibles.csv` (`fin_sans_convoi_pct` à refaire), simulateur relancé. **+1 h**.
- **Fiche 07** : `tables/07/Interface/Annonces.csv` (retirer `EXTRACTION_VOLEURS`, `EXTRACTION_POLICE`, `ROTATION_BIENTOT`, `CONTINU` ; ajouter `PASSEUR_EN_ROUTE`, `APPEL_EXTRACTION`, `PASSEUR_ARRIVE` ; `BOUCLAGE_BIENTOT` de 43:00 dit aussi « dernier appel à 44:00 »), `FilCentral.csv` (`FC_EXTRACTION_SIGNALEE` devient l'appel), `Astuces.csv` (`AST_SORTIR`, `AST_DERNIER_CONVOI`, et une nouvelle `AST_PASSEUR`), `Retours.csv` (`EXTRACTION_OUVERTE`, `PARTIR_CONVOI`), barre « Passeur dans 0:42 · commission 10 % ». **+2 h**.
- **Fiche 08** : 6 points à placer, inchangé. 0 h. **`GAME_DESIGN.md`** §1, §10, §16, §19 : textes du QG.
- **Total : environ +6 h** (estimation, non mesurée) ; avec A ce serait −6 h, avec C +11 h.

## Question au créateur

S'extraire à tout moment : **B, appel au passeur** (police prévenue, commission qui baisse avec l'heure) ; ou A, sorties fixes toujours ouvertes ; ou C, sortie payante hors des départs ?

Ce que vous devez faire : répondre par une lettre (« B » recommandé, ou « B sans commission » pour une sortie sans prix) ; rien d'autre.
