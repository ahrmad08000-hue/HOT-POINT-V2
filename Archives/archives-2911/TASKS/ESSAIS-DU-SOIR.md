# Essais du soir — vendredi 13/11, 19 h

> Écrit par la session chef. Chaque essai ci-dessous a une capture du vrai lanceur que le chef a regardée lui-même. Ce qui n'en a pas est rangé dans « Pas ce soir ».

## Avant de commencer

- Unreal doit être **fermé** : toutes les sessions s'arrêtent à 18 h 45.
- **Un lanceur à la fois** : ferme le jeu avant d'ouvrir le suivant. La première ouverture prend 3 à 5 minutes.
- Les lanceurs s'ouvrent dans une fenêtre de 1600 × 900. Dans cette fenêtre le jeu tient environ 90 images par seconde ; en plein écran sur ton écran (3440 × 1440), environ 80.
- Pour chaque essai : **une note sur 20 et une phrase**.

## 1. Conduite — `Tools\Essayer_poursuite.bat`

- **Touches** : Z accélérer, S freiner, Q et D tourner, ESPACE drift, MAJ turbo, E monter ou descendre, R retour au départ.
- **À regarder** : un virage à 90 degrés pris vite dans une rue ; ESPACE dans un virage, puis lâche ESPACE, garde Z et joue du volant (la voiture reste en travers tant que tu accélères) ; MAJ en ligne droite (deux flammes à l'échappement, plus aucun dessin à l'écran).
- **Ce qui a changé depuis ton 2e essai** : virages encore plus courts, vrai drift tenu au gaz, turbo refait sans effet enfantin, plein jour.
- **Défauts connus** : l'effet d'air chaud du turbo n'a pas été vérifié sur image ; cet essai se passe encore sur l'ancienne carte d'essai, pas dans la nouvelle ville.

## 2. Tir et personnage — `Tools\Essayer_tir_narrative.bat`

- **Touches** : clic gauche tirer, clic droit viser à l'épaule, V passer à la 1re personne (V encore pour revenir), 1 pistolet, 2 fusil, H se soigner (on commence blessé à 60 sur 100, exprès), R recharger, MAJ courir, ESPACE sauter et grimper, C s'accroupir, molette pour la distance de la caméra.
- **Ce qui marche** : notre voleur en tenue noire à la 3e personne, arme en main et fusil dans le dos ; visée à l'épaule ; 1re personne avec des bras noirs ; chargeurs pleins au départ.
- **Ne marche pas encore** : la visée aux yeux (en 1re personne, le clic droit repasse à l'épaule le temps de viser).
- **Défauts connus, à ne pas noter** : X (ramper) ne montre qu'une pose accroupie ; pas d'animation au changement d'arme ; pas de barre de santé ; les armes arrivent 3 à 5 secondes après l'apparition, et le personnage peut rester gris 2 secondes.
- Les touches R, MAJ, ESPACE, C et la molette sont posées mais n'ont pas été vues à l'écran par la session : dis-moi si l'une ne répond pas.

## 3. La ville — `Tools\Essayer_ville_neuve.bat`

- **À regarder** : le départ et les rues du centre avec les nouveaux immeubles (version A, couleurs vives, 324 immeubles, plus celui à gauche du départ) ; les nouveaux sols lisses (chaussée, trottoirs, herbe) ; les arbres, garde-corps, clôtures et grillages pris dans tes packs ; les voitures garées de tes packs ; le ciel Good SKY (jour et couchant) ; la voiture de police noir et blanc garée au commissariat.
- **Touche F8** : fait défiler un filtre « dessin animé » (0 normal, 1 léger, 2 moyen, 3 fort), le niveau s'affiche 2 secondes. Le jeu démarre en **0, rendu normal**, parce que les niveaux 1 à 3 ont un défaut connu : sur les nouveaux sols lisses, les ombres font des taches à bords durs. Essaie-les pour me dire si la direction te plaît, pas pour juger la finition.
- **Défauts connus** : hors du centre, les anciens immeubles sont encore là ; les lieux à braquer (banque, armurerie, entrepôt, maisons) ont encore leurs bâtiments des packs ; les voitures qui roulent sont encore des boîtes et la circulation se bloque à un carrefour ; la nuit, c'est encore notre ancien ciel ; la banque a de l'herbe pour sol.
- **Ta note porte sur** : le style des rues du centre. Est-ce le dessin animé que tu veux ? Trop, pas assez ?

## 4. Les passants — `Tools\Essayer_civils.bat`

- **À essayer, dans l'ordre** : marche dans la rue et regarde-les vivre ; tire en l'air (ils fuient, se cachent ou se couchent) ; vise un passant à moins de 8 mètres (il lève les mains, puis donne son portefeuille au bout de 6 secondes) ; fonce dessus à pied ou en voiture ; vole-le (certains se défendent).
- **Ta note porte sur** : la rue a-t-elle l'air vivante, les réactions sont-elles justes ?

## 5. L'armurerie — `Tools\Essayer_armurerie.bat`

- **À essayer** : entre par la porte, fouille le râtelier et le mur d'armes, regarde la caisse, le coffre et la réserve, ressors.
- **À savoir** : la vitrine du mur d'armes donne une arme 6 fois sur 10, sinon elle est vide (règle de la fouille) ; de jour, l'armurier est armé et peut riposter.
- **Défauts connus** : une affiche du pack en anglais au mur ; le bâtiment est encore celui du pack, il passera au nouveau style.

## À regarder en images (pas de lanceur)

- Les 9 familles de bâtiments au nouveau style, qui remplaceront les bâtiments des packs : `Saved\Claude\TF1\` (`jeu_L1` à `jeu_L12`, banque, villa, commerce, entrepôt, tour, commissariat, hypermarché).
- Le ciel, avant et après : `Saved\Claude\S15\ciel\planche.html`.
- Les sols, avant et après : `Saved\Claude\S15\sols\planche.html`.

## Pas ce soir, et pourquoi

- **Police IA à pied** (plaquer, menotter, tirer) : essais réseau verts, mais pas encore de capture du vrai jeu.
- **Banque** : sol encore en herbe, posé après ton essai.
- **Circulation** : simulation encore rouge (voitures bloquées à un carrefour).
- **Grenades** : vertes en essai automatique, pas encore dans un lanceur.
- **Toute la ville au nouveau style** : le centre est fait ; le reste et les lieux à braquer prendront plusieurs jours.

## Ce que j'attends de toi

1. Une note sur 20 et une phrase pour chacun des 5 essais.
2. Le niveau de rendu dessin animé que tu préfères (F8 : 0, 1, 2 ou 3).
3. Les fenêtres allumées la nuit : leur donner un sens (allumé veut dire occupé), les garder en ambiance, ou les retirer.
