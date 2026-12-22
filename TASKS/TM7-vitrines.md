# TM7 · Les vitrines de Ville-Neuve

## Champ

Enrichir les travées vitrées fermées sans gêner les accès, la lecture des lieux de jeu, les collisions ou les vitres cassables. Graphisme en volume, étalages avec relief, lampes et éclairage lié au ciel. Cadrages témoins 80 à 85 en partie.

## Méthode

Reprendre la chaîne locale des pièces de façade de Tools/facades/kit.py et importer.py (Blender 5.2, FBX aux couleurs de sommets, occlusion cuite, matériau commun, instances groupées). La règle de la rue vers +Y et les cotes sont celles de Tools/facades/immeuble.py, Tools/ville_neuve/facades_kit.py et HotPointCiel.cpp. La vitrine est en retrait de 15,6 cm et une étagère existante commence à 23 cm dans le centre. Garder une réserve de chaque côté. Le quartier hors des meubles provisoires autorise un relief plus profond. Ne pas modifier le code du ciel ni ses acteurs générés à l'exécution.

Contrôler le calage sur les vrais vitrages existants, exclure toute baie de porte et toute vitrine de lieu jouable. Vérifier les distances de disparition et le contraste de nuit (MPC_VN_Meteo). Aucun éclairage dynamique supplémentaire par étalage. Contrôle en jeu nécessaire pour juger les intersections.

## Livraison locale

Six modèles originaux et un matériau commun. 2 954 étalages vérifiés après rechargement, sur 2 960 baies correspondantes. Six baies écartées près des lieux jouables. Relief réduit sur 1 808 travées pour conserver le mobilier existant. Les étalages restent décoratifs, sans collision ni ombre portée dynamique. Extinction à 62 m. La vapeur et les reflets des disques sont animés dans le matériau.

Reconstruction avec Blender 5.2 en arrière-plan sur Tools/facades/etals.py, puis lancer_unreal.py importer_etals --rendu et lancer_unreal.py poser_vitrines après verrouillage. TM7_CONTROLE=1 sur ce dernier vérifie la pose sans écriture sur la carte. Après régénération des repères, exécuter python -B Tools/ville_neuve/ambiance_vitrines.py --ecrire puis relancer sans option. Sources des réglages dans HotPointAmbiance.cpp, SourcePlusProche et Ambiances.csv. 57 cafés espacés de 90 m ou plus, deux bars, un snack et la basilique. Portée du café de 12 m, entre 8 h et 21 h 30 avec fondu.

Six tests Python réussis. Unreal avec AudioMixer valide TSA.Calcul, Sons et Solo. TSA.Donnees échoue encore ligne 303 sur la géographie de l'ancien plan, sans barrage ni autoroute sur le nouveau. Pas de validation à l'oreille. Relecture indépendante suivie de corrections des soucoupes, des appels de supporters et de la sélection des modèles. Vérification visuelle de la couleur des fleurs après correction du réimport FBX.

Mesures au départ à 3440 × 1440 sur 2 305 images après chauffe, 31 puis 51 images/s, pire 1 % de 25 puis 36. Hauteur du joueur différente entre essais, aucune attribution de gain. Alerte préexistante sur le comptage des voitures, 27 avant et après contre 6 attendues, aucune sous le seuil. Captures en jeu 80 à 88 dans Saved/Claude/TM3/photos_jeu. Deux générations ElevenLabs refusées par le service, aucun résultat ni débit confirmé. Aucun achat. Sons du projet et graphisme procédural local.
