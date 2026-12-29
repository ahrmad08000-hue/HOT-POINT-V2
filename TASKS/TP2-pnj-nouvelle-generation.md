# TP2 — PNJ nouvelle génération (visages, matières, personnalisation)

| Champ | Valeur |
| --- | --- |
| Statut | en cours : méthode écrite, témoin préparé, **pas encore lancé** |
| Demande | créateur, 26/12 : « se concentrer sur les PNJ, les plus avancés possible en textures, graphismes, personnalisation » |
| Réseau | le serveur choisit seulement une **graine** et un type par civil ; chaque PC reconstruit la même personne |
| Atelier | `D:\Hot Point\HorsProjet\AtelierPNJ` (projet à part : le jeu n'est pas touché) |

## État actuel, noté face aux AAA (26/12, photos du 06/11)

**7/20.** `Saved/Claude/PNJ/planche_civils_validation.jpg`, `comparaison_outils_3d/zoom_visages_3outils.jpg`.
- Chaque civil est **un seul bloc** (corps, cheveux, vêtement collés) : 17 personnes fixes, aucune pièce ne se change.
- Visage figé : yeux et bouche ne sont pas modelés, donc ni regard, ni clignement, ni peur.
- Une seule image de couleur : peau, tissu et cheveux brillent pareil (plastique).
- Le skill `ue-assets` le dit : ne jamais animer un modèle généré sans refaire son maillage. **La chaîne TRELLIS.2 est donc abandonnée pour les visages** ; les 17 civils restent en jeu jusqu'à leur remplacement.

## Méthode choisie

**La technique MetaHuman d'Unreal 5.9, avec des visages stylisés** (guide officiel d'Epic sur les personnages stylisés).
- Ce n'est pas un retour au « réaliste » refusé le 06/11 : on garde les peaux, yeux, cheveux et expressions, on change les formes (yeux plus grands, traits simplifiés, tête un peu plus forte), d'après l'image `cible_5`.
- `STYLE.md` §2 dit « Aucun MetaHuman ». **Cette ligne ne change qu'après le choix du créateur sur photos** (identité du jeu).
- Déjà sur le PC, dans le moteur : 29 modèles de base, 38 coiffures, 16 barbes, 16 moustaches, 18 sourcils, une seule tenue (t-shirt et short), expressions (peur, colère, surprise).
- Écartés : TRELLIS.2 (ci-dessus) ; pièces police et soldat seules (une seule tête) ; refaire à la main (visage animé trop long).

### Personnalisation visée
Une personne = visage × corpulence × peau × cheveux et couleur × barbe × haut × bas × chaussures × teintes × objets portés, tirés d'une graine, avec des règles par type (`Civils.csv`) pour rester crédible. Aucun visage n'est la copie d'une vraie personne : modèles mélangés puis stylisés.

### Images par seconde (à mesurer avant toute série)
60 civils au plus (`Foule.csv`). Près : visage animé et cheveux en cartes ; moyen : visage simple ; loin : version très légère. `MetaHuman Crowd` est expérimental et sa réplication n'est pas documentée : on garde nos civils serveur (`HotPointCivil`), on ne change que le corps affiché.

## Étapes

1. **Témoin hors ligne** (préparé : `scripts/temoin.py`) : 3 modèles, photos visage et corps, note face aux AAA.
2. Le même visage à **3 degrés de stylisation** ; le créateur choisit.
3. Assemblage pour le jeu. **Exige une connexion à un compte Epic**, faite par le créateur : le code refuse d'assembler sans squelette de visage ni peaux haute définition (`MetaHumanCharacterEditorSubsystem.cpp:2435` et `:2443`).
4. Garde-robe : une seule tenue est livrée ; proposer 3 choix notés avant de créer.
5. Un civil complet dans la vraie ville, animations reciblées, puis mesure à 60 civils et essai réseau.
6. Série des types, puis policiers et commerçants.

## Skills

- `ue-assets` : « ne jamais animer un modèle généré brut » → choix de la méthode.

## Sources

- https://dev.epicgames.com/documentation/metahuman/metahuman-stylized-character-tutorial
- https://dev.epicgames.com/documentation/metahuman/create-metahuman-crowds-in-unreal-engine
- Exemples d'Epic : `Engine/Plugins/MetaHuman/MetaHumanCharacter/Content/Python/examples/`

## Ville-Neuve · Première passe en jeu du 29 décembre

- Dans la version principale avec les modèles actuels, le serveur lit les polygones de Quartiers.csv au chargement de la ville. La sélection des passants, clients et conducteurs qui descendent utilise les affinités de Civils.csv, avec une transition de 15 m en bordure. Elle évite les doublons à moins de 14 m tant qu’une autre silhouette est disponible. Les activités spontanées dépendent du téléphone ou de l’appareil photo. Les rôles imposés gardent leur modèle.
- À pied, le policier qui perd la cible interrompt le suivi direct et rejoint la dernière position observée. La descente de voiture se décide sur les dernières observations. Les trois pivots de recherche ménagent des temps d’observation. Le secours utilise le geste de relevage déjà répliqué et l’agent se tourne vers la victime. Aucun changement de seuil de chaleur ou de droit de tir.
- Les voitures de circulation anticipent une traversée jusqu’à 1,8 s et excluent les piétons à plus de 2,5 m de différence de hauteur. Les roues avant suivent la courbure rendue, calculée côté affichage. Ces réglages sont des hypothèses à apprécier en partie. Les voitures conduites par le joueur gardent leur physique. Le nom local FondEntree du lanceur évite une erreur de compilation groupée.
- Preuves dans Saved/Claude/PNJ_Ville. La série tests1 couvre dix cas dont cinq vérifications de traversée dans TM4.Simulation.Reactions. Comparer les captures ville et mains au même carrefour des Halles, puis secours sur le boulevard du Port.
- À poursuivre avec les essais en groupe, la conduite jouable, le trafic dense, les rôles spécialisés et le témoin graphique TP2. Aucun modèle ou matériau remplacé dans cette passe.
- Dernière correction visuelle. Pendant le relevage, le composant d’affichage demande le rangement de l’arme du bot sans changer l’inventaire. La sélection reprend en fin de geste. Les séries tests1, secours_tests et mains_tests totalisent 20 passages réussis pour 12 tests distincts. Avertissements de chargement, de poses, de navigation et de réseau à consulter dans les rapports. Les mains restent hautes et la remise à l’étui complète reste à vérifier en gros plan. Après les captures, la distance de secours inclut aussi la hauteur pour éviter de relever un passant à un autre étage. Compilation dans Saved/Claude/ville_pnj5.log, dernier contrôle dans hauteur_tests.

### Suite du 29 décembre 2026 · secours et ville

- Le policier s’agenouille et ajuste les mains par rapport au thorax de la victime (spine_03). La référence de victime est répliquée. Les gros plans hôte et client dans Saved/Claude/PNJ_Ville/reseau5 montrent le geste près du bandage et un seul étui. Revoir sur pente, avec sac et autres morphologies. Les témoins échelonnent leur départ. Les tests de contagion, de traversée, de passage des secours, de pont et de mémoire de poursuite sont dans tp2tests et verification15. Contrôler aussi les situations complètes en circulation réelle.
- Inventaire reproductible dans Tools/pnj/inventaire_tp2.py et résultat local dans Saved/Claude/PNJ_Ville/inventaire.json. Les 17 civils partagent M_PNJ_Civil. Les références de peau, tissu et cheveux restent isolées. Prochaine étape sur un seul civil stylisé en situation, après examen des rôles 07, 14 et 15. Les scripts de capture locaux sont dans Saved/Claude/PNJ_Ville/Reprise.
