# T02t — Turbo à l'écran, et voiture en réseau sans retard

| Champ | Valeur |
| --- | --- |
| Statut | code terminé le 02/11 ; **essai du créateur attendu** (turbo à l'écran ; le réseau se juge à 2 PC, T09a) ; demandé par le créateur le 02/11 « avant mon essai » |
| Agent | Claude Code d'Ahrmad, session conduite |
| Modèle | Opus 5.5 |
| Réseau | le serveur décide toujours ; le joueur prédit seulement sa propre voiture et se recale sur le serveur ; essais réseau `HotPoint.T02p.Reseau`, `HotPoint.T02z.Reseau`, `HotPoint.T02t.*` |
| Branche | `agent/claude/T02t-turbo-reseau` (partie de `agent/claude/T02s-plugin-package`, `784f61c`) |
| Dépend de | T02s (code), T02p (conduite et essai réseau) |
| Budget prévu | une session |

## Objectif

1. **Turbo** : quand le turbo pousse, celui qui conduit le sent à l'écran, dans toutes les vues (20/20, C, K) : un tremblement fin de la caméra et des lignes de vitesse du centre vers les bords, qui apparaissent vite et s'éteignent plus lentement. Les deux peuvent être coupés dans `Data/Effets.csv`.
2. **Réseau** : le joueur invité ne sent plus le retard d'environ 0,15 s : sa voiture répond tout de suite à ses touches, et le serveur garde le dernier mot (il recale la voiture s'il voit autre chose).

## Messages du créateur (02/11)

- « Avant mon essai, il y a des améliorations à faire comme le turbo dans ce dossier » : `D:\ingenering\PACK_CONDUITE\CORRECTIFS_2026-11-02\nitro_camera\LISEZMOI.md`. Puis : « Fais toutes les améliorations possibles selon le dossier […] s'il manque encore quelque chose, je peux te le fournir. »
- « Corrige au passage le multijoueur. Voici un exemple, soit tu l'améliores, soit tu t'en inspires » : `…\CORRECTIFS_2026-11-02\MULTIJOUEUR\LISEZMOI.md` ; « donne une note actuelle, donne une note après modification ».

## Ce que disent les deux dossiers, et ce qu'on en prend

**Turbo** (`nitro_camera\LISEZMOI.md`) :
- tremblement : bruit de Perlin ; côté et haut-bas 1 cm à 35 Hz (« supposé » par le dossier) ; tangage et lacet 0,1° à 25 Hz ; pas d'avant-arrière, pas de roulis, pas de champ de vision ; entrée 0,1 s, sortie 0,5 s ;
- lignes de vitesse : dégradé radial, lignes du centre vers les bords, animées ; chiffres inconnus (« à régler à l'œil ») ;
- courbes : montée de 0,2 à 1 en 0,2 s, descente de 1 à 0 en 0,6 s (déjà dans `Effets.csv` : `turbo_effet_depart`, `turbo_montee_s`, `turbo_retombee_s`) ;
- une option pour couper l'effet.

Pris : ces chiffres comme valeurs de départ dans `Data/Effets.csv`. Les lignes sont dessinées par notre code (Slate), sans matériau ni fichier du dossier `brut\`.

**Multijoueur** (`MULTIJOUEUR\LISEZMOI.md`) : dans ce jeu, chaque voiture est calculée chez son joueur, et les autres machines la recalent vers l'état reçu (extrapolation ≤ 0,25 s) ; les voitures lointaines sont simplifiées. Pris : l'idée de calculer sa propre voiture chez soi et de la recaler. Pas pris : « le joueur décide » (chez nous, le serveur décide), leurs chiffres de recalage (autre modèle).

## Note actuelle du multijoueur de la voiture (02/11, avant) : 10/20

- Bien : le serveur décide de tout (conduite, chocs, moteur cassé, score) ; à 2 joueurs avec 50 ms par sens et 1 % de pertes, aucune téléportation, plus grand saut 46 cm (`HotPoint.T02p.Reseau`) ; 15 voitures roulent ensemble (`HotPoint.T02q.Reseau`).
- Mal : l'invité voit sa voiture répondre un aller-retour après ses touches (≈ 0,1 à 0,15 s), plus jusqu'à 33 ms d'attente avant l'envoi des touches (30 envois par seconde) ; en roulant, sa voiture est jusqu'à 3,25 m derrière celle du serveur ; jamais essayé sur 2 vrais PC ; coût de 15 voitures non mesuré.

## Plan

1. Turbo : `UHotPointTurboEcran` (modificateur de caméra, priorité 132, après les vues C et K) : tremblement et lignes, pour la voiture conduite sur cette machine ; colonnes ajoutées à `Data/Effets.csv` ; essais `HotPoint.T02t.Turbo.*`.
2. Réseau : touches datées du numéro de pas de physique du serveur (horloge du moteur, `APlayerController::GetPhysicsTimestamp`), envoyées à chaque image ; le serveur les applique au pas prévu. La voiture du joueur invité fait le pas complet chez lui avec ses touches, garde l'historique de ses pas et, à chaque état reçu du serveur, se recale de l'écart mesuré au même pas. Interrupteur `prediction_locale` dans `Data/ConduitePoursuite.csv`… ou un réglage commun (choisi pendant le travail, écrit ici).
3. Mesures avant / après dans l'essai réseau : temps entre l'appui et la réponse chez l'invité, écart au même pas, plus grand saut d'une image.

## Résultats

- **Turbo (commit `b6a3711`)** : `UHotPointTurboEcran` (`Source/HotPoint/Vehicles/Effets/HotPointTurboEcran.*`), posé par `AHotPointControleurJoueur::BeginPlay` ; 13 colonnes ajoutées à `Data/Effets.csv` (`turbo_ecran`, `turbo_tremblement_*`, `turbo_lignes_*`). Essais `HotPoint.T02t.Turbo.Reglages / Courbes / Tremblement / Lignes` (sans monde) et `HotPoint.T02t.Turbo.Ecran` (le joueur au volant, turbo 1 s puis touche relâchée 1 s) : tous verts. Mesures : tremblement au plus 1,000 cm et 0,100° sur 4 s (côté 47,5 changements de signe par seconde, tangage 11,5) ; en jeu : tremblement et lignes pleins (48 lignes) après 1 s de turbo, 0,87 cm et 0,088° au plus, ni avant-arrière ni roulis, lignes posées à l'écran ; 1 s après la touche relâchée : plus rien. Cassé exprès (`turbo_ecran` = 0) : `T02t.Turbo.Ecran` rouge (4 vérifications), puis CSV remis.
- **Ressources du dossier `nitro_camera`** : le `LISEZMOI.md` est la source des chiffres ; les fichiers de `brut\` (`.uasset` + `.uexp` cuisinés, sortis de l'archive du jeu d'origine) ne sont pas entrés dans le projet. Les réglages de `PP_Nitro` (densité, épaisseur des lignes) sont inconnus du dossier : réglés à l'œil, à revoir à l'essai.
- **Réseau** :
  - `FHotPointPredictionVoiture` (`Source/HotPoint/Vehicles/Voiture/HotPointPredictionVoiture.*`, calcul pur) : touches datées, historique, recalage.
  - `AHotPointVoiture` : l'invité au volant fait le pas complet chez lui avec ses touches, tout de suite ; le pas de physique où ses touches changent part au serveur (`ServeurEntreesDatees`, daté du pas du serveur : `APlayerController::GetNetworkPhysicsTickOffset`) ; le serveur les applique à ce pas (`EntreePourPas`) ; chaque état reçu du serveur (`PostNetReceivePhysicState`, `FRepMovement::ServerFrame`) est comparé à l'historique au même pas et l'écart est corrigé d'un coup ; la réplication de la physique ne tire plus cette voiture (`RemoveReplicatedTarget`) ; arrêtée sur le serveur, elle rejoint doucement sa place ; endormie par la physique, elle est réveillée dès qu'une touche la commande.
  - Interrupteur `hp.Voiture.Prediction` (1 par défaut ; 0 = comme avant, et alors les touches partent tout de suite quand elles changent, plus 30 fois par seconde).
  - Marge du serveur pour les touches datées : `np2.TickOffsetBufferTime` 90 → 40 ms (`Config/DefaultEngine.ini`, `[ConsoleVariables]`).
  - Essais : `HotPoint.T02p.Reseau` (sans prédiction) et `HotPoint.T02t.Reseau` (avec), la même course (hôte + invité, 50 ms par sens, 1 % de pertes), mesures ajoutées ; `HotPoint.T02t.Prediction` (sans monde).
- **Chiffres avant / après** (même course, même code, `hp.Voiture.Prediction` 0 puis 1) :

| Mesure | Avant | Après |
| --- | --- | --- |
| Réponse au gaz sur l'écran de l'invité (5 km/h atteints) | 0,360 s | 0,208 s |
| Réponse au volant sur l'écran de l'invité (lacet de l'autre côté) | 0,260 s | 0,201 s (0,126 à 0,209 selon le passage) |
| La même réponse au gaz vue par le serveur (donc par les autres joueurs) | 0,276 s | 0,325 s |
| Écart invité / serveur au même pas de physique | — | 1,1 cm en moyenne, 18 cm au plus |
| Écart en roulant, à la même image (avant : l'invité est derrière ; après : devant) | 3,36 m | 5,95 m |
| Plus grand saut d'une image chez l'invité ; téléportations | 79 cm ; 0 | 85 cm ; 0 |
| À l'arrêt, invité / serveur | 0,5 cm, 0,61° | 0,3 cm, 0,34° |

## Note du multijoueur de la voiture après (02/11) : 14/20

- Mieux : la voiture de l'invité répond à ses touches sur son écran sans attendre le réseau ; le serveur garde le dernier mot (écart moyen de 1 cm au même pas : les deux calculent la même voiture) ; aucune téléportation ; arrêt au même endroit.
- Moins bien : les autres joueurs voient cette voiture 50 ms plus tard qu'avant (la marge du serveur) ; un choc entre deux voitures sera décidé par le serveur et corrigé chez l'invité (pas encore essayé).
- Toujours à faire : essai sur 2 vrais PC (T09a), coût de 15 voitures, voitures lointaines simplifiées.
- À surveiller : avec la conduite du pack, le moteur calculé chez l'invité peut différer de celui du serveur (`T02s.Presentation.Hote` : 6 500 tr/min chez l'invité, 4 911 sur le serveur, en 2,5 s) ; la caisse est recalée, pas l'état interne du plugin (rapport, régime). Le son et le tableau de bord viennent du serveur (inchangés). À mesurer dans une course réseau en conduite du pack avant de régler.

## Vérification (02/11)

- Compilation `Build.bat HotPointEditor Win64 Development` : code 0, sans avertissement du compilateur.
- Verts (`Saved/Claude/T02t/final/` et `final2/`, `index.json` : aucun échec) : `HotPoint.T02t` (Turbo ×5, Reseau, Prediction), `HotPoint.T02p.Reseau` (sans prédiction), `HotPoint.T02z.Reseau`, `HotPoint.T02q.Reseau` (15 voitures), `HotPoint.T02s.Presentation` (Solo, Hote, Dedie), `HotPoint.T02s.Turbo`, `HotPoint.T02p.Plat.60`, `HotPoint.T02z.Plat.60`, `HotPoint.T02p.Choc`.
- Changé dans un essai existant : `T02s.Presentation.Hote` vérifiait que la copie de l'invité ne calcule jamais le moteur ; avec la prédiction, elle le calcule (vérifié des deux côtés) ; sans prédiction, l'ancienne vérification reste.
- Vu rouge : `T02t.Turbo.Ecran` (turbo_ecran = 0). `T02t.Reseau` n'a pas été cassé exprès ; la même course sans prédiction (`T02p.Reseau`) donne une réponse de l'invité après celle du serveur (0,360 s contre 0,276 s), ce que `T02t.Reseau` refuse.
- En-têtes 5.8 : `Runtime/Engine/Classes/GameFramework/PlayerController.h` (`GetPhysicsTimestamp`, `GetNetworkPhysicsTickOffset`, `GetNetworkPhysicsTickOffsetAssigned`, `FAsyncPhysicsTimestamp`) ; `Runtime/Engine/Classes/Engine/ReplicatedState.h` (`FRepMovement::ServerFrame`, vitesse angulaire en degrés : `Private/PhysicsEngine/PhysicsReplicationCache.cpp:280`) ; `Runtime/Engine/Classes/GameFramework/Actor.h:2971` (`PostNetReceivePhysicState`) ; `Runtime/Engine/Public/PhysicsReplicationInterface.h:49` (`RemoveReplicatedTarget`) ; `Runtime/Experimental/Chaos/Public/PBDRigidsSolver.h:185` (`GetCurrentFrame`) ; `Runtime/Experimental/Chaos/Public/PhysicsProxy/SingleParticlePhysicsProxy.h` (`FRigidBodyHandle_Internal::SetX/SetR/SetV/SetW/SetObjectState`, `ObjectState`) ; `Runtime/Engine/Private/PlayerController.cpp:140` (`np2.TickOffsetBufferTime`) ; `Runtime/Engine/Classes/Camera/CameraModifier.h` (`ModifyCamera`, `Priority`) ; `Runtime/SlateCore/Public/Rendering/DrawElements.h` (`FSlateDrawElement::MakeLines`).

## Rapport de l'agent (10 lignes maximum)

- Fait : turbo à l'écran (tremblement fin et lignes de vitesse, d'après le dossier `nitro_camera`, réglables et coupables dans `Data/Effets.csv`) ; voiture de l'invité calculée chez lui et recalée sur le serveur (touches datées du pas de physique, marge du serveur 40 ms), interrupteur `hp.Voiture.Prediction`.
- Preuve : compilation 0 ; essais T02t, T02p, T02q, T02s, T02z verts ; chiffres avant / après dans la même course réseau (réponse au gaz 0,36 → 0,21 s, au volant 0,26 → 0,20 s, écart au même pas 1,1 cm).
- Reste : l'essai du créateur (turbo) ; l'essai sur 2 PC (T09a) ; le moteur du pack prédit chez l'invité à mesurer ; voitures lointaines simplifiées, coût de 15 voitures.
- Risques : les autres joueurs voient la voiture 50 ms plus tard qu'avant ; chocs entre voitures prédites pas encore essayés.
- Budget consommé : une session, sans sous-agent ; 0 $.
