# TC4 · Point Chaud — Conduite et sensations de jeu

**Feuille de route du 27 décembre 2026 · À démarrer au lot 0 · Aucun changement en jeu.**
Projet unique `D:\Hot Point\HotPoint\HotPoint.uproject` · Unreal 5.9.0 · Branche observée `agent/claude/TM3-ville-neuve` · Révision lue `0b4ddd293` avec modifications locales. Budget de préparation externe 0 €, 0 crédit ElevenLabs.

**[Ouvrir l’audit original et essayer le compteur](file:///C:/Users/Ahramd/Documents/ChatGPT/JEUX%20HOT%20POINT/Point-Chaud-Plan-Conduite.html)** · [Ancien banc TC3 sur ce PC](../Saved/Claude/TC3/essais.html) · [Conduite](TC3-poursuite.md) · [Régressions à surveiller](T59-conduite-trafic.md) · [Poursuites récentes](POURSUITE-2712.md)

> **À coller dans la prochaine session**
> Reprends TC4 dans D:\Hot Point\HotPoint, directement et sans copie. Lis AGENTS.md, .agents/ue-project-context.md, TASKS/TC4-sensations.md et le HTML indiqué en tête. Exécute le premier lot non coché, actuellement le lot 0. Mesure la version en place avant de régler la conduite. Garde les modifications des autres sessions. Enregistre les preuves, les écarts et la prochaine action en bas de TC4. Ne généralise rien aux 75 profils avant validation des quatre témoins. Aucun achat ni crédit ElevenLabs.

## Ce que le joueur doit pouvoir faire

Au même carrefour, freiner fort devant un piéton sans pivoter, passer proprement en appui ou provoquer un 180° et repartir dans la rue opposée. Dans les trois cas, voir la sortie, entendre le retour d’adhérence et garder la main. Le second parcours relie fuite à pied, vol, poursuite, choc, sortie d’urgence et reprise de la visée. C’est sur ces enchaînements que se juge la cohérence du jeu.

**11,5/20 est l’estimation de l’audit. 17/20 est la cible de conduite.** Les cinq axes ont le même poids. Conserver aussi les appréciations du créateur sur virages, glisse, vitesse/turbo et caméra. Une mesure de pointe ne vaut pas une note de conduite.

| Axe | Départ | Cible | Preuve à présenter |
|---|---:|---:|---|
| Moteur et diversité | 15 | 17,5 | Relances distinctes et ligne droite sur les 75 profils |
| Virages et dérapages | 10 | 17,5 | Trajectoires superposées, sorties récupérées et demi-tours |
| Caméra | 12,5 | 17,5 | Épingle, S, souris libre, mur et retour de visée |
| Physique et animations | 10 | 15 | Bordure, freinage, réception, siège et portière vus à deux |
| Compteur et télémétrie | 10 | 17,5 | Lectures rapides et valeurs comparées au relevé |

## Lot 0 · Établir le point de départ

- [ ] **0.1 Sécuriser la comparaison.** Relire le journal, les fiches liées et le [cycle du projet](_CYCLE_COMPLET.md). Relever branche, révision, fichiers locaux modifiés et versions des CSV. Le 27/12, le ciel, le décor et `Config/DefaultEngine.ini` avaient déjà des changements locaux. Aucun nettoyage, changement de branche ou remplacement du travail voisin. Relever carte, mode de jeu, pilote actif (poursuite ou pack DVK), arguments de lancement, matériel, résolution, qualité, météo, heure et trafic. Conserver ces conditions entre deux passages.
- [ ] **0.2 Refaire le témoin.** Lancer `HotPoint.TC3.Profils` sur la version identifiée. Dans `Source/HotPoint/Tests/HotPointTC3Test.cpp`, quatre contacts fixes à 60 Hz, seule la vitesse avant évolue. Garder les tolérances existantes, écart de pointe ≤ 2 km/h et écart de 0 à 100 < 0,45 s par profil. L’ancien bilan de l’audit (1,55 km/h et 0,25 s au maximum) reste historique. Rejouer aussi `HotPoint.T02p.Logique.FreinGlisse`, `HotPoint.SonsVoitures.DopplerSignaux` et `HotPoint.TM4.Simulation.Reactions`. Consigner les échecs préexistants.
- [ ] **0.3 Instrumenter sans modifier les forces.** Partir de `Vehicles/Voiture/HotPointTourEssai.cpp`, `HotPointVoiture.cpp` et `HotPointConduitePoursuite.cpp` sous `Source/HotPoint/`. Tampon local de 20 s en développement, export sur demande dans `Saved/Claude/TC4/<session>/<profil>/<essai>/`. Par pas horodaté, enregistrer entrée brute, commande appliquée, poussée, frein, vitesse, cap continu, direction de déplacement, dérive signée, vitesse de lacet, charge, contact et course de chaque roue, surface, état de siège, champ de vision et corrections réseau. Indiquer unités, données estimées et absences. Contrôler le coût avec et sans collecte. Aucun export en continu en partie.
- [ ] **0.4 Créer le parcours reproductible.** Dans `L_VilleNeuve`, consigner positions et caps de départ, porte de sortie, vitesse initiale et chronologie des entrées. Rejouer épingle, S, courbe rapide, évitement, 180° gauche/droite et bordure. Ajouter mur frôlé et réception. Distinguer sec et mouillé seulement si le contact au sol les différencie. Filmer un passage libre au clavier et à la manette. Livrer tableau initial, traces et une séquence de référence par témoin avant tout réglage.

- [ ] **0.5 Enregistrer la référence hors conduite.** Sur le second parcours, mesurer le délai entre commande et mouvement visible, le temps de sprint, la distance de freinage à pied, la réception, le retour du viseur et la durée d’entrée en voiture. Capturer image et son ensemble, avec les mêmes volumes, pour comparer pas, tir, impact, moteur et sirène. Relever les temps d’image sur ce trajet avant les nouveaux effets. Distinguer une fonction absente d’un résultat égal à zéro.

**Choix vérifié dans les données locales.** `HotPointProfilPoursuite.cpp` réunit `Data/VoituresJouables.csv` (20) et `Data/ConduiteComplement.csv` (55). Les 75 noms distincts donnent 11 tractions, 44 propulsions et 20 intégrales. Vérifier la disponibilité réelle de chaque témoin dans le mode d’essai, sans déverrouiller le garage du joueur.

| Témoin | Transmission et masse | Manœuvre révélatrice |
|---|---|---|
| Volute_Pastille | Traction, 1 000 kg | Lever de pied en épingle et glisse courte |
| Volute_Vrille | Propulsion, 970 kg | Tenue au gaz puis contre-braquage en S |
| Kestrane_Verdict | Intégrale, 1 753 kg | Reprise rapide, lisibilité à haute vitesse et poursuite police |
| Volute_Galet | Intégrale, 1 100 kg | Petit 4×4 de 1,706 m selon `CarrosseriesLegeres.csv`, proposé pour le roulis et les bordures |

## Lots 1 à 3 · Les quatre voitures pilotes

Les nombres de départ ci-dessous viennent des sections 03 à 06 du HTML fourni. Les confronter aux réglages réellement chargés. Comparer un changement à la fois avec un retour possible au comportement initial par réglage. Garder les valeurs d’équilibrage dans les tables de données.

- [ ] **1 · Adhérence et masse.** Dans `HotPointConduitePoursuite` et `Data/ConduitePoursuite.csv`, répartir les efforts avant/arrière selon les quatre contacts, la charge et la transmission. Partager l’adhérence entre accélération et virage. Comparer à vitesse et accélération latérale égales. Mesurer les ressorts, amortisseurs et barres antiroulis avant d’ajouter une animation. Essayer environ 2° de roulis sur sportive et 4° sur véhicule haut. Vérifier plongée au freinage, cabrage à la relance, absence de poussée aérienne et reprise proportionnelle à la charge au sol. Conserver le contrôle en vol et la remise sur roues.
- [ ] **2 · Glisse et demi-tour.** Distinguer accroche, amorce, dérive, pivot volontaire et reprise. Frein à main par défaut, préserver le geste volant + gaz du jeu. Rendre séparément configurables le coup de frein et le double appui sur les gaz. Comparer l’amorce actuelle de l’audit (0,45 s) à 0,15–0,25 s. Relever les seuils de départ (30 km/h, entrée 10°, sortie 5°) avant réglage. Réduire l’aide au contre-braquage et au volant neutre. Doser la dérive au gaz, autoriser une brève glisse en traction et préserver une trajectoire propre compétitive.
  - Pour le 180°, tester 25–65 km/h, braquage supérieur à 80 % et frein à main tenu environ 0,3 s. Cumuler la rotation signée de la caisse en corrigeant le passage de ±180°. L’angle de glisse seul confond 20° et 160°. Relâcher progressivement l’arrière, amortir vers 145°, restituer la motricité au redressement. Annuler l’aide en cas de choc, décollage ou contre-ordre. Bloquer la nitro pendant le pivot. Aucun changement de cap instantané.
  - Conserver une aide légère au clavier. Superposer commande de direction, angle demandé par l’assistance et dérive réellement mesurée. Repérer le retard à l’inversion et toute aide qui continue à faire tourner la voiture au relâchement. Vérifier à la manette que les petites corrections restent progressives.
  - Priorité au frein hors dérive volontaire. Demander une action continue à très faible vitesse dans le plan des roues pour reculer. Garder la coupure de nitro sous 10 % de vie et le moteur coupé à zéro, avec roulage sur l’élan.
- [ ] **3 · Siège, caméra et compteur.** Le serveur valide vol, entrée et sortie avec un repère de siège partagé, même quand l’animation distante est invisible. Relâcher E annule le vol en cours. Mémoriser au plus 0,15 s de gaz en fin d’entrée, effacer au relâchement. Monter en poussée sur 0,2 s après validation et bassin assis. Terminer la fermeture en roulant, conserver mains au volant, doublure et posture cohérentes. Prévoir un geste adapté aux modèles sans porte articulée. Purger les commandes à la sortie et distinguer l’éjection d’urgence.
  - Dans `HotPointCameraVoiture`, `HotPointCameraLibre`, `Vehicles/Effets/HotPointCameraPack` et `Data/CamerasVoitures.csv`, identifier la caméra active. Comparer les 30 % de suivi de trajectoire de l’audit à 45–60 % en dérive stable. Limiter l’angle, amortir les inversions et garder horizon, sonde anti-mur et priorité à la souris. Préserver le délai de 3,5 s puis le retour de 0,55 s. Relever la plage 72–86° et le plafond vers 263 km/h avant d’adapter le champ à la vitesse autour du choix du joueur. Éviter le zoom brutal au freinage.
  - Reprendre le dessin Slate de `HotPointVoiture.cpp` autour de `NITRO`. Comparer les cinq vues du HTML avec le même cadrage en jeu. Les chiffres de maquette sont fictifs. L’option **Renforcer le contraste** ajoute un fond local. Vérifier 16:9 et écran large, plein soleil, nuit, tunnel et pluie.

| Vue de la maquette | Comportement attendu |
|---|---|
| Actuel | Capture de comparaison uniquement, conserver la référence originale |
| Conduite | Vitesse dominante, km/h, rapport, nitro disponible et vie. Nom et pointe à la prise du volant puis effacement |
| Dérapage | Angle et sens uniquement pendant une vraie dérive, sans masquer la route |
| Relance | Bref signal au retour d’adhérence, une fois par sortie, désactivable |
| Panne | « MOTEUR HS » prioritaire, vitesse réelle même sur l’élan, aucun doublon vie/dégâts |

## Lot 4 · Cinq réglages graphiques accessibles aux joueurs

- [ ] **Intégrer les mêmes réglages au menu principal et en pause.** Examiner `UI/HotPointMenusPack.cpp`, `UI/HotPointMenuPause.cpp`, `VilleNeuve/HotPointCiel.cpp`, `HotPointImage.h` et les effets véhicule. Des niveaux généraux existent déjà. Exposer chaque réglage séparément, avec description, coût mesuré, aperçu, appliquer, annuler, réinitialiser et sauvegarde locale. Tester après redémarrage, changement de carte, entrée en voiture et changement de qualité générale. Tout choix individuel passe en profil personnalisé. Afficher les incompatibilités et les besoins de redémarrage réels.

| Paramètre | Choix proposés | Scène témoin et preuve |
|---|---|---|
| Éclairage volumétrique | Désactivé / Bas / Élevé | Phares dans la brume au port, soleil en ruelle. Réduire les volumes lumineux sans supprimer les signaux utiles |
| Rendu basé sur la physique (PBR) | Économique / Standard / Élevé | Même carrosserie, cuir, béton et verre sous deux éclairages. Conserver la réponse physique de base et moduler les détails, normales et couches de vernis des matériaux |
| Réflexions planes | Désactivées / Sélectives / Élevées | Eau du port et sol poli de banque. Vérifier la prise en charge du projet et le plan de coupe avant activation. Limiter surfaces visibles, résolution, distance et fréquence de capture. Revenir aux reflets courants hors budget |
| Perspective atmosphérique | Légère / Normale / Renforcée | Même axe vers la côte et les reliefs. Régler la profondeur colorée avec le ciel et la brume, sans retirer le brouillard de jeu ni révéler un adversaire |
| Profondeur de champ cinématographique (DOF) | Désactivée / Cinématiques / Contextuelle | Comparer garage, introduction, interaction et reprise de contrôle. Priorité au sujet, retour au net immédiat en tir et en conduite. HUD toujours net |

**Confort séparé.** Régler amplitude du champ dynamique, suivi en dérive, sensibilité, flou de mouvement, secousses, arrêt visuel sur impact, intensité des effets et volumes musique/effets. Le mode confort neutralise zoom dynamique, secousses, flou et arrêt visuel. Une seule composition finale par caméra pour éviter l’addition ciel + turbo + dégâts. Vérifier qu’un réglage à zéro reste à zéro pendant toute une poursuite, même après réapparition. Deux clients peuvent avoir des préférences opposées sans divergence de partie.

## Lots 5 à 7 · Sensations dans tout le jeu

- [ ] **5 · À pied, combat et interactions.** Examiner `Player/HotPointPersonnage`, `HotPointJoueurPack`, `HotPointJoueurFPS`, `HotPointMains`, `HotPointSiege`, `Prison/HotPointMouvement` et `Weapons/HotPointReculCamera`. Avec CharacterMovement, régler accélération, freinage et changement de direction selon vitesse et appui. Répondre dès la première entrée, conserver l’élan d’un sprint, d’une glissade et d’un saut. Comparer délai de réponse, distance d’arrêt et correction serveur. Rejouer les états personnalisés pendant la prédiction réseau.
  - Piloter longueur de foulée, appuis sur pente, inclinaison, réception et mains par vitesse, accélération et contacts. Préserver la vue à l’épaule et le passage en première personne. Vérifier couverture, tir, recul, rechargement, mêlée, crochetage, ramassage d’or et gestes en cellule. Tester annulation, changement d’arme et interruption par arrestation. Les bras ne doivent masquer ni cible ni butin.
  - Pour les chutes physiques (ragdoll), utiliser l’impulsion et la zone touchée. Prévoir transition depuis la pose, limite d’articulations actives à distance, repos puis retour animé vers une position sûre. La capsule et l’état validés par le serveur restent la référence pour tirs, menottes, soins et reprise. Tester pente, bordure, habitacle, sortie forcée et réapparition.
- [ ] **6 · Impacts, son et musique.** Raccorder les effets existants dans `Vehicles/Effets`, `Vehicles/Voiture/HotPointSonVoiture*`, `VilleNeuve/CasseMonde.cpp`, `Weapons` et `Ambiance/HotPointBandeSon`. Distinguer sons d’interface et musique en partie. Inventorier d’abord les ressources disponibles. Chaque événement porte un identifiant, une heure, une position, une normale, une surface et une intensité mesurée. Dédupliquer la prédiction et la confirmation réseau.

| Signal | Réponse locale attendue | Garde-fou |
|---|---|---|
| Vitesse, régime, charge, rapport | Champ et flou progressifs, moteur sous charge, coupure de passage de rapport, reprise | Vitesse stabilisée sans pompage, réticule net, pas de cumul avec la nitro |
| Glissement × charge par roue | Crissement, fumée, traces, poussière ou eau au contact, extinction au redressement | Roue en l’air silencieuse au sol, moteur et sirènes audibles |
| Perte de vitesse normale au choc, impulsion, matériau | Secousse directionnelle, son, éclats selon normale et gravité. Brève suspension de la pose visuelle sur impact marqué (hit-stop) | Frottement léger sans arrêt. Aucun gel du monde, des entrées, de la visée ou des délais serveur |
| Réception, recul, coup et impact de balle | Appui du corps, réaction localisée, poussière ou étincelles selon surface | Une seule réaction par événement, pas de confirmation de touche avant validation |
| Exploration → alerte → poursuite → fuite réussie | Musique adaptative par couches originales ou déjà autorisées, transition musicale souple et retour au calme | Éviter les bascules rapides, ménager voix, radio et indices sonores, respecter le volume nul |

  - Normaliser chaque signal sur les mesures du lot 0, borner l’intensité et amortir sa décroissance. Faire varier légèrement échantillon, position dans la zone de contact, durée et gain, jamais l’instant de réponse des commandes. Limiter particules, collisions secondaires et voix simultanées par distance et importance. Comparer un choc isolé, un frottement continu et un carambolage.
- [ ] **7 · Maîtrise, risque et récompense.** Prototyper un score de style isolé de l’argent, de la chaleur, des dégâts et des performances. Exemples admissibles après validation serveur, virage propre rapide, dérive récupérée, 180° maîtrisé, évitement propre ou enchaînement déplacement–interaction réussi. Afficher un signe bref près du compteur ou du bord de l’écran, puis un multiplicateur croissant plafonné. Plus le palier monte, plus l’accent visuel et sonore devient marqué dans les limites de confort.
  - Laisser expirer la série pour sécuriser les points ou poursuivre pour multiplier le gain provisoire. Choc grave ou perte de contrôle fait perdre le provisoire. Ignorer répétition sur place, même obstacle en boucle, civils heurtés et événement rejoué. Comparer parcours propre et dérive à temps égal. Tester expiration, plafond, déconnexion et reconnexion. L’éventuelle recharge de nitro par maîtrise reste une variante à évaluer séparément. Déclenchement toujours manuel.

## Lot 8 · Direction artistique et lisibilité

- [ ] **Comparer avant de généraliser.** Le brief demande du semi-réalisme 3D lisible, proche d’un film d’action criminel. [STYLE.md](../STYLE.md) décrit encore un rendu très coloré semi-cartoon. Présenter deux traitements du même cadrage sur le boulevard, au port, dans une banque et en prison, de jour et de nuit. Conserver les réglages de référence. Après choix du créateur, consigner le traitement retenu dans la bible avant production en série. Looty Bay et les districts désertiques servent de références visuelles. Vérifier la présence des lieux avant de prévoir un essai sur carte, sans renommer la ville ni créer une nouvelle carte par déduction.

| Repères du brief | Application et vérification |
|---|---|
| 1–2, 20 · Identité | Action urbaine, survie tactique et poursuites arcade. Réserver contours affirmés et grain marqué aux illustrations promotionnelles et écrans de chargement originaux |
| 3–7 · Milieux et lumière | Ville côtière dense, béton gris, asphalte sombre et verre bleuté. Périphérie aride, ocre, sable jaune pâle, roche brune et poussière. Vérifier soleil dur, ruelles et cellules sombres. Orange des détenus et or du butin visibles dans les deux ambiances |
| 8–10 · Silhouettes | Proportions humaines crédibles, matières simples et camps reconnaissables à distance. Streetwear, cuir, masques, tatouages et uniformes tactiques. Voitures et motos personnalisables, du luxe au tout-terrain, selon les modèles disponibles |
| 11–12 · Lieux | Planques en tôle, bois et béton. Banques et galeries soignées, matériaux nobles, objets de valeur identifiables depuis l’entrée |
| 13–16 · Gestes | Cadrage TPS montrant équipement et environnement, vue FPS conservée. Filmer les transitions du lot 5 et la montée en voiture depuis les deux camps |
| 17–19 · Lisibilité et coût | Impacts, fumée et étincelles sobres. HUD discret. Comparer silhouettes, textures, triangles visibles, niveaux de détail et distance d’affichage depuis les mêmes points |

## Lot 9 · Décision de déploiement

- [ ] **Répéter après chaque lot concerné.** Conserver les mêmes entrées horodatées et comparer les traces à 30, 60 et 120 images/s. Distinguer cadence d’affichage et pas de simulation. Alterner ancien et nouveau réglage lors des essais libres. Pour chaque voiture et périphérique, répartir les essais gauche/droite et consigner chaque échec, y compris les annulations.

| Critère | Condition de passage |
|---|---|
| Demi-tour volontaire | Au moins 8/10 entre 165° et 195° de rotation dans le sens demandé, véhicule maîtrisé et capable de repartir |
| Freinage ordinaire | 0 pivot involontaire sur 20 freinages |
| Récupération | Au moins 8/10 glisses modérées sous 5° de dérive dans la seconde suivant le redressement |
| Commandes | Aucune poussée avant autorisation ou après sortie. Vol interrompu, changement rapide, frein + gaz, collision, panne et reprise souris testés |
| Lecture | Au moins 9/10 lectures correctes de la vitesse et de la vie, de jour puis de nuit. Centre de la route dégagé |
| Fluidité | Trois passages identiques par configuration proposée. Relever temps CPU/GPU, médiane, 95e et 99e centiles, mémoire, à-coups et coût isolé des cinq options. À 60 i/s, budget total de 16,67 ms par image. Comparer les images lentes à la dispersion initiale et corriger toute régression reproductible |
| Réseau | Solo, puis serveur et deux clients avec 50 ms par sens et 1 % de pertes, puis serveur dédié et charge de 14 joueurs selon le cycle du projet. Comparer possession, corrections, impacts, arrestation et score. Refuser les demandes invalides et vérifier l’absence de récompense double |
| Parcours complet | Bandit et police, braquage, fuite, poursuite, dégâts et extraction ou arrestation. Même scénario en mode confort et en qualité basse. Évaluer la précision des commandes, le son et les transitions en plus de la conduite |

- [ ] **Décider.** Toute accélération parasite, prise de contrôle de la souris, divergence serveur ou régression reproductible bloque l’extension du lot en cause. Désactiver ce changement isolé, rejouer le cas et documenter le résultat. Après validation des quatre témoins par le créateur, étendre par transmission et gabarit. Rejouer TC3 et les manœuvres automatisées sur les 75 profils. Refaire la moyenne des cinq notes à partir des essais du créateur. Publier séparément les résultats hors conduite. Ne jamais annoncer 17/20 sur les seules mesures automatiques.

## Reprise et preuves

**État initial** · Plan enregistré. Aucun essai Unreal exécuté pour cette fiche. Aucun effet activé. **Prochaine action** · 0.1, relever l’état réel du projet et le mode de conduite avant le premier passage.

À la fin de chaque session, cocher uniquement les étapes prouvées. Ajouter une ligne ci-dessous et mettre à jour le journal. Conserver les relevés bruts hors Git dans `Saved/Claude/TC4/`. Pour chaque lot, distinguer les valeurs de l’audit des hypothèses de conception et des résultats effectivement joués.

| Date, révision, lot | Voiture, commande, cadence, réseau | Avant / après et chemin de preuve | Avis du créateur, défaut restant et prochaine action |
|---|---|---|---|
| 27/12/2026 · préparation | Lecture du HTML et des tables | 75 profils distincts, 5 vues de compteur, aucun test de conduite nouveau | Essai initial à réaliser au lot 0 |

**Références de travail.** Le HTML d’origine regroupe les liens de l’audit (entrées en glisse, caméra, contre-braquage, télémétrie, pneus, contraste). Les valeurs d’essai de TC4 sont des propositions. Avant chaque mise en œuvre, vérifier les méthodes dans le moteur installé, les ressources existantes et les règles de [conception](../GAME_DESIGN.md), [production](../PRODUCTION.md) et [réseau](../ARCHITECTURE.md). Utiliser les guides du [contexte Unreal](../.agents/ue-project-context.md). Verrouiller tout binaire à modifier. Compiler uniquement si nécessaire au code à exécuter. Livrer tests, capture ou extrait de journal et relecture indépendante.
