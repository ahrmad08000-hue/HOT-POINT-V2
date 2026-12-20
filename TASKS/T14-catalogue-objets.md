# T14 — Catalogue d'objets en données

| Champ | Valeur |
| --- | --- |
| Statut | terminée (20/12) |
| Agent | Claude |
| Modèle | Opus 5.5 |
| Réseau | le serveur refuse d'acheter un objet à venir ; salon rejoué en réseau |
| Branche | `agent/claude/T14-catalogue-objets` |
| Dépend de | T12 |
| Budget prévu | aucun |

Tous les objets du GDD (`03`) existent maintenant en données, avec leurs chiffres et leurs usages. **Aucun n'est encore jouable** : chacun dit quelle tâche le construit.

Skills utilisés : ue-data-assets-tables, balance-check.
- **ue-data-assets-tables** — une table, une vérité, un contrôle croisé : `HotPointCatalogue::Verifier`.
- **balance-check** — chercher l'option qui bat toutes les autres et l'objet qu'on ne peut jamais utiliser : `HotPoint.T14.Equilibre` et `HotPoint.T14.Boutique`.

## (a) Ce qui existe maintenant

- `Data/Catalogue/` : `Objets` (212 : 30 en jeu, 182 à venir), `Chiffres` (un chiffre par ligne), `Usages` (détournements et trace du document `10`), `Matieres`, `Demontage`, `Recettes` (14), `Armes` (8, mêmes colonnes que `Data/Armes.csv`).
- `Data/Boutique.csv` : +153 articles. Deux colonnes neuves : `pret` (1 = en vente) et `valeur` (ce que l'objet compte dans le plafond emporté).
- `Source/HotPoint/Salon/HotPointCatalogue.*` : `Chiffre(objet, clé)`, `Trouver`, `Recettes`, `Verifier`.
- `Tools/lancer_groupes.ps1` : plusieurs groupes d'essais en même temps.

**Pour construire un objet** : lire ses chiffres ici, créer sa ligne dans la table vivante, passer `etat` à `JEU` (avec `table_jeu` et `ligne_jeu`) et `pret` à 1.

## (b) Trous et erreurs du GDD, corrigés ici

| Trou | Décision | Raison |
|---|---|---|
| Ajouter des objets sans comportement aux tables déjà lues par le jeu | ils vont dans `Data/Catalogue/` ; la boutique les cache (`pret = 0`) | on ne vend jamais un objet qui ne fait rien |
| Une dizaine de petites tables prévues (`NonLetal`, `Outils`, `Information`…) | une seule table d'objets et une de chiffres | un seul lecteur, pas de colonnes vides |
| **Défaut déjà dans le jeu** : 5 armes de police coûtent plus que le plafond emporté de leur niveau (fusil de précision 4 800 $, plafond 1 500 $) : achetées, jamais emportées | elles comptent au prix du voleur (1 050 $) ; leur prix d'achat ne change pas | la même arme a la même valeur dans les deux camps |
| Même piège pour 19 articles à venir (lance-grenades…) | un objet ne compte jamais plus de 60 % du plafond de son niveau (`Salon.csv`) | il reste de la place pour le reste |
| Carabine urbaine (22 dégâts, 5/s) meilleure que le fusil d'assaut en tout | 3,6/s : tue en 1,11 s contre 1,00 s | précise et légère, mais perd de près |
| Aucune tâche pour les 8 armes à feu et les munitions spéciales | rattachées à T39 | — |
| « Grenade aveuglante » = la grenade de choc déjà en jeu | un seul objet, deux noms | pas de doublon |
| Le voleur peut utiliser le non létal, mais pas de prix au marché noir | 30 % du prix police, en argent sale | même écart que les autres armes |
| Tenues civiles de 0 à 120 $ | restent gratuites | on ne fait pas payer ce qui est déjà donné |
| `Serrures`, `Cles`, `Codes`… | laissées à T47, dont c'est la tâche | — |

**À surveiller, pas changé** : les crochets de précision (120 $) coûtent moins que les crochets simples (150 $), chiffres validés ; lance-grenades et fusil lourd sont très chers (4 500 $ et 3 800 $ sales), pour rester rares.

## (c) Preuves

- Compilation réussie. `HotPoint.T14.Catalogue`, `.Boutique`, `.Equilibre` verts. Journal lu : 212 objets, 52 en vente, 153 à venir, 0 erreur ; les 11 armes vendues sont achetées puis emportées à leur niveau.
- Le premier passage de `Equilibre` était **rouge** (carabine) : c'est ce qui a fait corriger son chiffre.
- Voisins verts : `TL1.Donnees`, `TL1.Reseau`, `TL1.ServeurDedie`, `TL3` (2), `T11` (2), `T06s` (9), `T12.Tables`, `T12.Profil`, `TR1.Profil.Fin`.
- **Pas vérifié** : l'écran de la boutique n'a pas été regardé. Les articles en vente sont les mêmes qu'avant.
- Les modèles 3D seront proposés en 3 choix notés, tâche par tâche.
