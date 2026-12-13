# Migration de POINT CHAUD vers Unreal Engine 5.9 — plan pour Claude Code

> **Pour Claude Code** : exécute ce plan tâche par tâche (superpowers:executing-plans), de façon autonome. Coche chaque case quand elle est vraie. Lis d'abord `Docs/Migration-5.9/AUDIT-UE-5.9.md` (le « pourquoi » et les sources Epic).

**But** : faire tourner le jeu en 5.9, aussi vert qu'en 5.8, puis profiter des nouveaux outils IA.
**Méthode** : Git est le filet de sécurité (tag `avant-5.9`), pas une copie du projet. Petites étapes, une famille d'erreurs à la fois.
**Pile** : Unreal 5.9 (`C:\Program Files\Epic Games\UE_5.9\`), C++ d'abord, Blueprints en complément, outils par MCP.

## Contraintes globales

- Branche : le dossier `D:\Hot Point\HotPoint` suit `agent/claude/TM3-ville-neuve` (la branche d'intégration ; `main` est en retard). Le moteur 5.8 n'existe plus sur le PC, donc **aucune autre session ne peut compiler** : migre seul, les autres sessions attendent. Enregistre par `python -I -B Tools/enregistrer.py "message" <fichiers> --pousser` (règles de `CLAUDE.md`).
- **Garde-fous d'Ahrmad** : aucune dépense, abonnement, achat ni compte sans son « oui » écrit ; dépôt privé, aucun secret ; rien d'effacé hors de Git sans son accord (quarantaine) ; jamais de `push --force` sur `main`. Ses assets : on les intègre, on ne cherche pas leur provenance.
- **Quota LFS de GitHub dépassé** (journal du 29/11) : **ne jamais resauvegarder le contenu en masse** (ni « Resave All », ni ouverture-sauvegarde en boucle). Un `.uasset` ou `.umap` ne se sauve que si on le modifie vraiment, après `git lfs lock`. Les `.uasset` nouveaux restent en local tant que le quota n'est pas rétabli.
- **Réparer, jamais désactiver** : ni plugin retiré du `.uproject`, ni code mis en commentaire, ni seuil d'essai changé pour passer au vert. Une vraie impossibilité : preuve dans le rapport, puis demande.
- Une classe ou fonction Unreal se vérifie dans les en-têtes **5.9** (`C:\Program Files\Epic Games\UE_5.9\Engine\`), chemin cité.
- Le serveur MCP reste sur la **boucle locale**, port **18765**.
- Skills obligatoires de `CLAUDE.md` (3 au plus, ouverts en entier) ; un skill propre à « 5.8 » se relit avec méfiance et se corrige si la 5.9 diffère.
- Avant Unreal ou compilation : la file `D:\Hot Point\HorsProjet\FILE-UNREAL.md`.
- « Fait » = essai vert **et** preuve regardée (capture ou journal). Dire ce qui n'est pas vérifié.
- Parler peu : 3 lignes à Ahrmad, toujours terminées par « Ce que vous devez faire ».

## Quand s'arrêter pour Ahrmad (sinon, continuer sans demander)

Dépense ou compte · installation d'un outil manquant sur son PC · quota LFS · note sur 20 d'une sensation · lecture de la nouvelle EULA · deux approches différentes échouées sur un même blocage (écrire le blocage dans le journal, puis demander).

## Points de vigilance (les cinq plus probables)

1. **Resauvegarde massive** → quota LFS explosé. Test : `git status --short | grep -E "\.(uasset|umap)$"` vide après chaque ouverture de l'éditeur.
2. **Vert truqué** : un essai « vert » parce qu'il ne tourne plus. Test : le nombre d'essais lancés reste égal à l'avant (287 repérés dans `Source/`).
3. **Client et serveur de versions différentes** : le format réseau de Mover change en 5.9. Test : tout essai réseau utilise le même binaire des deux côtés.
4. **Rendu qui change sans erreur** (Lumen, Substrate, tracé d'ombres). Test : trois vues fixes comparées à des captures d'avant.
5. **Outils qui visent un dossier `UE_5.8` inexistant** et échouent en silence. Test : `git grep -n "UE_5\.8" -- Tools Plugins Config` ne renvoie rien.

---

### Tâche 0 — Point de départ

- [ ] Lire `CLAUDE.md`, `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, `Docs/Migration-5.9/AUDIT-UE-5.9.md`.
- [ ] `git status` propre (sinon : enregistrer d'abord le travail en cours de chaque session), `git log -1` sur `agent/claude/TM3-ville-neuve`, aucun Unreal ouvert.
- [ ] Poser le repère : `git tag avant-5.9` puis `git push origin avant-5.9` (retour arrière : `git show avant-5.9:<fichier>`).
- [ ] Noter dans le journal : liste des essais verts connus (journal du 10/12 : TL1, TR1, T06a, réseau perte, menottes, agonie, réanimation) = la référence de comparaison.
- [ ] Lire `D:\Hot Point\HotPoint_B` (copie de l'atelier B) : `EngineAssociation`, branche. Ne pas la migrer ; la signaler dans le rapport.

### Tâche 1 — Outils de compilation

- [ ] Vérifier l'installation : `C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe` existe.
- [ ] Vérifier Visual Studio : `vswhere -latest -products * -property displayName,catalog_productDisplayVersion`. Attendu : **VS 2026 (conseillé)** ou **VS 2022 17.14 au moins** ; MSVC 14.38 au moins (14.50 conseillé) ; Windows SDK 10.0.26100.0 (22621 au moins) ; .NET 10 pour VS 2026.
- [ ] Comparer `.vsconfig` (racine du dépôt) aux composants demandés par la 5.9 ; l'ajuster.
- [ ] Un outil manque → **arrêt** : dire à Ahrmad exactement quoi installer (Visual Studio Community est gratuit).

### Tâche 2 — Basculer le projet

- [ ] `HotPoint.uproject` : `"EngineAssociation": "5.9"`.
- [ ] `Plugins/NarrativePro/NarrativePro.uplugin` : `"EngineVersion": "5.9.0"`.
- [ ] Remplacer `UE_5.8` par `UE_5.9` dans les 19 fichiers de `Tools/` (liste : `git grep -l "UE_5\.8" -- Tools`). Vérifier : `git grep -n "UE_5\.8" -- Tools Plugins Config` ne renvoie rien.
- [ ] `Source/HotPoint.Target.cs` et `HotPointEditor.Target.cs` : laisser `V7` et `Unreal5_8` pour la première compilation, **puis** régler `DefaultBuildSettings` et `IncludeOrderVersion` d'après les avertissements `[Upgrade]` et les énumérations de `Engine\Source\Programs\UnrealBuildTool\Configuration\TargetRules.cs`. **Ne pas deviner** les valeurs.
- [ ] Commit : « Migration 5.9 : association du moteur et chemins des outils ».

### Tâche 3 — Compiler

- [ ] Éditeur fermé : `"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" HotPointEditor Win64 Development "D:\Hot Point\HotPoint\HotPoint.uproject" -WaitMutex`, sortie dans `Saved/Claude/Migration59/build_editeur.log`.
- [ ] Corriger **une famille d'erreurs à la fois**, un commit par famille. Pistes citées par Epic : `TEnumAsByte` (nos usages sont des enums non scopés : sans danger), GAS (`HasReceivedEffectWithPredictedKey` renommé), Mover dans NarrativePro (`Plugins/NarrativePro/Source/NarrativeArsenal/Public/UnrealFramework/NarrativeCharacter.h` le cite), Chaos dans DriftVehicleKit (collisions de maillage), Mutable, `TIsArray`. NarrativePro est livré avec ses sources : on le corrige chez nous.
- [ ] Puis la cible jeu : `HotPoint Win64 Development`, même méthode.
- [ ] Sauver la liste des avertissements de dépréciation dans `Saved/Claude/Migration59/avertissements.txt` ; corriger ceux qui annoncent un retrait.
- **Terminé quand** : les deux cibles compilent sans erreur.

### Tâche 4 — Éditeur, contenu et MCP

- [ ] Lancer l'éditeur : `UnrealEditor.exe "D:\Hot Point\HotPoint\HotPoint.uproject" -ModelContextProtocolPort=18765` (ou « Editor Preferences > Agentic Workflows > Model Context Protocol > Server Port Number »). Si l'éditeur propose de convertir, **convertir sur place** (pas de copie : Git et le tag suffisent).
- [ ] Ne rien sauvegarder. Lire `Saved/Logs/HotPoint.log` : erreurs de chargement, plugins non chargés, shaders, `LogLinker`. Tout lister dans `Saved/Claude/Migration59/ouverture.md`.
- [ ] Vérifier le vide : `git status --short | grep -E "\.(uasset|umap)$"`. Si des fichiers apparaissent, les restaurer **un par un** (`git restore <fichier>`), jamais le dossier.
- [ ] MCP : dans l'éditeur, `ModelContextProtocol.GenerateClientConfig ClaudeCode` écrit `.mcp.json` (fichier ignoré par Git) ; y remettre le port **18765** et le nom `unreal-mcp` (les outils s'appellent `mcp__unreal-mcp__*`). Vérifier qu'un appel répond.
- [ ] Par `execute_python` : afficher la version du moteur et celle de Python (attendu : 5.9 et 3.13).
- [ ] Lister les boîtes à outils disponibles (`list_toolsets`) dans `Saved/Claude/Migration59/toolsets.md`.

### Tâche 5 — Paquets tiers et pack du joueur

- [ ] NarrativePro : se charge ; Mover et NetworkPrediction (Experimental) se chargent ; ses essais s'il en a.
- [ ] Pack du joueur RPG_Engine (Blueprints) : par MCP, compiler tous ses Blueprints sans les sauvegarder (`unreal.BlueprintEditorLibrary.compile_blueprint`, ou l'équivalent trouvé dans les en-têtes 5.9) ; lister les échecs. Essayer à la main un tour : marche, saut, arme, inventaire, menus.
- [ ] Packs ignorés par Git (`Modular_Police`, `Soldier_03`, `InfimaGames`, `More Assets`) : charger, lister les erreurs. Un pack qui ne se charge pas : demander à Ahrmad s'il a une **version 5.9** dans sa bibliothèque ; ne pas chercher d'où il vient.
- [ ] Mutable et HairStrandsMutable se chargent.

### Tâche 6 — Essais automatiques

- [ ] Tout lancer : `Tools/lancer_tests.ps1 -Filtre "HotPoint" -Dossier "Saved\Claude\Migration59\tout"`, puis les essais réseau (`HotPoint.T02`, `Tools/reseau/jouer_a_2_simule.ps1`).
- [ ] Comparer à la référence de la tâche 0 : un essai passé de vert à rouge est une **régression 5.9** jusqu'à preuve du contraire. Chercher la cause (journal, en-têtes 5.9) avant de corriger.
- [ ] Le nombre d'essais lancés ne baisse pas (point de vigilance 2).
- **Terminé quand** : autant d'essais verts qu'avant, rouges expliqués un par un dans le journal.

### Tâche 7 — Scripts Python de `Tools/`

- [ ] Lister ceux que lance Unreal : `git grep -l "ExecutePythonScript\|lancer_unreal" -- Tools`.
- [ ] Lancer `Tools/ville_neuve/test_outils.py` et un essai court par famille (ville neuve, façades, intérieurs, commissariat, personnages, effets) sous Python 3.13. Corriger ce qui casse.

### Tâche 8 — Rendu et performance

- [ ] Journal d'ouverture : avertissements Lumen, MegaLights, Substrate, shaders. Si un réglage a été retiré, utiliser son remplaçant de la 5.9 (jamais l'ancien).
- [ ] Trois vues fixes de la ville (rue témoin, port, intérieur du commissariat) : captures avec l'éditeur, comparées aux dernières captures de `Saved/Claude/` ou de `Docs/Style/`.
- [ ] Mesure de 60 s à ces trois endroits par la boîte à outils de performance et Insights : images par seconde, temps GPU, mémoire vidéo ; comparer aux budgets de `STYLE.md` §10.
- [ ] Envoyer à Ahrmad les captures avec la question : « même rendu qu'avant ? note sur 20 ».

### Tâche 9 — Jeu à deux et version jouable

- [ ] `Tools/reseau/fabriquer_version_jouable.ps1` puis le jeu à 2 joueurs simulés, **même binaire** des deux côtés.
- [ ] Préparer pour Ahrmad l'essai à 2 PC dès qu'Ibrahim est en 5.9 (message de la tâche 10).

### Tâche 10 — Intégration et Ibrahim

- [ ] Tout enregistré et poussé sur `agent/claude/TM3-ville-neuve` ; `main` avance sur ce palier vert (sans force).
- [ ] Écrire dans le journal et dire à Ahrmad de passer à Ibrahim : installer UE 5.9, `git pull`, ouvrir le projet **sans rien sauvegarder**, mêmes versions de Visual Studio. Un `.uasset` sauvé en 5.9 ne s'ouvre plus en 5.8 : Ibrahim migre le jour même.
- [ ] Signaler la copie `HotPoint_B` (tâche 0).

### Tâche 11 — Mettre à jour les documents du dépôt

- [ ] Remplacer toute mention du moteur 5.8 : `git grep -n "5\.8" -- "*.md"` (hors archives) ; `CLAUDE.md` (chemin des en-têtes, mention MCP 18765), `AGENTS.md` §9, `ARCHITECTURE.md` §1 et §5 (ligne « Moteur »), `STYLE.md`, `PRODUCTION.md`.
- [ ] Alléger : `AGENTS.md`, `PROCEDURE.md` remplacés par les versions allégées de `Docs/Migration-5.9/` si Ahrmad les valide (elles sont dans le Project claude.ai) ; l'ancien texte reste lisible par `git show avant-5.9:AGENTS.md`.
- [ ] `GAME_DESIGN.md` (146 Ko) : découpage **sans perte** par section (`## n.`) dans `Docs/Regles/GD-nn-titre.md` (un petit script ; vérifier que la concaténation redonne l'original), puis remplacer `GAME_DESIGN.md` par un résumé qui renvoie à ces fichiers. Garder les numéros de section : les fiches y renvoient (`git grep -n "GAME_DESIGN.md" -- Source Data Tools TASKS`).
- [ ] `TASKS/` : garder les fiches actives de `_INDEX.md` ; `git rm` des fiches terminées ou remplacées (l'historique et le tag les gardent) après avoir reporté dans `GAME_DESIGN.md` ou `ARCHITECTURE.md` toute décision encore valable qu'elles seules contiennent. `_JOURNAL.md` : une page.
- [ ] Mettre à jour `TASKS/PROMPT-CHEF.md` pour la 5.9.

### Tâche 12 — Essayer les nouveautés IA (après tout vert, une à la fois)

Chaque essai : une petite vraie tâche, mesure du gain, rapport en 3 lignes. Rien de payant ni de compte sans le « oui » d'Ahrmad.

- [ ] Boîte à outils **Python** (`execute_python`, outils écrits par nous).
- [ ] **Performance** et **Insights** par MCP (pour les budgets de `STYLE.md` §10).
- [ ] Boîtes à outils **interface** (UMG, MVVM, Common UI) pour les menus.
- [ ] **Navigation** et **World Partition** pour la ville.
- [ ] Gestes d'arrestation : comparer **Guided Animation** et le choix Mixamo en attente.
- [ ] À ne pas adopter sans demande d'Ahrmad : Unreal Assistant (fait doublon), Canvas (clés payantes), Fab Agent (achats), Lore.

### Tâche 13 — Rapport

- [ ] 10 lignes : fait, preuve (essais, captures), reste, risques, usage consommé. Séparer faits vérifiés et hypothèses. Finir par « Ce que vous devez faire ».

---

## Prompt à coller dans Claude Code

> Lis `Docs/Migration-5.9/MIGRATION-5.9.md` et `Docs/Migration-5.9/AUDIT-UE-5.9.md` (branche `agent/claude/T-migration-5.9` : fais `git fetch` puis lis-les avec `Docs/Migration-5.9/MIGRATION-5.9.md`, sans changer de branche dans le dossier partagé). Exécute le plan de la tâche 0 à la tâche 13, seul, en respectant `CLAUDE.md`. Arrête-toi seulement dans les cas de la section « Quand s'arrêter ». Parle peu : trois lignes, puis « Ce que vous devez faire ».
