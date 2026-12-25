# 17 — LES LIEUX DE POLICE (24/12/2026)

> **Demandes d'Ahrmad (24/12)** : « crée des règles, rends ces lieux fun, mets-toi dans la peau d'un flic et d'un voleur » ; puis « consulte Rob Run et les vrais jeux de voleurs et policiers ; les joueurs aiment quand c'est un peu toxique et difficile ; modifie si besoin ».
> **Statut** : les règles et les chiffres sont des **propositions à valider** ; les chiffres se règlent en jeu.
> **Plan de construction** : `18-PLAN-LIEUX-DE-POLICE.md`.

## Les 10 jeux regardés

| Jeu | Ce qu'on en prend | Où |
|---|---|---|
| Rob Run | ses plaintes : camping, tir à vue, joueur seul écrasé → règles contre | §5 |
| Jailbreak | tableau public des plus recherchés | §4 affiches |
| Need for Speed Most Wanted | plus tu agis, plus c'est dur et payant ; liste noire | §1 montée, §4 rival |
| Sea of Thieves | le gros butin se voit : risque et récompense | §1 carton visible |
| Hunt: Showdown | le porteur de la prime est repérable | §1 carton visible |
| L'Ombre du Mordor | l'ennemi se souvient de toi | §4 rival |
| Dead by Daylight | les joueurs se chambrent avec des gestes, et ça peut virer au toxique (avis de forums) | §4 limites |
| Payday 2 et 3 | scellés, brouilleur | §1, §3 |
| GTA Online | reprendre sa voiture à la fourrière | §2 |
| The Division 2 | prime et notoriété (déjà dans le GDD) | §4 |

## 0. L'idée : un bras de fer

Chaque lieu donne **une raison d'attaquer** au voleur, **une raison de défendre** au policier, et **une riposte à chacun**.

Règles communes :
- **Aucun mur** : tout s'ouvre, mais ça coûte du temps, du bruit ou de la chaleur.
- **La police n'apprend rien par magie** : tout passe par un signalement.
- **Le serveur décide.** Les chiffres sont dans `Data/LieuxPolice.csv`.
- **Rien de nouveau à l'écran** : message « E — … », lignes du carnet et « flash info » écrit (`15`).

---

## 1. La salle des scellés : « Reprends ton butin »

**Voleur** : « Ils ont pris mon sac. J'y vais ? Si je sors avec ce carton, tout le monde le verra. »
**Flic** : « J'ai saisi 4 000 $. Si je pars en patrouille, qui garde ? »

Existe déjà : le grand coup « salle des scellés » (`GAME_DESIGN.md` §6) et sa serrure `COMMISSARIAT_SCELLES`.

| Règle | Chiffre |
|---|---|
| Chaque saisie crée un **carton** : la valeur, le nom du voleur, le nom du policier | 6 cartons au plus, ensuite ils se cumulent |
| Entrer : serrure des scellés (clé, coffret des gardes, déguisement, forcer…) | selon `Serrures.csv` |
| Prendre un carton : il va dans le sac (1 place) | E 4 s |
| La police **perd** la valeur **seulement quand le voleur l'extrait** | — |
| Porteur arrêté, mort ou parti, ou partie finie : le carton revient, **compté une seule fois** | — |
| La police est prévenue **après un délai** ; le voleur ne sait pas quand | 20 s |
| **Voleur seul** (aucun complice à moins de 50 m) : délai plus long | 30 s |
| **Carton visible** dans le dos (sceau rouge) : on court moins vite, les civils qui le voient appellent | course −10 % |
| Reprendre **ton** carton : tu reprends aussi **1 objet** de ton équipement saisi | 1 |

**La difficulté monte** : après chaque carton pris, le suivant prend **+2 s** (6 s de plus au maximum), l'alerte part **5 s plus tôt** (jamais sous 5 s), et il donne **+50 XP**.

**La riposte du flic** : **étiqueter** un carton (E 6 s) : il prend **4 s de plus** et **bipe 60 s** (position signalée toutes les 10 s).
**La riposte du voleur** : choisir le gros carton piégé, ou le petit carton libre.
**Récompense** : voleur +100 XP par carton extrait (une seule fois) ; police +100 XP s'il y a eu au moins un carton et qu'aucun n'est sorti.

**Les 3 questions** : *Abus* : se faire arrêter exprès pour l'XP → la valeur ne grandit jamais, l'XP est unique. Voler à la dernière seconde pour ruiner la police → sans extraction, elle ne perd rien. *Perdant* : le policier a le délai, l'étiquette, le carton visible et l'extraction. *Identité* : oui, on vole la police.

---

## 2. La fourrière : « Ma voiture est chez eux »

**Voleur** : « J'ai une seule voiture par partie. Je la reprends ou je marche ? »
**Flic** : « Sa voiture est là. Il va revenir. Je pose un piège ? »

| Règle | Chiffre |
|---|---|
| La fourrière est **à part**, loin du commissariat | 150 m au moins |
| La voiture **saisie** (à l'arrêt, police à moins de 6 m pendant 5 s) y part quand le voleur est loin | à 50 m, après 15 s |
| Seule **la voiture du garage** du voleur va en fourrière ; une voiture volée retourne à sa place | 3 places |
| 4e voiture : la plus ancienne rentre à son point de départ, sans sabot | — |
| Elle porte un **sabot** | retirer : E 8 s, bruit 30 m |
| Autre voie : voler la **clé du sabot** au tableau à clés du commissariat | E 2 s, sans bruit ; sabot retiré en 2 s |

**La riposte du flic** :
- **Fouiller** la voiture (E 4 s) : le butin du coffre va aux scellés, une ligne s'ajoute au dossier du voleur.
- **Poser une balise** (grade Capitaine, E 4 s) : si la voiture sort, position signalée toutes les 10 s pendant 60 s.

**La riposte du voleur** : **vérifier** la voiture (E 3 s) puis **arracher la balise** (E 3 s). Il perd 6 s à découvert.

**Les 3 questions** : *Abus* : le flic campe → mérite divisé (§5) et un complice attaque ailleurs. *Perdant* : le voleur peut abandonner la voiture et en voler une autre. *Identité* : oui.

---

## 3. Le relais radio : « Coupe leurs oreilles »

**Voleur** : « Je coupe la radio avant la banque. Mais ils sauront où je suis. »
**Flic** : « Plus de radio. Je cours au pylône, ou je garde la banque ? »

`GAME_DESIGN.md` dit aujourd'hui **60 s**. **Proposition : 180 s au plus**, arrêt dès la réparation. Raison : le pylône est à **850 m** du commissariat ; en 60 s, personne n'a le temps de réparer.

| Règle | Chiffre |
|---|---|
| Saboter au pied du pylône | E 6 s |
| Pendant le brouillage : délai du central **×2**, précision **×2** (moins précis) | 180 s au plus |
| Les appels radio de police ne portent qu'à **20 m** | idem |
| Les **alarmes des lieux** marchent toujours (elles sont câblées) | — |
| La police reçoit **tout de suite** le lieu exact du sabotage ; le voleur devient recherché | chaleur +15 |
| Un policier **répare** et arrête le brouillage | E 8 s, à deux 4 s |
| Recharge avant un nouveau sabotage | 10 min |

**Récompense** : police +50 XP par réparation ; voleur +50 XP par sabotage.
**Les 3 questions** : *Abus* : couper sans arrêt → 10 min de recharge. *Perdant* : la police garde la vue, les alarmes, la radio à 20 m et la réparation. *Identité* : oui, coordonner un coup.

---

## 4. Chambrer : « Tu m'as eu, je te le rends »

On se moque **par des actes**, jamais par des insultes.

| Geste | Voleur | Flic | Gain et coût |
|---|---|---|---|
| **Mur des affiches** (cour du commissariat, les 3 voleurs les plus recherchés) | barbouille **sa** affiche (E 3 s) | la remplace (E 2 s) ; tamponne « ARRÊTÉ » après une arrestation (E 2 s) | voleur +50 XP, chaleur +5 ; flic +25 XP |
| **Carte de visite** dans le casier vidé | laisse sa signature (E 2 s, `01` §7) | la relève | flash « Les scellés ont été vidés » ; la police connaît sa méthode |
| **Rival** (le carton dit « saisi par X ») | sort **ce** carton : « Revanche » | arrête **ce** voleur : « Revanche » | +100 XP |
| **Sabot en cadeau** | pose le sabot retiré sur une voiture de police (E 3 s) | — | +50 XP, flash écrit ; 3 s à découvert |

**Limites** :
- Chaque geste compte **une fois par partie** et par cible.
- Jamais sur un joueur **à terre ou menotté**.
- La rivalité **s'arrête à la fin de la partie** : personne n'est poursuivi d'une partie à l'autre.
- Aucune insulte, aucune voix.

**Les 3 questions** : *Abus* : s'arranger entre amis pour l'XP → une fois par partie. *Perdant* : il lit un flash, il ne perd ni argent ni temps de jeu. *Identité* : oui, voleurs contre flics, c'est personnel.

---

## 5. Contre l'acharnement (leçons de Rob Run)

| Problème | Règle |
|---|---|
| Le flic **campe** les scellés ou la fourrière | arrestation à moins de 30 m après 90 s d'attente sans alerte : **mérite ×0,5** |
| Le flic mort **revient se venger** | arrêter son tueur moins de 60 s après être réapparu : **0 mérite** |
| Le flic protégé à la réapparition arrête gratuitement | plaquer ou menotter **fait perdre la protection** |
| Le **joueur seul** est écrasé | alerte des scellés à 30 s au lieu de 20 |

## 6. Corrections

- **Courant** : **une armoire électrique** par lieu, 2 choix. *Caméras* (6 s, 180 s, sans alerte) ou *Tout* (6 s, 90 s, police prévenue). Un policier peut **réarmer** (E 4 s).
- **Supérettes** : **4**.
- **Grandes surfaces** : retirées de la carte depuis le 13/11.
- **Gelé jusqu'à la porte 1** (rien n'est supprimé) : trappe, cabines, fabrication, mods, mutateurs, balancer, yacht, porte-conteneurs, banque centrale.
- **Écarté pour l'instant** : le pot-de-vin de Rob Run (un ami peut s'en servir pour donner de l'argent).

## 7. Risques

- **Trop de règles** : ce document est devenu gros. Construire d'abord les scellés, puis le reste.
- L'**intérieur du commissariat** n'est pas vérifié.
- L'**accès au pylône** et l'endroit de la **fourrière** ne sont pas vérifiés.
- La **saisie de voiture** n'est déclenchée par **aucun code de jeu**.
- Aucun chiffre n'a été essayé.
