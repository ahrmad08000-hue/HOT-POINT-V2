# Migration 5.9 — Tâche 6 : essais automatiques (12/12)

Skills utilisés : ue-testing-debugging (un essai qui lit une cible d'image doit vérifier que la ressource existe sous -NullRHI : `HotPointS13ReseauTest.cpp:1659`).

## 1. Tous les essais `HotPoint` (UnrealEditor-Cmd, -NullRHI)

- 1er passage : **plantage** au bout de 145 s dans `HotPoint.S13.Armurerie` (photos). Cause : en 5.9, sans rendu, `GameThread_GetRenderTargetResource()` est nul et `FImageUtils::GetRenderTargetImage` le lit sans le vérifier (`Engine/Private/ImageUtils.cpp:455` puis `:567`). Correction : l'essai saute la photo si la ressource manque (comme en 5.8). Compilé (48 s).
- 2e passage : **373 essais en 41 min, 368 verts, 5 rouges** (`Saved/Claude/Migration59/tout/`). Référence 5.8 reconstruite d'après les rapports d'avant le 11/12, 20 h : 364 essais connus (`reference_58.json`).
- Absents par rapport à la 5.8 : `T02p.Ville.*`, `T02p.Poursuite.*`, `T02p.Choc`, `T02z.Ville.*` (retirés avec l'ancienne ville le 06/12), `T05c.Arsenal`, `TS16.PionDuPack` (retirés avant), `Atelier.*` (hors filtre). Aucun essai perdu à cause de la 5.9. 24 essais nouveaux depuis.

| Rouge | Cause | 5.9 ? |
|---|---|---|
| `S13.Charge14` | budget de temps (0,405 ms pour 0,30) pendant le passage complet ; **vert seul** | non (charge du PC) |
| `TP1.Donnees.Armes` | déjà rouge en 5.8 (14/11) | non |
| `TSA.Calcul`, `TSA.Donnees` | cherchent le quartier VILLAGE et le repère CITY_STADE, absents de `Data/VilleNeuve` depuis le nouveau plan de ville (06-07/12) ; derniers verts le 11/11 | non (essais à mettre à jour) |
| `TM3.Vitres.Reseau` | « boîte du lampadaire ABSENTE » chez l'invité : sa position locale est à 12-19 m de celle du serveur après le déplacement d'office de l'essai ; dernier vert connu le 08/11, sans la partie « lampadaire » ajoutée ensuite | **inconnu, à diagnostiquer** |

## 2. Réseau : serveur dédié + 2 clients, 100 ms et 1 % de pertes, port 17777

| Essai | Résultat |
|---|---|
| perte (`-ExtraServeur "HotPoint.Vies.VoleurEssai 4"`) | **VERT** (`bilan_perte.py M59b_perte`) |
| menottes (idem) | **VERT** |
| agonie = unevie (`AgonieS 8, VoleurEssai 4`) | **VERT** |
| réanimation | **VERT** |
| aterre | rouge sur « retour après la mort » seulement : l'essai finit 13 s après la mort, l'écran de retour du voleur (09/12) dure 10 à 20 s ; dernier vert le 03/12, avant cet écran | non (essai à rallonger) |

Le premier passage réseau sans `VoleurEssai 4` était rouge : erreur de commande (règle des vies du 10/12), pas de la 5.9.

## 3. Plantage d'un client (vu une fois, essai aterre, 17:02)

`EXCEPTION_ACCESS_VIOLATION` dans `FTViewTarget::CheckViewTarget` ← `APlayerCameraManager::GetViewTargetPawn` ← `APawn::GetViewRotation` ← `FPoseSearchTrajectoryData::UpdateData` (`PoseSearchTrajectoryLibrary.cpp:101`), sur une tâche d'animation en parallèle.
- `ABP_SandboxCharacter` (RPG_Engine) appelle `PoseSearchGenerateTrajectory` (ancien nom, redirigé en 5.9 vers `PoseSearchGenerateTransformTrajectory`) dans sa mise à jour « thread safe ».
- Pour un personnage d'un autre joueur (sans contrôleur chez ce client), `GetViewRotation` parcourt les contrôleurs et appelle `GetViewTargetPawn`, qui **écrit** dans la caméra (`PlayerCameraManager.cpp:279`, `:1540`) depuis la tâche de fond : course avec le fil du jeu.
- Non reproduit au 2e passage. Risque réel en partie (tout client qui voit un autre joueur).
- Correction proposée : décocher « Use Multi Threaded Animation Update » sur `ABP_SandboxCharacter` (copie de secours d'abord), puis essais réseau. Coût : la mise à jour Blueprint de l'animation repasse sur le fil du jeu (à mesurer à 14 joueurs).

## Pas vérifié
- Tour du joueur à la main et Mutable en jeu (tâche 5) ; le `tir` réseau n'a pas de bilan automatique (2 joueurs reçus, fini sans erreur).

## 4. Correction du plantage (12/12, 19 h)

Skills utilisés : ue-animation-system (règle : jamais toucher l'acteur depuis `NativeThreadSafeUpdateAnimation`, faire ce travail sur le fil du jeu).
- Copie de secours : `D:\Hot Point\HorsProjet\secours_abp_1212\ABP_SandboxCharacter.uasset`.
- Par le MCP : `ABP_SandboxCharacter.bUseMultiThreadedAnimationUpdate = False`, compilé (BS_UP_TO_DATE), enregistré. Le compilateur recopie le réglage dans l'instance (`AnimBlueprintCompiler.cpp:1027`) ; `AnimInstance.cpp:1103` n'envoie plus la mise à jour sur une tâche de fond.
- Réseau après correction (100 ms, 1 %) : perte VERT, agonie (unevie) VERT, aterre ×2 sans plantage (rouge seulement sur le retour, essai trop court, connu) ; 0 nouveau plantage.
- Coût mesuré, banc 3 joueurs (mémoire du PC), même banc avec `a.ForceParallelAnimUpdate 1` (ancien comportement) puis sans : serveur 13,33 → 13,15 ms par image, client 1 : 55 → 55 images/s. Aucun coût visible. Non mesuré à 14 joueurs.
- RPG_Engine est hors Git : fichier à passer à Ibrahim avec les 5 Blueprints Mutable de la tâche 5.
