# Lieux de police — plan de construction pour Claude Code (24/12/2026)

> **Validé par Ahrmad le 26/12/2026** ; les chiffres se règlent à l'essai. « Après la porte 1 » ne bloque plus (`TASKS/REPRISE-2612.md`).

> **For agentic workers:** REQUIRED SUB-SKILL: use superpowers:subagent-driven-development or superpowers:executing-plans, task by task. Steps use checkboxes.

**Goal:** construire la salle des scellés, la fourrière, le relais radio, l'armoire électrique et les gestes pour chambrer de `17`.

**Architecture:** un sous-système serveur par lieu dans `Source/HotPoint/Police/`, sur le modèle de `UHotPointCommissariat`. Les objets utilisables implémentent `IHotPointInteractif`. Tous les chiffres viennent de `Data/LieuxPolice.csv`.

**Tech Stack:** Unreal 5.9, C++, essais automatiques d'Unreal, CSV.

**Spec:** `Docs/GDD-COMPLET/17-LIEUX-DE-POLICE.md`.

## Global Constraints

- **Ordre** : après la **porte 1** (`16` §4). T95 attend **T48** (moteur de serrure). T98 se fait avec **T54**.
- Lire `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md` ; ouvrir 3 skills au plus par tâche ; une fiche `TASKS/Txx-nom.md` par tâche.
- Branche `agent/claude/Txx-nom` ; `git pull` avant ; `git lfs lock` avant un `.uasset`/`.umap`.
- Le **serveur décide** ; le client demande seulement. Essai réseau 100 ms / 1 % sur chaque règle.
- Aucune valeur de réglage en dur : `Data/LieuxPolice.csv` (`Name,valeur,description`).
- Aucune voix humaine ; aucun nouvel élément d'écran ; réutiliser les sons existants, sinon 3 choix notés sur 20.
- Enregistrer : `python -I -B Tools/enregistrer.py "message" <fichiers> --pousser` (cet outil n'envoie que la branche de travail `agent/claude/TM3-ville-neuve`).
- Essais : `.\Tools\lancer_tests.ps1 -Filtre "HotPoint.Txx" -Dossier "Saved\Claude\Txx"` → attendu : 0 échec.
- Aucune insulte, aucune voix, aucun nouvel élément d'écran : gestes, carnet et « flash info » écrit.
- « Fait » = essai vert **et** capture regardée. Sensation = note sur 20 d'Ahrmad.

## Review Focus

1. Porteur d'un carton arrêté ou mort : le carton revient, la police n'est **pas comptée deux fois** (T95).
2. Joueur qui se déconnecte avec un carton, ou fin de partie : le carton revient, compteur inchangé (T95).
3. Deux joueurs tiennent E sur le même carton ou sabot : **un seul** réussit (T95, T96).
4. Propriétaire arrêté, mort ou parti : sa voiture reste en fourrière, **jamais en double** (T96).
5. Fin de partie pendant un brouillage, ou réparation après la fin : aucun brouillage bloqué (T97).
6. Même geste répété par deux amis : compté **une seule fois** par partie et par cible (T99).

---

### T94 : Repérage (avant tout code)

**Files:**
- Modify: `Data/VilleNeuve/Reperes_VilleNeuve.csv`
- Create: `TASKS/T94-reperage-police.md`

**Interfaces:**
- Produces: repères `COMMISSARIAT_1_SCELLES`, `COMMISSARIAT_1_TABLEAU_CLES`, `FOURRIERE_PLACE_1..3`, `RELAIS_BOITIER`.

- [ ] Dans le jeu, regarder si l'on entre dans le commissariat. Sinon, poser scellés et tableau dans la cour, comme l'armoire.
- [ ] Trouver un terrain de fourrière avec 3 places, **à 150 m au moins** de `COMMISSARIAT_1` (`17` §2).
- [ ] Vérifier qu'un joueur à pied atteint le boîtier du relais près de `PYLONE_RADIO`.
- [ ] Poser les repères ; une capture par repère dans la fiche, regardée.
- [ ] Commit.

### T95 : Salle des scellés

**Files:**
- Create: `Source/HotPoint/Police/HotPointScelles.h` / `.cpp`
- Create: `Source/HotPoint/Police/Tests/HotPointT95Test.cpp`
- Create: `Data/LieuxPolice.csv`
- Modify: `Source/HotPoint/Partie/HotPointCompteurPartie.h` / `.cpp`

**Interfaces:**
- Consumes: `UHotPointCompteurPartie::ServeurSignalerSaisie(EHotPointSaisie, int32, APlayerState*)`, `ServeurAjouterExtraction(APlayerState*, int32)`, moteur de serrure T48, le sac, les repères T94.
- Produces: `UHotPointScelles::Get(const UObject*)` ; `int32 ServeurDeposer(int32 Dollars, APlayerState* Proprietaire)` (numéro du carton, `INDEX_NONE` si refus) ; `bool ServeurPrendre(int32 Carton, APawn* Voleur)` ; `bool ServeurExtraire(int32 Carton)` ; `bool ServeurRendre(int32 Carton)` ; `bool ServeurEtiqueter(int32 Carton, APawn* Policier)` ; `int32 GetNbCartons() const` ; `int32 UHotPointCompteurPartie::ServeurAnnulerSaisie(int32 Dollars)` (dollars retirés).

Valeurs : `cartons_max` 6, `carton_prise_s` 4, `alerte_delai_s` 20, `etiquette_pose_s` 6, `etiquette_surcout_s` 4, `etiquette_balise_s` 60, `balise_repetition_s` 10, `xp_carton` 100, `xp_scelles_intacts` 100, `alerte_solo_s` 30, `solo_distance_m` 50, `carton_course_pct` -10, `montee_prise_s` 2, `montee_prise_max_s` 6, `montee_alerte_s` 5, `alerte_min_s` 5, `montee_xp` 50.

- [ ] Écrire `HotPoint.T95.Regles` : saisie de 1000 → 1 carton, police 1000 ; prendre → police **1000** ; extraire → police 0, voleur +1000 ; porteur arrêté ou mort → carton revenu, police 1000 (pas 2000) ; déconnexion ou fin de partie → police 1000 ; 7 saisies → 6 cartons, total inchangé ; annuler 5000 sur 1000 → retire 1000, jamais négatif ; 2 prises du même carton → une seule vraie ; XP une fois par carton ; aucun carton de la partie → 0 XP police ; policier qui prend → refusé ; 2e carton → 6 s et alerte à 15 s ; 5e carton → 10 s et alerte à 5 s ; voleur seul → alerte à 30 s ; porteur d'un carton → course −10 %.
- [ ] Lancer : attendu échec (classe absente).
- [ ] Coder les signatures ci-dessus ; signalement `SCELLES_OUVERTS` après 20 s (`Data/Signalements.csv`, lieu exact, invisible au voleur) ; objet rendu au propriétaire (1 au plus) ; carton visible dans le dos et signalement `TEMOIN_CARTON` par les civils ; chaque carton garde le policier saisisseur (`APlayerState* GetSaisisseur(int32 Carton) const`).
- [ ] Lancer : attendu vert.
- [ ] `HotPoint.T95.Reseau` (100 ms / 1 %) : un client qui annonce « carton pris » est refusé ; le voleur ne reçoit pas le signalement. Vert.
- [ ] Capture : un voleur avec le carton, un policier qui étiquette. Commit.

### T96 : Fourrière

**Files:**
- Create: `Source/HotPoint/Police/HotPointFourriere.h` / `.cpp`
- Create: `Source/HotPoint/Police/Tests/HotPointT96Test.cpp`
- Modify: `Data/LieuxPolice.csv`, `Source/HotPoint/Police/HotPointCommissariat.cpp`

**Interfaces:**
- Consumes: `UHotPointEvenements::DiffuserVoitureSaisie(AActor* Voiture, AActor* Conducteur)`, `AHotPointVoiture`, `UHotPointScelles::ServeurDeposer`.
- Produces: `bool ServeurRemorquer(AHotPointVoiture*, APlayerState* Proprietaire)` ; `bool ServeurRetirerSabot(AHotPointVoiture*, APawn*)` ; `bool ServeurBaliser(AHotPointVoiture*, APawn* Policier)` ; `bool ServeurArracherBalise(AHotPointVoiture*, APawn* Voleur)` ; `int32 ServeurFouiller(AHotPointVoiture*, APawn* Policier)`.

Valeurs : `saisie_vitesse_kmh` 5, `saisie_portee_m` 6, `saisie_s` 5, `remorquage_distance_m` 50, `remorquage_s` 15, `places` 3, `sabot_s` 8, `sabot_bruit_m` 30, `sabot_cle_s` 2, `balise_pose_s` 4, `balise_controle_s` 3, `balise_retrait_s` 3, `balise_duree_s` 60, `fouille_s` 4.

- [ ] Construire la détection de la saisie (GD §6) : `DiffuserVoitureSaisie` n'est appelée que par l'essai T03, rien en jeu.
- [ ] Écrire `HotPoint.T96.Regles` : saisie à 4,9 s non, à 5 s oui ; voiture du garage → fourrière avec sabot ; voiture volée → retour à sa place ; 4e voiture → la plus ancienne libérée ; sabot 8 s, avec clé 2 s ; balise → 6 signalements en 60 s ; arrachée → 0 ; propriétaire parti → une seule voiture ; 2 retraits en même temps → un seul.
- [ ] Ajouter (`17` §5), avec un essai par règle : protégé qui plaque ou menotte → protection perdue ; arrestation à 29 m après 90 s d'attente sans alerte → mérite ×0,5 (à 89 s → ×1) ; arrêter son tueur à 59 s après réapparition → 0 mérite (à 61 s → normal). Valeurs : `camping_distance_m` 30, `camping_s` 90, `camping_merite_x` 0.5, `vengeance_s` 60.
- [ ] Lancer (échec), coder, lancer (vert).
- [ ] `HotPoint.T96.Reseau` vert ; capture des 3 places, voitures de police libres de sortir. Commit.

### T97 : Relais radio

**Files:**
- Create: `Source/HotPoint/Police/HotPointRelais.h` / `.cpp`
- Create: `Source/HotPoint/Police/Tests/HotPointT97Test.cpp`
- Modify: `Source/HotPoint/Piste/HotPointPiste.h` / `.cpp`, `Data/Signalements.csv`, `Data/ChaleurActes.csv`, `Data/LieuxPolice.csv`

**Interfaces:**
- Consumes: `UHotPointPiste::ServeurSignaler(const FHotPointSignalement&)`, les appels radio T30.
- Produces: `bool UHotPointPiste::ServeurBrouiller(float DureeS)` (0 : arrête) ; `bool EstBrouille() const` ; `bool UHotPointRelais::ServeurSaboter(APawn*)` ; `bool ServeurReparer(APawn*)`.

Valeurs : `brouillage_s` 180 (`17` §3 ; `GAME_DESIGN.md` dit encore 60 : demander à Ahrmad avant), `delai_x` 2, `precision_x` 2, `radio_brouillee_m` 20, `sabotage_s` 6, `reparation_s` 8, `reparation_duo_s` 4, `relais_recharge_s` 600, `xp_relais` 50. Lignes : `RELAIS_SABOTE` (délai 0, lieu exact, sans délai central) ; acte `SABOTAGE_RELAIS` (15, rend recherché).

- [ ] Écrire `HotPoint.T97.Regles` : brouillé → délai et précision doublés ; `ALARME_LIEU` inchangée ; fini à `brouillage_s` ; réparation → fini tout de suite ; 2e sabotage avant 600 s refusé ; nouvelle partie → rien de brouillé.
- [ ] Lancer (échec), coder, lancer (vert).
- [ ] `HotPoint.T97.Reseau` vert ; capture du sabotage et de la réparation. Commit.

### T98 : Armoire électrique (remplace le boîtier de T54)

**Files:**
- Modify: la fiche et le code de T54, `Data/Acces/Methodes.csv`, `Source/HotPoint/Pieges/HotPointPiege.cpp`

**Interfaces:**
- Consumes: `ServeurCouper(APlayerState*, float DureeS)` des pièges, `COUPURE_COURANT`.
- Produces: une armoire par lieu avec `bool ServeurCouperCameras(APawn*)`, `bool ServeurCouperTout(APawn*)`, `bool ServeurRearmer(APawn* Policier)`.

Valeurs : `armoire_s` 6, `cameras_coupees_s` 180, `courant_coupe_s` 90, `rearmer_s` 4.

- [ ] `HotPoint.T98.Regles` : « caméras » → caméras mortes 180 s, alarme vivante, 0 signalement ; « tout » → tout mort 90 s, 1 signalement ; réarmer → tout revient ; un voleur ne réarme pas.
- [ ] Lancer (échec), coder, lancer (vert), essai réseau, capture. Commit.

### T99 : Chambrer

**Files:**
- Create: `Source/HotPoint/Police/HotPointChambrage.h` / `.cpp`
- Create: `Source/HotPoint/Police/Tests/HotPointT99Test.cpp`
- Modify: `Data/LieuxPolice.csv`

**Interfaces:**
- Consumes: `UHotPointScelles::GetSaisisseur(int32)`, la fourrière T96, la signature de T26 (`01` §7).
- Produces: `bool ServeurBarbouiller(int32 Affiche, APawn* Voleur)` ; `bool ServeurRemplacer(int32 Affiche, APawn* Policier)` ; `bool ServeurTamponner(int32 Affiche, APawn* Policier)` ; `bool ServeurPoserSabotCadeau(AHotPointVoiture*, APawn* Voleur)` ; `bool ServeurRevanche(APlayerState* Gagnant, APlayerState* Rival)`.

Valeurs : `affiches` 3, `barbouiller_s` 3, `remplacer_s` 2, `tampon_s` 2, `sabot_cadeau_s` 3, `xp_barbouiller` 50, `chaleur_barbouiller` 5, `xp_tampon` 25, `xp_revanche` 100, `xp_sabot_cadeau` 50.

- [ ] Écrire `HotPoint.T99.Regles` : barbouiller son affiche → +50 XP une fois ; 2e fois → 0 XP ; affiche d'un autre → refusé ; tampon sans arrestation → refusé ; revanche des deux côtés → +100 une fois ; cible à terre ou menottée → refusé ; nouvelle partie → aucun rival.
- [ ] Lancer (échec), coder, lancer (vert), essai réseau, capture du mur d'affiches. Commit.

### T100 : Essai des lieux de police

- [ ] Relancer T94 à T99 et les essais voisins (T04, T28, T30, T36, TR1) : 0 échec.
- [ ] Une partie complète avec les 3 lieux ; Ahrmad note chaque lieu sur 20. Regarder : la police campe-t-elle ? Les gestes font-ils rire ou énervent-ils ?
- [ ] Écrire les règles validées dans `GAME_DESIGN.md` ; corriger « 4 supérettes » et retirer les grandes surfaces.
- [ ] Une ligne dans `TASKS/_JOURNAL.md`.

---

## Message à copier dans Claude Code

```
git fetch, puis prends dans la branche agent/claude/T94-lieux-police :
Docs/GDD-COMPLET/17-LIEUX-DE-POLICE.md et 18-PLAN-LIEUX-DE-POLICE.md.
Construis T94 à T100, une tâche à la fois, après la porte 1.
Les règles du 17 sont des propositions : demande-moi avant de changer un chiffre.
Parle-moi en français simple et court.
```
