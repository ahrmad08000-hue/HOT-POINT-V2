# Tableau de bord du projet (T00d)

Une page qui montre l'avancement de POINT CHAUD, mise à jour toute seule chaque minute depuis GitHub. Fiche : `TASKS/T00d-tableau-de-bord.md` (conception et plan).

> **Depuis le 02/01/2027**, la page compte `TASKS/AVANCEMENT.md` : le plan actuel, des sections « ## J1 · Titre » et un tableau `N° | Chose | État | Le | Preuve ou reste` (état : fait, à essayer, en cours, à faire, abandonné ; chaque ligne vaut 1). Les formats ci-dessous ne servent plus que pour relire le passé.
>
> **Depuis le 29/11**, l'index ne range plus les fiches en groupes A à E : la page lit le dossier de production `TASKS/PRODUCTION-AAA/` (les jalons J1 à J5 de `90_ORDRE-DE-CONSTRUCTION.md`, les choses des lots `01_…` à `08_…`) et le journal d'une page (voir « Ce que la page lit »). Avec un état d'avant (un `--figer`), elle lit encore les anciens formats ci-dessous.
>
> **Depuis le 12/11**, `PROTOTYPE.md` n'existe plus : la page lit les étapes 0 à 9 de `PROCEDURE.md` §3 et l'état de chaque fiche dans `TASKS/_INDEX.md` (voir « Ce que la page lit »). Avec un ancien état du projet (un `--figer` d'avant le 12/11), elle lit encore `PROTOTYPE.md`.

## Pour Ahrmad et Ibrahim

- Double-clic sur `Tools\Tableau_de_bord.bat`. Il lit GitHub, ouvre la page dans le navigateur, puis laisse une fenêtre réduite « Tableau de bord - mise a jour » qui relit GitHub chaque minute. Fermer cette fenêtre arrête la mise à jour : la page garde les dernières données, et son voyant passe au rouge au bout de 5 minutes. Un 2e double-clic rouvre la page sans ouvrir une 2e fenêtre de mise à jour.
- En haut : le dernier envoi de chacun (Ahrmad, Ibrahim, QG / Claude), avec « il y a … » (l'heure de la modification envoyée).
- **Avancement** : l'anneau dit la part du jeu déjà faite (chaque fiche de l'index vaut 1 point ; une fiche « à essayer » compte comme faite) ; viennent ensuite une barre par personne (ses fiches) et une barre par étape de `PROCEDURE.md`. **Sous la barre de chacun, une petite barre par tâche « En ce moment »**, par exemple « ↳ Conduite · T02e + T02f », avec « 7 / 11 cases » à droite.
  - Elle compte les cases cochées (`- [x]`) de la liste « Terminé quand » (ou « Critères de fin ») de la fiche de la tâche. Quand la tâche a plusieurs numéros, les cases de leurs fiches s'additionnent.
  - Elle avance, à la lecture suivante, quand une case cochée est **envoyée** sur GitHub, même sur une branche pas encore fusionnée dans `main`.
  - Passe la souris sur la petite barre (ou choisis-la avec Tab) : la bulle donne le détail, fiche par fiche (« T02e : 4 sur 7 · T02f : 3 sur 4 »).
  - Quand il n'y a rien à compter, la page le dit à la place de la barre : « pas encore de fiche : la barre apparaîtra quand elle sera écrite », ou « pas de liste « Terminé quand » dans la fiche ».
- **Avancement au fil des jours** : une courbe, avec un point par jour du calendrier : la part du prototype faite ou à valider à la fin de ce jour (un jour où rien n'a été fini garde la valeur de la veille). Les lignes en pointillés disent où il faut en être à chaque arrêt (« ARRÊT J1 · 39 % »).
  - **Elle est approximative.** La date d'une tâche vient de la ligne « Tâches terminées » du journal ; sans date là, de la dernière modification de la fiche ou du journal qui la dit faite, ce qui peut la placer trop tard. Les tâches « Déjà faits » sans date sont placées au premier jour. Et si le plan change (une tâche ajoutée ou retirée), tous les pourcentages de la courbe changent, même ceux des jours passés.
  - Une date tapée un peu dans l'avenir dans un journal (« 22/10 » écrit le 20/10, jusqu'à 31 jours d'avance) compte pour le jour même. Plus loin, elle est lue comme une date de l'an dernier, et la courbe s'étire sur des mois : corrige alors la date dans le journal.
  - Passe la souris sur la courbe : un trait suit le jour le plus proche, et une bulle donne le pourcentage, le jour et les tâches finies ce jour-là (« 22 % · 19/10 · finies ce jour : TM1a, T05a, T07n, T07a »). Au clavier : Tab jusqu'à la courbe, puis les flèches gauche et droite pour changer de jour.
  - « Les chiffres en tableau » (replié) donne les mêmes chiffres, jour par jour.
  - Tant qu'aucune tâche n'est finie, ou que la première tâche finie l'a été aujourd'hui (la courbe n'aurait qu'un point), une phrase prend la place de la courbe.
- **Prochaine étape** : la première étape pas cochée de `PROCEDURE.md` §3, ce que tu y fais (« Toi : … »), quand elle est finie (« Terminé quand : … »), ses fiches pas finies (pour une fiche à essayer : quoi essayer et avec quel lanceur), et ce que chacun peut démarrer tout de suite. Quand tu as fini une étape, coche-la dans `PROCEDURE.md` : la page passe à la suivante. Dans « Toutes les tâches », sous l'état d'une tâche à faire : « Prête à démarrer », « Prête si : … » ou « Attend … ».
- **Nouveautés** : en revenant sur la page, un bandeau et des pastilles « nouveau » montrent ce qui a changé depuis que tu l'as quittée (onglet caché, fermé ou rechargé) : envois, tâches qui ont changé d'état (avec l'ancien), cartes « En ce moment », questions. Onglet caché : son titre affiche « (N) » quand N envois arrivent. Chaque PC a sa propre mémoire (celle du navigateur).
- **Animations** : quand un chiffre change entre deux lectures, l'anneau et les barres glissent en 0,8 s jusqu'à leur nouvelle valeur, et le chiffre défile en même temps. Une étiquette (« +5 % », « −2 % », « +1 case ») reste 10 secondes à côté du chiffre qui a changé.
  - À l'ouverture de la page, les barres et l'anneau se remplissent depuis zéro, sans étiquette.
  - Un changement arrivé pendant que l'onglet était caché se joue quand tu reviens sur l'onglet.
  - Rien ne bouge quand rien ne change.
  - Si l'ordinateur est réglé pour réduire les animations, rien ne glisse ni ne défile : barres et chiffres sont tout de suite à leur valeur, et les étiquettes restent. Sous Windows 11, c'est « Effets d'animation » coupé (Paramètres > Accessibilité > Effets visuels) ; sous Windows 10, « Afficher les animations dans Windows » coupé (Paramètres > Options d'ergonomie > Affichage).
- Rien à installer : Git Bash (déjà là pour Claude Code) et un navigateur suffisent.
- La page ne voit que ce qui est **envoyé sur GitHub**. Quand ce PC a des modifications pas encore envoyées, la page le dit en haut.

## Comment ça marche

1. `collecter.sh` (Git Bash) fait un `git fetch` en lecture seule, rangé dans `refs/tableau/*`. Il lit ensuite sur `main` : `PROCEDURE.md`, `GAME_DESIGN.md` et `TASKS/*.md` (et `PROTOTYPE.md` s'il existe). Sur chaque branche pas encore fusionnée (ancêtre commun avec `main`, envoi de moins de 14 jours), il lit les fiches et journaux modifiés. Il écrit tout dans `Saved/Tableau/donnees.js`, hors Git, avec les textes encodés en base64 pour garder les accents.
2. `analyse.js` lit ces textes et calcule les états, les points et les pourcentages, les cases des fiches (les petites barres) et la courbe d'avancement. Il ne dessine rien.
3. `affichage.js` et `tableau.html` dessinent la page ; `graphiques.js` dessine la courbe et fait glisser les barres, l'anneau et leurs chiffres. La page charge ces trois scripts dans cet ordre : `analyse.js`, `graphiques.js`, `affichage.js`. Elle relit `donnees.js` chaque minute, sans recharger la page. En quittant la page, ce qu'on voyait est gardé dans la mémoire du navigateur (`point-chaud.tableau.vu`) : c'est la référence des pastilles « nouveau ».

Pour chaque document, la version la plus récente gagne. La fiche ou le journal d'une branche remplace celui de `main` s'il a été modifié plus tard, et seulement si `main` ne l'a pas changé depuis le départ de la branche. Sinon la version de `main` reste, jusqu'à la fusion : une branche partie trop tôt ne peut pas effacer des lignes plus récentes.

## Ce que la page lit (formats à garder)

- **`TASKS/PRODUCTION-AAA/`** (depuis le 29/11 ; choisi quand `90_ORDRE-DE-CONSTRUCTION.md` existe et que `TASKS/_INDEX.md` n'a plus de sections « ## A. » à « ## E. ») :
  - `90_ORDRE-DE-CONSTRUCTION.md` : le tableau de « ## Les jalons » (colonne Jalon « **J1 — Titre** », Ce qui est vrai à la fin, Heures, Preuve) ; les numéros cités sous « ## J1 … », « ## J2 … » et dans les puces « **J3** », « **J4** », « **J5** » de « ## J3, J4, J5 » rangent les choses dans leur jalon, dans cet ordre. Les suites « `02.6` à `02.9` », « 07.8–07.10 », « `08.15a` à `08.15c` » comptent tous les numéros entre les deux.
  - Les lots `01_…` à `08_…` : le tableau de la section « ## (j) … », première colonne le numéro (« 11 », « 2 bis », « 15a ») qui devient « 02.11 » ; colonnes « Chose finie », « Heures » (« 12,5 → 5 » : 12,5 h prévues, 5 h restantes), « État » (lot 02 seulement), « Dépend de », « Jalon » (repli si 90 ne cite pas la chose). Une chose à 0 h (« faite par lot 07 n° 7, 0 h ») ne compte pas. Une chose vaut ses heures ; sans jalon, elle va dans « Autres ».
  - L'état d'une chose : d'abord les puces de « ## Lignes » de `TASKS/_JOURNAL.md`, phrase par phrase (coupées aux « ; » et aux points) : FAIT, FAITE(S) ou VERT(E) en capitales la finit ; « 1re partie », « en partie : » ou « PAS FINI » juste après son numéro la met en cours ; ce qui suit « Reste », « Pas fait », « À voir » ne compte pas. Sinon la colonne « État » du lot (« faite » avec des heures restantes : en cours, pour la part faite). La date de la ligne place la chose sur la courbe.
  - Journal d'une page : « ## Bloquant » (attentes bloquantes) et « ## Attendu du créateur » (non bloquantes) ; la ligne la plus récente de « ## Lignes » fait la carte « En ce moment » ; les puces de « ## État au … » font « Où on en est ».

- **`PROCEDURE.md` §3** (depuis le 12/11) : les lignes « - [ ] **Étape N — Titre.** … » (« - [x] » quand l'étape est finie), et sous chacune les points « Toi : … » et « Terminé quand : … ». La première étape pas cochée est la prochaine étape et porte « Vous êtes ici » dans « La vision ».
- **`TASKS/_INDEX.md`** (depuis le 12/11) : les tableaux des sections « ## A. … » à « ## E. … », colonne « Fiche » (le nom du fichier, sans `.md`) et colonne « Étape » (la 1re étape citée compte : « 3 à 7 » → étape 3 ; sans colonne : « Faits côté code »). Le groupe donne l'état : A à valider (attend ton essai), B en cours (« en pause » dans la ligne : en pause), C et D à faire, E fait. Les autres colonnes (ce qu'il faut essayer, lanceur, système) sont la description. La section F n'a pas de tâches.
  - L'index fait foi : le « Statut » des fiches ne compte plus. Seule exception : une branche envoyée au nom d'une fiche (`agent/claude/TBE-…`) met en cours une fiche que l'index dit à faire.
  - De la fiche, la page prend le titre (la 1re ligne `# …`, sans le numéro), les cases « Terminé quand » (petites barres) et le champ « Agent » : Ibrahim s'il y est nommé (sauf une « Proposition du QG », dont la charge a été reprise par Ahrmad), sinon Ahrmad.
  - Deux fiches au même numéro (`TM3-ville-neuve`, `TM3-fonctions-elements`) : la seconde garde son nom entier comme numéro.
  - Les numéros tout en lettres (`TBE`, `TSA`, `TIA`) sont reconnus dans les journaux parce qu'une fiche les porte.
- **`PROTOTYPE.md`** (avant le 12/11)
  - §1 : le tableau Étape | Contenu | Quand. La première étape porte « Vous êtes ici ».
  - §2 : la liste à puces « Où on en est ».
  - §5 : la sous-section « Déjà faits » (N° | Tâche ; ✅ fait, ❌ abandonnée).
  - §5 : les sous-sections « Jx — titre (période) » (N° | Tâche | Qui | Dépend de | Taille) et leurs paragraphes « **ARRÊT … ». Un jalon qui a un paragraphe « ARRÊT » donne un objectif en pointillés à la courbe.
  - Une ligne coupée en morceaux nomme ses morceaux dans sa cellule Tâche (« TM1 » cite « TM1a » et « TM1b »).
  - La colonne « Dépend de », séparée par des virgules : un numéro (`T05a`, un morceau `TM1a`, une part `T02e-r`) est réglé quand il est fait, à valider ou abandonné ; `J2` ou `ARRÊT J1` quand toutes les tâches du jalon le sont (la page ne peut pas savoir si l'essai de l'arrêt a eu lieu) ; `—` : rien ; tout autre texte (« images d'Ahrmad ») est une condition que la page ne vérifie pas. Une tâche à faire est alors « prête », « prête si : … » ou « attend … ».
- **Fiches `TASKS/<N°>-*.md`** (le numéro peut finir par `-r` ou `-fin` : `T02e-r-…`, `TM1-fin-…`) : la ligne « Statut » du tableau, sinon une ligne qui contient « Statut : ». Une fiche sans statut s'affiche « Partie illisible ».
  - Le premier mot d'état trouvé donne l'état : terminée ou à relire ; en cours ou reprise ; en pause, bloquée ou en attente ; à faire, validée ou proposée.
  - Une tâche faite reste « à valider » si le texte dit « côté code », « à relire », « à essayer », « à valider », « sauf », « en attente », « essai à la main » ou « à faire ».
  - La fiche T02g vaut pour T02g1 et T02g2.
  - **Cases** : la section « Terminé quand » ou « Critères de fin » (un titre `## …` ; la suite du titre est libre, comme dans « Critères de fin (tous obligatoires) »). Ses cases `- [ ]`, `- [x]` et `- [X]` (avec un tiret) font la petite barre. Les sous-cases comptent, et aussi les cases sous un sous-titre `### …` de la section. Ne comptent pas : les cases des autres sections, celles des blocs de code et les liens `- [x](lien)`. Une fiche sans case dans cette section n'a pas de barre.
- **Journaux `TASKS/_JOURNAL*.md`**
  - « ## Tâche en cours » : le 1er point compte. Son 1er passage en gras est le titre ; les numéros de tâche sont ceux écrits avant son tiret (« **T09a — jouer à 2 (attend T08a)** » ne compte que T09a). « Prochaine tâche… » donne « prochaine » ; « faite… à essayer » donne « à valider ».
  - « ## Tâches terminées » : les numéros avant la 1re parenthèse de la colonne Tâche. La 1re date `jj/mm` de la colonne Date dit à la courbe le jour de ces tâches.
  - Sections « ## En attente… » : une réponse vide ou entre parenthèses est une question ouverte.
  - Si `_JOURNAL.md` (session chef) ou `_JOURNAL_COLLAB.md` (Ibrahim) perd « Tâche en cours » ou « Tâches terminées », la page affiche « Partie illisible » (avant le 12/11 : aussi `_JOURNAL_CARTE.md`). `_JOURNAL_TM3.md` n'a pas ces sections : il ne donne pas de carte « En ce moment ».
- **Dates des documents** : `collecter.sh` lit aussi la date de la dernière modification de chaque document (dans les `MAX_HISTOIRE` derniers envois de `main` qui touchent `TASKS/`, `PROCEDURE.md`, `PROTOTYPE.md` ou `GAME_DESIGN.md`, et dans les envois propres à chaque branche). Cette date sert à choisir la version la plus récente, et de repli pour dater une tâche dans la courbe.
- **Branches** : `agent/collab/…` = Ibrahim, `agent/claude/…` = Ahrmad. Une branche `…/T07b-…` met T07b en cours. Elle s'affiche dans la carte de sa personne (si la personne a deux cartes, dans celle dont le titre nomme T07b). Une fiche renommée sur une branche n'apparaît que sous son nouveau nom.
- **Une ligne à plusieurs numéros** (« T02e-r + T02f-r ») n'est faite que quand chaque numéro l'est ; avant, chacun compte pour sa part.
- **Auteurs des envois** : un nom contenant « Ibrahim » ou « Ahrmad », sinon « QG / Claude ». Aucune adresse mail n'est lue.

Si un format change, seule la partie concernée affiche « Partie illisible ». Il faut alors adapter `analyse.js` et ses tests. La courbe est une partie à elle : elle affiche « Partie illisible » si le plan, les tâches ou l'avancement le sont (jamais « aucune tâche finie » à tort). Si le calcul des petites barres échoue, la partie « En ce moment » le dit et les barres des personnes restent, sans petites barres.

## Les petites barres, la courbe et les animations

Les calculs sont dans `analyse.js` (`lireCriteres`, `tachesEnCours`, `lireDateJour`, `courbeAvancement`). Le dessin est dans `affichage.js` (les petites barres) et `graphiques.js` : la courbe, dessinée à la main en SVG (`dessinerCourbe`), le moteur d'animation (`creerAnimateur`) et leurs petits calculs (`pasDesEtiquettes`, `echelleDe`, `courbeDouce`). `graphiques.js` ne touche pas à la page quand on le charge : les essais Node le chargent aussi.

- **Petites barres** (sous la barre de chaque personne, partie « Avancement »)
  - Une ligne par carte « En ce moment » dont le titre nomme au moins une tâche, sous la personne du journal (« Ahrmad — carte » est à Ahrmad). Une carte sans numéro (« Aucune tâche en cours ») n'a pas de ligne.
  - Libellé « ↳ Conduite · T02e + T02f » : si la personne a deux cartes ou plus (Ahrmad), le mot après le tiret du nom du journal (`POSTES` : « Conduite », « Carte ») ; sinon « En cours », ou « Prochaine » quand la carte annonce la prochaine tâche.
  - Fiche de chaque numéro de la carte : celle qui porte son numéro (la fiche T02g vaut aussi pour T02g1 et T02g2, sauf si T02g1 a la sienne). Un morceau (TM1a) prend la fiche de sa ligne du plan (TM1). Seul un morceau emprunte ainsi : un numéro d'une ligne « T02e + T02f » qui n'a pas sa propre fiche reste « sans fiche » (il n'emprunte pas celle de T02e).
  - La fiche lue est la version la plus récente du document, branche comprise (voir « Comment ça marche ») : une case cochée sur une branche et envoyée fait avancer la barre avant la fusion.
  - Total : les cases des fiches de la carte, additionnées ; une fiche qui sert à deux numéros (TM1 pour TM1a et TM1b) compte une fois. Si seuls certains numéros ont une fiche avec une liste, la barre compte celles-là et la bulle nomme les autres (« T02f : pas encore de fiche », « T02f : pas de liste « Terminé quand » »).
  - Rien à compter : pas de barre, mais « pas de liste « Terminé quand » dans la fiche » si une fiche existe sans liste, et « pas encore de fiche : la barre apparaîtra quand elle sera écrite » sinon.
- **Courbe « Avancement au fil des jours »**
  - Elle est recalculée à chaque lecture, d'après les documents d'aujourd'hui : la page ne garde aucun historique et ne lit rien de plus sur GitHub.
  - Un point par jour du calendrier de l'ordinateur (heure locale), du jour de la première tâche finie au jour des données ; un jour sans tâche finie garde la valeur de la veille. Le jour du changement d'heure n'a qu'un point.
  - Valeur d'un jour : les points faits ou à valider à la fin de ce jour, sur le total actuel du plan (abandonnées non comptées), au dixième.
  - **Date de chaque numéro fait ou à valider**, dans cet ordre :
    1. la ligne « Tâches terminées » d'un journal qui le nomme (la plus ancienne s'il y en a plusieurs) : la 1re date `jj/mm` de la colonne Date. C'est le jour le plus récent qui tombe au plus `AVANCE_MAX_JOURS` (31) jours après le jour des données : « 28/12 » lu en octobre est de l'an dernier, « 22/10 » lu le 20/10 (faute de frappe) est de cette année, et « 02/01 » lu le 30/12 de l'année qui vient ; une date après le jour des données compte ce jour-là. Une date écrite autrement (« 2026-10-19 », « Arrêt 1 ») ne compte pas : on passe à la suite ;
    2. sinon, s'il est coché ✅ dans « Déjà faits » : le premier jour de la courbe ;
    3. sinon : le jour de la dernière modification du document qui le dit fait (la fiche ou le journal) ; si Git ne date pas ce document (voir `MAX_HISTOIRE`), le jour des données.
  - Une ligne à plusieurs numéros (« T02e + T02f ») compte chaque numéro pour sa part, chacun à sa date ; un morceau fait ou à valider (TM1a) compte sa part.
  - **Objectifs** (pointillés) : un par jalon qui a un paragraphe « ARRÊT » : les points de « Déjà faits » et de tous les jalons jusqu'à lui (dans l'ordre du plan), sur le total ; par exemple « ARRÊT J1 · 39 % ».
  - **Dessin** : échelle de 0 à la plus grande valeur entre l'objectif le plus haut et le dernier point, plus 10 %, arrondie à la dizaine au-dessus (100 % au plus) ; grille tous les 20 % (tous les 10 % si l'échelle s'arrête à 40 % ou moins) ; au plus 10 dates en bas, une sur deux, sur trois… quand il y a plus de jours (et assez espacées pour ne pas se toucher dans une fenêtre étroite). La courbe est retracée à la largeur de la fenêtre pour que le texte garde sa taille. Sa bulle est la sienne (pas celle de la page) ; au clavier, la courbe prend le focus avec Tab et les flèches changent de jour (avec Alt, Ctrl ou Meta, elles restent au navigateur : Alt+← revient à la page d'avant). Quand la page se redessine, la courbe garde son focus et la bulle du jour choisi, si ce jour existe encore (au pointeur, seulement s'il est toujours sur la courbe).
  - **Limites** :
    - un numéro sans date de journal prend celle de son document, ce qui peut le placer trop tard (une fiche retouchée après coup) ;
    - une date écrite plus de 31 jours dans l'avenir (faute de frappe : « 22/12 » dans un journal lu le 20/10) est lue comme celle de l'an dernier : la courbe commence alors des mois plus tôt, et il faut corriger la date dans le journal. Une date jusqu'à 31 jours dans l'avenir compte pour le jour des données (décision du créateur, 20/10) ;
    - une ligne de journal vieille de plus de 11 mois environ (365 − 31 jours) serait lue comme une date de l'année en cours : les dates `jj/mm` n'ont pas d'année ;
    - le total est celui du plan du jour : si le plan change, toute la courbe change d'échelle ;
    - un arrêt demande toutes les tâches des jalons d'avant ; J3, mené en parallèle de J2, n'entre pas dans l'objectif de l'ARRÊT J2.
- **Animations** (`creerAnimateur` dans `graphiques.js`, appelé par `affichage.js` ; les classes `.anime` et `.delta` sont dans `tableau.html`)
  - La page est redessinée en entier à chaque lecture. Chaque dessin confie ses barres, son anneau et ses chiffres à l'animateur, chacun sous une clé (`personne:Ibrahim`, `pct:global`, `cases:…`). Une nouvelle barre ou un nouveau chiffre doit passer par l'animateur (`segments`, `arcs`, `nombre`), sinon il saute sans glisser.
  - L'animateur garde en mémoire de la page (pas dans `localStorage`) la dernière valeur affichée page visible : recharger la page l'efface, et tout se remplit alors depuis zéro.
  - Première fois qu'une clé est vue : départ de zéro, sans étiquette. Même valeur : rien ne bouge. Nouvelle valeur : départ de la valeur affichée ; si un glissement est en cours (deux lectures rapprochées, retour sur l'onglet), il continue où il en est, et rien ne revient en arrière. Un nouveau glissement part à la fin du dessin (`terminer`), une fois la page en place : pris pendant le dessin, son départ le ferait commencer déjà avancé sur un PC chargé.
  - Glissement : une transition CSS (classe `anime`, 0,8 s, `cubic-bezier(.2, .8, .2, 1)`) sur la largeur des segments des barres (`flex-grow`) et sur les arcs de l'anneau (`stroke-dasharray` et `stroke-dashoffset`). Les chiffres défilent avec `requestAnimationFrame`, avec la même durée et la même courbe (`courbeDouce`).
  - Onglet caché : le dessin pose les valeurs finales sans animer et sans les retenir ; au retour, la page se redessine et le changement s'anime depuis ce qui avait été vu, avec ses étiquettes.
  - Étiquette de différence (« +5 % », « −2 % », « +1 case », « +2 cases ») : la valeur moins celle qui était vue. Elle reste 10 s en tout, même si la page est redessinée entre-temps ; pendant les 0,3 dernières secondes, elle s'efface.
  - Petites barres : leur clé est « journal + numéros ». Quand un journal passe à d'autres tâches (T02e + T02f finies), la nouvelle barre part de zéro, sans étiquette : « −7 cases » laisserait croire que des cases ont été décochées.
  - « Réduire les animations » (`prefers-reduced-motion: reduce`, relu à chaque dessin) : ni glissement ni défilement, les valeurs sont posées tout de suite ; les étiquettes restent. Le CSS coupe aussi les transitions.
- **Texte** : tout texte venu des documents est inséré comme texte (`textContent`), jamais comme HTML. À garder pour tout nouveau dessin.

## Réglages

- En tête d'`analyse.js` :
  - `POINTS` : S 1, M 2, L 3, « M + M » 4, autre 2, « Déjà faits » 1 par numéro ;
  - `POSTES` : le nom de chaque journal. Il doit commencer par « Ahrmad » ou « Ibrahim » pour que ses cartes aient une petite barre sous cette personne ; le mot après le tiret nomme la petite barre d'une personne qui a deux cartes (« Conduite », « Carte ») ;
  - `PERSONNES` ;
  - `DONNEES_VIEILLES_S` : 300 (5 minutes sans nouvelles : voyant rouge) ;
  - `MAX_MODIFICATIONS` : 15 ;
  - `AVANCE_MAX_JOURS` : 31 (une date de journal jusqu'à 31 jours dans l'avenir est une faute de frappe, comptée au jour des données ; plus loin, une date de l'an dernier).
- En tête de `graphiques.js` :
  - `DUREE_MS` : 800 et `COURBE` (départ rapide, arrivée douce) : écrites aussi dans la classe `.anime` de `tableau.html` (`0.8s cubic-bezier(.2, .8, .2, 1)`), à changer aux deux endroits ;
  - `ETIQUETTE_MS` : 10000 (durée des étiquettes de différence, disparition comprise) et `FONDU_MS` : 300 (leur disparition) : `FONDU_MS` est écrit aussi dans la classe `.delta` de `tableau.html` (`opacity 0.3s`), à changer aux deux endroits ;
  - `MAX_DATES` : 10 (dates écrites sous la courbe, au plus) et `HAUTEUR` : 240 (px).
- En tête de `collecter.sh` :
  - `JOURS_MAX` : 14, au-delà une branche est ignorée ;
  - `MAX_COMMITS` : 30 ;
  - `MAX_HISTOIRE` : 2000 (envois lus pour dater les documents : un document pas modifié depuis ces 2000 envois n'a pas de date, et la courbe le date du jour des données ; le projet a fait plus de 1 000 envois du 20/10 au 12/11) ;
  - `VERSION_DU_SCRIPT` : à augmenter quand le contenu des données change (force une lecture complète).

## Tests

- `node --test "Tools/tableau/tests/*.test.js"` (il faut Node.js, bash et git) : la lecture (dont les cases des fiches et les dates `jj/mm`), le modèle, « prêtes ou bloquées », les nouveautés, les petites barres et la courbe d'avancement (`graphiques.test.js`, qui essaie aussi le moteur d'animation sous Node, sans navigateur), l'état réel du projet au commit 73bf319 du 19/10, les étapes de `PROCEDURE.md` et l'index (`procedure.test.js`), l'état réel au commit 4f164e5a du 12/11 (`etat_12_11.test.js`), et la lecture contre un faux GitHub local. L'état du 19/10 attendu : 22 %, J0 50 %, J1 38 %, Ahrmad 7 %, Ibrahim 24 %, 4 questions en attente ; prêtes T00c, T05b et TS2 (si « images d'Ahrmad ») ; chemin vers l'ARRÊT J1 : T00c → T06a → T08a → T07b → T09a ; courbe de 1,5 % le 14/10 à 22,4 % le 19/10, avec les objectifs ARRÊT J1 38,8 % et ARRÊT J2 59,7 % ; petites barres : Conduite 7 sur 11 cases, Carte 0 sur 8, Ibrahim « Prochaine » sans fiche. Le faux GitHub vérifie que `origin/*` reste intact, quelles branches sont lues, le verrou de la boucle, la lecture rapide et les pannes de Git (un faux `git` ralentit, fait échouer une commande ou compte les appels).
  - Les essais de dates fixent le fuseau (`process.env.TZ = 'Europe/Paris'`) : les jours de la courbe sont ceux du calendrier local, et le passage à l'heure d'hiver (25/10/2026, essayé du 24 au 27/10) garde un seul point par jour.
  - L'état du 12/11 attendu : 31 fiches, 29 % (2 faites, 7 à essayer, 7 en cours, 1 en pause, 14 à faire) ; Ahrmad 25 % (28 fiches), Ibrahim 67 % (3) ; prochaine étape : l'étape 0, avec ses 7 fiches à essayer et T02q en pause ; courbe du 15/10 au 12/11 (29 %), objectifs « Étape 0 finie » 32,3 % et « Étape 1 finie » 35,5 %.
  - Le 12/11, l'historique de `main` sur GitHub a été réécrit : les commits d'avant (dont 73bf319) n'existent que dans une copie plus ancienne du dépôt. Sans eux, l'essai du 19/10 est sauté (« skipped ») ; celui du 12/11 tourne.
- `node Tools/tableau/tests/capture_page.js --donnees <donnees.js | aucun> --sortie page.png [--sombre] [--largeur <px>] [--contient <texte>]... [--remplacer-par <autre donnees.js>]` (il faut Playwright et Chromium) : une image de la page, prise une fois les animations finies. Il échoue à la moindre erreur de la page, si un objet s'affiche comme du texte, ou si un `--contient` manque dans la page.
  - `--largeur <px>` : la largeur de la fenêtre (1280 sinon ; par exemple `--largeur 390` pour un téléphone). Il échoue aussi si la page déborde à droite de plus d'un pixel, et nomme ce qui dépasse (les tableaux qui défilent seuls ne comptent pas).
  - `--donnees` : le fichier de données (par exemple `Saved/Tableau/donnees.js`), ou `aucun` pour la page sans données. `--remplacer-par` : une fois la page dessinée, remplace le fichier de données et attend qu'elle se redessine seule, sans rechargement et sans changer de place.
- `node Tools/tableau/tests/essai_animations.js --donnees <donnees.js> [--sortie page.png] [--sombre] [--largeur <px>]` (Playwright et Chromium, environ 30 s) : joue les animations dans une copie de la page qui relit ses données toutes les 2 s. À partir des données données, il fabrique trois versions : v1 (les mêmes), v2 (v1, plus T05b finie dans le journal d'Ibrahim et une case de plus cochée dans la fiche de T02e) et v3 (v2 lue une minute plus tard). Il suit la barre d'Ibrahim et les étiquettes, échoue à la moindre erreur de la page, et vérifie cinq choses :
  1. à l'ouverture, la barre se remplit depuis zéro, sans étiquette ;
  2. avec v2, elle glisse de l'ancienne à la nouvelle largeur ; « +1 case » (Conduite) et « +… % » (Ibrahim) paraissent, puis partent au bout de 10 s ;
  3. avec v3, rien ne bouge et aucune étiquette ne paraît ;
  4. quand v1 arrive onglet caché, l'animation se joue au retour ; un second dessin juste après le retour ne la fait ni revenir en arrière ni sauter au bout ;
  5. avec « réduire les animations », les valeurs sont posées tout de suite et l'étiquette est là.
  - `--sortie` : une image de la page avec les étiquettes de v2. Rien n'est touché dans `Saved/Tableau` (la page et ses données sont copiées dans un dossier temporaire).
  - Il a besoin, dans les données :
    - de la fiche `T02e-conduite-gta5.md`, avec une case vide dans « Terminé quand » ;
    - d'une ligne « Conduite » sous Ahrmad : deux cartes « En ce moment » pour lui, dont celle de `_JOURNAL.md`, qui nomme T02e ;
    - de T05b pas encore finie et donnée à Ibrahim dans le plan (colonne Qui), et du journal d'Ibrahim avec son tableau « Tâches terminées » : la ligne de T05b ajoutée en v2 fait monter son pourcentage.
  - Ce n'est plus le cas depuis le 12/11 (T02e supprimée, T05b finie, une seule carte pour Ahrmad) : il faut lui donner l'état d'un ancien commit, `bash Tools/tableau/collecter.sh --figer 73bf319 --sortie <fichier>`, depuis une copie du dépôt qui a encore l'historique d'avant le 12/11.
- `node Tools/tableau/tests/essai_nouveautes.js --avant <donnees.js> --apres <donnees.js> [--sortie page.png] [--sombre]` (Playwright et Chromium) : joue un départ, des envois pendant l'absence (« (N) » dans le titre de l'onglet), le retour (pastilles « nouveau ») et deux onglets ouverts (le 1er ne revient qu'après avoir vu ce que le 2e a gardé dans la mémoire du navigateur). La page relit ses données toutes les 2 s, dans un dossier temporaire. Les deux fichiers de données doivent différer d'au moins un envoi.
- Ces trois outils recopient la page et ses scripts (`tableau.html`, `analyse.js`, `graphiques.js`, `affichage.js`) dans un dossier temporaire : un nouveau fichier de la page doit être ajouté à leur liste de copie.
- `bash Tools/tableau/collecter.sh --sans-reseau` lit sans demander à GitHub ; `--figer <commit> --sortie <fichier>` donne l'état d'un ancien commit (sans `--sortie`, il remplace les données de la page jusqu'à la lecture suivante, une minute plus tard). Les données figées sont datées de l'heure de la lecture : la courbe s'arrête donc à aujourd'hui, pas au jour du commit (l'essai du 19/10 les date du commit).

## Sans danger pour le travail en cours

- Le `git fetch` écrit seulement dans `refs/tableau/*` : avec `--refmap=`, Git ne met pas `origin/*` à jour au passage, donc `git status` ne change pas. Ce coin est invisible dans `git branch -a` et n'est jamais envoyé.
- Quand rien n'a bougé sur GitHub ni sur ce PC, la lecture ne relit pas les documents : elle met seulement l'heure à jour. L'empreinte de ce dont dépendent les données (branches, jour, version du script) est rangée dans `donnees.js` lui-même : un fichier écrit autrement (`--figer`, une autre version) est relu en entier. Environ 25 petits programmes par minute quand rien ne change, au lieu d'environ 250 ; la lecture complète n'a lieu qu'après un envoi. (Un fichier `donnees.js.signature` laissé par la version du 20/10 au matin ne sert plus.)
- Si une commande Git échoue pendant la lecture (branches, envois pas partis, documents), l'ancien `donnees.js` est gardé tel quel, la fenêtre de mise à jour le dit, et la lecture suivante relit tout. Si ça dure, la page passe au rouge au bout de 5 minutes et dit d'aller lire cette fenêtre.
- Une seule boucle à la fois (`Saved/Tableau/boucle.pid`). Un verrou laissé par une boucle disparue, par exemple après un redémarrage, est ignoré si son numéro appartient à un autre programme, ou au programme qui demande.
- Le fetch se fait sans `FETCH_HEAD`, sans rangement automatique et sans téléchargement LFS.
- Aucun `checkout`, `pull`, `push` ni `stash` ; l'index n'est jamais touché. Le `git pull` de Claude Code n'est pas gêné.
- Les graphiques et les animations ne changent rien à la lecture : mêmes données, pas de lecture de GitHub en plus, aucune bibliothèque, aucun accès au réseau, pas de nouveau fichier de données. La page marche toujours ouverte directement (`file://`).
- Pour tout retirer d'un PC : `git for-each-ref --format="delete %(refname)" refs/tableau | git update-ref --stdin`, puis supprimer le dossier `Saved/Tableau`.
