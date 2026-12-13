# Index des fiches — où en est chaque tâche

> Relevé par le QG le 12/11 d'après le statut écrit dans chaque fiche (certains statuts datent du 06 ou du 07/11). **Quand le statut d'une fiche change, sa session corrige sa ligne ici.** Les étapes renvoient à `PROCEDURE.md`.

## 0. Relevé de la session chef (12/11, après-midi) — il corrige les groupes B à E ci-dessous

**PAUSE DU PROJET (13/11, 01 h 35)** : PC éteint à la demande du créateur ; toutes les sessions arrêtées, tout poussé. Reprise : bloc « PAUSE 13/11 » de chaque fiche, `TASKS/_JOURNAL.md` (premier point de « Tâche en cours ») et `TASKS/SOUS-SESSIONS-ASSETS-1111.md` §11 et §12.

Les 11 et 12/11, 16 sous-sessions ont codé et essayé les systèmes ci-dessous (branche `agent/claude/TM3-ville-neuve`). « Vert » = essais automatiques réussis, réseau compris. Détail : `TASKS/SOUS-SESSIONS-ASSETS-1111.md` (« REPRISE DU 12/11 ») et `TASKS/_JOURNAL_TM3.md`.

| Fiche | Système | État au 12/11 | Sous-session | Étape |
| --- | --- | --- | --- | --- |
| `TM3-ville-neuve` | Carte | **13/11, 20 h 53 : la nouvelle ville des 8 images est sur la carte** (1,61 km², 3 à 6 niveaux, basilique et Arc en volumes simples ; yacht VERT ; relevé et casse ROUGES à reprendre ; 86 images/s) ; rue témoin VIEILLE_VILLE_004 à monter avec S19 et S15 (consigne §22) ; avant : plafond de 6 niveaux, plan d'une page validé par le créateur à 20 h 04 ; avant : **2,09 km², construite** (12/11) ; bâtiments des packs du 12/11 au soir posés (maisons, villa, armureries, entrepôt du port ; 13/11) ; 72 images/s, vrai lanceur vérifié à l'écran (13/11) ; **13/11** : arbres, garde-corps, clôtures, chaussée et trottoirs des packs du créateur sur toute la carte ; **centre au style A** (kit de façades de S19, 324 immeubles) ; voitures garées de S2 ; banque dans la coque ModularBank ; casse et relevé VERTS ; 72 images/s ; départ à 14 h, vrai lanceur vu ; FluidFlux en attente (notre mer) ; ruelles, rampes, 38 lieux, fichiers d'échange ; relevé et chemin du yacht **verts** ; 61 images/s (31 au pire 1 %) ; **tour du créateur attendu** (`Tools\Essayer_ville_neuve.bat`) | S9 | 1 |
| `TSA-style-allege` | Style dessin animé et allègement | TSA-0 fait ; TSA-1 ter (réalisme stylisé, 3 ambiances) prêt, **bloqué : carte en reconstruction (S9)** | S15 | 2 |
| `TF1-facades-stylisees` | Bâtiments au style des 8 images du créateur (pierre à blocs, volets bleus, toits d'ardoise, 6 niveaux au plus), fabriqués en local par programme, sans balcons | **13/11 soir : rue témoin en pente d'après `cible_3` faite et capturée en jeu** (`Saved/Claude/TF1/jeu_R1_rue_en_pente.png`, `parcours_rue_pente_personnage.png`) ; essai en jouant vert (marches, descente) ; kit de 112 pièces, 1 matière ; commerces et marché ; **règle des maisons de pierre prête pour la carte** (`Tools/facades/pierre.py`) ; avant : variante A choisie par le créateur, 9 familles de lieux faites ; **à venir** : façades de la rue VIEILLE_VILLE_004 de S9, grands repères après la réponse du créateur sur les 3 assets (liste chez le chef) | S19 | 2, 7 |
| `TBE-batiments-exploitables` | Bâtiments où l'on entre | TBE0 fait ; **TBE2 bis, armurerie `Gun_Shop` jouable : essai à 2 joueurs VERT (13/11, 16:00 : entrer, voler le râtelier, mur d'armes vidé chez les deux, ressortir), lanceur `Tools/Essayer_armurerie.bat` contrôlé avec rendu ; essai du créateur attendu (19 h)** ; banque dans la coque ModularBank de S9, lumière intérieure ; reste : coques de S19, matières des rangées en instances | S13 | 3 |
| `T08a-arrestation` | Blessés, relevage, menotté 2 min 30, 90 % du butin saisi | **vert** (31 essais, soins et militaires compris, 12/11) ; essai du créateur attendu | S5 | 4 |
| `T06s-argent-sac-rangement` | Sacs (tué : sac au sol 4 min ; lancer) | **vert** (10 essais, 12/11 : armes de fouille, payer, arrêté par les militaires) ; essai du créateur attendu | S6 | 4 |
| `T04c-scene-de-crime` | Douilles, traces, relevés | **vert** ; essai du créateur attendu | S4 | 4 |
| `T05c-armes-tir` | 8 armes, tir décidé par le serveur | **vert** (11/11, Charge14 0,55 ms machine calme) : recul du pack TPS (motif), grenades du serveur (frag, fumée, choc), vrai clic Arsenal ; 13/11 14 h ; essai du créateur attendu | S8 | 4 |
| `TJ1-joueur-rpg-engine` | Joueur à pied sur le pack `RPG_Engine` (étape 0) | **16/11 (00 h 11) : en cours, ARRÊT de fin de journée (bloc « REPRISE DU 16/11 » en tête de la fiche). Gel du tir, de la visée et du déplacement ; banc d'essai du saut, partie A, commencé (F6 dans `Jouer.bat` ; cible atteinte en jeu seul ; en réseau le réglage n'arrive pas au serveur, à réparer) ; suite : fin du banc A, partie B (`Tools\Essai_corps_B.bat`), planche A contre B. Historique du 15/11 : Point e3 (16/11, 00 h 03) : le gilet encaisse d'abord (branchement posé dans la santé, pour tous les personnages), barre bleue, interface gardée au volant ; audit de faits poussé (`AUDIT-joueur-etat-1511.md`) ; GEL du tir, de la visée et du déplacement (décision du chef après le 15,9/20), e4 non commencé. Point e2 (23 h 07) : le joueur du pack vole, conduit et quitte nos voitures (le serveur décide ; E tenue 2 s, saut au-dessus de 20 km/h ; voiture et pack non modifiés), mesuré en jeu seul et à 3 machines ; suite : e3 (gilet). Point e1 (22 h 20) : une seule vie, la nôtre (`UHotPointSante` sur le joueur du pack, barre de vie, régénération du pack coupée, police IA et nos armes le blessent, mort du pack puis retour à 100 avec ses armes), mesuré en jeu seul et à 3 machines ; suite : e2 (voiture). Réseau (17 h 50) : essai serveur dédié + 2 clients fait (apparition, déplacement, arme, visée, tirs, chaleur passent) ; cause des tirs sans dégâts trouvée et corrigée (rangs de canaux de tracé du pack, correction n° 18) ; 18 h 30 : le tir du pack est décidé par notre serveur (dégâts de `Armes.csv`, 10 balles pour 100 de vie, vérifié sur serveur dédié + 2 clients) ; 21 h : munitions et recharge comptées par le serveur, cibles remontées selon le retard (10 coups au but en 11 tirs sous 277 ms, 4 en 22 sans), trait du pack arrêté par le décor, fusil du pack à la cadence et à la recharge de la table ; reste : réserve de munitions, compteur de balles du pack déréglé au-dessus de 110 ms de retard, police IA qui ne blesse pas le joueur du pack (point e), cadence du pistolet (table 3, pack 3,33 : QG). 5e essai du créateur : 19/20, pistolet 19,5/20 (ne plus y toucher), fusil 14/20.** Corrigé depuis, à essayer : fusil avec un seul point rouge sur la vitre (0,1 px du centre), plus rien sur l'écran en visée, mire stable (2,1 px en marche, 0,4 px au repos) ; tir permis en saut simple et après l'impulsion du double saut (0,30 s). Avant : Visée (4e essai, 15/20 : « l'arme n'est pas droite ») : l'œil reste fixe à hauteur de tête (166 cm) et c'est l'arme qui vient à l'œil (corps visible du joueur local déplacé d'un bloc) ; canon à 0,00° du regard (était 6,9°), mire à 0 px du centre, œil visée = œil hanche, œil immobile en marche, course et recharge (était 25,7 cm) ; hausse et guidon du pistolet ; arme visible à la 1re personne ; recul de l'arme en ressort ; verdict critère par critère (`Tools/joueur/verdict_visee.py`) et planche comparée. **Barre de chaleur faite (15/11)** : notre chaleur portée par le joueur du pack (notre état de joueur dans son mode de jeu), tir du pack déclaré comme délit par le serveur, barre du dessin officiel ; essai `HotPoint.TJ1.ChaleurTirDuPack` vert, en jeu 0 → 2 → 12 → 22 → 32. **Ensuite** : c (revue), d (réseau), e (branchement). Point a : Le menu du pack de menus du créateur est en service sur ÉCHAP (Reprendre, Réglages, Quitter ; pages Jeu, Touches, Son, Image), relié à nos réglages, prouvé sans fenêtre par clics et touches réels ; notre page à la main est retirée. Corrigé au passage (mesuré) : sensibilité, inversion et volume ne faisaient plus rien ; sensibilité en visée ; le pack du joueur réappliquait ses réglages d'image à chaque lancement. En attente : 4e essai du créateur sur la visée et la vue (3e : 15/20). Suite : b (arme visible en 1re personne, hausse et guidon), c (4 points de la revue), d (réseau), e (branchement) |
| `TS16-systemes-complets` | Narrative Pro installé ; pion du pack = notre personnage ; pas et chutes | **fermée le 14/11** : le joueur bâti sur le pion de Narrative Pro (noté 5/20 par le créateur) est retiré du code (temps A de `TJ1-joueur-rpg-engine`, commit `428278269`) ; les pas et les chutes restent en service (`Source/HotPoint/Systemes`, essais TS16) ; la suite du joueur à pied est dans **TJ1** (pack RPG_Engine) | S16 | 4 |
| `T07s-swat-militaires`, `T08c-commissariat` | Police jouable, policiers postés, commissariat ; police IA qui tire (lot A) et en voiture (lot B) d'après le pack du créateur et Narrative | **vert** (20 essais) ; comparaison du 13/11 faite ; **lot A fait** (police IA à pied qui plaque, menotte et tire ; T07b 4/4 verts, réseau compris), preuve à l'écran à faire ; lot B attend la voiture de police roulante de S2 ; essai du créateur attendu | S10 | 4-5 |
| `T06a-lieux-fouille-butin` | 24 lieux (carte à 2 km² de S9), 17 types, butin | fait (lot 2b, 13/11) : T03, T06a et S13.Tables **verts** (25/25) ; S13.Charge14 rouge (5 688 o/s au repos pour 5 600, cause à chercher) ; reste : maisons, bijouterie, entrepôt, banque centrale, planques, extractions de la nouvelle carte (lot suivant) | S13 | 4 |
| `T06c-commerces`, `T06d-distributeurs`, `TB1-banque` | Commerces, distributeurs, banque | code fait ; essais verts sauf S13.Reseau (toutes ses vérifications vertes, rouge par les CSV d'armes de S8 en avance sur son code) et S13.Charge14 (5 688 o/s au repos pour 5 600 permis : hausse venue des personnages, à chercher) | S13 | 6 |
| `TC1-voitures-3d` | 20 voitures jouables, 31 rares, 12 légères, police | **vert** : 20 voitures jouables allégées et importées (36 à 38 000 triangles, police noir et blanc), preuve dans le vrai lanceur (12/11, 23 h 25) ; rares sur la carte et gestes faits ; essai du créateur attendu ; 13/11 : pack Vehicles_Vol1 intégré (police Sentinelle + 4 civiles, vu à l'écran), CitySampleVehicles importé (police Rempart + 6 civiles), 31 rares allégées et réimportées (capot et vitres corrigés), rampe de police cachée hors service ; reste : légères vues sur la carte (gel S9 15 h 10), essai du créateur | S2 | 7 |
| `TS-sons-voitures` | Voix des voitures, klaxon, sirène | **vert** (10 essais) ; **essai du créateur prêt** : `Tools\Essayer_sons_voitures.bat` | S1 | 0 |
| `TS-sons-interaction` | 700 sons des objets | **vert** (7 essais) ; essai à l'oreille attendu | S7 | 8 |
| `TS-ambiances` | Ambiance sonore de la ville | **vert** (8 essais) ; essai à l'oreille attendu | S12 | 8 |
| `TM4-circulation` | Circulation civile | **en cours** (13/11) : réseau, serveur dédié, réactions, voies **verts** ; simulation de la ville rouge (bloquées aux grands carrefours : correctif des phases dans le brouillon) ; puis ville et charge à relancer, feux du pack PoliceAI, voitures civiles de S2 | S3 | 7 |
| `TM2-circulation-pietons` | Civils animés, commerçants | en pause (créateur 13/11 : « pas assez de civils », à reprendre plus tard) | S11 | 7 |
| `TL1-salon-boutique` | Salon : boutique, inventaire, garage (créateur, 12/11 : tout s'achète, armes et voiture choisies avant la partie) | **chemin principal fait** (12/11, 23 h) : boutique, réserve, choix, départ équipé avec sa voiture, sauvegarde Narrative ; `HotPoint.TL1.*` 3/3 verts (réseau, dédié) ; habillage après le choix du style | S14 | 5, 8 |
| `TL2-salon-maquette` | Salon complet en maquette (12 écrans voleur et police, compétences, récompenses de fin de partie) et règles proposées | **à relire, attend la note du créateur** (15/11, 16 h) : style validé (crépuscule, noir et jaune), 12 écrans dans `Docs/Style/salon_maquette_1511/images_v2/` (vue d'ensemble `00_ensemble.png`), 2 035 crédits ; rien en jeu | Maquettes | 8 |
| `TU1-interface` | Interface (vie, bouclier, menus) | en pause jusqu'au choix du style | S14 | 8 |
| `T04b-piste`, `T02h-degats-voitures`, boucle de partie (extraction, chrono, SWAT à 40:00) | — | **sans sous-session** : à lancer aux étapes 4 et 5 | — | 4, 5 |

### Notes du créateur du 12/11 au soir (essais `Tools\Essayer_poursuite.bat` et `Tools\dvk\Essayer_pack.bat`)

- **Conduite : 17/20.** Mot pour mot : « il manque les virages (la voiture doit tourner dans les rues et doit être très maniable, elle doit pivoter pour prendre les virages vite, ce qui n'est pas encore le cas) ; les sons des impacts, que je ne trouve pas cohérents ; le dérapage fait trop déraper la voiture ; l'effet de boost doit être vraiment beau, là ce n'est pas le cas ». « Ce que je veux, c'est une conduite très arcade. »
- **Réglages validés** (photo `Saved/Claude/Conduite/reglages_valides_1211.webp`) : « Conduite poursuite », F7 conduite NEUVE, F6 entrée en glisse PROGRESSIVE, C caméra (20/20), H effets NON, K caméra DVK à l'arrêt, J écran DVK non.
- **`Essayer_pack.bat`** : « dès le début la voiture glisse toute seule » : refusé ; la conduite validée est celle de la poursuite.
- **Son du moteur : 20/20.** Sons des armes : « un peu trop forts, résonnent trop ».
- **Voitures** : « trop travaillées et pas assez dessin animé » ; carrosseries comme dans *ROB RUN* ou un jeu semblable, en plus beau (*ROB RUN* : 15/20, on vise 18/20).
- **3e personne et tir** : « doit être pris des packs que j'ai fournis, avec le système de tir : chose qui n'a pas été respectée ».
- **Voitures témoins allégées : validées par le créateur** (12/11, 22 h : « Parfait, je valide les voitures » ; 3 voitures à ~38 000 triangles, peinture brillante vive, police noir et blanc ; `Saved/Claude/TC1/legers/`). S2 fait les 17 autres jouables de la même façon, puis l'import dans Unreal.
- **Packs « Cozy Cartoon » refusés** (12/11 : « trop enfantin, 10/20 ») ; style recalé sur *ROB RUN* : réalisme stylisé (`STYLE.md` §1).
- **2e essai de conduite (12/11, minuit)** : virages « vraiment mieux » ; turbo **pas validé, « trop enfantin »** ; encore plus de virage ; dérapage à faire ressembler à **un vrai drift**. S17 passe sur Fable 5.2.
- Suite : sous-session **S17 conduite arcade** (virages, dérapage, boost) ; S1 (sons d'impact) ; S8 et S16 (tir et 3e personne des packs, sons des armes) ; S2 et S15 (carrosseries dessin animé).

## A. Attend l'essai du créateur (note sur 20)

| Fiche | Ce qu'il faut essayer | Lanceur | Étape |
| --- | --- | --- | --- |
| `T02u-glisse-turbo` | drift et turbo notés avec la conduite : **20/20** (13/11 au soir) ; la glisse à paliers n'est plus à faire sans demande du créateur (réglages gelés) | `Tools\Essayer_poursuite.bat` | 0 |
| `T02t-turbo-reseau` | Turbo à l'écran ; réseau à juger à 2 PC | `Tools\Essayer_poursuite.bat` | 0 |
| `T02p-conduite-poursuite` | **Conduite : 20/20 (créateur, 13/11 au soir).** Retouche faite et confirmée par lui : traînée rouge des feux retirée. Réglages gelés. Portée dans la nouvelle ville et dans `Tools\Jouer.bat` (vue sur capture : flammes, drift, compteur) | `Tools\Jouer.bat` | 0 |
| `T02s-plugin-package` | Conduite du pack : **refusée** le 12/11 (« la voiture glisse toute seule ») ; lanceur retiré | — | — |
| `T02z-conduite-V2` | Conduite du pack : **refusée** le 12/11 ; la conduite livrée est celle de T02p | — | — |
| `T02-voiture-reseau` | Essai à 2 PC et ressenti | voir la fiche | 0 |
| `TM3e-casse` | Objets qui cassent sous la voiture | voir la fiche | 0 |

## B. En cours

| Fiche | État | Étape |
| --- | --- | --- |
| `TM3-ville-neuve` | Carte : nouvelle ville des 8 images construite (13/11, 20 h 53) ; rue témoin en pente à monter (consigne §22), relevé et casse à reprendre | 1 |
| `TSA-style-allege` | TSA-0 fait ; TSA-1 ter prêt, bloqué par la carte en reconstruction (S9) | 2 |
| `T08a-arrestation` | Étude faite ; essai réseau de l'escalade rouge le 07/11 | 4 |
| `T06a-lieux-fouille-butin` | Données faites ; code des lieux à préparer | 4 |
| `TM2-circulation-pietons` | 17 civils ; reciblage des animations à faire | 7 |
| `TP1-personnages-bandits` | Pièces, gilets et sacs choisis | 8 |
| `TIA-ia-du-jeu` | Données en cours | 7 |
| `T02q-effets-cameras` | En pause : photos et lanceur restants | 0 |

## C. Étude faite, code à écrire

Ces fiches attendaient un « tour d'Unreal » (limite supprimée le 12/11) ou un lot de `Core/` d'Ibrahim (charge reprise par Ahrmad, `AGENTS.md` §11) : la session chef vérifie ce qui bloque encore.

| Fiche | Système | Étape |
| --- | --- | --- |
| `TBE-batiments-exploitables` | Entrer dans tous les bâtiments (après TSA) | 3 à 7 |
| `T04b-piste` | Chaleur, signalements, piste | 4 |
| `T06s-argent-sac-rangement` | Argent et sac | 4 |
| `T08c-commissariat` | Poste de police | 4 |
| `TM3i-interieurs` | Intérieurs (à rapprocher de TBE) | 3 à 7 |
| `T06c-commerces` | Commerces de quartier | 6 |
| `T06d-distributeurs` | Distributeurs de billets | 6 |
| `TB1-banque` | Banque | 6 |
| `TM3-fonctions-elements` | Carte vivante, grands coups (musée à ajouter) | 6 |
| `TC1-voitures-3d` | Modèles 3D des voitures | 7 |

## D. À faire, pas commencé

| Fiche | Système | Étape |
| --- | --- | --- |
| `T02h-degats-voitures` | Dégâts, « moteur cassé » | 4 |
| `T02i-sirene-klaxon-ambiance` | Sirène, klaxon | 4 |
| `T02j-voiture-dans-la-rue` | Voiture dans la rue | 4 |
| `T07a-policier-ia-repere` | Policier IA (fiche d'Ibrahim, état à vérifier) | 4 |

## E. Fait côté code

| Fiche | Système |
| --- | --- |
| `T05a-sante-mise-a-terre-couteau` | Santé, mise à terre, couteau (4 tests verts) |
| `T05b-pistolet-tir-serveur` | Pistolet, tir décidé par le serveur (4 tests verts) |

## F. Études et méthodes (à lire, rien à exécuter)

- **À lire avant de travailler** : `_METHODE.md` (comment raisonner). **Liste unique des assets manquants** : `ASSETS-A-FOURNIR.md`.
- Vue d'ensemble : `JEU-COMPLET.md`, `SESSIONS-SYSTEME.md`, `_CYCLE_COMPLET.md`, `_ENCHAINEMENT.md`, `_MODELE_TACHE.md`.
- Études par système : `JEU-argent-sac-rangement`, `JEU-arrestation`, `JEU-banque`, `JEU-commerces`, `JEU-commissariat`, `JEU-distributeurs`, `JEU-fouille`, `JEU-ia`, `JEU-interieurs`, `JEU-piste`, `JEU-voitures-3d`.
- Méthodes : `TM2-methode-civils`, `TP1-methode-personnalisation`, `T02z-INVENTAIRE-PACK`.
- Journaux : `_JOURNAL.md` (chef), `_JOURNAL_TM3.md` (sessions dédiées), `_JOURNAL_COLLAB.md` (Ibrahim).
- Outil : `T00d-tableau-de-bord` (tableau de bord du projet, `Tools\Tableau_de_bord.bat` ; il lit cet index et `PROCEDURE.md`, remis en marche le 12/11).
