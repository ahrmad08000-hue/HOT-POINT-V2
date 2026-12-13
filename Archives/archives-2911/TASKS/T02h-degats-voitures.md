# T02h — Dégâts des voitures : une voiture trop abîmée devient inutilisable

> Fiche écrite par le QG le 19/10/2026, après la décision du créateur : **règle primordiale**, comme « moteur cassé » (`GAME_DESIGN.md` §6). Même cadre que les autres fiches de système : **un objectif, des ressources et des données, pas une méthode**.

| Champ | Valeur |
| --- | --- |
| Statut | à faire (validée par le créateur le 19/10) |
| Agent | Proposition du QG : Claude Code d'Ibrahim (surtout des fichiers nouveaux). Le créateur attribue la tâche ; la branche suit (`agent/collab/…` ou `agent/claude/…`) |
| Modèle | Opus 5.5 (par défaut) |
| Réseau | Le serveur décide de tout : points de vie, panne, qui peut monter. L'état de la voiture est répliqué à tous les joueurs (fumée, son, panne). Tests réseau automatiques : voir « Terminé quand » |
| Branche | `agent/collab/T02h-degats-voitures` |
| Dépend de | Rien pour les fichiers nouveaux (le choc existe déjà sur `main`). Le **point d'accroche** dans la conduite se fait après l'ARRÊT 1A |
| Taille | Moyenne (arrêt bloquant au-delà de 4 h) |

## Objectif

Une voiture qui a trop souffert **devient inutilisable, comme avec un « moteur cassé »**. Le joueur **voit et entend** sa voiture souffrir avant la panne. À 0 point de vie, la voiture s'arrête sur sa lancée, personne ne peut la relancer ni y monter, le conducteur en descend avec E. Valable pour **les 10 voitures**, **les deux camps**, **chocs et balles**, décidé par **le serveur**. Percuter devient ainsi un vrai outil de la police.

## Ce qui existe déjà

- **Le choc** : le serveur reçoit chaque choc d'une voiture par `OnChoc` (`Source/HotPoint/Vehicles/HotPointVehiclePawn.h`, structure `FHotPointChocVoiture` : ce qui est touché, voiture ou non, impulsion en N·s, vitesse du choc en km/h, point, normale ; émis dans `HotPointVehiclePawn.cpp`, serveur seulement, au plus une fois par autre acteur tous les 0,25 s, dès 1 km/h). **Personne ne l'écoute** : une voiture ne perd jamais de points de vie.
- **Les points de vie** : colonne `vie_max` de `Data/Vehicules.csv` (`Source/HotPoint/Data/HotPointLigneVehicule.h`), de 800 (BANDIT_CITADINE) à 2 500 (POLICE_RHINO). T02g donne à chaque voiture son caractère : CIVILE_SPORT « fragile », BANDIT_FOURGON « encaisse », POLICE_RHINO « insensible aux chocs ».
- **Les balles** : colonne `degats_vehicule_pct` de `Data/Armes.csv` (pistolet 0,5, mitraillette 0,3, mitrailleuse 0,5, couteau 0), en pour cent de la vie par tir. Les armes arrivent avec T05 : cette tâche fournit l'**entrée « dégât en % de la vie »** que T05 branchera par un événement de Core.
- **Le statut recherché** (T04, `AHotPointEtatJoueur` dans Core) et **descendre avec E** (T02c, `GAME_DESIGN.md` §3).
- **La fumée** : effet visuel de l'état de dommage, à intégrer au système véhicule actuel. **Le son** : chocs et frottements relèvent de l'intégration audio de TC1 E13 ; ne pas créer un second système sonore.
- **Non-régression** : conserver les tests réseau véhicule existants et ajouter des essais dédiés aux dégâts (collision, projectile, épave, réplication et reconnexion). Vérifier les noms de tests dans le code avant de les documenter.

## Données de départ (hypothèses en mots ; les chiffres se règlent à l'essai du créateur)

| Situation | Effet visé |
| --- | --- |
| Mur ou bordure frotté à 60 km/h | quelques pour cent de la vie ; jamais la panne |
| Mur de face à 100 km/h | gros dégâts (environ la moitié de la vie d'une berline de patrouille) |
| Mur de face à 150 km/h | panne pour toutes les voitures sauf POLICE_RHINO |
| 3 à 6 chocs d'une voiture de police | mettent hors service la voiture d'un bandit |
| Balles | `degats_vehicule_pct` (0,5 % par tir pour le pistolet et la mitrailleuse) : 200 balles pour une voiture neuve. Le pistolet n'y arrive presque jamais seul ; la mitrailleuse, en environ 17 s de tir (21 s avec son rechargement) |
| Voiture de police contre un non-recherché | aucun point de vie retiré à ce dernier (`GAME_DESIGN.md` §8) |
| Deux voitures qui se percutent | les deux s'abîment, chacune selon sa résistance |
| Voiture de la circulation (TM2) | sans points de vie ; le choc abîme la voiture du joueur seulement |

- **L'état se voit et s'entend avant la panne** : au moins trois états se distinguent (intacte, abîmée, au bord de la panne) puis la panne ; fumée de plus en plus épaisse, moteur qui tousse puis s'arrête. Vitres cassées et carrosserie abîmée : ce que les carrosseries provisoires permettent, le reste vient avec TV1.
- **Épave** : elle reste sur place pendant la durée définie dans le CSV et sert d'obstacle temporaire. À l'expiration, le serveur applique la règle de récupération du véhicule définie dans `GAME_DESIGN.md` et le système de garage/commissariat ; aucune réapparition de test ne doit être confondue avec la règle V1.
- **Avant T10, les dégâts ne changent pas la conduite** : même puissance, même tenue, même direction à 100 % de vie et à 20 %. Seule la panne finale compte.

## Ressources

- **Dossier de Fable** (`C:\Users\Ahramd\Desktop\Fable_Conduite_OpenWorld`) : `08_IA_circulation_police.md` §2.5 et §2.6 et `donnees/ia_police_courbes_choc.csv` : courbes de dégâts et d'étourdissement selon la vitesse du choc (repères CarX, en % de `vie_max`), un seul compte par choc ; `04_Nitro_carburant_usure.md` §2.4 : l'usure CarX reste **désactivée** (elle doublerait « moteur cassé »).

- `GAME_DESIGN.md` §6 (« Véhicules »), §8, §14 ; rapport n°3 `Docs/Recherche/Conduite-monde-ouvert-trois-dossiers.md` §2 (collisions et dégâts), §4 (écart 2), §7.
- Sons : Kenney Impact Sounds (CC0, 130 sons de chocs) ; Vehicle SFX Free (itch.io, heyheythere, CC BY 4.0 : pneus éclatés, collisions, portes). Contenu et licences annoncés par le rapport, **à vérifier à l'ouverture** ; attribution dans `Docs/Licences/LISTE.md`.
- Ce qu'on a écarté et pourquoi : Chaos Modular Vehicles et la déformation de carrosserie (rapport n°3 §5).

## Liberté de Claude Code

- Tu choisis **comment** : comment un choc devient des dégâts (impulsion, vitesse, direction, zone touchée), comment l'état se montre, comment le moteur est coupé, comment l'état se réplique.
- Plan écrit ci-dessous **avant** de coder, sans attendre de validation.
- Touches d'essai hors version livrée permises (infliger un tir, remettre la voiture à neuf) pour que le créateur teste ; **panneaux et outils de réglage autorisés uniquement dans les outils de développement et bancs d'essai, jamais dans la version livrée**.

## Règles

- Le serveur décide ; chiffres dans un **CSV** de `Data/` (`vie_max` reste dans `Vehicules.csv`) ; façon de coder libre (C++, Blueprint du pack ou autre), un Blueprint modifié se verrouille (`git lfs lock`).
- Les modules se parlent par des événements de Core (`ARCHITECTURE.md` §3) : « voiture touchée » (en % de sa vie) et « voiture hors service » ; noms à toi.
- Tout ce qui est version 1 attend : réparation au commissariat, gyrophare, déformation de la carrosserie, pièces détachables.
- Aucun achat sans accord écrit ; appliquer `GAME_DESIGN.md`, `CLAUDE.md` et les garde-fous généraux d'`AGENTS.md` §7.

## Essai du créateur (ARRÊT DÉGÂTS, non bloquant)

Prépare un essai de 10 minutes (un mur, une 2e voiture pour percuter, un tir simulé tant que T05 n'existe pas). Questions :

1. « Tu vois venir la panne avant qu'elle arrive ? oui / non »
2. « La panne arrive : trop tôt / au bon moment / trop tard (mur à 150 km/h, plusieurs chocs de la 2e voiture) »
3. « Percuter avec la police : trop fort / bien / trop faible »
4. « Descendre d'une voiture en panne et en prendre une autre se fait sans accroc ? oui / non »
5. Une **note sur 20** pour « une voiture cassée, c'est clair et c'est juste » et une phrase sur ce qui ne va pas.

## Hypothèses à valider par le QG

1. Seuils en mots du tableau ci-dessus ; épave de 3 minutes ; validation à **15/20** (la conduite demande 17/20 ; ces seuils se règlent encore après T10).
2. Au moins trois états visibles avant la panne.
3. Choc entre deux voitures : les deux s'abîment ; voiture de la circulation sans points de vie.
4. *(à compléter par Claude Code : règle manquante choisie, continuer)*

## Plan de Claude Code (à remplir avant de coder)

> 10 à 20 lignes : ce que tu gardes de l'existant, ton approche, tes critères mesurables, d'où viennent les sons et leurs licences.

## Fichiers autorisés

- `Source/HotPoint/Vehicles/Degats/` (nouveau dossier, à T02h seule), `Source/HotPoint/Tests/` (nouveaux fichiers), `Source/HotPoint/Data/` (structure du nouveau CSV), `Source/HotPoint/Core/` (les événements ci-dessus ; à noter dans le rapport)
- `Data/DegatsVehicules.csv` (nom indicatif) ; dans `Data/Vehicules.csv`, **seulement** les valeurs de `vie_max`
- **Point d'accroche, après l'ARRÊT 1A** (quelques lignes) : `HotPointVehiclePawn.*` et `HotPointVehicleMovement.*` (couper le moteur, interdire la montée), `Vehicles/Conduite/HotPointSonVoiture.*` et `HotPointConduiteEffets.*` (moteur qui tousse, fumée). Avant l'ARRÊT 1A, ces fichiers sont à la session conduite : tu travailles dans ton dossier et tu gardes l'accroche pour plus tard
- `Content/Vehicules/Degats/` (nouveaux sons et matières ; `.uasset` sur `main`, verrouillés avec `git lfs lock`)
- `Docs/Licences/LISTE.md`, cette fiche, ton journal (`TASKS/_JOURNAL_COLLAB.md` chez Ibrahim), `Saved/Claude/T02h/`

## Fichiers interdits

- Le reste de `Source/HotPoint/Vehicles/` (conduite, pneus, direction, caméra), `Data/Vehicules.csv` hors `vie_max`, `Data/CameraConduite.csv` et les données audio : session Conduite / TC1, selon les responsabilités de `TASKS/_ENCHAINEMENT.md`.
- `Content/Maps/`, `Content/Carte/` : session carte.
- Acheter sans accord écrit. Aucune version pour un 2e PC (T09).

## Terminé quand

- [ ] `Build.bat` code 0
- [ ] Essais `HotPoint.T02h.Degats.*` verts, à 30, 60 et 144 images/s : un choc retire des points de vie en proportion ; **chacune des 10 voitures** peut tomber en panne ; à 0 la voiture ne roule plus, personne ne la relance ni n'y monte, le conducteur descend avec E ; voiture de police contre un non-recherché : rien de retiré ; une balle simulée retire la valeur d'`Armes.csv` ; l'épave revient intacte à son point de départ au bout du temps du CSV
- [ ] Les tests de non-régression de la conduite actuelle restent verts ; les dégâts n'altèrent pas puissance, tenue ou direction avant la panne, conformément à cette fiche.
- [ ] Banc réseau `HotPoint.T02.*` vert **avec une panne en cours** : 0 téléportation, 0 désynchronisation, même état de dégâts sur les 2 écrans
- [ ] 4 captures dans `Saved/Claude/T02h/` : intacte, abîmée, au bord de la panne, en panne (sur les 2 écrans du banc)
- [ ] Sons inscrits dans `LISTE.md`
- [ ] **ARRÊT DÉGÂTS : le créateur a noté ≥ 15/20**

## Rapport (10 lignes maximum, à remplir par Claude Code)

- Fait :
- Preuves :
- Reste :
- Risques :
- Temps et modèle :
