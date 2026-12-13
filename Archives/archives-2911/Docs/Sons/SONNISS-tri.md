# Banque Sonniss (GDC 2026) : tri et fichiers son préparés pour POINT CHAUD

- **Date** : 16/11/2026, 12 h 11 (travail commencé à 11 h 38 ; heures lues sur le PC).
- **Nature** : tri **par la mesure seulement**. Je n'ai écouté aucun son. Tout ce qui touche au contenu réel d'un fichier vient de son nom et des chiffres.
- **Ce que j'ai lu** : `TASKS/DIRECTION-SONORE.md` (« 0 bis », section 3 avec les clés B01 à B66, sections 4a à 4d et 4i) ; `Tools/son/analyse_son.py` ; les noms des 347 fichiers `.wav` de la banque (simple listage) ; les `.wav` eux-mêmes, par `ffprobe` et `ffmpeg`.
- **Règle suivie** : dans `D:\Hot Point\A_trier\` je n'ai rien ouvert d'autre que les `.wav` (ni le PDF de licence, ni le tableau `.xlsx`), suivi aucun lien, rien cherché sur internet. **Les originaux sont intacts** : contrôle fait à la fin, 347 `.wav` et 349 fichiers en tout (8 024 824 233 octets), aucun fichier de `A_trier` modifié depuis 11 h 30. Le dossier `Sonniss` porte la date de 11 h 33, soit avant mon premier accès (11 h 38) : ce n'est pas moi.
- **Ce que j'ai écrit** : le dossier de travail `Saved/Claude/Sons_Sonniss_1611/` (sons, scripts, mesures) et ce document. Aucun Unreal, aucune compilation, aucun git, aucun outil de génération, aucune dépense ; un seul `ffmpeg` à la fois.
- **Résultat** : **106 fichiers** WAV 48 kHz 16 bits (102 Mo), tirés de 66 fichiers d'origine (41 bibliothèques sur 122) : 60 sons courts, 18 boucles, 12 passages et cloches, 16 remplacements à juger à l'oreille. Contrôle final de format, de crête et de couture : aucun écart, sauf les trois points de la section 0.

## 0. L'essentiel

1. **Clés couvertes par un vrai enregistrement** : B04 (4 coups au corps), B05 (souffle, boucle de 4,2 s), B40 (cloches : 3 proches, 2 lointaines), B50 (2 bips ; aussi un autre choix pour B57), B59 (bar et galerie marchande, à écouter), B63 (2 klaxons), et une partie de B24 (velcro, mousquetons, fermoir). S'y ajoutent des lits et des ponctuels que la liste ne numérote pas : pluie, ville de jour et de nuit, circulation, parc, vagues, clapotis, grue, tram, camion, train, motos.
2. **Couches à empiler** (pas le son complet) pour B01, B02, B07, B09, B10, B12, B13, B18, B33 et B49 : choc sourd, tissu, mousquetons, choc de métal, papier, main dans un sac, clé, serrure, clic de verrou.
3. **Remplacements à juger à l'oreille** (dossier à part) pour B08, B20, B31, B38 et B55, B48, B54, et une couche d'éclats pour B14 et B29.
4. **La banque n'a rien** pour : chute du corps, balle dans le gilet, zip, bijoux, vitre de voiture, alarme de voiture, moteur cassé, pneu, douilles, porte vitrée, vitrine, rideau de fer, caméra, sifflet, bip radio, pigeons, tous les pas, alarmes N2 et N3, coffre, perceuse, bélier, hélicoptère, corne de bateau, marché, drisses, goélands (tableau 2).
5. **Trois alertes mesurées** :
   - **Trop de graves pour un téléphone** (règle des 75 %) : les 4 `CORPS_IMPACT` (84 à 89 %), `VERROU_CLIC_01` (94 %), `VOITURE_PORTIERE_FERME_01` (84 %), `PORT_BATEAU_MOTEUR_01` (94 %, presque tout à 25 Hz), `VILLE_CIRCULATION_01` (76 %). Pour le coup au corps, la couche `CORPS_TAPE_01` est là pour ça ; pour le moteur, une version filtrée est livrée à côté.
   - **La pluie reste à −29,8 LUFS** au lieu de −23 : ses gouttes sont si pointues que la crête vraie touche −1 dB avant. Je n'ai pas écrasé les pointes (ce serait un traitement à juger à l'oreille) ; il suffit de la régler 7 dB plus haut dans la table du jeu. Même chose, en petit, pour un remplacement : `PIEGE_LASER_02` s'arrête à −24,6 LUFS.
   - **Le souffle ne peut pas passer le contrôle « demi-seconde »** (écart de 25,9 dB) : ce contrôle est fait pour un fond continu. Ses deux coupes tombent dans les silences de l'enregistrement (moins de −90 dB), ce qui est la meilleure couture possible.

## 0 bis. Comment les fichiers ont été faits

- **Aucun traitement du son** en dehors de ce qui suit : ni compression, ni égalisation, ni réduction de bruit. Seule exception : un filtre qui retire ce qui est sous 45 Hz sur deux fichiers de moteur (dit dans les tableaux).
- **Conversion** : `ffmpeg` vers 48 kHz (rééchantillonneur soxr), écriture en WAV 16 bits.
- **Sons courts** : événements repérés par les silences (`silencedetect` sur le fichier d'origine ; seuil = le plus haut de « fond + 12 dB » et « crête − 45 dB » ; silence d'au moins 60 ms). Attaque = premier échantillon à moins de 40 dB sous la crête de l'événement ; début 5 ms avant ; fin 20 ms après la fin de l'événement, en fondu de 30 ms ; crête ramenée à −3 dBFS, relue par `volumedetect` sur le fichier fini (à 48 kHz). Les événements gardés (3 à 6 par usage) ont été choisis sur leur niveau et leur durée.
- **Passage en mono** : moyenne des deux canaux. Sur trois fichiers les deux canaux s'annulaient en partie une fois additionnés (plus de 4 dB perdus) : j'y ai gardé le canal le plus fort.
- **Boucles** : toutes les fenêtres de 20 à 30 s sont notées (écart-type des niveaux par tranche de 1 s, plus 0,2 fois l'écart entre la pointe sur 0,1 s et la médiane) ; on garde la plus longue durée dont la note vaut la meilleure à 0,3 près. Couture : la seconde qui **suit** le passage est posée en fondu sous la première seconde (méthode « queue en tête » de la section 4c ; 0,5 s pour les boucles de 3 s). Le fondu garde la puissance constante : ses poids tiennent compte de la ressemblance mesurée entre la tête et la queue (fondu linéaire si elles sont en phase, comme pour un moteur ou un bourdon après calage à ±60 ms ; fondu à puissance égale si elles n'ont rien de commun, comme pour la pluie). La couture tombe ainsi entre deux échantillons qui se suivaient déjà dans l'original : pas besoin de chercher un passage par zéro. Contrôles faits : le saut à la couture reste dans les sauts ordinaires de chaque fichier, et la seconde du fondu a le même niveau que ses voisines sur les sons réguliers (écart de 0,0 à 0,3 dB pour le frigo, le moteur filtré et les bourdons). Volume : mesure `ebur128`, gain vers −23 LUFS sauf si la crête vraie dépasserait −1 dBTP (dans ce cas, d'autres fenêtres sont essayées, jusqu'à 40). Contrôle : écart de niveau entre la dernière et la première demi-seconde sous 1,5 dB.
- **Passages** : début et fin trouvés à l'enveloppe (là où le niveau repasse sous le plus haut de « fond + 3 dB » et « pointe − 35 dB », avec 0,25 s de marge), fondus de 0,2 s et 0,4 s, mono, crête à −3 dBFS. Cloches : fenêtres posées à la main sur les coups (repérés à l'enveloppe).
- **Colonnes des tableaux** : niveau moyen et crête = `volumedetect` ; LUFS et crête vraie (dBTP) = `ebur128` ; grave (20 à 120 Hz) et médium (500 à 2 000 Hz) = `Tools/son/analyse_son.py`, qui mesure à 11 kHz (ce qui est au-dessus de 5,5 kHz lui échappe, et sur les sons très courts les deux parts sont approximatives).
- **Rangement** : `Saved/Claude/Sons_Sonniss_1611/sons/` (`courts`, `boucles`, `passages`, `candidats`), `scripts/` (tout se refait en deux minutes), `mesures/` (journaux ; `tableau.csv` donne les noms d'origine complets, les instants de coupe et toutes les mesures).

## Tableau 1. Les fichiers retenus

### 1a. Sons courts (dossier `sons/courts`, 60 fichiers)

| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Niveau moyen ; crête (dB) | Grave / médium | À écouter par le créateur | Remarque |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `CORPS_IMPACT_01_0.3s.wav` | B04 ; couche de B07 | 344 Audio - Cinematic Fight Vol. 1 : `FGHTImpt_4 x Punch, Body 02_344 Audio_Cinematic Fight Vol 1` | 0,32 s | mono | −16,8 ; −3,0 | 84 % / 3 % | non | coup de poing au corps (bruitage de film) ; **graves à 84 % : au-dessus de la règle des 75 %** |
| `CORPS_IMPACT_02_0.4s.wav` | B04 ; couche de B07 | 344 Audio - Cinematic Fight Vol. 1 : `FGHTImpt_4 x Punch, Body 02_344 Audio_Cinematic Fight Vol 1` | 0,45 s | mono | −16,7 ; −3,0 | 86 % / 2 % | non | coup de poing au corps (bruitage de film) ; **graves à 86 % : au-dessus de la règle des 75 %** |
| `CORPS_IMPACT_03_0.4s.wav` | B04 ; couche de B07 | 344 Audio - Cinematic Fight Vol. 1 : `FGHTImpt_4 x Punch, Body 02_344 Audio_Cinematic Fight Vol 1` | 0,38 s | mono | −15,4 ; −3,0 | 89 % / 1 % | non | coup de poing au corps (bruitage de film) ; **graves à 89 % : au-dessus de la règle des 75 %** |
| `CORPS_IMPACT_04_0.5s.wav` | B04 ; couche de B07 | 344 Audio - Cinematic Fight Vol. 1 : `FGHTImpt_4 x Punch, Body 02_344 Audio_Cinematic Fight Vol 1` | 0,46 s | mono | −17,2 ; −3,0 | 89 % / 1 % | non | coup de poing au corps (bruitage de film) ; **graves à 89 % : au-dessus de la règle des 75 %** |
| `CORPS_TAPE_01_0.3s.wav` | couche médium de B04 et B07 | InMotionAudio - Foley T-Shirt : `FOLYClth_SinglePats04_InMotionAudio_FoleyT-Shirt` | 0,26 s | mono | −21,9 ; −3,0 | 21 % / 10 % | non | tape sur un tee-shirt : à poser sur `CORPS_IMPACT` pour lui donner du médium ; 24 % d'énergie inaudible sous 20 Hz |
| `CORPS_TISSU_01_1.1s.wav` | couche de B01 et B07 | InMotionAudio - Foley T-Shirt : `FOLYClth_ClothMovement24_InMotionAudio_FoleyT-Shirt` | 1,13 s | mono | −29,9 ; −3,0 | 32 % / 33 % | non | frottement de tee-shirt |
| `CORPS_TISSU_02_0.7s.wav` | couche de B01 et B07 | InMotionAudio - Foley T-Shirt : `FOLYClth_ClothMovement24_InMotionAudio_FoleyT-Shirt` | 0,68 s | mono | −28,2 ; −3,0 | 10 % / 40 % | non | frottement de tee-shirt ; 22 % d'énergie inaudible sous 20 Hz |
| `CORPS_TISSU_03_1.3s.wav` | couche de B01 et B07 | InMotionAudio - Foley T-Shirt : `FOLYClth_ClothMovement29_InMotionAudio_FoleyT-Shirt` | 1,34 s | mono | −23,8 ; −3,0 | 1 % / 28 % | non | frottement de tee-shirt |
| `CORPS_CHOC_SOURD_01_0.5s.wav` | couche de B01 et B07 | InMotionAudio - Instrument Case : `OBJLug_CaseDown_Concrete12_InMotionAudio_InstrumentCase` | 0,52 s | mono | −25,9 ; −3,0 | 25 % / 28 % | non | étui posé sur du béton, avec ses deux petits rebonds |
| `CORPS_CHOC_SOURD_02_0.3s.wav` | couche de B01 et B07 | 344 Audio - Antique Books : `PAPRMisc_Pile Of Antique Books Falling Over 8_344 Audio_Anti…` | 0,33 s | mono | −20,2 ; −3,0 | 35 % / 5 % | non | pile de livres qui tombe (premier choc seul) |
| `EQUIP_MOUSQUETON_01_0.1s.wav` | couche de B01 et B07 (équipement) ; B24 | 344 Audio - Climbing Gear Foley Vol. 1 : `EQUISprt_Climbing Gear, Carabiner, Screwing Lock 01_344 Audi…` | 0,07 s | mono | −29,7 ; −3,0 | 30 % / 1 % | non | virole de mousqueton : petit cliquetis de métal |
| `EQUIP_MOUSQUETON_02_0.2s.wav` | couche de B01 et B07 (équipement) ; B24 | 344 Audio - Climbing Gear Foley Vol. 1 : `EQUISprt_Climbing Gear, Carabiner, Screwing Lock 01_344 Audi…` | 0,19 s | mono | −30,7 ; −3,0 | 38 % / 1 % | non | virole de mousqueton : petit cliquetis de métal |
| `EQUIP_MOUSQUETON_03_0.2s.wav` | couche de B01 et B07 (équipement) ; B24 | 344 Audio - Climbing Gear Foley Vol. 1 : `EQUISprt_Climbing Gear, Carabiner, Screwing Lock 01_344 Audi…` | 0,20 s | mono | −30,0 ; −3,0 | 10 % / 1 % | non | virole de mousqueton : petit cliquetis de métal |
| `EQUIP_MOUSQUETON_04_0.2s.wav` | couche de B01 et B07 (équipement) ; B24 | 344 Audio - Climbing Gear Foley Vol. 1 : `EQUISprt_Climbing Gear, Carabiner, Screwing Lock 01_344 Audi…` | 0,22 s | mono | −27,7 ; −3,0 | 28 % / 2 % | non | virole de mousqueton : petit cliquetis de métal |
| `EQUIP_MOUSQUETON_05_0.2s.wav` | couche de B01 et B07 (équipement) ; B24 | 344 Audio - Climbing Gear Foley Vol. 1 : `EQUISprt_Climbing Gear, Carabiner, Screwing Lock 01_344 Audi…` | 0,19 s | mono | −29,6 ; −3,0 | 13 % / 2 % | non | virole de mousqueton : petit cliquetis de métal |
| `UI_EQUIPER_VELCRO_01_0.2s.wav` | B24 | InMotionAudio - Velcro : `OBJTape_VelcroRip29_InMotionAudio_Velcro` | 0,20 s | mono | −20,9 ; −3,0 | 0 % / 14 % | non | la ligne B24 demande du stéréo : livré en mono comme les autres sons courts |
| `SAC_FERMOIR_01_0.3s.wav` | sac (à défaut du zip de B11) ; B24 | InMotionAudio - Instrument Case : `OBJLug_Case_Closed06_InMotionAudio_InstrumentCase` | 0,30 s | mono | −24,7 ; −3,0 | 6 % / 66 % | non | fermoir d'étui, deux clics |
| `SAC_POIGNEE_01_0.1s.wav` | sac saisi (hors liste) | InMotionAudio - Instrument Case : `OBJLug_Handle_Movement15_InMotionAudio_InstrumentCase` | 0,13 s | mono | −25,6 ; −3,0 | 4 % / 77 % | non |  |
| `SAC_POIGNEE_02_0.1s.wav` | sac saisi (hors liste) | InMotionAudio - Instrument Case : `OBJLug_Handle_Movement15_InMotionAudio_InstrumentCase` | 0,12 s | mono | −21,0 ; −3,0 | 4 % / 53 % | non | origine faible, montée de 15 dB |
| `SAC_FOUILLE_01_0.8s.wav` | couche de B12 et B13 (main dans le sac) | 344 Audio - Antique Luggage : `OBJLug_Rumaging Through Suitcase, Antique Suitcase_344 Audio…` | 0,79 s | mono | −28,5 ; −3,0 | 11 % / 42 % | non | fond de l'origine à −52 dB dans le fichier |
| `SAC_FOUILLE_02_0.8s.wav` | couche de B12 et B13 (main dans le sac) | 344 Audio - Antique Luggage : `OBJLug_Rumaging Through Suitcase, Antique Suitcase_344 Audio…` | 0,75 s | mono | −25,9 ; −3,0 | 6 % / 40 % | non | fond de l'origine à −47 dB dans le fichier |
| `SAC_FOUILLE_03_1.0s.wav` | couche de B12 et B13 (main dans le sac) | 344 Audio - Antique Luggage : `OBJLug_Rumaging Through Suitcase, Antique Suitcase_344 Audio…` | 0,97 s | mono | −23,6 ; −3,0 | 19 % / 22 % | non | fond de l'origine à −45 dB dans le fichier |
| `SAC_FOUILLE_04_1.0s.wav` | couche de B12 et B13 (main dans le sac) | 344 Audio - Antique Luggage : `OBJLug_Rumaging Through Suitcase, Antique Suitcase_344 Audio…` | 0,98 s | mono | −29,3 ; −3,0 | 42 % / 36 % | non | fond de l'origine à −55 dB dans le fichier |
| `SAC_FOUILLE_05_0.3s.wav` | couche de B12 et B13 (main dans le sac) | 344 Audio - Antique Luggage : `OBJLug_Rumaging Through Suitcase, Antique Suitcase_344 Audio…` | 0,31 s | mono | −20,0 ; −3,0 | 27 % / 5 % | non | fond de l'origine à −52 dB dans le fichier |
| `SAC_VERROU_01_1.0s.wav` | mallette verrouillée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Being Locked, Antique Suitcase 1_344 Audio_A…` | 0,98 s | mono | −26,5 ; −3,0 | 56 % / 12 % | non |  |
| `SAC_VERROU_02_0.8s.wav` | mallette verrouillée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Being Locked, Antique Suitcase 1_344 Audio_A…` | 0,79 s | mono | −23,7 ; −3,0 | 19 % / 13 % | non |  |
| `SAC_VERROU_03_0.9s.wav` | mallette verrouillée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Being Locked, Antique Suitcase 1_344 Audio_A…` | 0,92 s | mono | −26,8 ; −3,0 | 28 % / 9 % | non |  |
| `SAC_VERROU_04_0.4s.wav` | mallette verrouillée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Being Locked, Antique Suitcase 1_344 Audio_A…` | 0,43 s | mono | −31,6 ; −3,0 | 21 % / 24 % | non |  |
| `SAC_VERROU_05_0.4s.wav` | mallette verrouillée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Being Locked, Antique Suitcase 1_344 Audio_A…` | 0,41 s | mono | −24,7 ; −3,0 | 20 % / 15 % | non |  |
| `SAC_VALISE_OUVRE_01_2.3s.wav` | mallette ouverte (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Opening and Closing, Antique Suitcase_344 Au…` | 2,35 s | mono | −27,1 ; −3,0 | 40 % / 15 % | non | ouverture supposée d'après l'ordre du nom (ouvrir puis fermer) |
| `SAC_VALISE_FERME_01_1.6s.wav` | mallette fermée (hors liste) | 344 Audio - Antique Luggage : `OBJLug_Suitcase Opening and Closing, Antique Suitcase_344 Au…` | 1,59 s | mono | −23,0 ; −3,0 | 51 % / 13 % | non | fermeture supposée d'après l'ordre du nom |
| `SAC_TOILE_01_0.5s.wav` | sac de toile (à défaut du zip de B11) | Epic Stock Media - Fantasy Game 2 - Sound Kit for Enchanted Realms : `CLOTHFlp_Action Inventory Open Flip Cloth Canvas Bag Slide L…` | 0,52 s | mono | −23,8 ; −3,0 | 23 % / 32 % | non | vient d'un kit de sons de jeu d'aventure (sac de toile) |
| `SERRURE_CROCHET_01_0.3s.wav` | serrure ; couche de B10 | 344 Audio - Antique Small Metals : `METLMvmt_  Tinkering Antique Lock_344 Audio_Antique Small Me…` | 0,29 s | mono | −26,0 ; −3,0 | 0 % / 36 % | non |  |
| `SERRURE_CROCHET_02_0.1s.wav` | serrure ; couche de B10 | 344 Audio - Antique Small Metals : `METLMvmt_  Tinkering Antique Lock_344 Audio_Antique Small Me…` | 0,14 s | mono | −24,8 ; −3,0 | 2 % / 63 % | non |  |
| `SERRURE_CROCHET_03_0.2s.wav` | serrure ; couche de B10 | 344 Audio - Antique Small Metals : `METLMvmt_  Tinkering Antique Lock_344 Audio_Antique Small Me…` | 0,23 s | mono | −23,9 ; −3,0 | 0 % / 35 % | non | origine faible, montée de 15 dB |
| `SERRURE_CROCHET_04_0.2s.wav` | serrure ; couche de B10 | 344 Audio - Antique Small Metals : `METLMvmt_  Tinkering Antique Lock_344 Audio_Antique Small Me…` | 0,19 s | mono | −25,0 ; −3,0 | 0 % / 66 % | non | origine faible, montée de 17 dB |
| `SERRURE_SEQUENCE_01_3.7s.wav` | serrure trifouillée, suite entière (hors liste) | 344 Audio - Antique Small Metals : `METLMvmt_  Tinkering Antique Lock_344 Audio_Antique Small Me…` | 3,72 s | mono | −36,1 ; −3,0 | 1 % / 43 % | non | toute la suite d'origine, silences compris |
| `VERROU_CLIC_01_0.2s.wav` | couche de B09, B33 et B49 | Epic Stock Media - HD Lock And Mechanism Sound Design Kit : `MECHLtch_Click Deep Mechanism Latch Button Nearfield Thunk 0…` | 0,16 s | mono | −22,6 ; −3,0 | 94 % / 3 % | non | clic grave de loquet ; **graves à 94 % : au-dessus de la règle des 75 %** ; canal droit seul : additionnés, les deux canaux s'annulaient en partie (6,5 dB perdus) ; l'origine commence sur le son (marge de 1,1 ms au lieu de 5) |
| `BILLETS_COMPTEUSE_01_0.3s.wav` | compteuse de billets (hors liste) | Epic Stock Media - HD Lock And Mechanism Sound Design Kit : `MACHMech_Mechanism Counting Machine Interact Loose Container…` | 0,27 s | mono | −20,7 ; −3,0 | 1 % / 46 % | non | très court ; le fichier d'origine commence et finit dans le son |
| `BILLETS_LIASSE_PAPIER_01_1.2s.wav` | couche de B12 | Cinematic Sound Design - Paper Foley : `A4 Printing Paper Rattle Page Turn Tail` | 1,15 s | mono | −28,4 ; −3,0 | 7 % / 56 % | non | feuille A4 ; canal droit seul : additionnés, les deux canaux s'annulaient en partie (4,8 dB perdus) |
| `BILLETS_LIASSE_PAPIER_02_0.4s.wav` | couche de B12 | Cinematic Sound Design - Paper Foley : `Encyclopedia Glossy Page Turn Muted` | 0,43 s | mono | −23,1 ; −3,0 | 22 % / 62 % | non | page de papier glacé ; l'origine commence sur le son (marge de 0,0 ms au lieu de 5) ; origine faible, montée de 15 dB |
| `BILLETS_LIASSE_PAPIER_03_1.4s.wav` | couche de B12 | Cinematic Sound Design - Paper Foley : `Newspaper Static Foley Rummage` | 1,41 s | mono | −30,1 ; −3,0 | 1 % / 35 % | non | journal froissé ; coupe posée à la main sur un creux de niveau, pas par les silences |
| `BILLETS_LIASSE_PAPIER_04_1.0s.wav` | couche de B12 | Cinematic Sound Design - Paper Foley : `Newspaper Static Foley Rummage` | 0,95 s | mono | −32,1 ; −3,0 | 1 % / 28 % | non | journal froissé ; coupe posée à la main sur un creux de niveau, pas par les silences |
| `BILLETS_LIASSE_PAPIER_05_0.4s.wav` | couche de B12 | 344 Audio - Casino Cards Vol. 1 : `GAMECas_Pick Up Multiple Cards At Once 5_344 Audio_Casino Ca…` | 0,36 s | mono | −19,2 ; −3,0 | 39 % / 17 % | non | paquet de cartes saisi ; origine faible, montée de 34 dB ; fond de l'origine à −51 dB dans le fichier |
| `METAL_CHOC_01_0.3s.wav` | couche de B02 et B18 | Epic Stock Media - HD Game Materials : `METLImpt_Metal Old File Impact Tap Against Tire Iron Metalli…` | 0,34 s | mono | −24,2 ; −3,0 | 0 % / 15 % | non | lime frappée contre un démonte-pneu |
| `UI_CRAN_01_0.1s.wav` | B23 (à essayer) | Sonic Bat - Vintage Radio : `SBvr_Mode Select Wheel 006` | 0,11 s | mono | −28,3 ; −3,0 | 3 % / 41 % | non | cran d'une molette de vieille radio |
| `UI_CRAN_02_0.1s.wav` | B23 (à essayer) | Sonic Bat - Vintage Radio : `SBvr_Mode Select Wheel 006` | 0,14 s | mono | −27,7 ; −3,0 | 1 % / 41 % | non | cran d'une molette de vieille radio |
| `UI_CRAN_03_0.1s.wav` | B23 (à essayer) | Sonic Bat - Vintage Radio : `SBvr_Mode Select Wheel 006` | 0,13 s | mono | −26,4 ; −3,0 | 35 % / 26 % | non | cran d'une molette de vieille radio |
| `UI_DECLIC_01_0.1s.wav` | B22 et B33 (à essayer) | InMotionAudio - USA Hotel : `MECHClik_USALightSwitch_On05_InMotionAudio_USAHotel` | 0,15 s | mono | −26,7 ; −3,0 | 5 % / 68 % | non | interrupteur mural |
| `UI_DECLIC_02_0.2s.wav` | B22 (à essayer) | Epic Stock Media - Board Game - Sound Set Kit for Tabletop and Digital Games : `UIClick_UI Button Analog Vintage Double Click Neutral Dry Pr…` | 0,17 s | mono | −26,4 ; −3,0 | 0 % / 15 % | non | bouton ancien, double clic ; l'origine commence sur le son (marge de 2,9 ms au lieu de 5) ; fond de l'origine à −54 dB dans le fichier |
| `PORTE_METAL_OUVRE_01_1.4s.wav` | porte de service en métal (hors liste) | InMotionAudio - USA Hotel : `DOORMetl_StairWellDoor01_InMotionAudio_USAHotel` | 1,37 s | mono | −30,0 ; −3,0 | 7 % / 34 % | non | porte de cage d'escalier (écho du lieu probable) ; sens supposé d'après l'ordre |
| `PORTE_METAL_FERME_01_1.4s.wav` | porte de service en métal (hors liste) | InMotionAudio - USA Hotel : `DOORMetl_StairWellDoor01_InMotionAudio_USAHotel` | 1,38 s | mono | −30,0 ; −3,0 | 3 % / 41 % | non | porte de cage d'escalier (écho du lieu probable) ; sens supposé d'après l'ordre |
| `VOITURE_PORTIERE_OUVRE_01_0.9s.wav` | portière de voiture volée ; à défaut pour B39 | SoundBits - Cars - Mad Mustang Mercury : `VEHDoor_Car Foley Car Door Open and Close Exterior 04 Perspe…` | 0,86 s | mono | −22,9 ; −3,0 | 16 % / 36 % | non | sens supposé d'après l'ordre du nom ; origine faible, montée de 14 dB |
| `VOITURE_PORTIERE_FERME_01_0.5s.wav` | portière de voiture volée ; à défaut pour B39 | SoundBits - Cars - Mad Mustang Mercury : `VEHDoor_Car Foley Car Door Open and Close Exterior 04 Perspe…` | 0,54 s | mono | −20,5 ; −3,0 | 84 % / 3 % | non | sens supposé d'après l'ordre du nom ; **graves à 84 % : au-dessus de la règle des 75 %** |
| `VOITURE_CLE_01_0.6s.wav` | clé de contact ; couche de B10 | SoundBits - Motorcycles - Kawasaki : `VEHMech_Kawasaki Ninja ZX 10R Keys In Out 01_SNDBTS_MCK` | 0,56 s | mono | −27,1 ; −3,0 | 0 % / 17 % | non | clé de moto mise au contact (sens supposé) |
| `VOITURE_CLE_02_0.2s.wav` | clé de contact ; couche de B10 | SoundBits - Motorcycles - Kawasaki : `VEHMech_Kawasaki Ninja ZX 10R Keys In Out 01_SNDBTS_MCK` | 0,19 s | mono | −27,2 ; −3,0 | 0 % / 8 % | non | clé de moto retirée (sens supposé) |
| `VILLE_KLAXONS_01_0.2s.wav` | B63 | SoundBits - Motorcycles - Kawasaki : `VEHHorn_Kawasaki Ninja ZX 10R Horn Single 03_SNDBTS_MCK` | 0,20 s | mono | −18,4 ; −3,0 | 0 % / 22 % | non | klaxon de moto, coup bref, pris de près ; l'origine commence sur le son (marge de 2,6 ms au lieu de 5) |
| `VILLE_KLAXONS_02_1.2s.wav` | B63 | SoundBits - Motorcycles - Honda : `VEHHorn_Honda CB500F Horn Long 02_SNDBTS_MCH` | 1,16 s | mono | −13,6 ; −3,0 | 0 % / 2 % | non | klaxon de moto, coup long, pris de près ; fond de l'origine à −51 dB dans le fichier |
| `COFFRE_MINUTERIE_01_0.2s.wav` | B50 ; autre choix pour B57 | InMotionAudio - Medical Thermometer : `BEEPMed_Thermometer_Beep11_InMotionAudio_MedicalThermometer` | 0,24 s | mono | −11,2 ; −3,0 | 0 % / 23 % | non | bip de thermomètre médical ; l'origine commence sur le son (marge de 3,9 ms au lieu de 5) ; origine faible, montée de 15 dB |
| `COFFRE_MINUTERIE_02_0.5s.wav` | B50 ; autre choix pour B57 | InMotionAudio - Medical Thermometer : `MACHMed_Thermometer_ButtonPress_Beep03_InMotionAudio_Medical…` | 0,48 s | mono | −9,7 ; −3,0 | 0 % / 0 % | non | bip de thermomètre médical (celui qui suit l'appui du bouton) ; canal droit seul : additionnés, les deux canaux s'annulaient en partie (5,4 dB perdus) ; origine faible, montée de 19 dB |

### 1b. Boucles (dossier `sons/boucles`, 18 fichiers)

| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Volume et crête vraie (niveau moyen ; crête) | Grave / médium | Boucle vérifiée | À écouter par le créateur | Remarque |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `VILLE_PLUIE_01_30s_boucle.wav` | pluie en ville (va avec B45) | The Noisery - City Rain : `RAINConc_Rain Medium Exterior Splatter City Traffic 6_The No…` | 30,0 s | stéréo | −29,8 LUFS, −1,0 dBTP (−32,6 ; −1,4) | 43 % / 23 % | écart 0,35 dB | oui : rue de ville | gouttes proches très pointues partout dans le fichier : avec la crête vraie tenue à −1 dB, le volume s'arrête avant −23 ; à régler 7 dB plus haut dans la table du jeu |
| `INTERIEUR_PLUIE_VITRE_01_26s_boucle.wav` | pluie entendue de l'intérieur (hors liste) | Jake Fielding - Interior Wind Rain and Storms : `RAINInt_Heavy Rain on Window,  Constant _JF_INT Storm` | 26,0 s | stéréo | −23,0 LUFS, −6,1 dBTP (−25,8 ; −6,1) | 22 % / 26 % | écart −0,08 dB | non | pluie forte sur une vitre |
| `VILLE_COUR_01_30s_boucle.wav` | lit de ville calme, jour | Epic Stock Media - Public Spaces - Urban Life Exteriors : `AMBTown_City Courtyard Calm Street Distant Traffic Children …` | 30,0 s | stéréo | −23,0 LUFS, −8,4 dBTP (−25,0 ; −8,4) | 32 % / 23 % | écart 0,30 dB | oui : enfants qui jouent d'après le nom | cour calme, circulation lointaine |
| `VILLE_NUIT_01_30s_boucle.wav` | lit de ville, nuit | Epic Stock Media - Public Spaces - Urban Life Exteriors : `AMBUrbn_City Nightlife Ext Street In Reutersplatz German Wal…` | 30,0 s | stéréo | −23,0 LUFS, −4,1 dBTP (−25,3 ; −4,1) | 31 % / 30 % | écart 0,59 dB | oui : voix allemandes d'après le nom | rue la nuit (Allemagne, d'après le nom) |
| `VILLE_JOUR_01_24s_boucle.wav` | lit de ville, jour | Sonik Sound Library - Urban Life : `AMBTown_Ambience, Big Town, Streets, Valdemoro, Spain, Dayti…` | 24,0 s | stéréo | −23,0 LUFS, −8,9 dBTP (−25,4 ; −9,0) | 12 % / 42 % | écart 0,36 dB | oui : voix espagnoles d'après le nom | rue d'une ville moyenne le jour (Espagne) ; le nom annonce aussi une débroussailleuse et des avions |
| `VILLE_CIRCULATION_01_30s_boucle.wav` | lit de circulation du centre | Epic Stock Media - Public Spaces - Basic Transportation Sounds : `AMBTraf_Downtown Construction Traffic Light Walla 03 Distant…` | 30,0 s | stéréo | −23,0 LUFS, −10,3 dBTP (−23,8 ; −10,3) | 76 % / 4 % | écart 0,08 dB | oui : brouhaha d'après le nom | centre-ville, chantier au loin d'après le nom ; **graves à 76 % : au-dessus de la règle des 75 %** |
| `VILLE_PARC_01_26s_boucle.wav` | parc (hors liste) | Epic Stock Media - Public Spaces - Storms Lakes Parks and Rural Nature Exteriors : `AMBPark_Berlin City Humboldthain Park Strong Wind On Trees F…` | 26,0 s | stéréo | −23,0 LUFS, −11,2 dBTP (−25,2 ; −11,2) | 27 % / 38 % | écart −0,49 dB | oui : parc de ville, promeneurs possibles | vent fort dans les arbres, circulation au loin |
| `PORT_VAGUES_01_26s_boucle.wav` | port et côte : vagues | Just Sound Effects - Rocky Coast of Norway : `WATRWave_Medium Waves at Pebble Beach_JSE_RCoN_Stereo` | 26,0 s | stéréo | −23,0 LUFS, −7,8 dBTP (−25,3 ; −7,8) | 23 % / 9 % | écart 0,90 dB | non | vagues moyennes sur des galets : le niveau monte et descend avec chaque vague, c'est normal |
| `PORT_VAGUES_02_28s_boucle.wav` | port et côte : vagues | Just Sound Effects - Rocky Coast of Norway : `WATRWave_Soft Waves Cliffs_JSE_RCoN_Stereo` | 28,0 s | stéréo | −23,0 LUFS, −9,3 dBTP (−25,7 ; −9,3) | 9 % / 21 % | écart −0,30 dB | non | vagues douces au pied de falaises |
| `PORT_CLAPOTIS_01_28s_boucle.wav` | port, yacht : clapotis | Epic Stock Media - Public Spaces - Storms Lakes Parks and Rural Nature Exteriors : `WATRLap_Summer Tennessee Lake Dock Water Ripples Wake Wave G…` | 28,0 s | stéréo | −23,0 LUFS, −1,5 dBTP (−27,1 ; −1,5) | 4 % / 65 % | écart −0,12 dB | oui, par prudence : ponton en été | clapotis contre un ponton (lac) |
| `PORT_GRUE_01_30s_boucle.wav` | port : grue | Victor Ermakov - Industrial Ambiences - Ship Repair Factory : `MACHInd_Crane Onboard Ride Squeaks Motors_CW` | 30,0 s | stéréo | −23,0 LUFS, −6,3 dBTP (−23,5 ; −6,3) | 24 % / 13 % | écart 0,00 dB | oui : chantier naval, voix possibles | grue de chantier naval : moteurs et grincements ; 33 % d'énergie inaudible sous 20 Hz |
| `PORT_ATELIER_01_28s_boucle.wav` | port : atelier naval | Victor Ermakov - Industrial Ambiences - Ship Repair Factory : `AMBInd_Factory Hall Busy Alarm Machines Voices_CW` | 28,0 s | stéréo | −23,0 LUFS, −11,3 dBTP (−25,5 ; −11,3) | 27 % / 49 % | écart 0,81 dB | oui : voix et alarme d'après le nom | hall d'atelier naval |
| `VILLE_TERRASSE_01_28s_boucle.wav` | B59 | Sonic Bat - Bars & Restaurants Ambience : `SBbra_Bar E 001` | 28,0 s | stéréo | −23,0 LUFS, −5,0 dBTP (−26,0 ; −5,0) | 2 % / 60 % | écart −0,70 dB | oui : bar, voix probables | intérieur de bar ; la ligne B59 (portée 25 m) demandera peut-être du mono dans le jeu |
| `VILLE_GALERIE_01_24s_boucle.wav` | galerie marchande ; autre choix pour B59 | Sonic Bat - Bars & Restaurants Ambience : `SBbra_Shopping Mall Food Court B 001` | 24,0 s | stéréo | −23,0 LUFS, −10,3 dBTP (−25,7 ; −10,3) | 1 % / 56 % | écart −0,47 dB | oui : galerie marchande, voix probables | aire de restauration d'une galerie marchande |
| `COMMERCE_FRIGO_01_20s_boucle.wav` | frigo de supérette (hors liste) | Jake Fielding - Fridge Hums Vol.2 : `MACHAppl_Rhythmic Electric Fridge Hum, Buzz, Static,_Jake Fi…` | 19,9 s | mono | −23,0 LUFS, −8,3 dBTP (−21,6 ; −8,3) | 51 % / 5 % | écart −0,62 dB | non | bourdon de frigo à 100 Hz (secteur à 50 Hz, comme en France) |
| `PORT_BATEAU_MOTEUR_01_20s_boucle.wav` | port, yacht : moteur au ralenti (brut) | Epic Stock Media - Public Spaces - Basic Transportation Sounds : `BOATMotr_Diesel Engine Boat Idle Steady Rpm Hum Motor Mic On…` | 20,0 s | mono | −23,0 LUFS, −5,5 dBTP (−14,6 ; −5,5) | 94 % / 2 % | écart −0,22 dB | non | 87 % de l'énergie à 25 Hz : un téléphone ne le rendra pas ; **graves à 94 % : au-dessus de la règle des 75 %** |
| `PORT_BATEAU_MOTEUR_02_20s_boucle.wav` | port, yacht : moteur au ralenti (filtré) | Epic Stock Media - Public Spaces - Basic Transportation Sounds : `BOATMotr_Diesel Engine Boat Idle Steady Rpm Hum Motor Mic On…` | 20,0 s | mono | −23,0 LUFS, −8,3 dBTP (−22,5 ; −8,3) | 42 % / 29 % | écart 0,15 dB | non | même moteur sans ce qui est sous 45 Hz : les harmoniques (51, 76, 101 Hz…) restent ; filtre passe-haut à 45 Hz |
| `CORPS_ESSOUFFLE_01_4s_boucle.wav` | B05 | SoundBits - Vox Hominis - Human Effort Voices : `HMNBrth_Panting Male 02 04_SNDBTS_VH` | 4,24 s | mono | −23,0 LUFS, −5,0 dBTP (−26,0 ; −5,0) | 2 % / 31 % | écart −25,86 dB : le critère ne s'applique pas ici (fin et début dans le silence : moins de −90 dB sur les 50 dernières et les 50 premières ms) | oui : souffle d'homme, vérifier qu'aucun son de voix ne passe | 3 cycles (souffle fort, puis souffle faible) ; coupes posées dans les silences de l'enregistrement, sans fondu enchaîné |

### 1c. Passages et cloches (dossier `sons/passages`, 12 fichiers)

| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Niveau moyen ; crête (dB) | Grave / médium | À écouter par le créateur | Remarque |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `VILLE_CLOCHES_PROCHE_01_14s.wav` | B40 | Ivo Vicic - Church Bells : `04 Church Bells, Near Distance, In Church Tower-3 Different …` | 13,6 s | mono | −21,1 ; −3,0 | 0 % / 89 % | non | première cloche : 10 coups repérés, puis la résonance |
| `VILLE_CLOCHES_PROCHE_02_8.0s.wav` | B40 | Ivo Vicic - Church Bells : `04 Church Bells, Near Distance, In Church Tower-3 Different …` | 8,01 s | mono | −19,8 ; −3,0 | 0 % / 65 % | non | deuxième cloche : 5 coups repérés, puis la résonance |
| `VILLE_CLOCHES_PROCHE_03_20s.wav` | B40 | Ivo Vicic - Church Bells : `04 Church Bells, Near Distance, In Church Tower-3 Different …` | 20,0 s | mono | −22,3 ; −3,0 | 0 % / 77 % | non | troisième partie : 16 coups repérés, au rythme moins régulier (peut-être plusieurs cloches ensemble) ; fin en fondu de 2 s dans la résonance |
| `VILLE_CLOCHES_LOINTAIN_01_20s.wav` | B40 | Ivo Vicic - Church Bells : `25 Church Bells, Far Distance, Rural Soundscape Distant, Hil…` | 20,0 s | mono | −18,8 ; −3,0 | 16 % / 35 % | non | fin de la sonnerie ; les cloches ne dépassent le fond de campagne (oiseaux) que d'environ 5 dB ; origine faible, montée de 23 dB |
| `VILLE_CLOCHES_LOINTAIN_02_16s.wav` | B40 | Ivo Vicic - Church Bells : `25 Church Bells, Far Distance, Rural Soundscape Distant, Hil…` | 16,0 s | mono | −19,9 ; −3,0 | 7 % / 43 % | non | début du fichier, cloches déjà en train de sonner ; même remarque ; origine faible, montée de 20 dB |
| `VILLE_VOITURES_PASSAGE_01_18s.wav` | ponctuel de circulation | SoundBits - Pass-By - Trains, Trucks & Cars 2 : `AMBTraf_Traffic Multiple Cars Passing By 25_SNDBTS_PB-TTC2` | 17,6 s | mono | −18,7 ; −3,0 | 15 % / 52 % | non | flot continu de voitures, impossible à couper voiture par voiture |
| `VILLE_TRAM_PASSAGE_01_18s.wav` | ponctuel : tram | SoundBits - Pass-By - Trains, Trucks & Cars 2 : `TRNTram_Generic Tram Pass Py 13_SNDBTS_PB-TTC2` | 17,5 s | mono | −20,2 ; −3,0 | 7 % / 37 % | non | un tram, montée et queue complètes |
| `VILLE_CAMION_PASSAGE_01_5.2s.wav` | ponctuel : camion | SoundBits - Pass-By - Trains, Trucks & Cars 2 : `VEHFrght_Freight Truck Pass By 22_SNDBTS_PB-TTC2` | 5,21 s | mono | −19,2 ; −3,0 | 23 % / 45 % | non | un camion ; le fichier d'origine (5,2 s) est pris en entier |
| `VILLE_TRAIN_PASSAGE_01_10s.wav` | ponctuel : train (hors liste) | SoundBits - Pass-By - Trains, Trucks & Cars 2 : `TRNMisc_Pass By Train 41_SNDBTS_PB-TTC2` | 10,1 s | mono | −22,0 ; −3,0 | 27 % / 24 % | non | un train |
| `VILLE_MOTO_PASSAGE_01_8.8s.wav` | B41 (variante de `PONC_MOTO`) | SoundBits - Motorcycles - Kawasaki : `VEHBy_Kawasaki Ninja ZX 10R Pass By Fast 04 mono_SNDBTS_MCK` | 8,85 s | mono | −24,5 ; −3,0 | 1 % / 33 % | non | Kawasaki 1000 à pleine vitesse : pas un scooter 50 cm³ |
| `VILLE_MOTO_ARRIVEE_01_13s.wav` | B41 (variante) | SoundBits - Motorcycles - Honda : `VEHMoto_Honda CB500F Approach Fast Engine Stop 04_SNDBTS_MCH` | 13,4 s | mono | −23,1 ; −3,0 | 23 % / 17 % | non | Honda 500 qui arrive vite et coupe le moteur |
| `VILLE_MOTO_DEPART_01_9.7s.wav` | B41 (variante) | SoundBits - Motorcycles - Kawasaki : `VEHMoto_Kawasaki Ninja ZX 10R Engine Start Leave 06_SNDBTS_MCK` | 9,70 s | mono | −20,5 ; −3,0 | 51 % / 11 % | non | Kawasaki 1000 : démarrage puis départ ; le fichier d'origine commence dans le son |

### 1d. Remplacements à juger à l'oreille (dossier `sons/candidats`, 16 fichiers)

| Fichier produit | Clé du jeu | Origine (bibliothèque : fichier) | Durée | Canaux | Volume et crête vraie (niveau moyen ; crête) | Grave / médium | Boucle vérifiée | À écouter par le créateur | Remarque |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `MENOTTES_CLIQUET_01_1.1s.wav` | B08 : chariot de machine à écrire | 344 Audio - Antique Typewriter : `COMType_Typewriter Carriage Movement, Typewriter_344 Audio_A…` | 1,07 s | mono | −30,6 ; −3,0 | 47 % / 6 % | pas une boucle | oui : remplacement à juger | environ 33 crans par seconde au début |
| `MENOTTES_CLIQUET_02_0.7s.wav` | B08 : chariot de machine à écrire | 344 Audio - Antique Typewriter : `COMType_Typewriter Carriage Movement, Typewriter_344 Audio_A…` | 0,73 s | mono | −21,0 ; −3,0 | 49 % / 10 % | pas une boucle | oui : remplacement à juger | second passage du chariot ; coupe posée à la main sur un creux de niveau, pas par les silences |
| `MENOTTES_CLIQUET_03_1.5s.wav` | B08 : retour de cadran de téléphone | 344 Audio - Antique Telephone : `COMTelph_Antique Telephone Rotary Dial Number  9_344 Audio_A…` | 1,47 s | mono | −19,7 ; −3,0 | 0 % / 58 % | pas une boucle | oui : remplacement à juger | environ 70 clics par seconde : plus un ronron qu'un cliquet ; fond de l'origine à −47 dB dans le fichier |
| `SWAT_GRENADE_01_1.0s.wav` | B54 : feu d'artifice proche | Ivo Vicic - Fireworks FX : `13 Fireworks_powerful explosions_multiples in a row_near` | 1,05 s | mono | −24,0 ; −3,0 | 12 % / 29 % | pas une boucle | oui : remplacement à juger | une seule explosion, en extérieur |
| `SWAT_GRENADE_02_0.9s.wav` | B54 : feu d'artifice proche | Ivo Vicic - Fireworks FX : `13 Fireworks_powerful explosions_multiples in a row_near` | 0,93 s | mono | −24,5 ; −3,0 | 14 % / 34 % | pas une boucle | oui : remplacement à juger | une seule explosion, en extérieur |
| `SWAT_GRENADE_03_0.9s.wav` | B54 : feu d'artifice proche | Ivo Vicic - Fireworks FX : `13 Fireworks_powerful explosions_multiples in a row_near` | 0,93 s | mono | −25,3 ; −3,0 | 14 % / 31 % | pas une boucle | oui : remplacement à juger | une seule explosion, en extérieur |
| `SWAT_GRENADE_04_1.1s.wav` | B54 : feu d'artifice proche | Ivo Vicic - Fireworks FX : `13 Fireworks_powerful explosions_multiples in a row_near` | 1,09 s | mono | −26,4 ; −3,0 | 17 % / 24 % | pas une boucle | oui : remplacement à juger | une seule explosion, en extérieur |
| `ARME_TIR_LOINTAIN_01_1.8s.wav` | B20 : feu d'artifice lointain | Sonic Bat - Fireworks Ambience : `SBfa_Distant Fireworks 005` | 1,82 s | mono | −35,7 ; −3,0 | 4 % / 29 % | pas une boucle | oui : remplacement à juger | une détonation lointaine et sa queue |
| `ARME_TIR_LOINTAIN_02_1.8s.wav` | B20 : feu d'artifice lointain | Sonic Bat - Fireworks Ambience : `SBfa_Distant Fireworks 005` | 1,82 s | mono | −32,1 ; −3,0 | 6 % / 19 % | pas une boucle | oui : remplacement à juger | une détonation lointaine et sa queue |
| `ARME_TIR_LOINTAIN_03_1.8s.wav` | B20 : feu d'artifice lointain | Sonic Bat - Fireworks Ambience : `SBfa_Distant Fireworks 005` | 1,83 s | mono | −30,9 ; −3,0 | 2 % / 44 % | pas une boucle | oui : remplacement à juger | une détonation lointaine et sa queue |
| `ARME_TIR_LOINTAIN_04_1.8s.wav` | B20 : feu d'artifice lointain | Sonic Bat - Fireworks Ambience : `SBfa_Distant Fireworks 005` | 1,82 s | mono | −34,3 ; −3,0 | 4 % / 38 % | pas une boucle | oui : remplacement à juger | une détonation lointaine et sa queue |
| `VITRINE_BLINDEE_01_2.3s.wav` | B48 : glace qui se fissure | Alexander Kopeikin - 100 kHz Designed Ice : `ice, surface cracking, fissure, fast, hard-003` | 2,27 s | mono | −17,2 ; −3,0 | 13 % / 50 % | pas une boucle | oui : remplacement à juger | son travaillé (bibliothèque « Designed Ice ») ; origine saturée (50 échantillons collés au maximum) |
| `VERRE_ECLATS_01_2.3s.wav` | couche de B14 et B29 : éclats de verre | Epic Stock Media - Elemental Mutation Whooshes and Impacts : `GLASMvmt_Whoosh Glass Crystal Fragments Sharp Shards Dry 05_…` | 2,34 s | mono | −20,1 ; −3,0 | 0 % / 9 % | pas une boucle | oui : remplacement à juger | son travaillé (souffle d'éclats de verre), pas un vrai bris |
| `CONVOI_MOTEUR_01_6s_boucle.wav` | B38 et B55 : diesel de bateau | Epic Stock Media - Public Spaces - Basic Transportation Sounds : `BOATMotr_Diesel Engine Boat Idle Steady Rpm Hum Motor Mic On…` | 5,98 s | mono | −23,0 LUFS, −8,2 dBTP (−22,5 ; −8,2) | 40 % / 28 % | écart 0,17 dB | oui : remplacement à juger | même diesel de bateau, 6 s, sans ce qui est sous 45 Hz ; filtre passe-haut à 45 Hz |
| `PIEGE_LASER_01_3s_boucle.wav` | B31 : courant capté par une bobine | 344 Audio - East Coast America Vol. 1 : `AMBSubn_Electricity Hum, Lightbulb,  Coil Pickup 01_344 Audi…` | 2,95 s | mono | −23,0 LUFS, −4,7 dBTP (−26,1 ; −4,8) | 1 % / 28 % | écart −0,08 dB | oui : remplacement à juger | sifflement électrique aigu (autour de 6,3 kHz, raies tous les 100 Hz) : pas un bourdon grave |
| `PIEGE_LASER_02_3s_boucle.wav` | B31 : grésillement d'arc électrique | InMotionAudio - Arc : `ELECBuzz_Buzz27_InMotionAudio_Arc` | 3,02 s | mono | −24,6 LUFS, −1,1 dBTP (−27,5 ; −1,5) | 3 % / 30 % | écart −0,04 dB | oui : remplacement à juger | grésillement d'arc ; volume arrêté avant −23 LUFS par la crête vraie |

## Tableau 2. Ce que la banque n'a pas (clés B01 à B66)

Lignes absentes de ce tableau : B04, B05, B40, B50, B59 et B63 (couvertes, tableau 1) ; B03, B09, B10, B25, B26 et B27 (déjà faites) ; B36 et B37 (rien à faire) ; B57 (génération prévue ; les deux bips de B50 font un autre choix).

« Génération (prévue) » veut dire que la ligne de la direction sonore annonçait déjà cette source.

| N° | Clé | Ce que la banque donne | Ce qu'il reste à faire |
| --- | --- | --- | --- |
| B01 | CORPS.CHUTE | aucune chute de corps ; trois couches : `CORPS_CHOC_SOURD` (2), `CORPS_TISSU` (3), `EQUIP_MOUSQUETON` (5) | empiler ces couches et juger ; sinon génération |
| B02 | GILET.IMPACT | rien ; une couche de métal (`METAL_CHOC_01`) | génération |
| B06 | CORPS.VIE_BASSE | rien d'utilisable (les autres respirations sont des voix jouées, un respirateur d'horreur, des monstres) | génération (prévue) |
| B07 | CORPS.PLAQUAGE | des couches seulement : `CORPS_IMPACT`, `CORPS_CHOC_SOURD`, `CORPS_TISSU`, `EQUIP_MOUSQUETON` | empiler et juger ; sinon génération |
| B08 | MENOTTES.CLIQUET | pas de menottes ; 3 remplacements (`MENOTTES_CLIQUET`) | écouter ; sinon génération |
| B11 | SAC.ZIP | aucune fermeture éclair ; à défaut `SAC_FERMOIR_01` et `SAC_TOILE_01` | génération |
| B12 | BILLETS.LIASSE | des couches : `BILLETS_LIASSE_PAPIER` (5), `SAC_FOUILLE` (5) | empiler et juger ; sinon génération (prévue) |
| B13 | BIJOUX.SAC | aucun bijou, aucune chaîne ; seulement la couche du sac (`SAC_FOUILLE`) | génération (prévue) |
| B14 | VOITURE.VITRE | aucun vrai bris de verre ; une couche d'éclats travaillée (`VERRE_ECLATS_01`) | pack ou génération |
| B15 | VOITURE.ALARME | rien | génération (prévue) |
| B16 | VOITURE.MOTEUR_CASSE | rien | pack de voitures, sinon génération |
| B17 | VOITURE.PNEU_ECLATE | rien | génération |
| B18 | VOITURE.IMPACT_BALLE | rien ; la couche `METAL_CHOC_01` | pack d'armes |
| B19 | ARME.PASSAGE_BALLE | rien (un coup de fouet, écarté) | pack d'armes |
| B20 | ARME.TIR_LOINTAIN | aucun tir ; 4 remplacements (`ARME_TIR_LOINTAIN`) | pack d'armes d'abord ; sinon écouter |
| B21 | ARME.DOUILLES | rien | pack d'armes |
| B22 | UI.ONGLET | 2 vrais déclics à essayer (`UI_DECLIC`), en mono | écouter ; sinon génération (prévue) |
| B23 | UI.CURSEUR | 3 vrais crans à essayer (`UI_CRAN`), en mono | écouter ; sinon génération (prévue) |
| B24 | UI.EQUIPER | velcro, mousquetons, fermoir ; pas de cuir | empiler et juger ; le cuir par génération si on y tient |
| B28 | COMMERCE.PORTE_VITREE | pas de porte vitrée (une porte d'escalier en métal : `PORTE_METAL`) | pack de portes, sinon génération |
| B29 | COMMERCE.VITRINE | rien ; la couche `VERRE_ECLATS_01` | pack ou génération |
| B30 | RIDEAU.METAL | rien | génération |
| B31 | PIEGE.LASER | 2 remplacements (`PIEGE_LASER`) | écouter ; sinon génération (prévue) |
| B32 | PIEGE.CAMERA | rien (un moteur de robot de jeu vidéo, écarté) | génération (prévue) |
| B33 | PIEGE.COUPE | le déclic seul (`UI_DECLIC_01`, `VERROU_CLIC_01`) ; pas le bourdon qui s'éteint | génération (prévue) |
| B34 | POLICIER.SIFFLET | un sifflet lointain noyé dans une gare (inutilisable : tableau 3) | génération |
| B35 | RADIO.BIP | rien sans voix | génération (prévue) |
| B38 | CONVOI.MOTEUR | pas de fourgon ; un diesel de bateau en remplacement (`CONVOI_MOTEUR_01`) | pack de voitures d'abord ; sinon écouter |
| B39 | CONVOI.PORTE | pas de porte coulissante ; à défaut la portière (`VOITURE_PORTIERE_FERME_01`) | génération |
| B41 | VILLE.SCOOTER | pas de scooter ; 3 passages de grosses motos (`VILLE_MOTO_*`) | génération pour le 50 cm³ |
| B42 | VILLE.PIGEONS | rien | génération |
| B43, B44, B45 | PAS.CARRELAGE, PAS.VERRE, PAS.FLAQUE | rien (seulement des pas en tongs, écartés) | pack de pas ou génération |
| B46, B47 | ALARME.N2, ALARME.N3 | rien (les « alarmes » de la banque sont des effets de bande-annonce) | génération |
| B48 | VITRINE.BLINDEE | 1 remplacement (`VITRINE_BLINDEE_01`, de la glace qui se fissure) | écouter ; sinon génération (prévue) |
| B49 | COFFRE.PORTE | rien ; la couche `VERROU_CLIC_01` | génération |
| B51 | PERCEUSE.CAROTTEUSE | rien (des marteaux-piqueurs dans une ambiance de chantier, non retenue) | génération |
| B52 | BIJOUX.PRESENTOIR | rien | génération (prévue) |
| B53 | SWAT.BELIER | rien d'utilisable (coups d'une ambiance d'horreur, écartés) | génération |
| B54 | SWAT.GRENADE | 4 remplacements (`SWAT_GRENADE`) | écouter ; sinon génération |
| B55 | ARMEE.CAMION | pas de camion au ralenti (un camion qui passe, et le diesel de bateau `CONVOI_MOTEUR_01`) | écouter ; sinon génération |
| B56 | HELICO.ROTOR | rien | génération |
| B58 | YACHT.CORNE | rien | génération |
| B60 | VILLE.MARCHE | rien (seulement des foules qui parlent) | génération |
| B61 | PORT.DRISSES | rien | génération |
| B62 | PORT.GOELANDS | rien dans les noms (je n'ai pas pu savoir s'il y en a dans les fichiers de vagues) | génération |
| B64, B65, B66 | PAS.MOQUETTE, PAS.GRAVIER, PAS.HERBE | rien | pack de pas ou génération |

## Tableau 3. Écartés, et pourquoi

| Fichiers ou bibliothèques | Pourquoi |
| --- | --- |
| **Signalés par le chef, écartés après mesure** | |
| `Climbing Gear … Flicking Carabiner On Rope` | 98 % de graves, aucun aigu : un bruit sourd de corde, pas un cliquetis |
| `Velcro … VelcroSqueeze01` | crépitement continu de 6 s, sans début ni fin nets ; l'arrachage suffit |
| `Sonik – Urban Life … Madrid` (5.1) | 85 % de graves (règle des 75 %) ; l'autre fichier de la bibliothèque est gardé. Aucun fichier à plus de deux canaux n'a donc été retenu |
| `Fridge Hums … Deep Fridge Hum` | 85 % de l'énergie à 50 Hz ; remplacé par l'autre frigo de la même bibliothèque |
| `HD Lock … Tape Measure`, `… Spring Wire` ; `Antique Small Metals … Measuring Tape`, `… Blowtorch` | sans usage dans la liste |
| `Vox Hominis` (pleurs, rire, sifflement), `Cinematic Fight … Choking` | écartés d'avance par le chef |
| **Trouvés en cherchant, puis écartés** | |
| `Transit Tunes … Train Station Whistle` | un son étroit à 3,46 kHz (de 35,2 à 36,9 s, puis de 37,4 à 37,9 s), peut-être le sifflet : il ne dépasse le fond de gare que de 4 dB |
| `Flip Flops` (`FFG002`, `FFW003`) | pas en tongs ; surface non dite par le nom ; pas collés les uns aux autres, impossibles à séparer par les silences |
| `Haunting Ambiences Vol. 3` (coups de métal, coups de bois) | ambiances d'horreur : coups de métal en continu ; coups de bois à 79-87 % de graves, sans aucun aigu, avec une longue résonance |
| `Melee Weapons` (`SWING IMPACTS`, `METAL SWING HIT`, `WHIP`) | le sifflement d'élan est collé à l'impact (0,2 s avant) ; le fouet fait plusieurs claquements et un écho |
| `Car Foley Vol. 1` (molette, porte-gobelet, commande de phares) | molette et commande de phares faibles (crête à −17 dB) et graves (55 et 83 %) ; le porte-gobelet est un claquement sans usage ; `UI_CRAN` et `UI_DECLIC` sont plus nets |
| `Vintage Radio … Power Button`, `… AM EQ Sweeping` | bouton : 81 % de l'énergie au-dessus de 8 kHz ; balayage de radio : sans usage |
| `Sinister Textures 5 … Concrete_MetalPipe` | bibliothèque d'horreur, nature du son incertaine |
| `Casino Cards` (distribution, mélangeur) | distribution très faible (crête à −30 dB), mélangeur sans usage ; un seul fichier gardé (`BILLETS_LIASSE_PAPIER_05`) |
| `Designed Ice` (3 autres fichiers) | sons travaillés ; un seul gardé, en remplacement |
| **Vrais enregistrements hors de la liste B01-B66** (à reprendre si le jeu en veut un jour) | |
| Orage et tonnerre (`STORM_Texas…`, `THUN_Interior…`, `Back Garden Storm`, `City Block Square Storm`), grêle, vents (`Chimney Wind`, `City Rain`, `Extreme Winds`) | pas de clé pour eux aujourd'hui |
| Chantier (`AMBCnst_Baltimore…`) | idem |
| 2 trains électriques ; intérieurs de train, d'avion et de voiture | idem |
| Voiture Mustang (conduite lente, dérapage sur gravier, pédales) ; moto Honda (démarrage avec dérapage, pilote qui s'installe) | idem |
| Chien (`Dog Vocalisations`) ; campagne, lac et forêt (Norvège, Connecticut) ; feux de camp ; feux d'artifice denses | idem |
| **Voix** (règle « aucun mot ») | |
| `Anime Fight Voices` (2), `British Police Radio`, détective, policier, annonceur de jeu de tir, fausses publicités, spectatrice de cinéma, annonce et hall de gare | voix au premier plan |
| Foules : `British Walla`, `Spanish Crowds`, `Spanish Wallas` (dont un dîner en terrasse à 10 canaux), `Nigerian Walla`, `South African Walla`, `Crowds Walla` (paquebot, métro, paintball, cour d'école), matchs de volley et de water-polo | des gens qui parlent : c'est le sujet même de l'enregistrement |
| **Hors du style du jeu** | |
| `Air Designed`, `Bass Drops` (3), `Dinosaurs` (2), `Elemental Palette`, `Ghostly Presences`, `Haunting Ambiences Vol. 5`, `Historical Weapons`, `Emotion and Magic`, `CB_Sounddesign`, les 11 autres bibliothèques `Cinematic Sound Design`, `Anime Game`, `Fantasy Game 2` (sauf le sac), `Elemental Mutation` (sauf les éclats), `Halloween Game`, `Humanoid Creatures`, `Strange Game Ambient Loops`, `Synthesized Nature`, `Tower Defense`, `Trailer Alarms`, `Trailer Booms`, `Arc` (sauf le grésillement), `Sinister Textures 4`, `Death Whistle`, `Horn Braams`, `Moaning Metal`, `Rich Glitch`, `Vox Bestiae`, `Music Boxes`, `Saxophone` | science-fiction, magie, dessin animé, monstres, bandes-annonces, interface de synthèse, musique |
| **Objets sans rapport** | |
| `Antique Books` (2 autres), `Antique Clocks`, `Antique Telephone` (2 autres), `Antique Typewriter` (2 autres), `Barbershop` (2), `Christmas`, `Cinema Experience` (siège, balai), `Board Game` (3 autres), `Christmas Cracker`, `HD Game Materials` (glace sèche, hochet de bois), `Medical Thermometer` (champ électrique), `Scratch Card`, `USA Hotel` (chasse d'eau), `Washing Basket`, `Wire Cars`, `Toy Quadcopter` | aucune clé ne les demande |

## Ce que je n'ai pas pu vérifier

1. **Je n'ai rien écouté.** La nature de chaque son vient de son nom anglais ; un nom peut tromper. Les mesures disent la durée, le niveau, l'équilibre grave-aigu et la régularité, pas si le son « fait vrai ».
2. **Les voix.** Aucune de mes mesures ne dit si on comprend un mot. Les 12 fichiers marqués « oui » au tableau 1 (toutes les ambiances de ville et de port où des gens peuvent passer, le bar, la galerie, le souffle) sont à écouter en entier avant d'entrer dans le jeu.
3. **Le sens des paires** : ouvrir ou fermer (mallette, porte, portière), clé mise ou retirée, souffle qui sort ou qui entre. Je l'ai supposé d'après l'ordre des mots du nom.
4. **Les coutures à l'oreille.** Elles sont contrôlées par deux mesures (niveau de part et d'autre, saut entre les échantillons), pas écoutées ; les « trois tours dans Unreal » de la section 4c restent à faire. Pour les vagues, une vague peut être fondue en plein milieu.
5. **Ce qui est bref et discret dans une boucle** (un klaxon au loin, un cri d'oiseau, un mot) : le choix du passage se fait sur le niveau, un petit événement passe dessous et reviendra à chaque tour.
6. **Les 16 remplacements** : rien ne prouve qu'une machine à écrire sonne comme des menottes, ni un feu d'artifice comme une grenade. Ce sont des essais à juger, rangés à part.
7. **Les sons de bruitage de film ou « travaillés »** : les coups au corps viennent d'une bibliothèque de combat de cinéma, la glace et les éclats de verre de bibliothèques d'effets. Leur réalisme n'est pas mesurable.
8. **Le fond sonore remonté** quand un son faible est ramené à −3 dB : je le mesure (colonne « remarque »), je ne sais pas s'il gêne.
9. **Les packs du créateur** : plusieurs lignes disent « vérifier le pack d'abord » (B04, B16, B18 à B21, B28, B38). Je n'y ai pas touché (hors mission).
10. **La licence** : je n'ai pas lu le PDF (règle du créateur). Le droit d'usage repose sur ce qu'en dit la section 3 de la direction sonore.
11. **Les fichiers au nom sans description** (`NIG015`, `SAV004`, `WIR006`, `FFG002`…) : je ne sais pas ce qu'ils contiennent au-delà du nom de leur dossier.
12. **Le volume des boucles courtes** (3 à 6 s) est mesuré sur un seul tour ; **l'import dans Unreal** (boucle, mono ou stéréo, conversion) n'a pas été essayé.
13. **Cloches lointaines** : dans leur bande (400 à 3 000 Hz) elles ne dépassent le fond que d'environ 5 dB ; elles peuvent sembler noyées.
14. **Graves et médium des sons très courts** (moins de 0,3 s) : l'outil du projet donne des parts approximatives sur une durée aussi brève.

## Suite proposée

- **À écouter par le créateur** : les 12 fichiers marqués « oui » du tableau 1b, puis les 16 du dossier `candidats`.
- **À trancher par le chef** : garder ou non les 4 `CORPS_IMPACT` malgré leurs graves (les doubler de `CORPS_TAPE_01` dans le jeu) ; lequel des deux moteurs de bateau ; régler la pluie 7 dB plus haut.
- **À l'import** : noms `A_<Famille>_<Nom>_<NN>` (section 4i) ; les lits restent en stéréo, tout le reste est déjà en mono.
