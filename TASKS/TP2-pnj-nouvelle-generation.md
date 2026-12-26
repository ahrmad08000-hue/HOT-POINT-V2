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
