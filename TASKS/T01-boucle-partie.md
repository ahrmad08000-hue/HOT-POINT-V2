# T01 — Boucle de partie côté serveur (Claude chef, depuis le 18/12/2026)

> Ordre du créateur (18/12, soir) : « Ta tâche : la boucle de partie côté serveur (extraction, fin de partie à 45:00, bilan, XP et profil serveur, critère de victoire). » Elle passe donc de Codex (mission 3 de `REPARTITION.md`) à Claude ; `REPARTITION.md` et `CODEX-mission-boucle-partie.md` sont corrigés en ce sens. Règles : fiche `PRODUCTION-AAA/01_partie-et-horloge.md` (B6 à B9, (g), (j) n° 7 à 12 et 16) ; GD §1, §19.

Skills utilisés : `ue-networking` (le serveur décide, l'état part au seul joueur concerné, essai 100 ms / 1 % avant « fait ») ; `balance-check` (chaque chiffre comparé à sa cible écrite, sinon « non jugé »).

## 1. Ce qui existe (audit du 18/12, sans rien refaire)

| Partie | État trouvé |
| --- | --- |
| Compteur d'extraction (30 s, cercle 10 m, pause par une force debout qui voit, remise à 3 s, groupe, dépôt, +25 % après 40:00, « Partir ») | écrit et essayé (`UHotPointExtractionPartie`, `HotPoint.TR1.Extraction`) |
| **Qui ouvre les points** | **rien dans le vrai jeu** : `Extraction.csv` `facon` vide = aucun point ouvert ; seule la façon B (passeur) est écrite, éteinte |
| Points sur la carte | 3 sur 9 (Port, Plage, rive nord) |
| Ce que voit le voleur / la police | seulement son propre compteur (canal privé) ; aucune liste des points ouverts, rien à l'écran du nouveau joueur |
| Compteur de victoire (M3), bilan, bouclage, fin 45:00 | écrits (atelier B) ; bilan et écran simple vus le 18/12 (fiche 01 (r)) |
| XP de fin (`UHotPointProgression`) | calculée et envoyée au joueur ; **écrite nulle part** |
| Résultats (`UHotPointResultatsPartie`) | fichier local `Saved/HotPoint/Resultats/*.json` ; **aucun profil ne les lit** (argent sale, XP de carrière perdus d'une partie à l'autre) |

## 2. Décision : quelle extraction allumer

Le créateur veut « s'extraire à tout moment » mais n'a pas choisi comment (fiche 96, question ouverte). GD §19 le dit : « Jusqu'à cette décision, les règles de la section 1 restent la base de travail. » **J'allume donc les départs de la section 1** (10:00, 20:00, 30:00 pendant 2 min, puis continu de 35:00 à 45:00 avec un nouveau tirage toutes les 3 min annoncé 30 s avant), sous le nom de façon `GD1`, sans toucher à A, B, C. Le jour où il répond, `facon` change dans la table et rien d'autre.
- *Abus* : camper un point ouvert 2 min → la rotation et la pause par une force debout l'empêchent (c'est la police qui campe, et elle met le compteur en pause). *Perdant* : le voleur qui rate un départ sait quand vient le suivant (annonce). *Identité* : la sortie se cherche et se défend (*Hunt*, *Tarkov*).

## 3. Ordre de travail (chacun fini, essayé, vu dans le vrai jeu)

1. Départs `GD1` côté serveur + liste des points ouverts envoyée à chacun (voleur : place exacte ; police : le quartier) + écran (direction, distance, barre 30 s) — n° 7 et 8.
2. Profil serveur : argent sale et XP de carrière écrits à la fin, relus au début (n° 11, 16 ; lot 06 n° 7).
3. Écran de fin complet : XP gagnée, niveau, ce qui a été gagné et perdu (06.8, sur l'écran simple du 18/12).
4. Mise en place 20 s (n° 12), fin plus tôt et « Rejouer » (n° 16).

## 4. Étape 1 — les départs d'extraction (`GD1`), faits le 18/12

- **Défaut trouvé d'abord** : les 3 points de la Ville Neuve (`EXTRACTION_PORT`, `_PLAGE`, `_NORD`) avaient leur place dans `Data/VilleNeuve/Lieux_VilleNeuve.csv` mais n'étaient pas inscrits dans `Data/Lieux.csv` (la liste des lieux) : le serveur n'en posait **aucun** (journal : jamais « Extraction : 3 points »). Ajoutés ; `DT_Lieux` refaite (`Atelier.CreerTableLieux`) ; l'essai `HotPoint.TR1.Departs.Table` le vérifie.
- **Code** : `Source/HotPoint/Partie/HotPointDepartsExtraction.*` (nouveau service : tirages de 10:00, 20:00, 30:00 pendant 2 min, continu de 35:00 avec rotation de 3 min et préavis de 30 s ; annonces `EXTRACTION_VOLEURS`, `EXTRACTION_POLICE`, `EXTRACTION_EN_COURS`, `ROTATION_BIENTOT` ; une seule façon à la fois) ; canal privé `AHotPointPartieJoueur::PointsOuverts` (voleur : place exacte ; police : zone de 250 m décalée, « en cours ») ; écran (`UHotPointInterfaceJeu`) : marque par point (au bord s'il est hors champ), distance, temps restant ; barre de 30 s, « PAUSE : POLICE EN VUE », « BUTIN DÉPOSÉ ». Chiffres : `Data/Partie/Extraction.csv` (`facon` = `GD1`, `gd1_*`, `zone_police_m`).
- **Essais** : `HotPoint.TR1.Departs.Fenetres`, `.Continu`, `.Table` verts ; TR1 entier 80/80.
- **Réseau** (100 ms / 1 %, déroulé `extraction`, 56) : `Saved/Claude/TJ1/ext02` puis `ext03` : 3 points ouverts à 10:00, voleur posé au port, compteur lancé, pause quand le policier arrive à 20 m en vue, reprise quand il repart, 1 500 $ déposés et comptés (balance en haut). **Captures regardées** : voleur (points, barre 20 s, pause, butin déposé) et policier (zones bleues, « PORT · EN COURS » en rouge). Deux défauts d'écran vus et corrigés : marques superposées au bord, texte coupé à droite.
- **Pas vérifié / reste** : 3 points sur 9 (6 à placer, lot 08) ; « Partir avec le convoi » (E maintenu) n'est pas relié au nouveau joueur ; pas de bateau ou fourgon du receleur (décor) ; la police voit des zones sur l'écran, pas encore sur la mini-carte (`07.13`).

## 5. Étapes 2 et 3 — profil serveur et écran du bilan, faits le 18/12

- **Décision** : à la fermeture, le serveur écrit une seule fois par joueur, dans son profil (`UHotPointSalon`, sauvegardé) : l'XP de la partie dans le camp joué (`XpVoleur` / `XpPolice`, nouveaux, privés au joueur), le niveau qui en découle (jamais en baisse, 1 à 100), et l'argent : le voleur garde son butin mis à l'abri en **argent sale**, le policier sa prime en **argent propre** (GD §7 « argent propre gagné en service »). Pendant la partie, chacun part de l'XP de carrière de son camp (le bonus de niveau en dépend).
  - Abus : rejouer la fin ? Une seule écriture par joueur et par partie (`Ecrits`), décidée par le serveur ; le client n'envoie rien. Perdant : il garde l'XP gagnée (jamais de perte de niveau), comme dans *Hunt* ou *The Division*. Identité : l'argent sale doit encore être blanchi (GD §7), ce qui nourrit le salon.
- **Code** : `Source/HotPoint/Partie/HotPointProfilPartie.*` (nouveau service), `UHotPointSalon::ServeurEcrireFinDePartie` et `GetXp`, ligne d'XP sur l'écran du bilan (`UHotPointInterfaceJeu`, `FinLigne3`).
- **Essais** : `HotPoint.TR1.Profil.Fin` vert (2 profils écrits, +2 000 $ sales au voleur, XP au-dessus du seuil du niveau 3, rien au policier, une seule écriture) ; TR1.Departs, TR1.Fin, TR1.Resultats verts.
- **Réseau** (100 ms / 1 %, `Saved/Claude/TJ1/ext05`) : la partie passe à 44:52, BILAN à 45:00 ; serveur : « Profil : … voleur +2013 XP (niveau 3), +1875 $ sales » et « police +440 XP ». **Captures regardées** (`ecran_31`, `ecran_32`) : « VICTOIRE DES VOLEURS », butin 1 875 $, « Toi : 1875 $ mis à l'abri », « +2013 XP · NIVEAU 1 → 3 · BONUS +20 % » chez le voleur, « +440 XP · NIVEAU 1 » chez le policier.
- **Défaut du déroulé corrigé** : le policier, envoyé à 200 m à l'ouest du port, tombait à la mer (la fin n'était plus jouée) ; il part maintenant vers la ville.
- **Pas vérifié / reste** : un joueur parti avant le bilan n'est pas écrit (il faudrait l'écrire à son départ) ; le salon n'affiche pas encore `XpVoleur` / `XpPolice`.
- **Essai cassé par le changement, corrigé** : `HotPoint.S13.Tables` comptait les points d'extraction comme des commerces (ils sont maintenant dans `Lieux.csv`) ; il les écarte.

## 6. Étape 4 — mise en place de 20 s (`01.12`), écrite le 18/12

- **Constat** : `UHotPointPartie::EstGele` existait mais rien ne l'appliquait (on pouvait courir et tirer pendant la mise en place) ; sur un serveur dédié, la mise en place partait au chargement de la carte, donc passait avant l'arrivée des joueurs ; la liste des 3 plus recherchés (atelier B) était envoyée mais jamais affichée.
- **Décision** : pendant les 20 s, personne n'avance ni ne tire (on peut regarder autour de soi) ; sur un serveur dédié, la mise en place part à l'arrivée du premier joueur et sert aussi à laisser charger les autres (comme le compte à rebours d'avant-partie de *Hunt* ou *Payday 2*).
  - Abus : un client qui triche ne gagne rien : la vitesse est bornée sur le serveur et le tir refusé par le serveur. Perdant : personne n'est pris de vitesse au départ. Identité : l'écran annonce les primes, ce qui désigne les cibles dès le départ (GD, lot 03 R8).
- **Code** : borne de vitesse à 0 pendant `MiseEnPlace` dans `UHotPointATerrePack::BornerVitesse` (serveur et joueur qui prédit, comme le ramper) ; refus du tir dans `UHotPointTirPack::ServeurTirer` ; `UHotPointPartie` : départ au premier inscrit (`bDepartAuPremier`) ; écran de départ dans `UHotPointInterfaceJeu` (« LA PARTIE COMMENCE DANS 0:08 », « LES PLUS RECHERCHÉS », 3 lignes rang, nom, prime). Les déroulés réseau sautent la mise en place (sauf 56, qui l'essaie à t+0).
- **Réseau** (100 ms / 1 %, `Saved/Claude/TJ1/ext06`, `ext07`) : « Partie : départ à l'arrivée du premier joueur », puis « MISE_EN_PLACE à -0:20 » au premier inscrit ; à t+3 le serveur écrit « vitesse max 0 cm/s, tir refuse » (« TIR … REFUSE : mise en place ») ; 0:00 ensuite, la partie suit. **Captures regardées** : `ext06/ecran_1` (défaut : le panneau était caché sous le bandeau « C'EST PARTI » de l'annonce DEPART ; déplacé sous le viseur), `ext07/ecran_1` (« LA PARTIE COMMENCE DANS 0:09 », « LES PLUS RECHERCHÉS », « aucune prime en jeu », lisible).
- **Pas vérifié** : la liste à 3 noms (personne n'a de prime dans l'essai ; le classement est l'essai de l'atelier B) ; le chrono du bandeau affiche 0:00 pendant la mise en place (le « DÉPART DANS » est dessous).

## 6 bis. Étape 4, suite — fin et nouvelle partie (`01.16`), écrite le 18/12

- **Constat** : la fin plus tôt existait déjà (atelier B : bilan 30 s après le dernier voleur en jeu, après 15:00 ; `UHotPointCompteurPartie::VerifierFinTot`), et les résultats sont écrits à la fermeture (`UHotPointResultatsPartie`). Manquait : après la fermeture (46:00), rien ; le serveur restait sur une partie close.
- **Décision** : à la fermeture, le serveur recharge la carte pour une partie neuve (« serveur remis à neuf ») ; ceux qui restent connectés la rejouent, ÉCHAP ouvre le menu pour quitter. Le bilan affiche « NOUVELLE PARTIE DANS 0:45 · ÉCHAP : QUITTER ». Pas de vote « Rejouer » : comme la rotation des serveurs de *Hunt* ou *Battlefield*, rester suffit ; un vote ajouterait une attente sans choix réel (une seule carte).
  - Abus : aucun (le serveur seul recharge, une fois). Perdant : il voit son bilan 60 s puis repart à zéro sans menu à traverser. Identité : enchaîner les parties de 45 min sans passer par un salon, en attendant le salon du lot 06.
- **Code** : `UHotPointPartie::ServeurNouvellePartie` (à la fermeture, après `nouvelle_partie_s`, jeu seulement : jamais dans l'éditeur ni les essais) ; réglages `nouvelle_partie_auto`, `nouvelle_partie_s` dans `Data/Partie/Partie.csv` ; ligne `FinBas` du bilan ; déroulé 56 : t+64 la partie passe à 45:56 ; l'essai réseau compte les joueurs par nom (ils se reconnectent après le rechargement).
- **Réseau** (100 ms / 1 %, `Saved/Claude/TJ1/ext09`, `ext10`) : « Partie : fermée », « nouvelle partie : la carte /Game/VilleNeuve/L_VilleNeuve est rechargée » ; les deux clients se reconnectent seuls, nouvelle mise en place (« vitesse max 0 cm/s, tir refuse ») ; le profil est relu dans la nouvelle partie : « voleur niveau 3 (2025 XP), 1875 $ sales ». **Captures regardées** : `ext09/ecran_40` (bilan + « NOUVELLE PARTIE DANS 0:47 · ÉCHAP : QUITTER »), `ext09/ecran_76` (écran de départ de la nouvelle partie).
- **Essais** : TR1 + JoueurPack + T07a + L02 + TU1 + T06a + S13.Tables : 121/121 verts (`Saved/Claude/T01/essais3`) ; TR1 + S13.Tables après `01.16` : 82/82 (`essais4`).
- **Pas vérifié** : la fin plus tôt (dernier voleur éliminé) n'a pas été rejouée en réseau ici (essai de l'atelier B vert) ; ÉCHAP pendant le bilan n'a pas été essayé ; dans `Tools\Jouer.bat` (une seule machine), le rechargement n'a pas été regardé.

## 7. Essai instable, hors T01

- `HotPoint.S13.Reseau` (étape « banque : vigile qui riposte, vu chez l'invité ») échoue 8 fois sur 10 sur cette machine, avec ou sans `GD1` (essais `Saved/Claude/T01/s13*`) : l'invité ne reçoit pas l'état « riposte » dans les 4 s, pendant un engorgement du réseau d'essai (« ServerMove: TimeStamp expired », « Hit limit of 96 saved moves ») qui commence à l'étape de la perceuse. Ce n'est pas causé par T01 (même échec avec le fichier d'avant) ; à reprendre par le propriétaire de S13.

## 8. Note de reprise (à jour à chaque arrêt)

- **18/12, nuit** : **T01 fait, étapes 1 à 4** (extraction GD1, profil serveur, écran du bilan avec XP, mise en place de 20 s, nouvelle partie à la fermeture), toutes vues en réseau, essais verts, enregistré. **Reste, hors de cette fiche** : écrire le profil d'un joueur parti avant le bilan ; « Partir avec le convoi » (E maintenu) pour le nouveau joueur ; 6 points d'extraction de plus (lot 08) ; mini-carte de la police (`07.13`) ; choix du créateur sur l'extraction (A, B ou C) qui remplacera `GD1` ; `01.17` (partie entière de 45 min jouée par le créateur) peut se faire.
