# 17 — LES LIEUX DE POLICE (24/12/2026)

> **Demande d'Ahrmad (24/12)** : « crée des règles, rends ces lieux fun, mets-toi dans la peau d'un flic et d'un voleur, fais le plan pour Claude Code. »
> **Statut** : les 3 lieux sont demandés par Ahrmad. **Les règles et les chiffres sont des propositions à valider** ; les chiffres se règlent en jeu.
> **Plan de construction** : `18-PLAN-LIEUX-DE-POLICE.md`.

**D'où viennent les idées**

| Lieu | Inspiré de | Mes ajouts (pas repris d'un jeu vérifié) |
|---|---|---|
| Scellés | Payday 3 « Boys in Blue » (reprendre à la police un butin saisi), salle des preuves de Payday 2 | carton, étiquette qui bipe, délai d'alerte |
| Fourrière | GTA Online (reprendre sa voiture : payer ou la voler) | sabot, clé du sabot, balise |
| Relais radio | Payday 3, brouilleur (radios et caméras ralenties) | réparation, position donnée à la police |

Watch Dogs, Ready or Not, L.A. Noire, The Precinct, Jailbreak, Police Simulator, The Division 2 et Need for Speed ont été regardés vite : aucune règle précise n'en vient.

## 0. L'idée : un bras de fer

Chaque lieu donne **une raison d'attaquer** au voleur, **une raison de défendre** au policier, et **une riposte à chacun**.

Règles communes :
- **Aucun mur** : tout s'ouvre, mais ça coûte du temps, du bruit ou de la chaleur.
- **La police n'apprend rien par magie** : tout passe par un signalement.
- **Le serveur décide.** Les chiffres sont dans `Data/LieuxPolice.csv`.
- **Rien de nouveau à l'écran** : message « E — … » et lignes du carnet (`15`).

---

## 1. La salle des scellés : « Reprends ton butin »

**Dans la peau du voleur** : « Ils ont pris mon sac. Il est au commissariat. J'y vais ? »
**Dans la peau du flic** : « J'ai saisi 4 000 $. Si je pars en patrouille, qui garde ? »

Existe déjà : le grand coup « salle des scellés » (`GAME_DESIGN.md` §6) et sa serrure `COMMISSARIAT_SCELLES` (`Data/Acces/`).

| Règle | Chiffre |
|---|---|
| Chaque saisie crée un **carton** : la valeur comptée et le nom du voleur | 6 cartons au plus, ensuite ils se cumulent |
| Entrer : serrure des scellés (clé au tableau à clés ou au coffret des gardes, déguisement, forcer…) | selon `Serrures.csv` |
| Prendre un carton : il va dans le sac (1 place) | E 4 s |
| La police **perd** la valeur **seulement quand le voleur l'extrait** | — |
| Porteur arrêté, mort ou parti, ou partie finie : le carton revient, **compté une seule fois** | — |
| La police est prévenue **après un délai** ; le voleur ne sait pas quand | 20 s |
| Reprendre **ton** carton : tu peux aussi reprendre **1 objet** de ton équipement saisi | 1 |

**La riposte du flic** : **étiqueter** un carton (E 6 s). Ce carton prend **4 s de plus** à voler et **bipe 60 s** (position signalée toutes les 10 s).
**La riposte du voleur** : voir l'étiquette et choisir : le gros carton piégé, ou le petit carton libre.
**Récompense** : voleur +100 XP par carton extrait (une seule fois) ; police +100 XP s'il y a eu au moins un carton et qu'aucun n'est sorti.

**Les 3 questions** : *Abus* : se faire arrêter exprès pour gagner de l'XP → la valeur ne grandit jamais, l'XP est unique. Voler un carton à la dernière seconde pour ruiner la police → sans extraction, elle ne perd rien. *Perdant* : le policier a le délai, l'étiquette et le temps d'extraction. *Identité* : oui, on vole la police.

---

## 2. La fourrière : « Ma voiture est chez eux »

**Voleur** : « J'ai une seule voiture par partie. Je la reprends ou je marche ? »
**Flic** : « Sa voiture est là. Il va revenir. Je pose un piège ? »

| Règle | Chiffre |
|---|---|
| La voiture **saisie** (à l'arrêt, police à moins de 6 m pendant 5 s) part à la fourrière quand le voleur est loin | à 50 m, après 15 s |
| Seule **la voiture du garage** du voleur va en fourrière ; une voiture volée retourne à sa place | 3 places |
| 4e voiture : la plus ancienne rentre à son point de départ, sans sabot | — |
| Elle porte un **sabot** | retirer : E 8 s, bruit 30 m |
| Autre voie : voler la **clé du sabot** au tableau à clés | E 2 s, sans bruit ; sabot retiré en 2 s |

**La riposte du flic** :
- **Fouiller** la voiture (E 4 s) : le butin du coffre va aux scellés, une ligne s'ajoute au dossier du voleur.
- **Poser une balise** (grade Capitaine, E 4 s) : si la voiture sort, position signalée toutes les 10 s pendant 60 s.

**La riposte du voleur** : **vérifier** la voiture (E 3 s) puis **arracher la balise** (E 3 s). Il perd 6 s à découvert.

**Anti-injustice** : les policiers réapparaissent dans la même cour, protégés 15 s. **Plaquer ou menotter fait perdre la protection.**
**Les 3 questions** : *Abus* : le flic campe → il ne patrouille plus, et un complice attaque ailleurs. *Perdant* : le voleur peut abandonner la voiture et en voler une autre. *Identité* : oui, c'est la vraie vie.

---

## 3. Le relais radio : « Coupe leurs oreilles »

**Voleur** : « La banque dans 2 minutes. Je coupe la radio avant. Mais ils sauront où je suis. »
**Flic** : « Plus de radio. Je cours au pylône, ou je garde la banque ? »

Existe déjà : « relais radio : **60 s** de signalements brouillés » (`GAME_DESIGN.md`). On garde **60 s**.

| Règle | Chiffre |
|---|---|
| Saboter au pied du pylône | E 6 s |
| Pendant le brouillage : délai du central **×2**, précision **×2** (moins précis) | 60 s |
| Les appels radio de police ne portent qu'à **20 m** | 60 s |
| Les **alarmes des lieux** marchent toujours (elles sont câblées) | — |
| La police reçoit **tout de suite** le lieu exact du sabotage ; le voleur devient recherché | chaleur +15 |
| Un policier **répare** et arrête le brouillage | E 8 s, à deux 4 s |
| Recharge avant un nouveau sabotage | 10 min |

**Récompense** : police +50 XP par réparation ; voleur +50 XP par sabotage.
**Les 3 questions** : *Abus* : couper sans arrêt → 10 min de recharge. *Perdant* : la police garde la vue, les alarmes et la radio à 20 m. *Identité* : oui, coordonner un coup.

**Point faible, à décider** : le pylône est à **850 m** du commissariat. En 60 s, réparer est presque impossible et un voleur seul n'en profite pas. Proposition : **180 s au plus**, arrêt dès la réparation.

---

## 4. Corrections

- **Courant** : **une armoire électrique** par lieu, 2 choix. *Caméras* (6 s, 180 s, sans alerte) ou *Tout* (6 s, 90 s, police prévenue). Un policier peut **réarmer** (E 4 s).
- **Supérettes** : **4** (elles sont dans les données).
- **Grandes surfaces** : retirées de la carte depuis le 13/11.
- **Gelé jusqu'à la porte 1** (rien n'est supprimé) : trappe, cabines, fabrication, mods, mutateurs, balancer, yacht, porte-conteneurs, banque centrale.

## 5. Risques

- **Camping** : scellés, fourrière et réapparition de la police sont **au même endroit**. C'est le plus gros risque. Si l'essai le montre, déplacer la fourrière.
- L'**intérieur du commissariat** n'est pas vérifié : le code dit qu'il manque, les données y posent du mobilier.
- L'**accès au pylône** et la place pour **3 voitures** en fourrière ne sont pas vérifiés.
- La **saisie de voiture** : la règle est écrite, mais seul un essai l'appelle. **Aucun code de jeu ne la déclenche.**
- Aucun chiffre n'a été essayé.
