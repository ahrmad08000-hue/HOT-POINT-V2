# POINT CHAUD — Bible visuelle

> **Direction du créateur (12/11/2026)** : « **Stylized 3D – Semi-Cartoon Realism** », choisie aussi pour **alléger le projet au maximum**. Le style et l'allègement (§10) vont ensemble : un asset beau mais lourd ne passe pas. **Précision du créateur (12/11, après-midi)** : un rendu **très dessin animé et très coloré, comme *ROB RUN* ou *Fortnite*** ; ces deux jeux sont les repères principaux.
> Couleurs et chiffres : hypothèses de départ. La bible se fige après le test de style (§9), jugé par le créateur.
> Règle de travail du créateur pour tout le visuel (04/11) : montrer d'abord plusieurs croquis ou un premier essai, et construire ou faire une série seulement après son choix (§8).

## 1. La direction en une phrase

Une ville française méditerranéenne inventée, en **3D stylisée semi-cartoon** : proportions un peu exagérées, formes simples et lisibles, **couleurs pleines peintes à la main**, peu de détails fins, lumière chaude de fin de journée. Repères de rendu : *Fortnite*, *Overwatch 2*, *Sea of Thieves*, *Valorant*, *Rocket League*, *Splitgate 2*, *Sunset Overdrive*, *Brawl Stars 3D*, *High on Life*, *Jailbreak* modernisé. **Personnages, voitures et décor ont un seul et même style.** Ni photo réaliste, ni dessin animé plat, ni low-poly à facettes.

**Calage du style (créateur, 12/11 au soir).** Devant les packs « Cozy Cartoon » proposés : « le style est trop enfantin, très loin des graphismes de ROB RUN ou de Fortnite ; ces assets sont des 10/20 ». Ce que montrent les images officielles de *ROB RUN* (page Steam, vues le 12/11 ; copies de travail : `Saved/Claude/Style/references_robrun/`) : **du réalisme stylisé, pas du dessin animé** : modèles détaillés aux proportions réelles, matières propres et brillantes, **couleurs vives et saturées**, lumière de plein soleil (palmiers, façades modernes, ciel bleu), voitures modernes aux formes nettes et à la peinture brillante (berlines, SUV, voitures de police), personnages aux proportions réelles légèrement stylisés, intérieurs riches (banque en marbre et or, bar néon). **À refuser** : le « mignon », le jouet, le low-poly, les aplats sans matière, les traits noirs autour des objets. **Conséquence** : les packs réalistes déjà fournis par le créateur (banque, commissariat, supérette, ville) sont **proches de la cible** : on les garde, on nettoie et on avive leurs matières et la lumière ; on ne les remplace pas par des packs dessin animé.

**Immeubles : la version A, couleurs vives (créateur, 13/11).** Devant deux immeubles témoins faits en local avec le même kit de façade (A : enduits saumon et jaune, volets turquoise et verts, encadrements blancs, stores rayés ; B : pierre et chaux, accents sourds), le créateur a choisi « A, couleurs vives ». Aucun pack d'immeubles, même gratuit, n'avait le style voulu. Règles qui en découlent : les immeubles de la ville sont faits avec le kit de façade de la fiche `TASKS/TF1-facades-stylisees.md` (outil `Tools/facades/`), dans des accords de couleurs vives qui varient d'un immeuble à l'autre ; **pas de balcons** (« inutiles pour le moment, seulement décoratifs ») ; ce qui sert au jeu passe d'abord (commerce où l'on entre, toit accessible, lisibilité des lieux à braquer) ; enseignes inventées. Images : `Saved/Claude/TF1/jeu_1_avant_apres.png`.

**Le style visé est un dessin animé stylisé, comme Fortnite et ROB RUN (créateur, 13/11, 12 h 30) — cette précision passe avant le « réalisme stylisé » écrit plus haut.** Ses mots : « A, couleurs vives, que j'ai choisi pour notre map : ce serait illogique que ces bâtiments que je vois restent de cette manière. De plus ils ne respectent pas le design que je cherche ; les structures qui ne respectent pas les designs de ce type, les supprimer. On cherche vraiment quelque chose de dessin animé comme Fortnite / ROB RUN, style cartoon stylisé, technologies modernes ; normalement Unreal propose ce genre de fonctionnalité, pas besoin de tout recréer. » Règles : (1) **toute la carte** suit le style A (formes nettes, couleurs vives, matières propres) ; (2) **toute structure qui ne le suit pas est retirée ou refaite** (immeubles à façades plates, bâtiments réalistes des packs) : aucun mélange durable de deux styles ; (3) **on ne refait pas tout à la main** : le rendu cartoon vient d'abord des fonctions d'Unreal (dans la 5.8 : Substrate, déjà activé chez nous, et son rendu « Toon » expérimental, `r.Substrate.Experimental.ToonUnifiedDiffuse`, `Engine/Source/Runtime/Renderer/Private/Substrate/Substrate.cpp` ; matières maîtresses et post-traitement ; pack gratuit `Content/StylizedMaterials`), appliquées à ce qui existe (arbres, voitures, objets, personnages, bâtiments gardés) ; (4) « dessin animé » ne veut pas dire « enfantin » : les packs « cozy cartoon » restent refusés (10/20) ; les références sont Fortnite et ROB RUN.

**LA CIBLE FINALE EN 8 IMAGES (créateur, 13/11, 18 h 30 : « voici à quoi doit ressembler le jeu final »).** Images rangées dans `Saved/Claude/Style/references_createur_1311/` (`cible_1` à `cible_8`). C'est la référence visuelle du jeu ; en cas de doute sur le style, ce sont elles qui tranchent. Ce qu'elles montrent : (1) **lumière** : fin d'après-midi dorée, ombres longues et colorées (violet, bleu), ciel bleu vif à nuages roses, sols qui reflètent ; la nuit : pluie, néons, flaques de lumière ; (2) **décor** : ville française stylisée, pierre claire aux blocs bien dessinés, volets bleus, pavés, lanternes, bornes, verrières à charpente verte (gare, marché couvert), auvents rayés, enseignes en français (Boulangerie, Fromagerie, Supérette, Banque, Marché du Centre), beaucoup de plantes, de fleurs et de bacs, une colline avec un grand édifice comme repère visible de partout, fleuve et ponts, port à grues et conteneurs, marina et yacht, campagne (vignes, éoliennes) ; (3) **personnages** : proportions dessin animé façon Fortnite (visages simples, grands yeux, mains et chaussures un peu fortes), tenues réalistes (sweat à capuche, pantalon cargo, sac à dos, gilet tactique, cagoule) ; (4) **voitures** : formes réalistes, peinture brillante, feux qui éclairent, reflets nets ; vue au volant avec compteur ; (5) **lieux à braquer** : bijouterie aux vitrines éclairées, banque (hall, coffre rond), supérette, armes sur un établi ; **forces de l'ordre** en bleu marine avec SUV à bandes ; (6) **interface** : boussole en haut, mini-carte ronde en haut à droite avec le nom du quartier, menus sombres à cartes arrondies (personnalisation, inventaire, carte de la ville). Ordre de travail qui en découle : la lumière et le ciel d'abord (le plus grand effet pour le moindre coût), puis les matières (pierre, pavés, bois), puis la densité de la rue (plantes, auvents, enseignes, étals), puis les personnages, enfin l'interface. Aucune vraie marque : les noms et logos visibles sur ces images sont à inventer pour le jeu.

**MOINS DE COULEUR, PLUS DE NATUREL (créateur, 26/12, devant la cathédrale) — cette précision passe avant « couleurs vives et saturées ».** Ses mots : « le château est vraiment beaucoup trop coloré », « c'est pas assez naturel », « les nuages font trop foncé durant la nuit », « juge honnêtement chaque image, compare-les à des jeux AAA ». Règles : (1) les formes restent stylisées et nettes (ses 8 images), mais **les matières et la lumière sont vraies** : pierre grise à peine chaude, salie au pied et sous les coulures, ardoise grise, vitrail sombre vu du dehors le jour ; (2) **une seule lumière domine** ; les couleurs fortes sont réservées à ce qui sert au jeu (camps, enseignes, voitures) ; (3) **le lointain pâlit** (air), les nuages n'ont ni liseré ni rose peint, et la nuit ils sont plus clairs que le ciel ; (4) chaque photo se note sur 20 à côté d'une vraie image de jeu AAA (barème et notes : `TASKS/TG1-graphismes-ville.md`, « Juger face aux AAA »).

**FILM D'ACTION CRIMINEL MODERNE (créateur, 27/12) — cette direction passe avant toutes les précédentes.** Rendu **semi-réaliste inspiré de GTA**, lisible avant d'être photoréaliste. Deux mondes qui s'opposent : une **ville côtière moderne** aux tons neutres (gris béton, asphalte sombre, verre bleuté) et un **désert** chaud et poussiéreux (ocre, sable, jaune pâle, roche brune). Contrastes de lumière forts. Couleurs vives **réservées** : orange fluo des détenus, doré du butin, bleu de la police ; jamais sur les murs. Personnages aux proportions réalistes et textures épurées, street-wear et tactique. Planques brutes (tôle, bois, béton), cibles luxueuses. Effets et interface sobres. Contours marqués et grain : **images promotionnelles et écrans de chargement seulement**. Ce qu'elle remplace : « couleurs vives » des immeubles (version A), le « dessin animé façon Fortnite », et la palette des 8 images du 13/11. Les vingt points, les décisions et le plan : `TASKS/DA1-direction-2712.md`.

**CHARTE FORTNITE × ROB RUN (créateur, 28/12) — cette direction passe avant toutes les précédentes, dont celle du 27/12.** ROB RUN dit quoi montrer (ville moderne, voitures, ambiance criminelle) ; Fortnite dit comment le fabriquer (formes stylisées, matières peintes, lumière, finitions). Ni photoréalisme, ni enfantin, ni cubique, aucune photo collée. Règles et palette : `TASKS/DA3-charte-fortnite-robrun.md`.

## 2. Les références du créateur

Images rangées sur le PC du créateur (`Saved/`, hors Git) :

- **Personnages** : les packs du projet (`Content/Modular_Police`, `Content/Soldier_03`) donnent les tenues et la silhouette ; ils passent au matériau maître stylisé (§10). Aucun MetaHuman.
- **Civils** : visage lisse et simplifié, couleurs franches, jamais une vraie personne ; le civil n°1 (`Saved/Claude/TM3/trellis2/civil_1/`) est refait dans le style semi-cartoon.
- **La vision de la ville** (04/11, deux planches « voila un peu ce que javais imaginé » et une image de menu) : `Saved/Claude/TM3/croquis/references/vision_jeu_1.webp` à `vision_jeu_3_menu.webp` : ville française moderne, barres beiges, cité, zone commerciale, port, commissariat, concession, ville côtière.
- **Images d'ambiance** (04/11, faites avec ChatGPT) : `Saved/Claude/TM3/croquis/ambiance/` (vue du ciel, cité nord, zone commerciale, corniche). Le créateur en a fait la cible du décor (05/11 : « créer des vrais décors sont les images qu'on a généré avec ChatGPT » ; « je veux que tout ressmeble a maximum au iamge »), à rendre en semi-cartoon, pas en photo.
- **Les voitures** : les 20 carrosseries du 04/11 (`Content/Vehicules/Carrosseries/`, session voitures) donnent le niveau de détail des véhicules.
- **Ambiance commune** : lumière dorée, cité vivante, détails de rue (bornes, scooters, grillages, snacks).

## 3. Formes et matières

- **De vrais lieux, faits avec les assets du créateur** (règle du créateur, 12/11) : on ne construit pas un lieu « pour construire un lieu ». Chaque lieu part d'un asset que le créateur fournit, puis on l'**adapte à la carte** (taille, entrées, ruelles autour) et **au style dessin animé** (matériau maître, couleurs vives, formes simplifiées). S'il n'y a pas d'asset pour un lieu, on applique « Demander avant de créer » (§8).

- **Un seul rendu** : le rendu normal d'Unreal avec **un matériau maître stylisé** pour tout le jeu (§10) ; chaque asset n'en est qu'une instance. Le Toon de Substrate sert seulement dans une scène de comparaison.
- **Personnages** (joueurs et civils) : têtes et mains légèrement agrandies, silhouettes reconnaissables de loin, visages lisses, tenues en aplats de couleur. Toute la diversité (peau, corpulence, âge, cheveux, barbe) : `GAME_DESIGN.md` §6.
- **Bâtiments** : volumes nets et un peu exagérés (toits, balcons, stores, enseignes épaisses), arêtes biseautées visibles, usure peinte (coulures, taches) et jamais de ruine. Intérieurs faits de **kits modulaires** partagés.
- **Végétation** : feuillage en grosses masses lisibles (pas de feuilles une à une), troncs simples.
- **Véhicules** : carrosseries un peu ramassées, roues bien visibles, arêtes nettes ; marques, logos et livrées fictifs, police comprise.
- **Textures** : **couleur peinte + masques simples** ; le détail vient de la forme et du dégradé, pas de la photo. Pas de texture photo brute ; une photo libre (Poly Haven, ambientCG) peut servir de base retouchée.
- **Armes à la première personne** : formes exagérées et lisibles, aucune marque.
- **Contour** : pas de contour noir sur tout l'écran ; un léger liseré seulement si le test de style (§9) le gagne.
- **Jugement** : beauté, lisibilité de loin, accord personnages / voitures / décor, ressemblance avec la vision du créateur, et **respect des budgets du §10**. Barre : 18/20 contre les jeux du §1.

## 4. Couleurs

| Usage | Couleur | Code |
| --- | --- | --- |
| Ciel de fin de journée | Orange, rose, violet | #F6A15B, #E77A8C, #7B6FB0 |
| Béton des cités | Beige chaud, ombre rosée | #E8D2B4, #B89A86 |
| Route | Gris bleuté | #5A5A66 |
| Police (repère) | Bleu | #1F4FB8 (gyrophare #3A7BFF) |
| Bandits (repère) | Orange | #F26A1B |
| Commerces | Rouge snack, jaune, vert | #D93A2B, #F2C230, #4FA35A |
| Végétation | Vert clair, vert foncé | #6E9B3A, #3F6E2B |

- Couleurs **franches**, textures peintes ; pas de grisaille photo.
- Le bleu et l'orange des camps restent les couleurs les plus fortes de l'écran : on repère un policier ou un bandit d'un coup d'œil. Sur les civils et le décor, pas de grandes surfaces de bleu ou d'orange vifs (un petit détail, comme les bandes d'une barrière, reste permis).

## 5. Lumière

- Au départ de chaque partie : **fin de journée dorée**, ombres douces et longues, ciel coloré.
- **L'heure tourne et la météo change** (décision du créateur, 05/11 ; `GAME_DESIGN.md` §6) : une journée de jeu en 2 heures (1 h de jeu = 5 min réelles ; décision du créateur, 06/11 au soir) ; soleil, nuages, pluie, orage, brouillard (`Data/VilleNeuve/Meteo.csv`). La nuit reste lisible : lampadaires, fenêtres allumées, on voit la route. Sur la ville neuve.
- Pas de ray tracing. Éclairage : **Lumen Lite** (5.8, réglages `ARCHITECTURE.md` §1). Reflets faibles : compensés par des couleurs vives et un léger reflet peint dans le matériau maître.
- Ombres douces, ambiance colorée (ombres chaudes ou violettes, jamais grises ou bleues froides).

## 6. Interface (HUD)

- Mini-carte ronde en bas à gauche.
- **Jauge de chaleur à nous, à 4 paliers** (pas les 5 étoiles de GTA). Idée de départ : 4 flammes, ou un thermomètre qui passe de l'orange au rouge.
- Santé, arme, munitions, butin porté, viseur au centre.
- Message court de la touche E au centre-bas (« E — Monter »), avec une barre de progression pour les actions longues.
- Police : livrées marquées ou banalisées, couleurs et identités visuelles exclusivement fictives, conçues pour POINT CHAUD.

## 7. Interdits visuels

- Aucune marque, aucun logo, insigne, nom commercial ou marquage réel : tout est fictif et original.
- Pas de représentation graphique du sang ni du gore. La violence de gameplay reste autorisée.
- Aucun symbole religieux, politique ou de groupe réel sur les tenues et les murs.

## 8. Ressources (modèles 3D, textures, sons)

**Règles**
- **Modèles 3D générés : TRELLIS.2 uniquement, sur le PC du créateur** (décision du 05/11 : « utilisé uniquement ce logcielléla sur mon pc »). Meshy et Tripo sont abandonnés ; l'abonnement Tripo Pro seulement si le créateur le décide. Image de départ : ChatGPT (dans le Chrome du créateur) ou ComfyUI, toujours en « stylized 3D semi-cartoon game asset, hand-painted, simple shapes ». Chaque modèle généré est ramené aux budgets du §10 (Blender) avant import. La carte graphique est partagée entre les sessions : une génération à la fois.
- **Bibliothèques gratuites** : BlendSwap (outil branché à Claude Code ; licence lue modèle par modèle : une licence CC BY oblige à citer l'auteur), Poly Haven et ambientCG (CC0, textures), Fab gratuit (pour les personnages entiers, le créateur, 06/11 : « oui bien sûr ajoute tout ce qui est gratuit et qui peut servire » ; c'est lui qui les ajoute à sa bibliothèque Fab), BlendKit (proposé par le créateur le 05/11, pas encore essayé). Kenney et Quaternius (low-poly) ne sont plus la référence ; les packs Kenney déjà importés restent dans le décor d'essai.
- **Outils** : Blender 5.2 (construction, nettoyage), ChatGPT (images, retouche de captures), ComfyUI si utile. Un autre logiciel, le créateur le fournit « a conditon quelle soit en local et gratuit » (05/11).
- **Payant** : le créateur l'accepte « même si c'est payant », mais chaque achat ou abonnement attend son « oui » écrit (`AGENTS.md` §7).
- **Demander avant de créer** (règle du créateur, 12/11) : avant toute création (modèle 3D, texture, son, animation, intérieur…), la session demande au créateur **3 assets** pour ce besoin (trois choix, même payants, chacun noté sur 20, avec lien ou nom du pack). Elle crée elle-même **seulement si le créateur ne peut pas les fournir**.
- **Chaque reprise** (téléchargement, modèle généré) est notée dans `Docs/Licences/LISTE.md`. Un premier essai est montré au créateur avant une série (exemple : un civil avant les 17).
- **Sons** : Sonniss (libre de droits pour un usage commercial), Kenney. Les sons de moteur du dossier `MODELES_3D` fourni par le créateur sont permis pour les 20 voitures jouables (décision du créateur, 06/11 vers 23 h, fiche `TASKS/TC1-voitures-3d.md`, question 4 = C).

**Candidats**

| Ressource | Pour | Remarque |
| --- | --- | --- |
| Game Animation Sample (Epic, Fab gratuit, ajouté par le créateur le 06/11) | Civils : démarrages, arrêts, demi-tours | Facultatif ; à recibler une fois vers le mannequin (`TASKS/TM2-methode-civils.md`) |
| Kit de vêtements à la taille du mannequin Unreal (BlendSwap n°28676, CC0) ; gilet jaune (n°28234, CC BY 4.0 : auteur à citer) | Civils | Pas encore pris |
| Quaternius Universal Animation Library 1 et 2 | T05 (marche, course, tir, mêlée) | CC0 ; squelette à recibler |
| Kenney Impact Sounds | T02h, T05 | 130 sons de chocs |
| Sonniss GDC 2026 (7,5 Go) | T02i, T05, T06 | Contenu à vérifier (sirène, ambiance de ville) |
| [Free Vehicle Sounds](https://moneywithjjcom.itch.io/free-vehicles-sounds) (itch.io, gratuit) | T02i | Klaxon, portière, clé de contact, ambiances : **à vérifier à l'ouverture** |
| [Vehicle SFX Free](https://heyheythere.itch.io/vehicle-sfx-free) (itch.io, CC BY 4.0) | T02h, T02i | Pneus éclatés, collisions, portes ; attribution à inscrire dans `Docs/Licences/LISTE.md` ; **à vérifier à l'ouverture** |

**Manques connus**
- **Civils** : aucun pack civil ; ils sont générés (TRELLIS.2) puis reçoivent le squelette du mannequin (`TASKS/TM2-methode-civils.md`).
- Objets uniques de la ville neuve (fontaine, statue, kiosque…) : à générer ; seul le palmier est fait.
- Armes : modèles 3D du Modern Guns Bundle (`Content/InfimaGames/`, 8 armes dont une mitrailleuse légère, sans son) ; le pack d'armes que le créateur fournira (06/11) donnera les modèles et les sons.
- Armurerie : aucun pack.
- **Sirène de police et ambiance de ville** (fond de ville, scooters, musique, voix lointaines) : à chercher (Sonniss) ou à fabriquer, au choix de T02i.
- Pas encore cherchés : animation de conduite assis.

## 9. Test de style (TSA)

Dans la ville neuve : un coin de rue à l'heure dorée avec un civil, un policier et un bandit, une voiture de chaque camp, un scooter, une façade et un intérieur ; **vue à la première personne** (bras + pistolet) et **vue en voiture**. **Trois versions** du semi-cartoon, notées sur 20 (règle du créateur), avec la taille disque et les images/s de chacune. Le créateur choisit, puis cette bible est figée. Plan : `TASKS/TSA-style-allege.md`.

## 10. Allègement (budgets)

Tout asset du jeu respecte ces budgets. Ce sont des **hypothèses** de départ, corrigées après les mesures de TSA ; un dépassement se justifie dans la fiche.

| Élément | Triangles (LOD0) | Textures max | Matériaux |
| --- | --- | --- | --- |
| Personnage joueur / policier | 25 000 | 2048 (corps), 1024 (tête, armes) | 2 instances au plus |
| Civil | 12 000 | 1024 | 1 à 2 instances |
| Voiture jouable | libre si Nanite (tôle opaque, géométrie d'origine) ; vitres et feux hors Nanite : 40 000 | 2048 (atlas carrosserie) | 3 instances au plus |
| Voiture de circulation | 12 000 | 1024 | 2 instances au plus |
| Arme 1re personne | 10 000 | 1024 | 1 instance |
| Bâtiment (façade, Nanite) | libre si Nanite | **trim sheets** 2048 partagées | 4 instances au plus |
| Pièce de kit d'intérieur | 2 000 | trim sheets partagées | 2 instances au plus |
| Petit objet (rue, mobilier) | 1 500 | 512 ou atlas | 1 instance |

- **Un seul matériau maître** `M_HP_Stylise` (couleur peinte, dégradé, usure, reflet peint) et quelques variantes (verre, eau, feuillage, émissif). Interdit : un matériau maître par pack.
- **Textures** : plafonds ci-dessus imposés par groupes de textures (`Config/DefaultDeviceProfiles.ini`) ; couleur + un seul masque regroupé (rugosité, usure, émissif) ; pas de carte de relief fine si la forme suffit.
- **Atlas et trim sheets** partout où c'est possible : un bâtiment ne charge pas ses propres textures.
- **Nanite** pour le décor statique (bâtiments, rochers, gros objets) et **la tôle opaque des voitures** (décision du chef, 30/11 : l'allègement maison des carrosseries créait trous, facettes et faces à l'envers ; on garde leur forme d'origine ; coût mesuré en poursuite à 14 voitures) ; **LOD** automatiques (3 niveaux) pour personnages, voitures, armes, végétation animée. **HLOD** de World Partition pour le lointain.
- **Packs fournis** : on n'importe que ce qui sert ; ce qui n'est référencé par rien quitte le projet vers la bibliothèque hors dépôt (`D:\Hot Point\HotPoint_Assets\`), sans suppression.
- **Cibles mesurées** (hypothèses) : 90 images/s de moyenne et 75 au pire 1 % sur le PC du créateur en poursuite à 14 joueurs ; mémoire vidéo ≤ 6 Go ; jeu installé ≤ 20 Go ; dossier `Content` du projet réduit d'au moins 40 % par rapport à la mesure de départ.
- **Vérification automatique** : `Tools/style/verifier_budgets.py` liste tout asset hors budget ; il passe avant chaque fusion d'un lot visuel.
