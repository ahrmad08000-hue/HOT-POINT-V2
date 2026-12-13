---
name: createur-direction-artistique
description: "06/11 — direction artistique : pas de réalisme pur ; « graphiquement très beau », accordé aux personnages joueurs et aux voitures ; civils stylisés"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 73d02a00-956d-4f05-955f-4bb9ac4d43e8
  modified: 2026-11-06T07:38:12.897Z
---

« Le décor doit être de même, on ne cherche pas quelque chose de purement réalisme, mais quelque chose graphiquement très beau qui se marie très bien avec les PJ et les voitures » (créateur, 06/11). Pour les personnages : un civil de jeu 3D réaliste (style des packs) jugé « trop réaliste » ; viser un semi-réaliste stylisé (formes simplifiées, visage lisse, textures peintes, couleurs franches, pas de dessin animé).

**Why:** le créateur veut un monde cohérent et beau, pas une copie de photo ; les images d'ambiance ChatGPT donnent l'ambiance, pas le rendu photoréaliste à atteindre.

**How to apply:** pour la carte (TM3) et ses juges : noter la beauté et l'accord avec les personnages et les carrosseries (Content/Vehicules/Carrosseries), pas la ressemblance photo ; images ChatGPT pour TRELLIS.2 en « rendu 3D de jeu stylisé », jamais de photo ; montrer le premier essai au créateur avant d'en faire une série. Voir [[createur-style-personnages]], [[createur-images-vision]].

06/11 (plus tard) : « C'était une erreur, "MetaHuman réaliste" ; non, on ne cherche pas à faire du réalisme en termes de graphisme » : la décision « réaliste comme l'image » de la fiche TP1 (bandits joueurs, 20/10) est annulée ; joueurs aussi en semi-réaliste stylisé. Personnalisation voulue pour les joueurs (tenue, peau, corpulence choisies une fois) : piste Mutable, à rechercher avant de faire.

**12/11/2026 — calage décisif.** Le QG avait écrit « très dessin animé (ROB RUN, Fortnite) » ; j'ai proposé des packs « Cozy Cartoon » (Mnostva) : le créateur les a refusés : « trop enfantin, très loin des graphismes ROB RUN ou de Fortnite, 10/20 ». Les images officielles de ROB RUN (Steam, copies dans Saved/Claude/Style/references_robrun/) montrent du **réalisme stylisé** : modèles détaillés, proportions réelles, couleurs vives et saturées, matières propres et brillantes, plein soleil façon Miami, voitures modernes à peinture brillante. **How to apply:** ne jamais proposer de pack mignon, jouet, low-poly, Synty ou Kenney ; toujours regarder les images de référence avant de proposer un asset ; ses packs réalistes (banque, commissariat, supérette, ville) sont proches de la cible : les garder et aviver matières et lumière.

13/11 : pour les immeubles, le créateur juge qu'aucun pack (même gratuit de sa bibliothèque : City Sample Buildings, Modular Building Set, Downtown West) n'a le style voulu (ROB RUN, Fortnite) ; il hésite entre un abonnement de génération et la génération locale. Choix du chef : local d'abord (S19, kit de façade par programme dans Blender, fiche `TASKS/TF1-facades-stylisees.md`) ; un abonnement = sa décision, après avoir vu le résultat. Ne plus lui proposer de packs d'immeubles réalistes.

13/11 (midi) : verdict du créateur sur l'immeuble témoin de S19 fait en local : il choisit « A, couleurs vives » (saumon, jaune, volets turquoise, encadrements blancs, stores rayés) plutôt que B plus réaliste ; pas de balcons. Les couleurs franches ne sont donc pas « trop enfantines » pour lui quand les formes restent réalistes et détaillées. Images : Saved/Claude/TF1/jeu_1_avant_apres.png ; règle écrite dans STYLE.md §1.

13/11 (12 h 30) — PRÉCISION QUI PASSE AVANT TOUT : « on cherche vraiment quelque chose de dessin animé comme Fortnite / ROB RUN, style cartoon stylisé, technologies modernes ; normalement Unreal propose ce genre de fonctionnalité, pas besoin de tout recréer » ; « les structures qui ne respectent pas les designs de ce type, les supprimer » ; toute la carte en version A (couleurs vives). Donc : cible = cartoon stylisé (pas « réalisme stylisé », formule de moi qu'il n'a jamais employée ; pas enfantin non plus : les packs cozy cartoon restent refusés) ; aucun mélange de styles sur la carte ; le rendu vient des fonctions d'Unreal (Substrate, déjà activé, a un rendu Toon expérimental en 5.8 ; matière maîtresse, post-traitement) appliquées à l'existant. Écrit dans STYLE.md §1 et consigne §16. Ne plus lui montrer de captures de bâtiments réalistes en disant que c'est le style.

14/11 : sur des captures du joueur avec un pack de tir, le créateur : « trop type Delta Force, SWAT ; nous on est plus Fortnite, ROB RUN ; moderniser les interfaces ». L’interface aussi doit être dessin animé (formes arrondies, couleurs franches, mini-carte ronde comme sur ses images cible), jamais l’allure militaire ou tactique des packs de tir.

## 15/11/2026 : style des MENUS (salon), deux verdicts le même jour

1. Maquette HTML (panneaux presque noirs, silhouettes plates, beaucoup de chiffres) : « C'est bien le A mais le style et le design ne respectent pas ce qu'on veut produire, nous on cherche quelque chose de plus animé comme les styles de photos que je t'ai envoyées. »
2. Mes deux images façon Fortnite (bleu roi, personnages très dessin animé) : « L'interface que tu as générée je n'aime pas, trop enfantin, le rendu pas assez affiné et mature. » Il a envoyé SON exemple : `Saved/Claude/Style/references_createur_1511_salon/exemple_createur_salon.png`.

**Son exemple (la cible des menus) :** ambiance de cinéma au crépuscule (ciel violet et orangé, sol mouillé, gyrophares au loin, tours de cité), trois personnages adultes au rendu soigné devant une voiture, panneaux noirs translucides, UNE couleur d'accent jaune d'or, titres blancs gras en italique, cartes illustrées pour le choix du camp, gros bouton jaune « LANCER LA PARTIE », colonne gauche (préparation, camp, groupe) et colonne droite (argent, équipement, véhicule).

**Why:** « animé » ne voulait pas dire « enfantin » : il veut du vivant et du beau, mais mûr et fini, comme un jeu triple A (PEGI 18, vrai criminel).

**How to apply:** (interprétation du chef) menus = style de son exemple, jamais bleu vif ni personnages enfantins. À garder de nos règles malgré son image : aucune vraie marque (son exemple en montre : armes, chaussures, voiture), notre contenu (chaleur, prime, 14 joueurs, équipes de 4, argent propre et sale). Point à lui faire trancher : ses personnages d'exemple sont presque réalistes alors qu'il a dit « jamais de personnes réalistes » (06/11) et « dessin animé stylisé » (13/11) ; proposer « stylisé mûr ». Toujours lui montrer UNE image d'essai avant de décliner. Images faites avec son abonnement, voir [[elevenlabs-abonnement]].

## 15/11/2026, 15 h 35 : style des menus VALIDÉ, et règle pour les bâtiments

Mots du créateur devant les deux images du salon en style mûr : « parfait je valide. Pour les bâtiments, se contenter du style de ROB RUN mais il faut que les bâtiments puissent être exploitables. Le style 1 est bon mais doit être légèrement animé comme le style de ROB RUN car la photo fait trop réel. »

**How to apply:** (interprétation du chef)
- Menus : la cible est `Docs/Style/salon_maquette_1511/style_reference/accueil_style_mur_1.png` (crépuscule, noir translucide, jaune d'or), avec un rendu de JEU 3D légèrement stylisé comme ROB RUN (`Saved/Claude/Style/references_robrun`) : ni photo, ni enfantin. C'est aussi la réponse à « personnages réalistes ou stylisés » : stylisés adultes.
- Bâtiments de la carte : style de ROB RUN suffit (propre, un peu simplifié), mais chaque bâtiment doit être **exploitable** (on y entre, on s'y cache, on y vole) : rejoint [[createur-utile-avant-decoratif]] et [[createur-carte-vivante]].
