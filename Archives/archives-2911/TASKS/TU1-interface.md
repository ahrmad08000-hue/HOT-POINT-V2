# TU1 — Interface du jeu (S14 interface)

| Champ | Valeur |
| --- | --- |
| Statut | menu Échap fait (13/11, 20 h 10 : `HotPoint.TU1.MenuPause` vert, capture du vrai jeu) ; HUD des images cibles en cours |
| Agent | S14 interface (sous-session de « POINT CHAUD coordination ») |
| Modèle | Opus 5.5 |
| Réseau | Le serveur décide de tout ce qui est affiché (santé, bouclier, munitions, sac, chaleur, statut, menottes, heure de partie) ; l'interface ne fait que **lire** l'état répliqué de son joueur. Seuls les réglages du joueur (sensibilité, touches, volumes, langue, affichage) sont locaux : ce sont ses préférences. Essais : solo, réseau 2 joueurs (50 ms, 1 % de pertes), serveur dédié, tricheur, arrivée en cours de partie, charge 14. |
| Branche | `agent/claude/TM3-ville-neuve` (dossier partagé, `enregistrer.py`) |
| Pack | `Content/EasyGameUI` (hors Git), contenu du créateur : intégré, jamais essayé |
| Fichiers | `Source/HotPoint/UI/`, `Source/HotPoint/Equipement/` (bouclier), `Content/UI/`, `Data/Interface*.csv`, `Data/Armure.csv`, cette fiche |

## Objectif

Le joueur voit tout ce qui compte d'un coup d'œil, comme dans un jeu triple A : sa vie et son bouclier, ses munitions, son sac et
sa charge, le temps de la partie et ce qui arrive, sa chaleur et s'il est recherché, l'état de son corps (à terre, menotté 2 min 30) ;
il ouvre la carte (M) sans pause, règle sa sensibilité, ses touches, le son, la musique et la langue (5 langues), et passe par des
écrans de lancement, de menu, de file d'attente et de chargement soignés, au clavier, à la souris et à la manette.

## Tableau de suivi (12 étapes de `TASKS/_CYCLE_COMPLET.md`)

Légende : ✅ fait (preuve) ; ⏳ en cours ; — sans objet (dit pourquoi dans la ligne).

| Élément | 1 Renseigné | 2 Fiche | 3 Données | 4 Serveur | 5 Contenu | 6 Interface | 7 Camps/PNJ | 8 Liens | 9 Essais | 10 Créateur | 11 Revue | 12 Clôture |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| E1 Vie et bouclier | ✅ §1 | ✅ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E2 Munitions et armes | ✅ §1 | ✅ | ⏳ | ✅ S8 | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E3 Sac et palier de charge | ✅ §1 | ✅ | ⏳ | ✅ S6 | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E4 Temps de partie et annonces | ✅ §1 | ✅ | ⏳ | ✅ S10 | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E5 Chaleur, recherché, repérage | ✅ §1 | ✅ | ⏳ | ✅ piste | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E6 À terre et menotté (2 min 30) | ✅ §1 | ✅ | ⏳ | ✅ S5 | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E7 Mini-carte et carte (M) | ✅ §1 | ✅ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E8 Message de la touche E | ✅ §1 | ✅ | ⏳ | — (lit `GetInfoCible`) | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E9 Menu Échap et réglages | ✅ §1 | ✅ | ⏳ | — (préférences locales) | ⏳ | ⏳ | — | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E10 Lancement, menu, file, chargement | ✅ §1 | ✅ | ⏳ | ⏳ | ⏳ | ⏳ | — | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |
| E11 Cinq langues | ✅ §1 | ✅ | ⏳ | — | ⏳ | ⏳ | — | ⏳ | ⏳ | ⏳ | ⏳ | ⏳ |

## 1. Se renseigner (étape 1)

### 1.1 Dix jeux regardés

| Jeu | Vie / armure | Munitions | Temps, annonces | Recherché, chaleur | Carte | Ce qu'on prend |
|---|---|---|---|---|---|---|
| *GTA Online* | Barres sous la mini-carte ronde, vie verte, armure bleue | En haut à droite : chargeur / total | Minuteurs de mission en bas à droite | 5 étoiles en haut à droite, qui clignotent quand la police perd la trace | Mini-carte qui tourne avec la caméra, carte de pause | mini-carte ronde (`STYLE.md` §6), étoiles qui clignotent → barre « Se faire oublier » |
| *GTA IV* | Arcs autour de la mini-carte ronde (vie à gauche, armure à droite) | En haut à droite | — | Étoiles + cercle de recherche sur la mini-carte | Mini-carte zoomée selon la vitesse | zoom de la mini-carte selon la vitesse |
| *Payday 3* | Anneau de vie + segment d'armure, en bas à gauche | Bas droite : chargeur / réserve | Bandeau « ASSAUT DE LA POLICE » en haut, compte à rebours de la vague | Jauge de détection (losange qui se remplit) | — | bandeau d'assaut (40:00), jauge de repérage, sac avec sa catégorie de poids |
| *Payday 2* | Anneau santé + armure | Bas droite | Bandeau d'assaut jaune, minuteur du casse | Icône « détection » | — | catégories de sac (léger → très lourd) visibles |
| *The Division 2* | Armure segmentée (bleu) au-dessus de la vie (rouge) | Bas droite, sous le réticule en option | Hélicoptère d'extraction : compte à rebours | Statut « Renégat » (crâne + minuteur) | Carte en direct, sans pause | segments d'armure, extraction avec compte à rebours, statut à minuteur |
| *Valorant* | Nombres : vie 100 + bouclier 25/50, bas centre | Bas droite : 25 / 75 | Minuteur de manche en haut au centre, gros chiffres | — | Mini-carte en haut à gauche | chiffres exacts (tir), minuteur en haut au centre |
| *Apex Legends* | Bouclier segmenté (25 par segment, couleur du niveau) au-dessus de la vie | Bas droite | Minuteur de l'anneau en haut | — | Carte plein écran, sans pause | 25 points par segment, morceau blanc qui « tombe » à la perte |
| *Call of Duty Warzone* | Plaques d'armure (3 segments) au-dessus de la vie | Bas droite | Minuteur du gaz en haut | Contrats « Most Wanted » : position révélée | Carte (M) avec zone, sans pause | plaques visibles, carte sans pause |
| *Hunt: Showdown* | Morceaux de vie, bas gauche | Bas droite | Pas de minuteur, sortie aux points d'extraction | — | Carte (M) sans pause, points d'extraction | sortie : bouton maintenu + compte à rebours |
| *Escape from Tarkov* | Aucune barre à l'écran (corps par membre dans l'inventaire) | Rien à l'écran (on vérifie le chargeur) | Liste des sorties et minuteur de raid (touche O) | — | Pas de carte intégrée | ce qu'on évite : trop peu d'information frustre (avis des joueurs) |
| *Fortnite* | Bouclier bleu au-dessus de la vie verte, bas centre | Bas droite | Minuteur de la tempête en haut à droite, bandeaux | — | Carte (M) sans pause | bandeaux courts avec son |

Sources : wikis des joueurs (gta.fandom.com/wiki/HUD, payday.fandom.com/wiki/Assault, thedivision.fandom.com/wiki/Dark_Zone,
valorant.fandom.com/wiki/Armor, apexlegends.fandom.com/wiki/Body_Shield, callofduty.fandom.com/wiki/Armor_Plate,
fortnite.fandom.com/wiki/Shield, escapefromtarkov.fandom.com/wiki/Extraction), et ce que les joueurs en disent (avis Steam,
forums) : on aime les chiffres exacts dans un jeu de tir (Valorant, Apex), les bandeaux courts et sonores (Payday), la carte sans pause
(Warzone, Apex) ; on n'aime pas un écran surchargé (critique fréquente de *Payday 3* au lancement) ni l'absence d'information (*Tarkov*).

### 1.2 Langues

Part des langues sur Steam (enquête matériel et logiciels de Valve, octobre 2025, relevé d'iXBT) : anglais 37,96 %, chinois simplifié
24,01 %, russe 9,66 %, espagnol 4,43 % ; en février 2025, portugais (Brésil) 2,61 %, allemand 2,04 % (AllKeyShop). Le français est la
langue d'origine du jeu.

### 1.3 Méthode technique (UE 5.8, en-têtes vérifiés)

- Interface en **Slate** (C++), comme le reste du jeu (`HotPointMessageInteraction`, `SHotPointViseur` de S8) : dessin direct
  (`FSlateDrawElement::MakeBox`, `MakeLines`, `MakeCustomVerts` pour les surfaces pleines de la carte :
  `Runtime/SlateCore/Public/Rendering/DrawElementTypes.h` l.102, 228, 305), ajout par `UGameViewportClient::AddViewportWidgetContent`.
- Un **sous-système par joueur local** (`ULocalPlayerSubsystem`, `Runtime/Engine/Public/Subsystems/LocalPlayerSubsystem.h` l.17,
  `PlayerControllerChanged` l.35) : l'interface naît avec le joueur local, sans toucher aux fichiers des autres sessions.
- Heure du serveur : `AGameStateBase::GetServerWorldTimeSeconds` (comptes à rebours) ; heure de partie : `UHotPointForces::GetHeurePartieS` (S10).
- Sensibilité : `UPlayerInput::SetMouseSensitivity` (`Runtime/Engine/Classes/GameFramework/PlayerInput.h` l.489) ; inversion :
  `GetInvertAxisKey` l.511.
- Volumes : `UGameplayStatics::SetSoundMixClassOverride` et `PushSoundMixModifier` (`Runtime/Engine/Classes/Kismet/GameplayStatics.h`
  l.968, 982) sur le mélangeur et les classes de son d'EasyGameUI.
- Langue : `FInternationalization::SetCurrentCulture` (`Runtime/Core/Public/Internationalization/Internationalization.h` l.51) ; la
  police par défaut de Slate a une police de secours pour le chinois (`DroidSansFallback.ttf`,
  `Runtime/SlateCore/Private/Fonts/LegacySlateFontInfoCache.cpp` l.127) ; Roboto a le cyrillique.
- Écran de chargement : `IGameMoviePlayer::SetupLoadingScreen` et `FLoadingScreenAttributes` (`Runtime/MoviePlayer/Public/MoviePlayer.h`
  l.132, 195), sur `FCoreUObjectDelegates::PreLoadMap` (`Runtime/CoreUObject/Public/UObject/UObjectGlobals.h` l.3464).

## 2. Décisions (règle « Décider soi-même » ; raison et jeu de référence)

- **D1 — L'interface est notre code C++ (Slate), habillée par EasyGameUI.** Le pack est un cadre Blueprint pour jeu solo : il remplace
  l'instance de jeu (`GI_EasyMainGameInstance`) et le HUD (`BP_EasyMainGameHUD`), met le jeu en pause dans son menu, garde des
  sauvegardes locales et lit ses réglages par le HUD. Le prendre tel quel changerait l'instance de jeu de **toutes** les sessions (leurs
  essais réseau passent par le jeu dans l'éditeur), mettrait en pause une partie en ligne, et ses réglages n'atteindraient pas nos
  entrées (touches fixes du jeu, pas d'« Enhanced Input »). Le pack n'est pas suivi par Git : toute retouche de ses fichiers resterait
  sur ce PC. Donc : **tout son contenu visuel et sonore** sert à nos écrans (fonds, formes, icônes du HUD, icônes de touches clavier,
  Xbox, PlayStation et Switch, sons d'interface, musiques, classes de son et mélangeur, indicateurs de daltonisme, contour
  d'interaction) ; sa logique Blueprint (menus solo, sauvegardes, mode photo, banc d'essai) est remplacée par la nôtre. Repère :
  *Lyra* (Epic), interface pilotée en C++. Décision qui remplace « utiliser tout » au sens strict : dite à la coordinatrice.
- **D2 — Disposition** (écran de 1920 × 1080, mise à l'échelle par la taille de l'interface, 75 à 125 %) :
  mini-carte ronde en bas à gauche (`STYLE.md` §6) ; à sa droite, **bouclier en segments de 25 points au-dessus de la vie**, avec les
  nombres (*Apex*, *Warzone*, *Valorant*) ; au-dessus, le **sac** ; en bas à droite, **l'arme et les munitions** ; en haut au centre, le
  **temps** et l'événement suivant ; en haut à droite, la **chaleur en 4 flammes** et « RECHERCHÉ » (`STYLE.md` §6 : 4 paliers, pas les
  5 étoiles de GTA) ; au centre, l'état du corps ; bandeaux d'annonce sous le temps (*Payday 3*).
- **D3 — Vie** : barre blanche, rouge sous 30 points avec un battement et un voile rouge au bord de l'écran ; à chaque perte, le
  morceau perdu reste blanc 0,6 s puis fond (*Apex*, *Fortnite*). **Bouclier** : bleu police (#3A7BFF), un segment par tranche de 25,
  caché sans gilet (GD §17 : « s'il porte un gilet »).
- **D4 — Temps** : on affiche le **temps restant avant l'assaut** (40:00 → 0:00), puis « BONUS » en orange (5:00 → 0:00), et sous lui
  l'événement suivant (« Extraction dans 3:12 », « Extraction ouverte · 1:42 », « Assaut des SWAT dans 4:30 », « Militaires dans 0:45 ») :
  le joueur lit ce qui lui reste, comme le minuteur de *Valorant* ou de *Fortnite* ; l'heure de partie (40:00, 44:00 de GD §1) reste la
  référence des annonces. Bandeaux : 35:00 état d'urgence, 40:00 assaut et bonus +25 %, 44:00 bouclage, 45:00 fin, ouvertures
  d'extraction (10:00, 20:00, 30:00, 2 min ; ouvertes de 35:00 à 45:00) et yacht (vers 18:00) : `Data/Interface_Evenements.csv`.
- **D5 — Chaleur** : 4 flammes (palier 1 à 4 de `Chaleur.csv`), la flamme en cours se remplit selon la chaleur ; « RECHERCHÉ » rouge
  qui bat ; quand personne ne le voit, la barre « Se faire oublier » se remplit sous les flammes (*GTA* : étoiles qui clignotent) ; la
  **jauge de repérage** (un œil qui se remplit, sous le temps) apparaît dès qu'un policier IA commence à le repérer (*Payday*, *Hitman*).
  Le policier ne voit pas de chaleur (il ne l'a pas) : à la place, le nombre de recherchés de la ville.
- **D6 — Corps** : à terre : « À TERRE » + compte à rebours du relevé seul (bandit) ou de la réapparition (policier) + « un allié peut te
  relever » ; menotté : « MENOTTÉ » + anneau de **2:30** + « un voleur peut te libérer » ; succombé : choix spectateur ou QG (S5).
- **D7 — Carte (M)** : plein écran, **sans pause** (GD §6) ; dessinée par le jeu à partir de `Data/VilleNeuve` (mer, fleuve, quartiers
  et leurs noms, 700 bâtiments, routes par type, lieux avec icônes) ; molette = zoom, glisser = déplacer ; **jamais les autres
  joueurs** (GD §6) : seulement soi, son cap, les points d'extraction ouverts (voleur : la place exacte ; police : le quartier, GD §10) ;
  les lieux verrouillés portent leur niveau (banque : 20). La mini-carte tourne avec la caméra (*GTA*) et s'éloigne en voiture selon la
  vitesse (*GTA IV*).
- **D8 — Menu Échap (et P, et Start à la manette)** : ne met **jamais** le jeu en pause (*GTA Online*) ; Reprendre, Carte, Réglages,
  Commandes, Quitter la partie. Réglages : Contrôles (sensibilité souris et manette, inverser le vertical), Touches (changer chaque
  action, échange en cas de conflit, retour aux touches d'origine), Son (général, effets, musique, ambiances, interface, voix),
  Affichage (langue, taille de l'interface, qualité graphique, mode d'écran, limite d'images, synchro verticale). Navigation clavier,
  souris et manette (Slate). Enregistrés dans `GameUserSettings.ini` de l'utilisateur.
- **D9 — Langues** : **français** (langue d'origine), **anglais**, **chinois simplifié**, **russe**, **espagnol** : les quatre plus
  grandes langues de Steam avec le français (§1.2) ; l'allemand et le portugais (2 à 3 %) viendront si le créateur en veut plus que 5.
  Textes dans `Data/Interface_Textes.csv` (une colonne par langue), lus par l'interface ; changement de langue sans redémarrer.
- **D10 — Écrans hors partie** : lancement (titre POINT CHAUD sur un fond du pack, « appuie sur une touche », musique), menu principal
  (Jouer, Réglages, Crédits, Quitter ; fond animé lentement), file d'attente (camp : voleur, policier verrouillé jusqu'au niveau 12,
  n'importe lequel ; règles de GD §12 affichées : départ à 8 joueurs, ou 60 s avec 4), chargement (fond, nom de la carte, conseil du
  jour, roue), arrivée en cours de partie (voile « Arrivée dans la partie » jusqu'à ce que l'état du joueur soit reçu).

## 3. Éléments

(Rempli au fil du travail : ce que voit le voleur, le policier, chiffres, données, essais.)

## 4. Demandes aux autres sessions

| À | Demande | Pourquoi |
|---|---|---|
| S5 blessés-menottes | Dans `UHotPointSante::RecevoirDegats`, avant de retirer la santé : `Degats = UHotPointArmure::ServeurAbsorber(GetOwner(), Degats);` puis sortir si `Degats <= 0` | Le bouclier absorbe les dégâts avant la vie (GD §6, « Armure ») |
| S8 armes-tir | Dans `SHotPointViseur::OnPaint`, ne plus dessiner le bloc « en bas à droite » (munitions, nom, emplacements) quand la variable `HotPoint.Interface.Active` vaut 1 (lue par `IConsoleManager`, sans dépendance de module) | TU1 dessine l'arme et les munitions dans le style commun ; S8 garde réticule, marqueur et lunette |

## 5. Pris dans les packs (13/11, `SOUS-SESSIONS-ASSETS-1111.md` §11)

Tout est déjà dans le projet (hors Git) : `Plugins/NarrativePro/Content/Pro/Core/UI` et `Content/TPSFPSCharacterSystemV2` ; rien à garder dans `D:\Hot Point\Assette` pour l'interface.

| Élément | Où | Décision | Raison (jeu de référence) |
|---|---|---|---|
| Inventaire (grille, inspecteur, info-bulle, emplacements d'équipement, filtre) | Narrative `UI/Menus/Inventory` | **pris** : écran de la réserve du salon (TL1), re-stylé | inventaire en grille d'*Arc Raiders* et *Tarkov* ; le serveur décide déjà (notre salon) |
| Pillage à deux colonnes + sélecteur de quantité | Narrative `Inventory/Loot`, `QuantitySelector` | **pris** : écran de la boutique (à gauche la boutique, à droite la réserve) ; prix et règles = `Data/Boutique.csv` | le « marchand » de Narrative est vide : on garde l'écran, pas la logique |
| Barres de vie, notifications, texte de dégâts | Narrative `Menus/GameHUD` | **pris pour leurs formes** (barres, animations) ; données de notre HUD C++ | vie + bouclier en segments (*Apex*, *Warzone*) |
| Carte du monde, mini-carte, boussole, marqueurs | Narrative `Menus/Map`, `Navigation` | **pris** : marqueurs et boussole ; la carte et la mini-carte restent dessinées par notre plan (`HotPointPlanVille`, données de la carte) | la carte doit suivre `Data/VilleNeuve` (2 km²), sans tuiles à refaire à chaque changement |
| Chargement, réglages (vidéo, son, entrées, accessibilité), pause | Narrative `Loading`, `Settings`, `Pause` | **pris** : chargement et rangement des réglages ; logique des volumes par classe de son (`NarrativeGameUserSettings.cpp` l.83-97) | *Fortnite* ; jamais de pause en ligne (*GTA Online*) |
| Icônes clavier / manette, polices Roboto Condensed et Source Sans | Narrative `ControllerData`, `Fonts` | **pris** (avec les icônes d'EasyGameUI) | — |
| Roue radiale | Narrative `RadialMenus` ; TPS/FPS `WeaponWheel` | **laissé** : 2 emplacements d'arme (touches 1, 2, molette) | *Valorant*, *Hunt* : pas de roue pour 2 armes ; une roue ralentit le tir |
| Réticule dynamique, marqueur de touche | TPS/FPS `PlayerHUD/Crosshair`, `Textures/UI/CrossHair` | **pris : textures** ; le widget dépend de leur personnage et contrôleur (`BP_CharacterCommon`, `PC_PlayerController`) : la logique reste au serveur (S8) | réticule qui s'ouvre avec la dispersion (*CS2*, *Valorant*) |
| Lunette de sniper | TPS/FPS `PlayerHUD/FirearmScope`, `Textures/UI/Scopes` | **pris tel quel** (widgets autonomes : seulement la texture `T_Sniper_Scope`) ; branché sur la visée du fusil de précision | — |
| Voile de blessure | TPS/FPS `PlayerHUD/PainScreen`, `Textures/UI/PainScreen` | **pris : textures** `T_painscreen_stage` (paliers) ; le widget dépend de leur personnage : voile piloté par notre santé | voile rouge de *Call of Duty* |
| Module d'arme, icônes d'armes et d'équipement, sac à dos | TPS/FPS `Textures/UI/Icon*`, `BackpackMenu`, `WeaponHealthModule` | **pris : icônes** pour la boutique et le HUD | — |
| Craft, ressources | TPS/FPS `WeaponWheelCraft*` | **laissé** : pas de fabrication dans POINT CHAUD | — |

Tout est re-stylé à la direction artistique (réalisme stylisé, couleurs vives : `STYLE.md`) au moment de l'habillage, après le choix du style. Les écrans de Narrative demandent son contrôleur (`ANarrativePlayerController`) et CommonUI : ils seront repris en copies dans `/Game/UI` reliées à nos données, jamais modifiés dans le plugin (`TS16` §6).

## 6. Menu Échap (13/11, demande du chef après l'essai du créateur)

- `UI/HotPointMenuPause.*` : ÉCHAP ou Start ouvre et ferme ; pages Reprendre, Réglages (sensibilité de visée, inversion du vertical, volumes général, effets, musique : réglages de Narrative Pro lus par son contrôleur), Quitter le jeu (confirmation) ; jamais de pause de la partie (*GTA Online*). Panneau sombre à coins arrondis, accent bleu (images `cible_7`, `cible_8`).
- ÉCHAP pris avant le jeu par un filtre de Slate, seulement dans le jeu lancé (dans l'éditeur : commande `HotPoint.Menu`) ; aucune touche ajoutée au contrôleur de S16 ; son « Quitter ? » de secours se tait quand ce menu existe.
- Preuves : compilation verte (13/11, 20 h 07) ; `HotPoint.TU1.MenuPause` vert (`Saved/Claude/S14/menu/essai3`) ; capture du vrai jeu (`L_VilleNeuve`, mode de Narrative, kit de tir) : `Saved/Claude/S14/menu/capture/menu_echap_2.png`.
- Pas encore vérifié : la navigation à la manette à l'écran (le focus se pose sur « Reprendre », sans repère visuel du focus).

## Rapport de l'agent

- (à remplir)
