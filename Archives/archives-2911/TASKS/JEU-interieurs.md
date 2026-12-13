# Les intérieurs : ce que font les jeux appréciés, et la méthode dans Unreal 5.8 (06/11)

> **Résumé pour le créateur**
> - **Les joueurs veulent des intérieurs** : « plus d'intérieurs » est la demande n°1 pour le prochain GTA (sondage de plus de 4 000 lecteurs) [2]. Mais ils préfèrent **peu de lieux utiles** à beaucoup de halls vides [3][21].
> - **On entre sans chargement**, la porte est une vraie porte : GTA V, Red Dead Redemption 2, FiveM [4][11][13]. Les boutiques réduites à un menu depuis le trottoir (Watch Dogs: Legion) et l'écran de chargement à la porte sont jugés comme un recul [29].
> - **Pas de fausse porte qui invite à entrer** : c'est le reproche n°1 fait à Cyberpunk 2077 [24][25].
> - **Un plan qui marche** : un avant public vu de la rue, un arrière privé (bureau, réserve, coffre), **au moins 2 sorties** (Payday, Jailbreak) [40][42][43].
> - **Ouvert ou fermé se voit de la rue** : lumière allumée et panneau, comme la bijouterie de Jailbreak [37] ; magasins fermés la nuit dans Red Dead Redemption 2 [19].
> - **Taille** : à la première personne, des dimensions proches du réel, un peu élargies : porte d'entrée de 1,40 m, allées de 1,60 m, plafond de 3,40 m dans les commerces [53][54][70][71].
> - **Méthode Unreal** : intérieurs fabriqués par programme, dans le même monde, chargés seulement de près, lumières sans ombre, verre que la police voit à travers, navigation qui passe les portes. Tout est vérifié dans les en-têtes 5.8 (§5).
> - **Tes 4 choix du 06/11** (§7) : style A « Midi chaleureux », le bar-tabac en intérieur témoin, des vitrines qui se brisent, au moins 90 images/s (75 au pire). Aucun achat sans ton « oui », pack par pack.

## 1. Ce que nos règles fixent déjà, et ce qui reste à décider

**Déjà fixé**
- `GAME_DESIGN.md` §2 (l.17) : « plus quelques intérieurs utiles (commissariat, planques, boutique). Les autres bâtiments sont des façades. » La décision 8 du plan (`TASKS/JEU-COMPLET.md` l.988-992) propose de changer cela : **un intérieur simple par type de lieu, on entre partout**, en 4 vagues, avec des croquis avant chaque vague.
- **À pied, première personne ; en voiture, troisième personne** (`GAME_DESIGN.md` l.29) : la caméra de 5,25 m ne sert qu'en voiture. Les intérieurs se jugent donc à hauteur d'yeux.
- **Le serveur décide de tout** ; 15 joueurs (5 bandits, 10 policiers ; places libres tenues par des policiers IA).
- **Être vu** : rien ne doit bloquer la vue (« mur, voiture, porte fermée », `GAME_DESIGN.md` l.146). Un verre n'y est pas cité : la méthode du §5 le rend transparent pour la vue (C14) ; ce que font les balles est la question Q3.
- **Dedans, sortir une arme ne rend pas recherché** ; dehors, si (`GAME_DESIGN.md` l.298, lot T06b-1). Aujourd'hui `EstDehors()` vaut toujours vrai (`Source/HotPoint/Weapons/HotPointArmes.h` l.55).
- **Intérieurs dans le même monde**, objets de jeu posés par le serveur à des positions relatives au lieu, pas de cartes séparées (`JEU-COMPLET.md` l.1049).
- Église : ni vol, ni cachette dedans (`TASKS/TM3-fonctions-elements.md` l.359).

**Décidé** : les 4 questions du §7 (réponses du créateur, 06/11). Les autres points sont tranchés au §6 avec leurs sources.

## 2. Ce que font les jeux appréciés

| Jeu | Combien d'intérieurs | Entrer | Dedans | Police et PNJ | Ouvert, fermé, nuit | Avis des joueurs | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- |
| GTA V et GTA Online | Environ 40 bâtiments visitables (chiffre de presse, aucun chiffre officiel). 20 magasins braquables (9 « 24/7 », 5 « LTD », 4 « Rob's Liquor » et 2 en Online), 11 Ammu-Nation, 6 agences Fleeca visitables | Sans chargement ; les logements Online passent par un écran de chargement. Beaucoup d'intérieurs existent mais restent fermés hors mission | Comptoir et caisse, arrière-boutique ; les 24/7 n'ont que **2 plans différents**, réutilisés partout. Commissariat : accueil libre, le reste (cellules, vestiaire, armurerie) donne 3 étoiles | Un vendeur par magasin, qui peut riposter ; le magasin ferme un moment après un braquage. Banque Pacific Standard : guichetiers et clients le jour | 24/7 ouverts jour et nuit ; banque **vide la nuit** ; bijouterie fermée « en travaux » après sa mission | Restaurants fermés regrettés dès 2013 (on y entrait dans GTA IV) ; « un lieu ouvert pour une mission doit le rester » | [1][2][3][4][5][6][7][8][9][10][11][12] |
| Serveurs FiveM (GTA V en ligne) | Intérieurs ajoutés (« MLO ») sans limite fixe : plafonds de réserves (450 « InteriorProxy », 225 « PortalInst ») | Sans chargement ; chaque pièce ne se dessine que si on la voit par un « portail » (porte, fenêtre) | Pièces, portes, groupes d'objets allumés ou éteints | Les scripts de braquage demandent un nombre minimum de policiers en ligne (souvent 1 ou 2) | L'état de l'intérieur est gardé par le **serveur** et renvoyé quand l'intérieur se charge | Joueurs qui clignotent ou disparaissent dans un intérieur mal déclaré ; textures perdues avec trop d'intérieurs lourds ; conseil : textures de moins de 16 Mio par fichier, un intérieur ajouté à la fois | [13][14][15][16][17][18] |
| Red Dead Redemption 2 | Aucun chiffre officiel ; 8 épiceries-bazars ; armuriers, médecins, tailleurs, banques, saloons | Sans chargement | Tout magasin se braque : **la caisse ou l'arrière-boutique** (coffre) | Témoins qui reconnaissent ou non le foulard | Magasins **fermés la nuit** en histoire (« attendre l'ouverture ») ; ouverts 24 h/24 en ligne | Partagé : beaucoup de « boîtes vides » aux fenêtres peintes ; un intérieur doit servir à quelque chose | [19][20][21][22] |
| Cyberpunk 2077 | Aucun chiffre ; politique officielle : impossible de « mettre un videur devant chaque porte » | — | — | — | — | Reproche n°1 : portes « verrouillées » sans rien derrière, surtout quand un panneau invite à entrer (stand de tir) | [23][24][25][26] |
| Watch Dogs 2 et Legion | WD2 : boutiques de vêtements ; Legion : « des dizaines » de lieux promis | Legion : digicode puis long écran de chargement | WD2 : intérieurs jugés génériques | WD2 : beaucoup de murs vitrés, **on est repéré à travers le verre** | — | Legion : boutiques réduites à un menu depuis le trottoir, rue « sans vie », recul face à GTA V | [27][28][29] |
| Mafia II et Definitive Edition | DE : presque rien de visitable en balade | — | Mafia II : se garer, entrer arme au poing, la caisse, repartir ; l'armurier riposte | Pris pendant le vol : fuite | — | DE : belle ville, peu à y faire | [30][31] |
| Sleeping Dogs | — | — | Intérieurs **volontairement plus grands que le réel** (boîte de nuit 5 fois une supérette) pour la caméra et les combats à la 3e personne | Vendeurs et restaurants donnent des bonus : une raison d'entrer | — | Vitrines montrant des boutiques fermées aux textures pauvres | [32][33] |
| Saints Row 2 et 2022 | 2022 : seulement les magasins | — | SR2 : le caissier mène au coffre de l'arrière-boutique ; alarme, puis la police | — | — | 2022 : bâtiments copiés-collés, ville « sans vie » | [34][35] |
| Jailbreak (Roblox, gendarmes et voleurs en ligne) | 14 à 16 lieux à braquer | Sans chargement | Station-service : **1 pièce, comptoir, caisse, 2 sorties**, 10 s à la caisse ; banque : 2 entrées et une sortie de secours | Police prévenue dès le début ; message à tous quand un policier entre ; un policier qui atteint le coffre fait arrêter les voleurs dedans | **Ouvert = lumières allumées et panneau « Fermé » éteint** ; environ 5 min de vol, puis 5 à 8 min de fermeture | Un long couloir avantage les voleurs, un plan court la police (wiki de joueurs) | [37][38][39][40] |
| Mad City (Roblox) | Banque, bijouterie… | Sans chargement | Banque : 2 plans tirés au hasard | — | Réouverture après 6 min | — | [41] |
| Payday 2 et 3 | Cartes de braquage | Chargement de mission | Bijouterie : entrée « par l'avant et par l'arrière », coffre au bureau ; 4 petits commerces : caisse, petit coffre sous le comptoir, grand coffre derrière, caméras ; banque : hall public, couloir des guichetiers, bureaux, salle de sécurité, coffre | Bijouterie : 0 à 3 gardes ; banque : 4 gardes dont 1 aux écrans ; **les passants voient l'intérieur par les vitrines** | — | Aiment : plan ouvert, cachettes, plusieurs chemins ; rejettent : couloirs étroits | [42][43][44][45][46][47][48] |
| Hitman | Cartes à zones | — | Zones publiques, privé simple, privé professionnel **lisible par le décor**, privé personnel rare | Les gardes réagissent selon la zone | — | Méthode citée en exemple par les concepteurs | [52] |
| GTA V et GTA Online : lieux de service | Vêtements : 5 enseignes, Binco et Discount Store partagent **le même intérieur** ; Los Santos Customs : 4 garages ; salle d'exposition (Online) ; super yacht (Online) | Garage : **on entre en voiture** ; salle d'exposition : on se gare et on entre à pied ; yacht : salon puis passerelle de commandement par une double porte | Salle d'exposition : 5 voitures exposées, changées chaque semaine | Garage : on y perd la recherche seulement si la police ne vous a pas vu en approchant, sinon **la porte ne s'ouvre pas** | Salle d'exposition ouverte 24 h/24 | — | [86][88][89][90] |
| GTA San Andreas : planques | 37 planques | Garage pour 1 à 3 voitures selon la planque ; certaines sans garage | Sauvegarde, garage, garde-robe | — | — | — | [87][91] |
| Teardown | — | — | Garder les cartes compactes ; le fouillis et la hauteur créent des raccourcis | 60 s après l'alarme pour partir | — | La plus grande carte jugée pénible à traverser (les auteurs) | [50] |

## 3. Ce que disent les joueurs

**Ce qui plaît**
1. Peu d'intérieurs, mais **chacun a un usage** (braquer, acheter, se soigner, se cacher) [1][21][33].
2. Entrer **à pied, sans chargement** [4][11][13] ; le chargement à la porte est jugé daté [29].
3. Un plan ouvert, des cachettes, **plusieurs chemins** [47] ; un avant public et un arrière privé lisible [52].
4. L'état d'un lieu lisible de la rue (lumière, panneau) [37] ; fermé la nuit [19].

**Ce qui est reproché**
1. Portes fermées sans rien derrière, panneaux qui mentent [24][25][26] ; lieux ouverts en mission puis fermés [9][12].
2. Faux intérieurs pauvres derrière les vitrines [32] ; boutiques réduites à un menu [29].
3. Intérieurs copiés-collés [5][34] — pardonné si le lieu sert à quelque chose [3].
4. Couloirs étroits [48].
5. En ligne : joueurs qui clignotent dans les intérieurs mal faits [15] ; textures perdues quand il y en a trop [18].

**Chiffres d'opinion** : sondage Inverse (mai 2020, plus de 4 000 lecteurs) : « plus d'intérieurs » est la demande la plus fréquente pour le prochain GTA, sans pourcentage publié [2]. Débat de 2025 : beaucoup préfèrent quelques grands lieux marquants à des centaines de halls vides [3]. Reddit n'a pas pu être lu par nos outils : les avis viennent de Steam, des forums et des wikis de joueurs.

## 4. Plans et tailles

**Ce que font les plans de braquage appréciés**
- Avant public (salle de vente, hall) vu de la rue ; arrière privé (bureau, réserve, coffre, salle de sécurité) [42][43][44][52].
- **Au moins 2 sorties** : avant et arrière [40][42] ; la banque de Jailbreak en a 3 (entrée, porte latérale, secours) [39].
- Petit commerce = 1 pièce, 1 comptoir, 1 caisse, 1 arrière-boutique, 2 sorties ; 10 s à quelques dizaines de secondes de vol [40][43].
- Plans variés : les banques de Mad City et de Payday 2 changent de plan au hasard [41][44] ; GTA V n'a que 2 plans de 24/7 [5].

**Mesures de level design publiées**

| Mesure | Valeur | Source |
| --- | --- | --- |
| Joueur | 60 × 176 cm, yeux à 152 cm | Level Design Book [53] |
| Couloir | 150 cm au moins (2 fois la largeur du joueur, « reste un peu étroit ») | [53] ; Valve, Left 4 Dead : couloir de 2 fois la largeur du joueur [55] |
| Porte | 110 × 220 cm ; 140 × 230 cm en exemple à la première personne | [53] ; World of Level Design [54] |
| Mur, hauteur | 300 cm (400 « un peu haut ») ; Fortnite (3e personne) : 384 cm | [54] ; [56] |
| Agent de navigation d'Unreal | rayon 34 cm, hauteur 144 cm, marche 35 cm, pente 44° | `Engine/Config/BaseEngine.ini` l.3038-3062 (§5) |

**Tailles réelles en France**

| Lieu | Réel | Source |
| --- | --- | --- |
| Supérette | 120 à 400 m² de vente (définition) ; 216 m² en moyenne | INSEE [57][58] |
| Hypermarché | 2 500 m² ou plus ; 6 349 m² en moyenne | INSEE [58][59] |
| Pharmacie | 111 m² en moyenne (groupe « produits pharmaceutiques ») | INSEE [58] |
| Boulangerie | 62 m² en moyenne (groupe « alimentation spécialisée ») | INSEE [58] |
| Bijouterie | 79 m² (groupe « équipements de la personne ») | INSEE [58] |
| Boutique de station-service | 40 m² (magasins d'une grande enseigne, 2005) | [61] |
| Bar-tabac | aucune moyenne publiée ; exemple : tabac-presse de 73 m² | [62] |
| Armurerie | exemples de 37 m² (plus 2 réserves) à 300 m² | [63] |
| Agence bancaire | aucune moyenne ; ancienne agence d'environ 90 m² remplacée par 590 m² | [64] |
| Maison | 116 m² en moyenne (2024) | INSEE [60] |
| Commissariat | accueil de 9 m² dans un vieux commissariat (critiqué) ; commissariat de quartier voisin : environ 640 m² dont 120 m² d'accueil ; grand commissariat : cellules au rez-de-chaussée | [65][66][67] |
| Rez-de-chaussée de commerce | 3,50 m au moins de plancher à plancher ; 4 m le long des rues commerçantes | règlements d'urbanisme [68][69] |
| Porte d'entrée (public) | 0,90 m (moins de 100 personnes), 1,40 m au-delà | accessibilité [70] |
| Allées de magasin | 1,40 m (1,20 m entre rayons existants) | accessibilité [71][72] |

**Ce qu'on en tire** : à la première personne (pas de caméra qui cogne), les tailles réelles conviennent ; Sleeping Dogs agrandit parce qu'il est à la 3e personne [33]. On élargit un peu les passages pour la poursuite et le plaquage (deux joueurs côte à côte : 2 × 60 cm, [53]).

## 5. Méthode technique dans Unreal 5.8 (vérifiée dans les en-têtes)

Moteur : `C:\Program Files\Epic Games\UE_5.8\Engine\` (abrégé `E\`). Lignes relues le 06/11 (par un agent, puis contrôlées une à une pour les lignes marquées ✔).

| Besoin | Méthode retenue | En-tête et ligne | Écarté, et pourquoi | Source |
| --- | --- | --- | --- | --- |
| Un intérieur par type, posé à chaque lieu | Maillages fabriqués par **notre programme Blender** (un jeu par type et variante), portés par un acteur C++ « intérieur » (maillages, lumières, volumes) **posé par `construire.py`** (carte-tm3) à la place du lieu | `E\Source\Runtime\Engine\Public\LevelInstance\LevelInstanceActor.h` l.18 ✔, l.50-51 ✔ ; `LevelInstanceTypes.h` l.56-65 | Level Instance « Embedded » : exige un niveau « un fichier par acteur », sinon retour silencieux au sous-niveau (`Private\WorldPartition\LevelInstance\LevelInstanceActorDesc.cpp` l.220-246) ; plan B si le créateur veut décorer à la main. **Packed Level Actor** : « les autres composants ne sont pas pris en charge » (ni lumières ni portes) (`PackedLevelActor\PackedLevelActor.h` l.18-25 ✔) ; HLOD qui oublie les Level Instances (bogue UE-256471) | [73][74][75] |
| Charger l'intérieur seulement de près, chez le client | Acteur intérieur `bIsSpatiallyLoaded = true` dans une partition « Interieurs » (grille à part, distance de chargement C12) ; **le serveur charge toute la carte** (défaut 5.8) : portes, collision et navigation existent partout chez lui | `E\Source\Runtime\Engine\Classes\GameFramework\Actor.h` l.1324-1330, l.812-818 (`RuntimeGrid`) ; `Public\WorldPartition\RuntimeHashSet\WorldPartitionRuntimeHashSet.h` l.57-86 ; `Private\WorldPartition\WorldPartition.cpp` l.128-134 ✔ (`wp.Runtime.EnableServerStreaming` = 0) | Couches de données : pour allumer ou éteindre un contenu, pas pour la distance (`DataLayer\DataLayerAsset.h` l.29) | [76] |
| Ne pas payer les intérieurs de loin | Hors HLOD (`bEnableAutoLODGeneration = false`) ; maillages coupés à C12 (`LDMaxDrawDistance`) ; occultation automatique (HZB, Nanite) | `Actor.h` l.556-559 ✔ ; `Private\Actor.cpp` l.6876-6881 ; `Classes\Components\PrimitiveComponent.h` l.324-344 ; `Renderer\Private\SceneVisibility.cpp` l.122-128 | `ACullDistanceVolume` (`Engine\CullDistanceVolume.h` l.14-60) : moins précis que la distance posée par le programme | [77] |
| Éclairer dedans, jour et nuit | 2 à 4 `URectLightComponent` **sans ombre** par lieu (rayon = la pièce, volets vers le bas), coupées à C12 avec fondu ; plafonniers et enseignes émissifs pilotés par le paramètre `Nuit` déjà envoyé par `HotPointCiel` ; l'état « ouvert » (répliqué) choisit plein ou veilleuse | `Classes\Components\RectLightComponent.h` l.24, 33, 40, 46 ; `LocalLightComponent.h` l.46 ; `LightComponent.h` l.59-65 ✔ (`MaxDrawDistance`, `MaxDistanceFadeRange`) ; `LightComponentBase.h` l.54-58 (`CastShadows`) ; projet : `Source/HotPoint/VilleNeuve/HotPointCiel.cpp` l.430-433 | **MegaLights** : « Experimental feature » et prévu pour le lancer de rayons matériel, coupé dans le projet (`Renderer\Private\MegaLights\MegaLights.cpp` l.25-31 ✔ ; `Config/DefaultEngine.ini` l.19) ; le mode logiciel existe mais est coupé par défaut (`MegaLightsRayTracing.cpp` l.148-151 ✔, `r.MegaLights.SoftwareRayTracing.Allow` = 0) : écarté pour le prototype. **Canaux de lumière** : ignorés par la GI de Lumen (`LightComponent.h` l.186-193). Ombres : les ombres virtuelles sont coupées au lancement ; le moteur garde en cache la part fixe des ombres (`r.Shadow.CacheWholeSceneShadows`, `ShadowSetup.cpp` l.124-129) mais un personnage qui bouge relance le calcul : le coût réel se mesure (S10) | [78][80][81] |
| Gagner des images si besoin | « **Lumen Lite** » existe en 5.8 : `r.Lumen.FinalGatherMethod=0` (« plus rapide, moins fin »), c'est le réglage de GI « Medium » | `E\Source\Runtime\Renderer\Private\Lumen\Lumen.cpp` l.55-61 ✔ ; `E\Config\BaseScalability.ini` l.326-333 ✔ | Réserve seulement : utilisée si la mesure de S10 dépasse le budget (Q4), avec l'accord du créateur, car elle change toute la ville | [78][79] |
| Fuites de lumière | Murs d'au moins 20 cm (Epic : jamais moins de 10 cm ; ici Lumen ne suit que le champ global, `r.Lumen.TraceMeshSDFs=0`) | `Config/DefaultEngine.ini` l.11 | — | [80] |
| Vitrines | Une seule matière de verre translucide simple (éclairage de surface, `TLM_SurfacePerPixelLighting`) | `Classes\Engine\EngineTypes.h` l.347-354 ; `Public\Materials\Material.h` l.600-602 | Verre « Thin Translucent » de Substrate (`EngineTypes.h` l.720) : plus juste, plus cher ; inutile pour notre style | [82] |
| Faux intérieurs des bâtiments où l'on n'entre pas | Fonction du moteur **`InteriorCubemap`** branchée dans `M_VN_Vitres` (carte-tm3) ; nos cubemaps faites dans Blender ; sur les vrais lieux, une plaque de faux intérieur visible seulement de loin (`MinDrawDistance`) | fichier `E\Content\Functions\Engine_MaterialFunctions01\Cubemaps\InteriorCubemap.uasset` ✔ ; `PrimitiveComponent.h` l.324-337 ; projet : `Tools/ville_neuve/construire.py` l.535-547 | Faux intérieurs pauvres (reproche fait à Sleeping Dogs [32]) : une cubemap par type de pièce, dans notre style | — |
| La police voit à travers le verre | Collision du verre : **bloque** Pawn, Vehicle, WorldDynamic, PhysicsBody ; **ignore** Visibility et Camera. La vue de la police IA passe par `ECC_Visibility` : elle voit sans changer son code | `EngineTypes.h` l.1104 ; `PrimitiveComponent.h` l.2036, l.2944 ; projet : `Source/HotPoint/Police/HotPointPolicierIA.cpp` l.279-290 | **Attention** : les balles passent aussi par `ECC_Visibility` (`Source/HotPoint/Weapons/HotPointArmes.cpp` l.589) : un verre transparent pour la vue l'est pour les tirs. Pour des vitrines qui arrêtent les balles, il faut un canal « Vue » à part (`ECC_GameTraceChannel1`, `EngineTypes.h` l.1119 ; `Classes\Engine\CollisionProfile.h` l.96-124) : question Q3 | — |
| Navigation dedans | Maillage de navigation **World Partition** construit d'avance (TM3f, carte-tm3), mis à jour seulement pour les zones modifiées (`DynamicModifiersOnly`) ; portes de jeu **hors navigation** et ouvertes par le serveur à l'approche ; porte verrouillée = `UNavArea_Null` par un `UNavModifierComponent` | `E\Source\Runtime\NavigationSystem\Public\NavMesh\RecastNavMesh.h` l.833-835 ✔, l.712-738 ; `Public\NavigationData.h` l.523-533 ; `Public\NavModifierComponent.h` l.16-26, 49 ; `Public\NavAreas\NavArea_Null.h` l.15 ✔ ; `Engine\Classes\Components\ActorComponent.h` l.1396 ✔ (`SetCanEverAffectNavigation`) ; projet : `Source/HotPoint/Police/HotPointPolice.cpp` l.63-103 (navigation construite au départ sur Paris) | `ANavLinkProxy` « smart link » (`AIModule\Classes\Navigation\NavLinkProxy.h` l.34-132) : inutile tant que la porte s'ouvre seule ; génération `Dynamic` complète : trop chère sur 4,8 km² | [83] |
| Portes, rideaux, lumières décidés par le serveur | **Un gestionnaire unique répliqué** (modèle de la casse : `AHotPointCasseReseau`) : tableau des états (fermée, ouverte, verrouillée ; rideau ; ouvert ou fermé), `OnRep` chez chaque client, dormance et `FlushNetDormancy` avant chaque changement ; chaque porte lit son état quand son intérieur se charge (méthode des serveurs FiveM [16]). Mêmes réglages que `AHotPointPorte` (angle, durée : `Data/Joueur.csv`) | `Actor.h` l.866-869, l.3172-3178 ; `EngineTypes.h` l.3597-3611 ; projet : `Source/HotPoint/VilleNeuve/CasseMonde.h` l.72-108, `CasseMonde.cpp` l.52-56 ; `Source/HotPoint/Player/HotPointPorte.h` l.15-59 | Une porte `AHotPointPorte` répliquée par porte : elle peut arriver chez le client avant que son intérieur soit chargé (porte qui flotte) ; plusieurs centaines d'acteurs répliqués | [84] |
| Réverbération dedans | Un `AAudioVolume` par intérieur (réverbération et réglages « intérieur ») | `E\Source\Runtime\Engine\Classes\Sound\AudioVolume.h` l.152 ✔, l.170 ✔ (`Settings`), l.174 ✔ (`AmbientZoneSettings`) | — | — |
| Meubler avec les packs du créateur (07/11) | Objets des packs posés par l'acteur intérieur d'après `Mobilier_Interieurs.csv` ; un même objet répété = un `UInstancedStaticMeshComponent` (`AddInstance`) ; couleurs du style A par matières de remplacement (`OverrideMaterials`, `SetMaterial`) ; tailles lues par `UStaticMesh::GetBoundingBox` au tour d'Unreal | `E\Source\Runtime\Engine\Classes\Components\InstancedStaticMeshComponent.h` l.158, l.271 ; `Classes\Components\MeshComponent.h` l.31, l.121 ; `Classes\Engine\StaticMesh.h` l.2204 | Déformer un objet pour remplir sa place (il paraît faux) ; reprendre les Blueprints des packs (leur logique ne passe pas par le serveur) | fiche TM3i §2 bis |
| Mesurer le coût | `Tools/ville_neuve/mesurer_fps.py` (carte-tm3) avant et après, avec `r.GPUCsvStatsEnabled 1` (coût de chaque passe), `stat unit`, `ProfileGPU` | `E\Source\Runtime\RHI\Private\GPUProfiler.cpp` l.118-121, l.2198-2205 ; `Core\Private\ProfilingDebugging\CsvProfiler.cpp` l.1115-1119 ; projet : `mesurer_fps.py` l.64-68 (ombres virtuelles coupées pendant la mesure) | — | [85] |

**Ce qui existe dans le projet et sert** : la porte répliquée `AHotPointPorte` (réglages repris), le gestionnaire répliqué de la casse (modèle), le paramètre `Nuit` (`HotPointCiel`), les pièces d'intérieur de City Streets (portes et cadres commerciaux, murs avec porte, sols, plafonds, bases de vitrine vitrées, rideaux `SM_Commercial_Shutters_3m/4m/6m`, faux intérieurs `SM_ShopRoom01/02` et cubemaps `T_CubeMapShopRoom01-05`, néons `SM_FluorescentLightOn/Off`, caméras `SM_DomeCam`).

**Ce qui manque dans le projet** : aucune ouverture dans les façades (murs pleins, vitrines peintes : `Tools/ville_neuve/blender/batiments.py` l.120-138, `facades.py` l.212-222) ; aucune navigation sur la ville neuve ; aucune lumière locale ; aucun comptoir, rayon, caisse ni coffre dans `Content/` ; aucun intérieur au yacht.

## 6. Chiffres retenus pour POINT CHAUD

| N° | Chiffre | Valeur retenue | D'où il vient |
| --- | --- | --- | --- |
| C1 | Hauteur sous plafond | Commerces 3,40 m ; banque 3,90 m ; commissariat 3,00 m ; maison 2,80 m ; hangar (entrepôt, garage, concession) 8,0 m. Étages au-dessus : fermés | Le rez-de-chaussée des bâtiments de la carte (commerce 4,5 m, banque 4,2 m, commissariat 3,3 m, villa 3,0 m, port 11 m de haut : `batiments.py` l.60-90, l.1515-1517) moins le plancher ; réel 3,50 à 4 m de plancher à plancher [68][69] ; level design 3,00 m [53][54] |
| C2 | Portes | Entrée des commerces 1,40 × 2,30 m ; porte de service, bureau, réserve 1,10 × 2,20 m ; porte de garage : la plus large carrosserie (`Data/Carrosseries.csv`) entre et sort en marche avant sans toucher (essai) | Réel : 1,40 m à partir de 100 personnes [70] ; level design : 140 × 230 cm à la première personne [54], 110 × 220 cm [53] ; navigation : l'agent de 34 cm de rayon (C15) passe une ouverture de 2 × 34 cm plus une cellule de 19 cm de chaque côté (`BaseEngine.ini` l.3052-3062), soit 1,06 m : la porte de 1,10 m passe |
| C3 | Passages | Allées entre rayons et meubles : 1,60 m au moins ; chemin principal (entrée → comptoir → porte de service) : 2,00 m au moins ; aucun cul-de-sac dans la salle publique | Réel 1,40 m [71] ; couloir de 2 fois la largeur du joueur, 1,50 m « un peu étroit » [53][55] ; deux joueurs côte à côte (2 × 60 cm) et le plaquage ; reproche des couloirs étroits [48] |
| C4 | Comptoir et guichet | Hauteur prise du comptoir de Gas & Dash FREE (bibliothèque du créateur) à l'import ; contrainte : sous les yeux du joueur (**1,65 m**, `Data/Joueur.csv` `hauteur_yeux_cm`) pour voir la caisse par-dessus ; guichet du restaurant rapide atteint depuis le siège d'une voiture (portée E de 200 cm, `Data/Joueur.csv`) | `Data/Joueur.csv` ; `Saved/Claude/Ressources/interieurs.md` §1.1 |
| C5 | Gabarits (intérieur, murs compris) | **08/11 : toujours l'emprise posée par carte-tm3** (`Lieux_VilleNeuve.csv`, `Batiments_VilleNeuve.csv`) : bar-tabac et café 12 × 9 m, pharmacie 13 × 10, boulangerie et snack 10 × 9, banque 45 × 42 (`BankBuild`), hypermarché 64 × 44 ; avant, emprises de `Lieux_VilleNeuve.csv` quand elles existaient : supérette 12 × 8 m, bijouterie 10 × 8, armurerie 10 × 6, maison 10 × 8 (rez-de-chaussée), boutique 12 × 8, planque 8 × 8, banque 20 × 15, entrepôt 30 × 20, commissariat 30 × 20 (rez-de-chaussée : hall d'environ 120 m², vestiaire, couloir, cellules, scellés ; cour de 30 × 12 m derrière), banque internationale : rez-de-chaussée de 30 × 25 ; restaurant rapide 20 × 13 (`batiments.py` l.1122). **Nouveaux types** : bar et bar-tabac 10 × 7,5 (bureau compris) ; pharmacie 12 × 9 ; boulangerie ou snack 8 × 8 (boutique et fournil) ; boutique de station 8 × 5 ; agence bancaire 10 × 9 ; hypermarché : l'avant seulement, toute la largeur de la façade du bâtiment de la carte, sur la profondeur de la ligne de caisses, de l'accueil et de 4 allées (C3) ; salon du yacht 8 × 4,6 m, 2,4 m sous plafond (mesure du modèle : superstructure de 18,6 × 5,2 m sur deux niveaux, `Data/VilleNeuve/Objets3D/bs_yacht/objet.glb`) | Réel : tabac-presse 73 m² [62] (le bar, de la même famille, prend la même taille) ; pharmacie 111 m² [58] ; boulangerie 62 m² [58] ; boutique de station 40 m² [61] ; agence d'environ 90 m² [64] ; accueil de commissariat 120 m² [66] ; cour : session commissariat (10 places de 3 m) ; supérette réelle plus grande (120-400 m², [57]) mais petits commerces de jeu d'une seule pièce [40][43] : on garde l'emprise de la carte ; maison 116 m² sur plusieurs niveaux [60] |
| C6 | Sorties | Au moins 2 par commerce et grand lieu (avant et service) ; banque et banque internationale : 3 (entrée, service, secours) ; seules les pièces privées (bureau, réserve, salle du coffre, cellule) n'ont qu'une porte | [39][40][42][44] |
| C7 | Variantes | **Un intérieur par type, recopié** à chaque lieu (décision du créateur relayée par la session commerces, 06/11) ; pour chaque lieu, un tirage : miroir, couleurs du style, petits objets déplacés ; les repères de jeu ne bougent pas | GTA V réutilise 2 plans de 24/7 partout [5] ; reproche du copié-collé [34], pardonné si le lieu sert [3] : le tirage évite les copies exactes |
| C8 | Zones | Chaque lieu : un avant public (salle, hall, accueil) et un arrière privé lisible par le décor (porte « privé », sol différent) ; la zone privée sert aux gardes et caméras (`VU_VIGILE`, `CAMERA_LIEU`) | Hitman [52] ; commissariat de GTA V : accueil libre, le reste interdit [10] ; Payday 3 (« zone privée » déjà citée par `TASKS/TM3-fonctions-elements.md`) |
| C9 | Coût permis | **Au moins 90 images/s de moyenne et 75 au pire 1 %** (choix du créateur, 06/11, Q4) ; au-delà, on réduit lumières, distances, objets, jamais le nombre de lieux ; textures de moins de 16 Mio par fichier | Mesures de la carte : 93 et 78 au tour 22, 97 et 84 au tour 26 (`Saved/Claude/TM3/fps.txt`), même machine (le PC du créateur) et même outil (`mesurer_fps.py`) ; aucun chiffre de jeu publié ; seule règle publiée : la taille des textures (FiveM [13]) |
| C10 | Portes | Commerces ouverts : la porte d'entrée s'ouvre seule à l'approche (joueur, PNJ, policier : même règle que celle dont la navigation a besoin, §5) ; fermés : verrouillée (crocheter E 6 s, forcer Maj + E 2 s : fouille) ; portes de service, bureaux, maisons : touche E ; angle 100°, ouverture en 0,6 s ; jamais refermée sur quelqu'un | Réglages de `AHotPointPorte` (`HotPointPorte.h` : `AngleOuvert` 100, `DureeS` 0,6 ; `Data/Joueur.csv`) ; méthode de navigation (§5) ; GD l.77 (durées) |
| C11 | Lumières | 2 à 4 lumières rectangulaires sans ombre par lieu ; aucune ombre par défaut ; une lumière à ombre seulement dans 2 ou 3 lieux phares (banque, bijouterie, commissariat), si la mesure de S10 le permet | Coût des ombres et des lumières : seule la mesure le dit (§5) ; Lumen Performance Guide [78] |
| C12 | Distances | Maillages et lumières de l'intérieur affichés jusqu'à 70 m (fondu des lumières de 60 à 70 m : un commerce ouvert ne paraît jamais éteint tant qu'on voit dedans) ; plaque de faux intérieur à partir de 60 m ; chargement chez le client à 120 m = 70 m + 50 m de marge pour le temps de chargement, vérifiée par l'essai de S10 (un intérieur qui apparaît en retard fait augmenter la marge) | Étiquette rouge des policiers à 50 m (`GAME_DESIGN.md` §8) et vue des policiers IA à 40 m (`Police.csv`, GD l.384) : au-delà, voir dedans ne sert plus au jeu ; 20 m de plus pour la vitesse |
| C13 | Verre | Une seule matière translucide simple, légèrement teintée ; vitrine en bas à 0,30 m du sol (allège) | §5 ; allège tirée des bases de vitrine de City Streets (`SM_Commercial_Base_Window_*_Glass`) à l'import |
| C14 | Verre et vue | Le verre bloque le passage, laisse passer la vue ; les balles le traversent et **la vitrine se brise**, réparée à la recharge (choix du créateur, 06/11, Q3) | §5 ; WD2 : on est repéré à travers le verre [27] ; Payday : les passants voient dedans [42][43] |
| C15 | Agent de navigation | Rayon 34 cm, hauteur 1,80 m : la capsule du joueur (`Data/Joueur.csv` : `rayon_capsule_cm` 34, `demi_hauteur_capsule_cm` 90) ; l'agent du moteur ne fait que 1,44 m de haut et passerait sous des meubles où le personnage ne passe pas ; marche 35 cm, pente 44° (moteur) | `Data/Joueur.csv` ; `E\Config\BaseEngine.ini` l.3038-3062 ; `RecastNavMesh.h` l.712-738 |
| C16 | Réverbération | Trois réglages : petite salle (commerces, bureaux), grand hall (banque, hypermarché, commissariat), hangar (entrepôt, garage) ; préréglages du moteur | `AudioVolume.h` l.152-174 |
| C17 | Menacer l'employé (07/11) | L'employé du comptoir est à **8 m au plus** de l'entrée et vu depuis elle (yeux du bandit à 1,65 m, torse de l'employé à 1,40 m) : le bandit qui entre peut le tenir en joue (bar-tabac : 7,0 m) | `GAME_DESIGN.md` §4 (décision du créateur du 07/11) ; contrôle dans `Tools/interieurs/verifier.py` |
| C18 | Grimper (07/11) | Un joueur passe par-dessus un comptoir ou un présentoir (obstacles jusqu'à 2,5 m) ; les policiers IA ne grimpent pas : chaque comptoir garde son passage de 2,00 m à son bout (C3) | `GAME_DESIGN.md` §3 (décision du créateur du 07/11) ; `Docs/Propositions/Relais-cachettes-carte.md` §5 |
| C19 | Mobilier des packs (07/11) | Un objet de pack prend la place d'une boîte du plan à **10 cm près** ; on corrige le plan, jamais l'objet (aucune déformation) ; jamais retourné en miroir (étiquettes) | fiche TM3i §2 bis ; packs du créateur copiés le 07/11 |
| C20 | Intérieurs génériques (07/11) | Le niveau d'entrée de chaque bâtiment, en kit : 50 à 150 objets en instances, aucune lumière dynamique ; tous ceux chargés (environ 22 dans 120 m, jusqu'à 50 au centre ; 699 bâtiments, carte-tm3) coûtent au plus 1,5 ms de carte graphique et 300 appels de dessin ; au-delà de 120 m et aux étages : faux intérieur (`InteriorCubemap`) | fiche TM3i S14 ; demande du créateur du 07/11 ; mesure de la banque du 07/11 (0,3 ms pour 1 980 objets sans lumières) |

**Tranché sans question** (sources ci-dessus) : la taille (C5), les variantes (C7), les portes (C10), les zones (C8), les sorties (C6), la méthode technique (§5). **Achats** : aucun sans le « oui » du créateur, pack par pack (`AGENTS.md` §7) ; on commence par le gratuit du projet et de sa bibliothèque.

**Comme un vrai criminel** (décision du créateur, 06/11 au soir, `GAME_DESIGN.md` §5, §6, §13) : tout civil et tout PNJ peut être braqué, frappé ou tué, et parfois il riposte. Pour les intérieurs (fiche S13) : des couvertures (comptoirs, rayons, d'au moins 1,05 m, C4) qui arrêtent les balles, un étui de l'arme du gérant posé derrière le comptoir et visible depuis l'entrée (session commerces, T06c O11), des chemins de fuite qui ne passent pas devant la caisse. Repères : le vendeur de GTA V peut riposter, celui d'Ammu-Nation tire [1][6] ; l'armurier de Mafia II se défend [31].

## 7. Questions au créateur (posées en une fois le 06/11 ; réponses : A, A, B, A, toutes les recommandations)

1. **Q1 — Le style** (croquis `Tools/interieurs/croquis/croquis_interieurs.html`) : A Midi chaleureux ; D Béton et néon ; ou B ou C (Riviera années 60, Moderne clair). **Recommandation : A pour tous**, avec des touches de D (carreaux, néons, rideau de fer) pour la Cité Nord, le port et le commissariat, et une version chic de A (marbre clair, laiton) pour la banque, la bijouterie et le yacht. Raison : le plus proche de la ville et des images d'ambiance (`STYLE.md` §1-§2), murs neutres qui laissent ressortir le bleu et l'orange des camps (`STYLE.md` §4), variété sans copier-coller [5][34].
2. **Q2 — Le premier intérieur** : A le bar-tabac des croquis, comme **intérieur témoin** sur notre carte d'essai (`Content/Interieurs/L_Interieurs_Essai.umap`, car il n'a encore ni place sur la ville neuve ni navigation), puis l'ordre du plan ; B l'ordre du plan (vague 1 : yacht et commissariat, pour le J2). Dans les deux cas, les vagues sont complétées (fiche S12 : vestiaire et cour en vague 1, planque en vague 2, tous les lieux du plan §3 en vague 4). **Recommandation : A** : c'est ce que tu as demandé en premier (« un vrai magasin »), et le plus simple pour vérifier la méthode (porte, lumière, police qui voit et entre, coût) avant le yacht.
3. **Q3 — Les balles et les vitrines** : A les balles traversent les vitrines sans les briser (aucun travail) ; B elles traversent et **la vitrine se brise** (éclats, vue libre ; réparée à la recharge du lieu) ; C vitrines pare-balles (la police voit à travers, les balles s'arrêtent : un canal de vue à part). **Recommandation : B** : c'est ce qu'attend un joueur de GTA, et une vitrine brisée raconte le braquage depuis la rue.
4. **Q4 — Le budget d'images par seconde des intérieurs** (aujourd'hui 97 de moyenne, 84 au pire 1 %) : A au moins 90 et 75 ; B aucune perte (97 et 84 : moins de lumières et d'objets) ; C au moins 60 (plus de lumières et d'ombres). **Recommandation : A** : la carte tenait 93 et 78 au tour 22, et les lumières sans ombre restent possibles.

**Décisions générales du plan qui bloquent ce système** (posées par la session d'origine) : 1 (la ville neuve devient la carte), 8 (intérieurs : on entre partout), 6 (horaires : lumière et rideau), 5 (bars et bars-tabacs au prototype), 4 (gérant : places des PNJ), 7 (gardes postés).

## 8. Sources

1. https://gta.wiki/w/Robberies
2. https://www.inverse.com/gaming/gta-6-world-map-explorable-interiors
3. https://www.gamingbible.com/news/gta-6-enterable-buildings-has-gamers-seriously-torn-294334-20250908
4. https://www.gtaboom.com/Why_Does_GTA_5_Have_So_Few_Interiors
5. https://www.grandtheftwiki.com/24-7
6. https://gta.wiki/w/Ammu-Nation_(HD_Universe)
7. https://gta.wiki/w/Fleeca
8. https://gta.wiki/w/Pacific_Standard_Public_Deposit_Bank
9. https://www.grandtheftwiki.com/Vangelico%27s_Fine_Jewelry
10. https://www.grandtheftwiki.com/Mission_Row_Police_Station
11. https://www.sportskeeda.com/gta/list-explorable-interiors-gta-online-gta-6
12. https://thegtaplace.com/forums/topic/28335-why-is-the-restaurants-in-gta-vyou-cant-enter-inside
13. https://space-node.net/blog/fivem-mlo-interiors-guide-2026
14. https://fivemx.com/blog/how-to-create-fivem-mlos
15. https://forum.cfx.re/t/onesync-people-stuttering-blinking-and-going-invisible-inside-interiors-mlos/778397
16. https://dev.to/fivemmlos/toggling-mlo-entity-sets-in-fivem-and-keeping-them-in-sync-for-every-player-56ee
17. https://farm-scripts.tebex.io/package/7183530
18. https://forum.cfx.re/t/server-texture-loss/1667553
19. https://twinfinite.net/guides/red-dead-redemption-2-how-to-wait-and-pass-time/
20. https://www.rdr2.org/forums/topic/1943-holding-up-doctor-in-valentine
21. https://www.rdr2.org/forums/topic/123-interiors/
22. https://wccftech.com/rdr2-nuts-physics-detailed-interiors/
23. https://eip.gg/cyberpunk-2077/news/night-city-wire-episode-2-qa-part-2/
24. https://www.thegamer.com/cyberpunk-2077-unlocked-door-night-city/
25. https://gamerant.com/cyberpunk-2077-missing-feature-shooting-range/
26. https://steamcommunity.com/app/1091500/discussions/0/3413181885098627109
27. https://uat4.www.digitaltrends.com/gaming/watch-dogs-2-review
28. https://gamingbolt.com/watch-dogs-legions-world-will-have-dozens-of-fully-fleshed-out-explorable-interiors
29. https://www.gamerguides.com/watch-dogs-legion/review
30. https://www.gamespot.com/mafia-definitive-edition/user-reviews/2200-12825176/
31. https://www.gamepressure.com/mafiaii/chapter-14-stairway-to-heaven-p-2/z62677
32. https://www.dualshockers.com/review-sleeping-dogs/
33. https://escapistmagazine.com/?p=58407
34. https://www.trustedreviews.com/reviews/saints-row-2022
35. https://saintsrow.wiki/wiki/Store_Hold-Up
36. https://www.rockstargames.com/VI (GTA VI : aucun chiffre officiel d'intérieurs ; les pourcentages qui circulent sont des rumeurs, écartées)
37. https://stealthygaming.com/rob-jewelry-store-jailbreak/
38. https://jailbreak.fandom.com/wiki/Robberies_%26_Heists
39. https://jailbreak.fandom.com/wiki/Rising_City_Bank
40. https://jailbreak.fandom.com/wiki/Gas_Station
41. https://mad-city.fandom.com/wiki/Bank
42. https://payday.fandom.com/wiki/Jewelry_Store
43. https://payday.fandom.com/wiki/Four_Stores
44. https://payday.fandom.com/wiki/Bank_Heist
45. https://payday.fandom.com/wiki/No_Rest_For_The_Wicked
46. https://80.lv/articles/designing-highly-replayable-stealth-levels-for-payday-2/
47. https://steamcommunity.com/app/218620/discussions/8/312265589448215235/
48. https://steamcommunity.com/app/218620/discussions/8/3075370110242009721/
49. https://gta.fandom.com/wiki/The_Fleeca_Job
50. https://blog.voxagon.se/2020/11/05/teardown-design-notes.html
51. https://store.steampowered.com/app/704850/Thief_Simulator/
52. https://www.gamedeveloper.com/design/mapping-out-the-subtle-social-cues-throughout-i-hitman-i-s-level-design
53. https://book.leveldesignbook.com/process/blockout/metrics
54. https://www.worldofleveldesign.com/categories/ue4/ue4-guide-to-scale-dimensions.php
55. https://developer.valvesoftware.com/wiki/Dimensions/Left_4_Dead
56. https://dev.epicgames.com/documentation/en-us/fortnite/architectural-modeling-guidelines-in-unreal-editor-for-fortnite
57. https://www.insee.fr/fr/metadonnees/nafr2/sousClasse/47.11C
58. https://www.insee.fr/fr/statistiques/1281004
59. https://www.insee.fr/fr/metadonnees/nafr2/sousClasse/47.11F
60. https://www.insee.fr/fr/statistiques/8727513
61. https://ac-franchise.com/article/les-magasins-des-stations-service-total-se-defont-du-tout-carburant
62. https://www.etreproprio.com/immobilier-26378264-vente-dpt-haute-garonne-31-a-vendre-toulouse-centre-tabac-presse-loto-de-73-m-ebe-175-000-euros-toulouse
63. https://tirsportifchabris.fr/blog/armurerie-val-le-havre
64. https://www.moneyvox.fr/votre-argent/actualites/40270/au-18-quai-a-rennes-bnp-paribas-teste-le-conseil-bancaire-en-mode-detente
65. https://questions.assemblee-nationale.fr/dyn/16/questions/QANR5L16QOSD354.pdf
66. https://gouvernement.lu/fr/actualites/toutes_actualites/articles/2021/03-mars/30-kox-inauguration.html
67. https://www.pss-archi.eu/immeubles/FR-06088-27309.html
68. https://www.mairie-villetaneuse.fr/files/villetaneuse/actus/plu/plu07_reglement.pdf
69. https://www.cnfpt.fr/sites/default/files/mem_ns_rdc_redux.pdf
70. https://www.finistere.gouv.fr/index.php/contenu/telechargement/4785/30362/file/FICHE_4.pdf
71. https://vendee.gouv.fr/contenu/telechargement/7217/62946/file/Regards_croises_Fiche_3_Allee.pdf
72. https://www.gers.gouv.fr/contenu/telechargement/15526/121856/file/Guide%20commerces.pdf
73. https://dev.epicgames.com/documentation/en-us/unreal-engine/level-instancing-in-unreal-engine
74. https://forums.unrealengine.com/t/packedlevelactors-workflow-and-best-practices-clarifications/1797249
75. https://issues.unrealengine.com/issue/UE-256471
76. https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine
77. https://forums.unrealengine.com/t/packed-level-actor-hlod-exclude-from-hlod-levels/2690789
78. https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine
79. https://tomlooman.com/unreal-engine-5-8-performance-highlights/
80. https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine
81. https://dev.epicgames.com/documentation/en-us/unreal-engine/using-lighting-channels-in-unreal-engine
82. https://dev.epicgames.com/documentation/en-us/unreal-engine/shading-models-in-unreal-engine
83. https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh
84. https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-network-dormancy-in-unreal-engine
85. https://docs.unrealengine.com/4.27/TestingAndOptimization/PerformanceAndProfiling/CSVProfiler
86. https://www.grandtheftwiki.com/Clothing_in_GTA_V
87. https://gta.wiki/w/Clothing_in_GTA_San_Andreas
88. https://gta.wiki/w/Los_Santos_Customs
89. https://gta.wiki/w/Premium_Deluxe_Motorsport
90. https://gta.wiki/w/Galaxy_Super_Yacht ; https://gameplay.tips/guides/4757-gta-5.html
91. https://gtaintel.com/news/san-andreas-all-safehouses-and-properties ; https://www.grandtheftwiki.com/Redsands_West_Safehouse

## Vérification

- Recherche web du 06/11 par deux agents (pages lues, paraphrasées ; aucun téléchargement, aucun compte) ; Reddit inaccessible à nos outils. Notes complètes, hors Git : `Saved/Claude/TM3i/recherche/` (`recherche_jeux_monde_ouvert.md`, `recherche_braquages_tailles.md`, `methode_ue58.md`).
- Lecture des en-têtes et du code du moteur 5.8 par un agent ; les lignes marquées ✔ au §5 ont été relues une à une par la session (06/11).
- État du projet relu par un agent (chemins et lignes cités dans la fiche `TASKS/TM3i-interieurs.md`, partie « Ce qui existe aujourd'hui »).
- Sans source fiable (écrit, jamais inventé) : surface moyenne d'un bar-tabac, d'une agence bancaire, d'un commissariat de quartier français, d'une salle des scellés, d'un intérieur de yacht ; taille des intérieurs de GTA V ; police IA qui entre dans un magasin de GTA V ; nombre officiel d'intérieurs de GTA VI.
