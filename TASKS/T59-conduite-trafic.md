# T59 • Conduite, audio et circulation

En cours, 12 décembre 2026. Lot isolé sur la base d54e46963. Aucun changement de carte, de règle de progression ou de paramètre du créateur.

## Méthode et critères avant intervention

- P1 et P4. Contrôler en lecture seule les chemins du pack et les tables du jeu. Relever les classes déclarées dans les en-têtes des ressources du pack sans les charger. Projeter les points du mobilier sur le tracé du QUAI_PORT de la Ville Neuve. Un point dans la chaussée mérite un contrôle visuel. Le test ignore les dimensions des objets et ne démontre aucune collision.
- P2. Dans HotPointConduitePoursuite.cpp, une voiture qui glisse à 20 m/s sur le côté avec une vitesse longitudinale nulle peut enclencher la marche arrière après le délai du CSV. Reprendre la vitesse déjà calculée dans le plan des roues. Vérifier les deux côtés, le retour à l'arrêt et le délai à 30, 60 et 120 Hz. Préserver la caméra conformément à GAME_DESIGN.md §6.
- P3. Dans HotPointSonVoiture.cpp, la sirène et le klaxon acceptent un rapport de fréquence négatif après un saut de l'écoute. Appliquer le plafond doppler_max déjà utilisé dans HotPointSonVoitureMixeur.cpp. Tester les deux bornes, le rapport neutre et un plafond mal renseigné. Garder les événements de rapport et leur coupure volontaire.
- P5. Dans HotPointCirculationSimulation.cpp, un civil peut vouloir se ranger à droite et contourner à gauche dans le même pas. La réaction d'urgence doit empêcher un nouveau dépassement. Vérifier aussi qu'un obstacle éloigné immobile ne fait pas contourner le véhicule plus proche qui avance. Conserver les temporisations du CSV et la décision serveur.

Les témoins sont les tests HotPoint.T02p.Logique, HotPoint.SonsVoitures.Doppler et HotPoint.TM4.Simulation.Reactions du projet. Les tests ajoutés suivent le même cadre Automation de l'installation 5.9, Engine/Source/Runtime/Core/Public/Misc/AutomationTest.h. Les diagnostics locaux sont distincts des essais en jeu. Risques à vérifier en jeu, départ en marche arrière sur pente, coupure audio après changement de vue et reprise du trafic après le passage des secours.

## Vérifications du 12 décembre

L’inventaire Tools/dvk/audit_conduite_59.py se lance avec le Python 3.13 d’Unreal 5.9, les paramètres --jeu et --pack désignant les deux racines. Exécution locale réussie, code 0.

| Source | Destination | État observé avant et après |
|---|---|---|
| PluginPackage/Projet/DVKGame_Host/Plugins | Plugins/DriftVehicleKit et Plugins/DVKPresentation | 41 sources présentes, 35 identiques après normalisation des fins de ligne et 6 adaptées |
| CSV de DriftVehicleKit | Plugins/DriftVehicleKit | Personnalités et pièces identiques, géométrie et profils différents. Usage effectif des personnalités non établi |
| Data/VoituresJouables.csv | Tables moteur, son, géométrie et profils, puis Content/Vehicules/Modeles3D | 20 identifiants reliés, 20 fiches 3D locales et 80 fichiers de roues. Dépendances internes à confirmer dans l’éditeur |
| Data/CirculationVoitures.csv | Content/Vehicules/Modeles3D | Contrôle complémentaire des 13 chemins de caisse et des 13 chemins de roue, tous présents |
| Contenu du pack, Maps/District et Maps/RaceTrackComplex | Content/Maps | Respectivement 2 et 9 cartes absentes aux mêmes chemins. Pour RaceTrackComplex, indices de 9 maillages et 3 instances de matériau |
| Contenu du pack, Environment | Rue QUAI_PORT, L_VilleNeuve | 28 maillages probables, 62 textures, 25 instances et 1 matériau. Aucun import. Les classes doivent être confirmées dans Asset Audit |

Rue témoin du port, de (−679, 680, 0) à (−640, 905, 0) en mètres. Sur les 26 m de largeur incluant les abords, 55 centres d’objets projetés et aucun sur les 16 m de chaussée. Ce relevé 2D ne couvre ni les volumes ni les collisions. Comparer les vues sur place avant toute substitution de décor.

### Résultats des témoins C++ isolés

Un banc temporaire MSVC a exécuté les conditions extraites des deux versions avec des entrées imposées et des opérations mathématiques standard équivalentes. Il n’exécute ni la physique ni les composants Unreal.

| Situation imposée | Avant | Après |
|---|---:|---:|
| Marche arrière déclenchée à tort en travers à 20 m/s, deux sens et trois cadences | 6 sur 6 | 0 sur 6 |
| Marche arrière active en fin de séquence après l’arrêt et le maintien du frein | 6 sur 6 | 6 sur 6 |
| Rapport des signaux après 40 blocs, rapport initial 1, cible −2, plafond 1,35 | −1,999601 | 0,740775 |
| Compteur avant décision de dépassement à 30 Hz, urgence détectée au seuil de 4 s | 4,033333 s | 0 s |

MSVC 19.50 a accepté les sept fichiers C++ en mode de vérification syntaxique /Zs, en reprenant les en-têtes précompilés et paramètres de HotPointEditor Development Win64 5.9. Aucune édition de liens. La seule alerte de commande signalait le remplacement de l’option de rapport d’erreur du compilateur.

### Points à valider avant fusion

Lancer HotPoint.T02p.Logique.FreinGlisse, HotPoint.SonsVoitures.DopplerSignaux et HotPoint.TM4.Simulation.Reactions, puis les suites existantes. Vérifier en particulier l’approche d’un véhicule prioritaire pendant un dépassement. La décision de rentrer plus tôt estime le couloir avec les vitesses du pas courant. Les priorités existantes en cas de véhicule en face et de fin de temporisation restent à tester en rue dense.

Rejouer les trois passages prévus par scénario sur car_002 et car_039. Il manque la session MCP, les essais à deux clients, les captures, les mesures de conduite et de rendu et le ressenti du créateur. Aucune note attribuée. Chaque lot peut être annulé séparément en inversant son commit, avec son test associé. Dépense externe engagée de 0 €.


## Contrôles complémentaires et reprise en 5.9

La base de comparaison est `d54e46963`. Aucun changement des binaires dans le dossier partagé. Les 387 chemins de modèles suivis mais absents localement correspondent exactement à ceux de `Saved/Claude/Migration59/statut_avant_t4.txt` (319 Legeres, 66 Kestrane_Verdict, 1 Violane_Riff, 1 Volute_Rebond). Leur absence est antérieure au lot. Ne pas les restaurer en bloc sans vérifier les remplacements.

- [Inventaire initial](../Docs/Codex/Inventaire-d54e46963.json). Sur 41 sources des plugins, 35 sont identiques après normalisation des fins de ligne. Les six écarts couvrent notamment le score de drift, la stabilisation, l’accès à la physique et le retour de force. Conserver ces adaptations.
- [Présélection du quai](../Docs/Codex/QUAI_PORT.csv). Le cône, la barrière jaune et la clôture présentent 24 chemins distincts au total, identiques entre les deux copies du pack. Écarter pour l'instant la caisse dont le matériau pointe vers ResidentalGarage_Toge. La recherche de chaînes ne détecte pas toutes les dépendances. Vérifier avec le registre UE et Reference Viewer, puis comparer collisions et coût de rendu sur la rue témoin avant d’étendre le décor. Aucun objet ajouté à la carte.
- Audio. Les 53 banques totalisent 3 521 segments structurellement valides. Le contrôle sans NumPy vérifie les en-têtes, longueurs, régimes et familles requises. Il ignore les échantillons, les raccords et le rendu sonore. Le test accepte une banque conforme et rejette cinq variantes corrompues.

Depuis la racine de la branche, avec le Python 3.13 livré dans Engine/Binaries/ThirdParty/Python3/3.13/Win64 de la 5.9, les arguments à utiliser sont les suivants.

```text
-B Tools/dvk/audit_conduite_59.py --pack "D:\ingenering\PACK_CONDUITE"
-B Tools/sons_voitures/verifier_banques.py
-B Tools/sons_voitures/test_verifier_banques.py
-B Tools/ville/inventaire_quai.py --pack "D:\ingenering\PACK_CONDUITE"
```

**Note avant et après en attente.** Le [barème validé](Codex-P1-P5-UE59.md) exige des essais comparables avant et après. Conserver la même copie des contenus locaux pour ces deux essais. Mesurer la référence en premier. Le contrôle de syntaxe ne démontre ni l’exécution des tests ni un gain de performances. Aucune dépense externe.

## Reprise dans la branche de travail (27/12)

Les huit commits de `agent/codex/P1-P5-UE59` (`ede6fc4cb` à `3dab0208e`) repris un par un : la branche n'a pas d'ancêtre commun avec la nôtre, elle ne se fusionne pas.

- P2 (marche arrière en glisse) et P5 (rangement avant dépassement) : absents du jeu actuel, repris tels quels.
- P3 (Doppler) : le même défaut avait été réparé à part le 25/12 (plantage au saut d'écoute). Un seul calcul maintenant, `BornerDoppler`, pour le moteur, le klaxon et la sirène.
- P1 et P4 : inventaires et outils de contrôle, sans effet sur le jeu.
