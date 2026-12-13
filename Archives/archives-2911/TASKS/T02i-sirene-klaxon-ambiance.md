# T02i — Sirène, klaxon et ambiance de ville : on entend la ville vivre et la police arriver

> Fiche écrite par le QG le 19/10/2026, après la validation du créateur (rapport n°3, §7). Même cadre que les autres fiches de système : **un objectif, des ressources et des données, pas une méthode**.

| Champ | Valeur |
| --- | --- |
| Statut | à faire (validée par le créateur le 19/10) |
| Agent | Proposition du QG : Claude Code d'Ibrahim (fichiers nouveaux). Le créateur attribue la tâche ; la branche suit (`agent/collab/…` ou `agent/claude/…`) |
| Modèle | Opus 5.5 (par défaut) |
| Réseau | Le serveur décide qui peut allumer la sirène et garde son état (allumée ou éteinte), répliqué à tous ; le klaxon est un état court répliqué. Aucun son sur un serveur dédié : chaque machine joue localement les sons à partir de l'état répliqué. Tests réseau automatiques : voir « Terminé quand » |
| Branche | `agent/collab/T02i-sirene-klaxon-ambiance` |
| Dépend de | TC1 E13 pour l'intégration des sons de véhicules ; la sirène et le klaxon se raccordent à l'état réseau de la voiture de police ; l'ambiance de la carte attend les routes de TM1 |
| Taille | Moyenne (arrêt bloquant au-delà de 4 h) |

## Objectif

Trois choses que le joueur entend (`GAME_DESIGN.md` §6, « Circulation, piétons et ambiance ») :

1. **Klaxon** pour toutes les voitures.
2. **Sirène** : un policier au volant d'une voiture de police l'allume et l'éteint. Elle s'entend de très loin, par tout le monde, **bandits compris** : c'est le signal « la police arrive », et l'éteindre est un choix (approche discrète ou intimidation). Dans la V1, elle n'a **aucun lien avec la chaleur**. Le gyrophare vient en version 1.
3. **Ambiance de ville** : fond de ville (circulation lointaine, scooters, musique de quartier, voix lointaines), écho sous un pont ou dans une ruelle, effet de passage (Doppler) des voitures et de la sirène qui s'approchent puis s'éloignent. Une ville muette sonne comme une carte de test ; la « cité vivante » de `STYLE.md` s'entend.

## Périmètre audio des véhicules

Le moteur, le roulement, les glisses et les sons distinctifs par modèle sont du ressort de **TC1 E13**. Cette fiche T02i couvre uniquement le klaxon, la sirène, les zones acoustiques et l'ambiance urbaine ; elle ne redéfinit pas les sons des anciennes bases de conduite.

## Ce qui existe déjà

- Le son moteur et les bruits propres à chaque modèle relèvent de TC1 E13 ; cette fiche ne duplique pas ce système et utilise les états réseau du véhicule pour déclencher la sirène et le klaxon.
- Le son d'une voiture est calculé voiture par voiture (distance, filtre passe-bas). **Rien** pour le klaxon, la sirène, le fond de ville, la réverbération, les zones acoustiques, l'occlusion ni l'effet Doppler (rapport n°3 §2).
- Les voitures de police et l'équipe du conducteur sont identifiées par les données de véhicule et l'état répliqué de Core. **Seul un policier au volant d'une voiture de police** peut allumer la sirène ; le serveur refuse toute autre combinaison.
- La touche E est réservée à l'interaction ; clavier, souris et manette sont autorisés pour les commandes de conduite et d'ambiance.

## Ressources

- **Ambiance et sons urbains** : s'appuyer sur des ressources disponibles compatibles avec `STYLE.md`, vérifier leur contenu et leur licence avant intégration, puis inscrire chaque source dans `Docs/Licences/LISTE.md`. Le son moteur et les sons de roulement restent gérés par TC1 E13.

- **Sirène et ambiance urbaine** : choisir dans les ressources déjà disponibles ou créer une synthèse maison ; ne pas supposer qu'un pack contient une sirène ou une ambiance adaptée avant inspection et vérification de licence.
- Klaxon, portières, ambiances de voiture : Free Vehicle Sounds (itch.io, moneywithjjcom, gratuit) ; Vehicle SFX Free (itch.io, heyheythere, CC BY 4.0 : passages, glissades, collisions, portes). Contenu et licences annoncés par le rapport, **à vérifier à l'ouverture** ; l'attribution CC BY va dans `Docs/Licences/LISTE.md`. Kenney Impact Sounds (CC0).
- Payant (Magic Sound Effects, Realistic Car Audio Pack, CSAF Pit Lane) : **pas sans « oui » écrit du créateur**.
- `Docs/Recherche/Conduite-monde-ouvert-trois-dossiers.md` §2 (sirènes, ambiance urbaine), §6 (packs audio), §7.

## Données de départ (hypothèses ; les chiffres se règlent à l'essai du créateur)

| Réglage | Départ |
| --- | --- |
| Distance d'écoute de la sirène, en terrain dégagé | 300 m (CSV) ; moins derrière des bâtiments si tu sais le faire |
| Distance d'écoute du klaxon | 80 m (CSV) |
| La sirène s'éteint quand | le policier descend, que la voiture est hors service (T02h), ou qu'il l'éteint |
| Qui peut l'allumer | le serveur accepte seulement un policier au volant d'une voiture de police |
| Coût audio des voitures, des sirènes et de l'ambiance | cible : au plus 25 % d'un cœur ; charge à mesurer sur une configuration représentative avant validation |

## Liberté de Claude Code

- Tu choisis **comment** : synthèse, sons enregistrés, mélange ; comment tu repères un pont ou une ruelle (volumes dans la carte, lancers de rayons autour de l'auditeur…) ; comment tu mesures (tout ce qui se mesure est mesuré et inscrit au rapport ; le reste se juge à l'oreille du créateur). Les touches du klaxon et de la sirène sont à définir pour clavier et manette, sans conflit avec l'interaction E.
- Plan écrit ci-dessous **avant** de coder, sans attendre de validation. Si une ressource bloque l'objectif : arrêt bloquant avec 2 ou 3 options.

## Règles

- Le son ne change **jamais** la conduite ; il ne dépend **pas** du nombre d'images par seconde ; pas de son sur un serveur dédié.
- Chiffres (distances, volumes, courbes) dans des **CSV** de `Data/` ; méthode libre (MetaSound, synthèse C++ ou sons enregistrés dûment licenciés) ; le serveur décide des états réseau.
- Un événement de Core « sirène allumée ou éteinte » (nom à toi) : TM2 s'en sert pour que la circulation dégage le passage (`ARCHITECTURE.md` §3).
- **Licences** : usage commercial autorisé, gratuit (ou déjà chez le créateur), chaque source inscrite dans `Docs/Licences/LISTE.md`. Appliquer `GAME_DESIGN.md` et les garde-fous généraux d'`AGENTS.md` §7.

## Essai du créateur (ARRÊT SIRÈNE ET AMBIANCE, non bloquant)

Prépare un essai de 10 minutes avec deux joueurs (le banc ou une 2e fenêtre) dans la ville de TM1 si elle est prête, sinon dans le quartier de test. Questions :

1. « La sirène se reconnaît comme celle de la police et s'entend de loin ? oui / non » et une **note sur 20**.
2. « L'allumer ou l'éteindre change ta façon d'approcher ? oui / non »
3. Une **note sur 20** pour le klaxon.
4. Une **note sur 20** pour « la ville sonne vivante sans me fatiguer ».
5. « Sous un pont ou dans une ruelle, tu entends la différence ? oui / non » ; « une voiture qui te dépasse vite : l'effet de passage s'entend ? oui / non ».

## Hypothèses à valider par le QG

1. Les distances et le coût du tableau ci-dessus ; validation à **15/20** pour chaque note.
2. Gyrophare prévu dans la V1 ; sirène indépendante de la jauge de chaleur.
3. L'ambiance se pose sur la carte de TM1 une fois les routes prêtes ; avant, elle se règle sur le quartier de test.
4. *(à compléter par Claude Code : règle manquante choisie, continuer)*

## Plan de Claude Code (à remplir avant de coder)

> 10 à 20 lignes : ce que tu gardes de l'existant, ton approche, tes critères mesurables, d'où viennent les sons et leurs licences.

## Fichiers autorisés

- `Source/HotPoint/Vehicles/Sirene/` et `Source/HotPoint/Ville/Ambiance/` (nouveaux dossiers, à T02i seule), `Source/HotPoint/Tests/` (nouveaux fichiers), `Source/HotPoint/Data/` (structures des nouveaux CSV), `Source/HotPoint/Core/` (l'événement ci-dessus ; à noter dans le rapport)
- `Data/Sirene.csv` et `Data/Ambiance.csv` (noms indicatifs)
- **Point d'accroche, après l'ARRÊT 1A** (quelques lignes) : `HotPointVehiclePawn.*` (ajouter le composant à la voiture) et `HotPointConduitePlayerController.*` (les deux touches). Avant, ces fichiers sont à la session conduite
- `Content/Sons/Ville/` (nouveaux sons ; `.uasset` sur `main`, verrouillés avec `git lfs lock`)
- `Tools/` (atelier de fabrication ou de contrôle des sons), `Docs/Licences/LISTE.md`, cette fiche, ton journal (`TASKS/_JOURNAL_COLLAB.md` chez Ibrahim), `Saved/Claude/T02i/`

## Fichiers interdits

- Le reste de `Source/HotPoint/Vehicles/` (conduite, pneus, direction, caméra, son du moteur), `Data/Vehicules.csv`, `Data/SonsVehicules.csv` : session conduite.
- `Content/Maps/`, `Content/Carte/` : session carte (rien n'y est ajouté sans son accord noté dans son journal, ou après l'ARRÊT CARTE avec verrou LFS).
- Acheter sans accord écrit. Aucune version pour un 2e PC (T09).

## Terminé quand

- [ ] `Build.bat` code 0
- [ ] Essais `HotPoint.T02i.*` verts, à 30, 60 et 144 images/s : seul un policier au volant d'une voiture de police allume la sirène (un bandit, ou un policier dans une voiture de bandit, est refusé par le serveur) ; elle s'éteint à la descente et à la panne ; le klaxon marche pour toutes les voitures
- [ ] Mesures du son inscrites au rapport (fichiers WAV fabriqués par le banc dans `Saved/Claude/T02i/`) : aucun claquement ni écrêtage, volume selon la distance du CSV, effet de passage mesuré, coût de l'ensemble sous le budget
- [ ] Tests réseau dédiés verts ; l'état de la sirène est identique chez les clients ; aucun son n'est joué sur le serveur dédié.
- [ ] Sons et licences inscrits dans `LISTE.md`
- [ ] **ARRÊT SIRÈNE ET AMBIANCE : le créateur a noté chaque point ≥ 15/20**

## Rapport (10 lignes maximum, à remplir par Claude Code)

- Fait :
- Preuves :
- Reste :
- Risques :
- Temps et modèle :
