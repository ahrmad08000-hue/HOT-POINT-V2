# Voitures : départ et déblocage (proposition du 11/11)

Demande du créateur : « les voitures de départ, comment elles se débloquent ? » avec des idées nouvelles, développées au maximum, pour que le joueur sente qu'il progresse, sans que ce soit trop facile.

## Contraintes déjà décidées (ne pas casser)

- Les voleurs **n'ont pas de voiture au départ** : ils volent celles de la carte (`GAME_DESIGN.md` §7). Aucune voiture ne passe d'une partie à l'autre (§1).
- 20 carrosseries jouables : 10 de police, 10 de bandits (§6). Équipement emporté limité par un plafond de valeur (§7).
- Les voitures de circulation ne sont pas volables. Aucun écart de puissance « payant » : l'argent n'achète pas la vitesse.

## Jeux regardés (10) et ce qu'on leur prend

| Jeu | Mécanisme retenu |
| --- | --- |
| *GTA Online* | Les voitures rares se repèrent et se volent (cargaison de véhicules, liste de cibles) |
| *Forza Horizon* | La collection : chaque modèle découvert reste dans un carnet ; les « épaves oubliées » se trouvent |
| *Need for Speed Heat* | Le risque monte avec le butin ; la nuit change la police |
| *Rocket League* | Les récompenses visuelles montrent le parcours sans changer la puissance |
| *Hunt: Showdown* | On emporte un équipement qu'on peut perdre ; l'argent risqué rend chaque partie tendue |
| *Escape from Tarkov* | Compétences qui montent avec l'usage ; assurance et perte |
| *Payday 2* | Le crochetage et la discrétion comme choix ; infamie = prestige |
| *Rust* | Les plans s'apprennent en faisant, pas en achetant |
| *Sea of Thieves* | Réputation par compagnies, titres gagnés par actes |
| *Warzone / DMZ* | Largage d'équipement et extraction |

## Les idées

1. **Carnet de vol** (Forza + GTA) : voler un modèle une première fois le **repère** ; 3 vols de ce modèle ouvrent son **dossier**. Un dossier ouvert donne : le temps de vol réduit sur ce modèle (2 s → 1,5 s), la livrée du modèle en cadeau visuel. Rien de plus fort que ça.
2. **Le tuyau** (GTA Online) : au salon, avant la file, on paie en argent propre pour un **tuyau** sur une classe (citadine, berline, sportive, muscle, rare). En partie, un indic place un **repère flou (zone de 150 m)** d'une voiture de cette classe. Un seul tuyau par partie, la police ne le sait pas, mais la voiture est dans un quartier que la police peut camper. Pas de téléportation : on la vole sur la carte.
3. **Serrures par classe** (Payday 2) : toute voiture se vole dès le niveau 1 en **forçant** (alarme). Le **crochetage silencieux** d'une classe s'apprend avec la compétence « crochetage » : citadine niveau 1, berline 3, sportive 6, muscle 8, rare 12. Personne n'est bloqué, mais le débutant fait du bruit.
4. **Traceurs** (NFS Heat) : les sportives, muscles et rares portent un **traceur** (déjà une source de signalement, §5). Un outil acheté au marché noir ou débloqué le **coupe en 8 s** ; sans lui, la voiture trahit son conducteur. Les belles voitures sont chères en chaleur : le choix est un vrai choix.
5. **Maîtrise du modèle** (Rocket League + Tarkov) : rouler 20 min avec un modèle donne de la **maîtrise** : fumée de turbo colorée, klaxon, plaque fictive dorée. **Cosmétique seulement** : aucun effet sur la conduite.
6. **Épaves oubliées** (Forza « barn finds ») : tous les 8 à 10 parties en moyenne, un indice (carte d'un civil, objet dans une planque) ouvre un **garage caché** avec une voiture rare unique. Elle n'est pas gardée à la fin de la partie, mais son modèle entre au carnet.
7. **Police : grades** (Hunt + Sea of Thieves) : les 10 carrosseries de police se débloquent par **grade** (points de service, §7), de la patrouille au véhicule d'intervention ; les **véhicules banalisés** se gagnent par l'enquête. Un grade ouvre un choix, jamais une supériorité.
8. **Collection** : compléter 5 puis 10 dossiers du carnet donne un titre et une plaque dorée dans le profil (§7), visibles seulement avec F2.

## Difficulté (pour ne pas être trop facile)

- Débloquer = **moins de risque ou plus de choix**, jamais plus de puissance. Un expert reste attrapable.
- Le carnet est **par joueur** et sauvegardé avec le profil (Nakama) ; le tuyau et les traceurs coûtent de l'argent propre ou de la chaleur.
- Mesure en essai : un joueur de niveau 10 vole-t-il toujours à peine plus vite qu'un joueur de niveau 3 ? Cible : écart de temps de vol de 2 s au maximum.

## Risques

- Le tuyau peut devenir un guide trop fort : plafond d'un par partie, zone floue.
- 20 dossiers + 5 classes = beaucoup de contenu à suivre : commencer par 3 classes en version 1.

## À valider par le créateur

Ces idées sont des propositions du QG ; aucune n'est décidée. Les chiffres sont des hypothèses.
