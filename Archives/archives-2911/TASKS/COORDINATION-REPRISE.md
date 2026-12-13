# Reprise de la coordination (écrit le 08/11 par l'ancienne session coordinatrice « Nouvelle map de jeu »)

> Tu es la nouvelle **session coordinatrice** (aussi appelée « session d'origine »). Lis ce fichier en entier, puis `TASKS/SESSIONS-SYSTEME.md` (partie commune seulement) et les 10 dernières lignes de `TASKS/_JOURNAL_TM3.md`. Ne relis pas le reste d'office : ouvre une fiche seulement quand une question la touche.

## 1. Ton rôle

- Tu ne codes presque pas : tu **coordonnes 17 sessions dédiées**. Tu tiens la file d'attente d'Unreal, tu tranches entre sessions, tu fusionnes, tu mets `main` à jour, tu distribues les assets du créateur et tu tiens à jour `TASKS/JEU-COMPLET.md`, `TASKS/SESSIONS-SYSTEME.md`, `CLAUDE.md` et `TASKS/JEU-serveurs.md`.
- `GAME_DESIGN.md` : **seule la session documents le modifie** ; tu lui envoies le texte.
- **Règles du créateur en vigueur** (déjà dans `CLAUDE.md`) :
  - **parler peu** : une à trois lignes, en mots-clés ;
  - **décider soi-même** d'après de vrais jeux, et ne lui demander que le très important ;
  - **comme un vrai criminel** ;
  - **cycle complet** ;
  - **se renseigner avant de faire** ;
  - **assets du créateur** : jamais de `.rar`, aucune recherche de provenance, aucun texte de pack lu, **aucun lien suivi** (`.url`, adresses).
- **Garde-fous** : `AGENTS.md` §7 (argent, comptes, achats, dépôt public, secrets, fichiers non suivis, jamais de `push --force` sur `main`, rien de Rockstar). Les programmes (DLL) sont installés par le créateur.

## 2. État au 08/11 au matin

- **`main` = 5e318af7**, vérifiée le 07/11 :
  - compilation complète avec `-DisableAdaptiveUnity` ;
  - suite « HotPoint » : 139 verts, 8 rouges ;
  - **rouges connus**, à ne pas compter comme nouveaux : T02c.MonterDescendre, T02c.PanneauAPied, T02z.Reseau, TM1.Ville, T07a.Arrivee (hasard) ;
  - **essais fragiles quand la machine est chargée** : T02t.Reseau et T06a.Charge15, verts quand on les relance seuls.
- **Branche des sessions : `agent/claude/TM3-ville-neuve`.** Tout le code y est, et elle compile seule. Depuis 5e318af7, elle a de nouveaux commits (vitres cassables d78434b, VITRE_BRISEE 8e9f069, fiches…). La prochaine mise à jour de `main` demande donc une nouvelle compilation et toute la suite (§5).
- **Dossier partagé** `D:\Hot Point\HotPoint`. Son `HEAD` est sur `agent/claude/T02u-glisse-turbo` (la conduite) : jamais de checkout, reset, stash ni worktree. Sur le disque, une modification de la conduite n'est pas enregistrée (`Source/HotPoint/Vehicles/Voiture/HotPointVoitureDVK.cpp`, `Data/VoitureDVK.csv`, la nitro) : ce n'est pas à nous, ne la touche pas.
- **Toutes les sessions sont en pause.**

## 3. Les 17 sessions (identifiants pour SendMessage)

| Nom | Id | Fiche |
|---|---|---|
| carte-tm3 | local_7a389826-01fa-4d0b-b327-e8302b3d39f5 | TM3-ville-neuve |
| interieurs | local_2fca6804-50e1-4259-b90b-76c2616d22c7 | TM3i |
| casse-objets | local_a7541a96-84dd-48cf-90c9-13743fef523d | TM3e |
| pnj-civils | local_949e9b6a-ed16-43db-8320-a87c9f52ee1d | TM2 |
| personnages-joueurs | local_b0a2ad29-8be0-4ef0-9246-10ab879785a2 | TP1 |
| fouille | local_3abb4078-53e6-4cb1-a193-8f3af9fe04c3 | T06a |
| argent-sac | local_8660746f-9fef-4d2e-bc91-7c01c9170f08 | T06s |
| piste | local_ed34f4ab-5367-4e86-bfae-2ca5a5a74128 | T04b |
| arrestation | local_94ac2738-32cd-462d-9fcd-2e8a86387b1f | T08a |
| commissariat | local_bc537f48-b984-4889-8d3e-f406b450359f | T08c |
| commerces | local_f7fb2bc5-9433-4054-9368-b2b35fcd8e0a | T06c |
| distributeurs | local_92c75059-e55c-44b4-8ab5-bf77cec1a212 | T06d |
| banque | local_07bf8d77-4dbe-4f32-a617-7ad9e2d44cbc | TB1 |
| ia-du-jeu | local_d572aa61-d99c-4908-928e-3d3796047bde | TIA |
| voitures-3d | local_5b996623-de9a-4132-a787-06197640c990 | TC1 |
| documents | local_2321319b-4245-493a-802b-594dde515134 | règles et licences |
| ressources | local_6eb3980a-fa20-46e3-838d-246c75a71395 | assets, Fab, payants |

- **Limites de la messagerie** :
  - environ **10 messages vers les sessions par message du créateur** ;
  - les sessions ne peuvent plus s'écrire entre elles tant que le créateur n'a pas écrit lui-même dans leur fenêtre. Elles laissent alors leurs messages dans les **notes partagées** : `C:\Users\Ahramd\AppData\Local\Claude-Data\claude_pzs8sxrjxfjjc\side-session-notes\local_3e99d668-fca9-4762-b316-31885720f50b\`. Toi, tu relaies.
- **Ces sessions ont été lancées par l'ancienne coordinatrice** : elles n'apparaîtront pas dans ta « famille » (`list_sessions` avec `linked` ne les montre pas). Envoie-leur tes messages avec leur id (`SendMessage`, `to` = l'id).

## 4. Tours d'Unreal

- **Règles** :
  - un seul Unreal, une seule compilation à la fois ;
  - chaque session demande son tour, tu dis « c'est ton tour », elle prévient à la fin ;
  - lancement par `Tools/ville_neuve/lancer_unreal.py` (il refuse si un Unreal ou une compilation tourne) ;
  - compilation avec `-DisableAdaptiveUnity` ;
  - si ça casse dans les fichiers d'une autre session, la session ne corrige rien chez l'autre et te donne la ligne.
- **Vérifier si c'est libre** :
  `Get-CimInstance Win32_Process | ? { $_.Name -like "UnrealEditor*" -or ($_.Name -eq "dotnet.exe" -and $_.CommandLine -match "UnrealBuildTool") }`
- **File au 08/11** :
  - arrestation : essai réseau de l'escalade, environ 10 min (le serveur ne reçoit pas le saut de l'invité) ;
  - casse : relancer HotPoint.TM3.Vitres.Reseau ;
  - personnages-joueurs : effacer le nom d'une vraie société sur l'écusson de la chemise de police ;
  - fouille : lot 2b, quand elle le demande ;
  - voitures-3d : première voiture.

## 5. Mettre `main` à jour (après chaque grosse série de lots)

1. Unreal libre. Comparer le disque à la branche, avec un index temporaire :
   `GIT_INDEX_FILE=/tmp/i git read-tree agent/claude/TM3-ville-neuve; GIT_INDEX_FILE=/tmp/i git diff --stat -- Source Config Plugins Data`
   Seul écart permis : la nitro de la conduite.
2. Compiler (PowerShell) :
   `& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development "-Project=D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex -NoHotReloadFromIDE -DisableAdaptiveUnity`
3. Toute la suite (environ 55 min, en arrière-plan) :
   `.\Tools\lancer_tests.ps1 -Filtre "HotPoint" -Dossier "Saved\Claude\Fusion_main_4"`
   Bilan : compter `Result={Success}` et `Result={Fail}` dans `tests.log`.
4. **Chaque rouge nouveau** :
   - relance-le seul, sur une machine calme ;
   - s'il reste rouge, la session propriétaire de l'essai cherche la cause pendant un tour d'Unreal.
   - Ne mets `main` à jour que si tous les rouges sont connus ou expliqués.
5. Mettre à jour sans forcer :
   - `git push origin agent/claude/TM3-ville-neuve:main`, après avoir vérifié `git merge-base --is-ancestor origin/main agent/claude/TM3-ville-neuve` ;
   - puis `git update-ref refs/heads/main origin/main` ;
   - puis une ligne dans `_JOURNAL_TM3.md`.
6. **Si le QG a poussé sur `main` entre-temps**, il faut le fusionner dans TM3 sans toucher au dossier partagé :
   - `git merge-tree --write-tree TM3 origin/main` ;
   - conflits résolus dans un index temporaire, puis `commit-tree` avec deux parents, puis `update-ref` avec l'ancienne valeur ;
   - recopier sur le disque les fichiers que la fusion a changés (s'ils n'avaient pas de changement local) ;
   - exemple réussi : commit d7c74dae du 07/11.

## 6. Enregistrer tes fichiers

- `python -I Tools/ville_neuve/enregistrer.py "message en français" --seulement=chemin1,chemin2 --pousser`
- Un chemin doit être dans `CHEMINS`, en tête du fichier. Pour en ajouter un : modifie la liste, puis lance `python -I Tools/ville_neuve/test_outils.py`.
- Erreurs passagères, à réessayer après 3 à 5 s :
  - « index-tm3.lock exists » : une autre session enregistre en même temps ;
  - `OSError Errno 22` en écrivant un fichier : un autre programme le lit.
- Piège : l'outil Bash change `\\` en `\` dans les textes. Pour les textes avec des barres obliques inverses, écris un script Python avec l'outil Write.

## 7. À faire en premier

1. **Nouveaux assets** dans `D:\Hot Point\Assette\DEMANDE\suite demande` (posés le 08/11). On les utilise comme les packs du 07/11. Ne touche ni aux `.rar` ni aux `.url`.

   | Pack | Taille | Dossier racine probable | Sessions |
   |---|---|---|---|
   | Crime_Scene_Assets_4.26 | 1,5 Go | `Crime_Scenes` | commerces (ruban, scène de crime S9), commissariat (scellés), piste |
   | Injured_and_Revive_Animation_Pack | 30 Mo | `IRAP` | arrestation (relevé, dose de relevage), personnages-joueurs, pnj-civils (touché, à terre) |
   | crash-&-smash soundbits | 432 Mo | `Crash_and_Smash-Designed` | casse-objets (sons de choc par matière), voitures-3d |
   | interaction-sound-effects-700 | 306 Mo | `Interact_Sound_Effects` | fouille, distributeurs, commerces, banque, commissariat (portes, tiroirs, bips) |
   | lo_backpacks_duffle_bags_and_handbag | 327 Mo | `YI_Luggage` | argent-sac (sac de butin), pnj-civils (sac à main), personnages-joueurs |

   Pour chaque pack :
   - vérifie le dossier racine qui contient les `.uasset`, et qu'aucun nom n'existe déjà dans `Content/` ;
   - copie-le avec `robocopy /E` (le code 1 veut dire « copié ») ;
   - ajoute-le à `.gitignore`, comme les autres packs ;
   - fais trier `DEMANDES-ASSETS.txt` (bureau) par la session ressources ;
   - préviens les sessions concernées, en une ligne chacune.

   Exemple de note pour les sessions : partie « Nouveautés du 07/11 » de `SESSIONS-SYSTEME.md`.
2. **Pour Ibrahim, par le créateur** (rappelle-lui en une ligne) :
   - la fin de `L0-relecture-07-11.md` (notes partagées) ;
   - la police IA doit pouvoir entrer dans les bâtiments (portes, escaliers, pièces ; demande D16 des intérieurs) ;
   - une balle qui traverse le verre (vitres) ;
   - quand un joueur rampe, seul le bas de son corps peut être touché (demande de l'arrestation).
3. **La conduite** (sa propre session, qui n'est pas dans la liste) doit corriger le seuil de T02t.Reseau et de T02p.Reseau : prendre la plus longue des deux dernières images.

## 8. En attente du créateur (ne pas lui reposer en boucle)

- **IA du jeu** : la mesure réelle (environ 0,45 €) attend qu'il installe le kit et mette le crédit et la clé.
- **Ressources** : des achats proposés (89,85 € HT).
- **Carte** : ses notes de beauté et de casse, sur 20.
- **Personnages-joueurs** : son essai à 2 de l'écran de création.
- **Hébergement des serveurs** : le compte et le paiement seront à lui au premier essai en ligne (`TASKS/JEU-serveurs.md`).
- **`L_Ville`** : on la garde tant qu'il n'a pas choisi la ville neuve (décision 1 = B). Les anciens circuits sont dans `D:\Hot Point\HorsProjet\Anciennes_cartes_0711`, et il peut les supprimer.

## 9. Outils utiles

- **ChatGPT (Codex)**, pour les longues recherches web et économiser les tokens :
  `codex --search exec -m gpt-6-luna -c 'model_reasoning_effort="high"' -s read-only --skip-git-repo-check -C <dossier vide> -o <fichier.md> "consigne"`
  Le modèle `gpt-6-astra` est refusé avec son compte. On retrouve `codex.exe` avec `Get-Process codex`. Ne jamais donner à Codex les dossiers d'assets du créateur.
- **Plan de la ville neuve en schéma** : `python -I Tools/ville_neuve/plan.py` écrit `Saved/Claude/TM3/plan.svg`.
- **Workflow et agents** : pour lire de gros journaux ou faire des corrections en parallèle (exemple : le diagnostic des 3 rouges du 07/11). Garde-les petits, car le créateur veut économiser.
