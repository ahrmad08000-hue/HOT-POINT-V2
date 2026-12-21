# TC2 · Finitions automobiles

Objectif du 21 décembre 2026. Redonner du relief aux voitures de rue, de circulation et de conduite, en préservant les livrées, les vitrages traversés par le regard et le comportement des véhicules.

## Méthode et contrôles

- Reprise des graphes de Tools/voitures_3d/unreal/importer_voitures.py et des nœuds HLSL à sorties multiples de Tools/graphismes/bras_matiere.py. Vitrage translucide de surface suivant Tools/facades/importer.py. Les demi-dimensions viennent de UMaterialExpressionObjectLocalBounds (UE 5.9, MaterialExpressions.cpp, ligne 12771).
- Vernis avec reflets en fonction de la vue, palette par modèle quand la teinte de rue est absente, jantes par rayon dans le repère du maillage. Pas de modification de la physique, de la conduite, des couleurs serveur ni des textures de tiers.
- Vérifier les risques de scintillement des reflets, de verre opaque, de peinture uniforme noire et de jantes débordant sur la carrosserie. Contrôler à cadrage constant dans Ville-Neuve en jeu et vérifier le journal de compilation des matériaux. Ne pas remplacer les matières spécifiques des véhicules du pack qui ont leur propre vitrage.

## Intégration

La peinture conserve les canaux 0 à 6 du jeu et les instances de circulation gardent leur teinte dynamique. Une teinte de repli par modèle évite les carrosseries noires en stationnement. Les reflets restent calculés dans la couleur du matériau, donc soumis à la lumière du monde. Les jantes utilisent le rayon de chaque roue dans son repère local, y compris pour les instances groupées. Les paillettes des finitions qui en ont sont fixées à la voiture.

Les exportations GLB des voitures légères examinées ont des garnitures uniformément blanches. Sur ces grandes coques seulement, la finition graphite sépare la surface peinte des détails. Les lentilles teintées sont limitées à la géométrie du verre pour éviter le débordement constaté sur les flancs de la Caravelle. Chaque vitrage reprend le mode de transparence du nouveau matériau et abandonne la surcharge glTF à transmittance colorée. La Fanal porte une vitre sur la pièce CAISSE elle-même, incompatible avec Nanite. Conserver cette pièce en maillage classique.

La Sillage et la Saccade ont des matériaux séparés pour les feux. Pour les onze autres véhicules légers, le vitrage lit les valeurs 4 à 7 de HotPointVoitureCirculation.cpp, déjà cadencées en jeu. Les modèles jouables n'activent pas ce chemin. Le test historique Legeres compte uniquement les emplacements M_CirculationFeux, donc ses avertissements sur les onze modèles sans cet emplacement restent attendus.

## Reproduction dans PowerShell

Après verrouillage Git LFS des chemins visés, à la racine du projet, en utilisant le dossier de sortie existant. L'option --rendu conserve le rendu hors écran nécessaire à la compilation sous UE 5.9. Le générateur vérifie les erreurs renvoyées par MaterialEditingLibrary::RecompileMaterial avant de sauvegarder chaque matériau.

```powershell
$env:TC2_LISTE = Join-Path (Get-Location) 'Saved/TC2-liste.txt'
git ls-files 'Content/Vehicules/Modeles3D/*/Materials/[Gg]lass.uasset' 'Content/Vehicules/Modeles3D/Legeres/*/MI_*Caisse.uasset' | Set-Content -Encoding utf8 $env:TC2_LISTE
$env:TC2_FANAL = '1'
python -I Tools/voitures_3d/lancer_unreal_tc1.py appliquer_finitions --rendu
python -I Tools/voitures_3d/lancer_unreal_tc1.py releve_tc2
$env:TM3_VERSIONS = '{"jour_TC2":["DisableAllScreenMessages","FOV 55"]}'
python -I Tools/voitures_3d/photos_style.py 70,71,72,73,74,75
```

## Vérifications du 21 décembre 2026

- Six paires à 14 h sous le soleil, sans retouche, caméra de jeu en 1920 × 1080. Les vues serie_TC2 précèdent les changements. Les vues final_TC2 montrent la finition de jour avant le branchement des signaux lumineux et le correctif Nanite de la Fanal.
- Deux vues banc_TC2 à 21 h 30 avec TC2_BANC_FEUX=1 et TM3_HEURE=21.5, après le branchement. Le fourgon reçoit les commandes des phares, de freinage et du clignotant droit en mémoire. La sortie lumineuse a été observée sur ce modèle. Ce contrôle fixe ne mesure pas la cadence du clignotant.
- Le diagnostic releve_tc2 a lu les sections des treize modèles urbains. Vérification des quatre graphes, de la présence du nouveau parent sur 69 instances de verre et du paramètre FeuxIntegres sur les onze vitrages de rue concernés.
- Le comparatif local Voitures-avant-apres.html embarque les quatorze captures. Correspondance exacte des PNG et commandes de comparaison vérifiées. Les captures proviennent des parties lancées pour cette intervention.
- Limites du contrôle visuel. Les masques des lentilles et des jantes dépendent des proportions des maillages. Les six vues ne couvrent pas tous les modèles, toutes les météos ni tous les niveaux de détail. Aucun relevé de coût GPU ou essai de version empaquetée dans cette passe. Aucun achat.
- Dernière exécution de HotPoint.TC1 (Donnees, Import, Legeres, Voiture, Rares, PlancheJeu et variantes), après correction de la Fanal. 11 réussites dont 5 avec avertissements, zéro échec. Les avertissements concernent les emplacements historiques de feux, la navigation et la réplication audio. Le signalement de verre incompatible avec Nanite a disparu. Rapport local dans Saved/Claude/TM6/TC2_feux/rapport_tests/index.json.
