# L'IA du jeu par l'API Claude : ce que font les jeux appréciés (06/11)

> **Résumé pour le créateur**
> - **Ce que font les autres** : une vingtaine de jeux et de mods font parler leurs PNJ avec une IA (Mantella pour Skyrim, Dark Vador dans Fortnite, PUBG Ally, Where Winds Meet…). Ce qui plaît : parler librement. Ce qui déplaît : l'attente, les PNJ qui disent n'importe quoi ou que les joueurs manipulent, la vie privée, et le coût des services en ligne.
> - **Leurs leçons** : le code fait agir, l'IA fait parler ; les joueurs cassent le personnage dans la première heure (Vador a juré moins d'une heure après sa sortie) ; un PNJ parle à une personne à la fois ; il faut des répliques de secours écrites d'avance.
> - **L'attente** : au-delà de 4 s, l'expérience se dégrade ; un geste « je réfléchis » et un petit « Hmm… » aident. Notre calcul : le PNJ commence à parler 1,4 à 2,7 s après la fin de la phrase du joueur (plus vite avec Haiku, moins vite avec Sonnet), à mesurer.
> - **La voix, gratuite et chez nous** : Parakeet (voix vers texte, 5 % d'erreurs en français) et Pocket TTS (texte vers voix, premier son en 0,2 s), sur le processeur du serveur, sans compte. Unreal ne sait pas parler français tout seul.
> - **Le coût, avec ta décision** (Haiku 5.5 pour les petites choses, Sonnet 5.5 pour les longues conversations et le directeur, choisis automatiquement) et **ta règle « payer le moins possible »** (06/11) : environ **1 $ par heure de jeu à 15**, soit **≈ 285 h** pour les 250 € (76 à 465 h selon l'activité et le nombre de joueurs). Tout le reste (voix, outils) est gratuit. Un plafond par joueur empêche un tricheur de vider le budget.
> - **La méthode** : un petit programme, le « relais IA », à côté du serveur ; il garde la clé, parle à l'API (le service en ligne d'Anthropic qui fait tourner Claude), fait la voix ; le serveur Unreal vérifie tout.

## 1. Ce que veut le créateur, et ce que nos règles fixent déjà

- **La demande** (06/11, mot pour mot) : « faut devoir que on va mettre une ia dans le jeux qui poura géré les joeur via l'api claude, l'ia sera la pour tout géré, via l'api claude nous avons 250E l'ia gére les pnj vue que il ya aura la chat vocal meme l'ia poura parlé et communiqué avec les vrais joeur ».
- **La règle sur l'argent** (06/11, soir, mot pour mot) : « on va essayé de ne pas payé a maximum » → gratuit d'abord partout ; une solution payante seulement si aucune gratuite ne marche, avec l'accord du créateur ; l'API réglée au moins cher (§7.3).
- **La décision sur le modèle** (06/11, soir, mot pour mot) : « je pense qu'il faut que une ia soit choisite automatiquemnt, c'est a dire pour les petite ia meetre haiku et pour dautre sonnet ca serait bien un systeme qui chosiite automatiqument un model selon la complixité de levenment » (§7.3).
- **Ce que nos règles fixent déjà** :
  - le serveur décide de tout (`GAME_DESIGN.md` §12) ; la police n'apprend jamais rien par magie, chaque information est un signalement (§5) ;
  - 15 joueurs, 5 bandits et 10 policiers ; les places de police libres sont tenues par des policiers IA à pied (§3) ;
  - le central fabrique les appels radio des policiers humains, en texte au prototype, **en voix en version 1** (§5, « Le central ») ;
  - chat vocal : Discord au prototype, voix de proximité et radio d'équipe en version 1, avec EOS Voice ou Vivox (§11) ;
  - contenu (§13) : rien ne lie une origine, une couleur de peau ou une religion à un camp ou à un crime ; noms inventés ; aucune marque réelle ; décision « comme un vrai criminel » (06/11) ;
  - tout PNJ peut être négocié, volé, braqué, frappé ou tué ; « négocier » : il obéit, donne ce qu'il porte, dit le code de sa carte (§6, « Les civils ») ;
  - garde-fous du créateur (`AGENTS.md` §7) : aucune dépense ni aucun compte sans son « oui » ; jamais de clé dans le dépôt.
- **Ce qui restait à décider** : ce que « gérer les joueurs » veut dire, si les mots peuvent changer ce qui se passe, la voix, l'argent, les répliques écrites d'avance, les ordres vocaux aux policiers IA. Ce sont les 6 questions de la fiche (§10).

## 2. Les jeux et mods qui font parler leurs PNJ avec une IA

Recherche du 06/11. Les notes Steam jugent **le jeu entier**. Les pages Nexus Mods ont refusé la lecture (Mantella, CHIM : téléchargements « non trouvé »). Les chiffres d'un vendeur (NVIDIA, Inworld, Modulate, Roblox) sont signalés.

### 2.1 Le tableau

| # | Jeu ou mod | Ce que fait l'IA | Briques | Attente, coût | Garde-fous, incidents | Avis des joueurs | Sources |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | **Mantella** (mod Skyrim, Fallout 4, depuis 2023) | conversation libre à la voix avec tout PNJ, mémoire | modèle au choix (en ligne ou local) ; Whisper ou Moonshine ; Piper | 3 à 5 s chez un joueur ; la doc vise moins de 0,5 s pour le modèle ; réponses limitées à 2-4 phrases | non décrits | GitHub : 418 étoiles ; éloge : la conversation naturelle ; reproche : bugs et attente | https://github.com/art-from-the-machine/Mantella ; https://art-from-the-machine.github.io/Mantella/pages/real_time_npcs.html ; https://www.uploadvr.com/playing-skyrim-vr-with-chatgpt-powering-npc-conversations/ |
| 2 | **CHIM** (ex-Herika, mod Skyrim) | tout PNJ devient « IA » d'une touche ; actions ouvertes | serveur relais vers les fournisseurs ; MeloTTS ou XTTS | « la latence est un gros problème » (Reddit) ; ~1 $ pour 2 jours d'essai (témoignage) | option pour retirer des actions aux PNJ non compagnons | éloge : compagnons qui construisent une histoire ; reproche : attente, installation lourde | https://github.com/MinLL/HerikaServer ; https://www.reddit.com/r/skyrimmods/comments/1f7o3mj/ |
| 3 | **Sentient Streets** (mod GTA V, Bloc, 2023) | joueur policier qui enquête ; plus de 30 PNJ IA ; micro avec touche maintenue | Inworld ; voix ElevenLabs | non trouvé | non trouvé | ~3 000 téléchargements avant retrait (Kotaku AU) ; « preuve de concept intéressante » | https://videogameschronicle.com/news/gta-5-modder-adds-ai-characters-you-can-talk-to-with-a-microphone |
| 4 | **Fortnite, Dark Vador IA** (Epic, 05/2025) | rejoint l'escouade, répond à la voix ; touche « appuyer pour parler » | Gemini 2.0 Flash ; voix ElevenLabs Flash v2.5 ; en ligne | non trouvé | 3 couches de filtres ; **un juron obtenu par des joueurs en moins d'une heure**, corrigé le jour même | succès viral ; reproche : poussé à jurer et insulter | https://decrypt.co/320500/fortnite-ai-powered-darth-vader-saying-slurs ; https://robotsoverdinosaurs.net/fortnites-ai-darth-vader-has-only-been-live-for-an-hour-and-already-epic-has-patched-out-him-saying-fk |
| 5 | **Fortnite UEFN « Conversations »** (Epic, expérimental depuis 04/2026) | les créateurs d'îles font des PNJ qui parlent par chat vocal | Gemini 3.1 Flash-Lite ; ElevenLabs v3 | Epic paie pendant le test | couches de sécurité ; transcriptions gardées **seulement en cas de signalement** ; **anglais seulement** | trop récent | https://dev.epicgames.com/documentation/en-us/fortnite/llm-conversations-in-unreal-editor-for-fortnite |
| 6 | **Ubisoft NEO NPC** (prototype, GDC 2024) | conversation vocale libre, objectifs selon ce que dit le joueur | Inworld ; Audio2Face | — | les scénaristes écrivent passé, savoir et façon de parler de chaque PNJ | essais de presse seulement | https://wccftech.com/inworld-ai-npc-gdc-2024-hands-on-nvidia-and-ubisoft-show-a-glimpse-of-the-future/ |
| 7 | **Ubisoft « Teammates »** (prototype jouable, 11/2025) | ordres vocaux à 2 coéquipiers IA et un assistant | non publiées | non trouvé | « Ils peuvent improviser, mais c'est nous qui fixons les règles » (directrice narrative) | test fermé ; presse prudente | https://news.ubisoft.com/en-us/article/3mWlITIuWuu0MoVuR6o8ps/ubisoft-reveals-teammates-an-ai-experiment-to-change-the-game |
| 8 | **PUBG Ally** (Krafton + NVIDIA ACE, bêta 06/2026) | coéquipier IA d'un humain : parle, reçoit des ordres, agit | petit modèle local (Minitron 2B) ; **un arbre de comportement pour les réflexes, le modèle pour les intentions et la parole** | **1,6 s en local, 3,4 s en ligne** par échange ; avec une API : **1,11 à 1,98 $ par partie avec Claude Haiku 4.5**, 3,70 à 5,17 $ avec Sonnet 4.6, Opus jugé « impraticable » | filtre de mots avant la voix ; contexte ~5 000 jetons ; face à la provocation, 63,6 % de réponses sans danger | recommandation +25,1 points ; reproches : dit « OK » sans agir, parle pendant les combats | https://arxiv.org/abs/2609.29837 ; https://developer.nvidia.com/blog/how-krafton-built-pubg-ally-a-co-playable-character-powered-by-nvidia-ace/ |
| 9 | **inZOI, Smart Zoi** (Krafton, 2025) | les habitants planifient et agissent | Minitron 0,5B local (~1 Go de mémoire vidéo) | — | option « expérimentale » ; petit modèle = plus d'erreurs (PC Gamer) | Steam 79 % de 14 632 avis ; « ressemble à une IA de PNJ ordinaire » | https://store.steampowered.com/app/2456740/ |
| 10 | **Where Winds Meet** (NetEase, 11/2025, coop et JcJ) | beaucoup de PNJ discutent en texte et en voix | non publiées | non trouvé | **des joueurs valident des quêtes en écrivant des actions entre parenthèses** (« (je te donne le chat) ») ou en répétant les mots du PNJ | Steam 86 % de 65 048 avis ; Kotaku : PNJ « sans vie » | https://kotaku.com/where-winds-meet-ai-npc-llm-chatgpt-steam-2000650074 ; https://www.gamesradar.com/games/action-rpg/where-winds-meet-players-find-a-way-to-skip-side-quests-by-manipulating-the-mmos-ai-chatbot-npcs-into-just-giving-over-the-goods-instead |
| 11 | **Justice Online Mobile** (NetEase, 2023) | dialogue libre écrit ou vocal | modèle maison (selon une source) | non trouvé | non décrits | avis sur l'IA : non trouvé | https://technode.com/2023/02/17/netease-announces-use-of-chatgpt-like-tech-in-new-mobile-game/ |
| 12 | **Suck Up!** (Proxima, Steam 10/2025) | convaincre des PNJ à la voix de vous laisser entrer | ChatGPT, en ligne | non trouvé | l'IA refuse certaines demandes (avis) | Steam **62 % de 228 avis** ; reproche : trop facile, « je n'ai JAMAIS échoué » | https://store.steampowered.com/app/2726370/Suck_Up/ |
| 13 | **Vaudeville** (Bumblebee, 2023-2025) | enquête : interroger des PNJ à l'écrit ou au micro | Inworld en ligne, puis version **hors ligne** | « facture substantielle » d'Inworld dès le 1er mois ; voix en ligne abandonnées, trop chères | **pannes du service**, dont une pendant la vidéo d'un grand streamer | Steam **47 % de 287 avis** | https://www.gamedeveloper.com/design/vaudeville-pre-mortem |
| 14 | **Dead Meat** (Meaning Machine, prévu 2026) | interroger un suspect avec ses propres mots | NVIDIA ACE local | — | — | pas encore sorti | https://www.techradar.com/tech-events/nvidia-has-finally-done-the-one-ai-thing-ive-been-dreading-and-pc-gaming-might-never-be-the-same |
| 15 | **Whispers from the Star** (Anuttacon, 08/2025) | un personnage, conversation vocale libre | non publié, en ligne, compte obligatoire | non trouvé | filtres contre le contenu explicite | Steam **80 % de 1 666 avis** ; **premier reproche : la collecte de données vocales** | https://store.steampowered.com/app/3730100/ |
| 16 | **Stellar Cafe** (AstroBeam, 12/2025, VR) | tout à la voix | voix Inworld, en ligne | — | « très bien jusqu'à ce que les garde-fous se voient » | UploadVR 3,5/5 ; reproche : phrases répétées | https://www.uploadvr.com/stellar-cafe-review/ |
| 17 | **Covert Protocol** (NVIDIA et Inworld, démo 2024) | détective, objectifs selon les conversations | Inworld ; Riva ; Audio2Face | « faible latence » sans chiffre (vendeur) | — | démo seulement | https://www.nvidia.com/en-eu/geforce/news/nvidia-ace-gdc-gtc-2024-ai-character-game-and-app-demo-videos/ |
| 18 | **Mecha BREAK, Martel** (démo 2024, jeu 2025) | mécanicien PNJ qui conseille à la voix | Minitron 4B local | ~300 ms annoncés | un seul PNJ | présence dans le jeu sorti non confirmée ; Steam 71 % | https://tomshardware.com/tech-industry/artificial-intelligence/nvidias-first-ai-npc-debuts-in-mecha-break-minitron-4b-model-only-requires-2gb-of-vram |
| 19 | **Roblox, Text Generation API** (2025, serveurs multijoueurs) | PNJ qui répondent par écrit | modèle libre amélioré par Roblox | entrée 5 000 jetons, sortie 1 000, 20 messages d'historique par joueur | toute entrée et sortie modérée ; **conseil officiel : ne montrer la réponse qu'au joueur qui parle** ; anglais seulement | crainte : « quelqu'un trouvera toujours une parade » | https://create.roblox.com/docs/characters/generate-text ; https://devforum.roblox.com/t/beta-introducing-text-generation-api/3556520 |
| 20 | **Friends & Fables** (2023, Discord puis web) | maître du jeu IA pour 6 joueurs | non publiées | abonnement | non trouvé | écho : les micros reprennent la voix du bot | https://fables.gg/ |

### 2.2 Le multijoueur (notre cas)

- **Aucun jeu publié n'a été trouvé où un PNJ IA tient une vraie conversation de groupe avec plusieurs joueurs humains.** Les cas proches : Vador dans une escouade, PUBG Ally avec un seul humain, Where Winds Meet (une conversation par joueur), Friends & Fables (maître du jeu pour 6).
- Roblox conseille de ne répondre qu'au joueur qui parle ; un mod multijoueur de Terraria fait une conversation séparée par joueur (https://steamcommunity.com/workshop/filedetails/?id=3525226872).
- **Pour nous** : un PNJ parle à **un seul joueur à la fois** ; les joueurs proches entendent, comme notre voix de proximité (`GAME_DESIGN.md` §11 : la police entend les bandits) ; la file d'attente est sur le serveur (fiche IA7).

### 2.3 Les leçons retenues

1. **La vitesse compte plus que l'intelligence** pour la parole (PUBG Ally, n° 8) → réflexion coupée, réponses courtes, voix dès la première phrase, petit mot d'attente (§4).
2. **Le code fait agir, l'IA fait parler** (PUBG Ally, Ubisoft Teammates) → l'IA choisit les mots ; les actes viennent des règles (fiche, principe commun et IA8).
3. **Les joueurs cassent le personnage dans la première heure** (Vador, Where Winds Meet) → **aucune récompense ni aucun changement d'état ne dépend de ce que le joueur dit** ; le serveur vérifie les faits, jamais une phrase comme « (je te donne l'argent) ».
4. **Des filtres en plusieurs couches, avant la voix, écrits pour le français** (Epic, PUBG Ally ; Roblox et Fortnite ne parlent qu'anglais) → filtre français (argot, verlan, variantes d'orthographe) et 50 essais de provocation (fiche IA18).
5. **Un PNJ parle à une personne à la fois** (Roblox) → fiche IA7.
6. **Le coût se compte par partie** : PUBG Ally paie 1,11 à 1,98 $ par partie pour un seul coéquipier avec Claude Haiku 4.5 ; Smallville a coûté « des milliers de dollars » en appelant le modèle à chaque pas → n'appeler le modèle **que sur des événements**, un seul appel par réplique, consigne en cache (§7.4).
7. **Trop parler gêne** (PUBG Ally parle pendant les combats ; Stellar Cafe répète ses phrases ; 130 joueurs : plus de charge mentale avec un PNJ IA qu'avec des choix écrits, https://arxiv.org/abs/2604.10107) → silence des PNJ et du directeur pendant les poursuites et les fusillades ; jamais « reçu » sans acte réel (fiche IA15, IA7).
8. **Un service en ligne coûte cher et peut tomber en panne** (Vaudeville) → répliques écrites d'avance et mode secours (fiche IA4, IA5), plafonds (fiche IA3).
9. **La vie privée fait la note** (Whispers from the Star ; Epic ne garde les transcriptions qu'en cas de signalement) → aucune voix gardée, aucune phrase gardée hors des essais, aucune question personnelle posée par un PNJ (fiche IA19).

### 2.4 Les études chiffrées

| Étude | Chiffres | Source |
| --- | --- | --- |
| **PUBG Ally** (Krafton, 09/2026) : 1 046 adultes, 38 956 sessions | 1,6 s (local) contre 3,4 s (en ligne) par échange ; **les joueurs parlent 1,23 à 1,38 fois par minute** ; à l'aveugle (154 joueurs) : 69,5 % préfèrent le local quand le nuage est lent, mais à vitesse égale le nuage gagne 52,4 % contre 31,1 % ; coût par partie : voir n° 8 | https://arxiv.org/html/2609.29837 |
| Generative Agents (Smallville, 2023) | 25 agents, 2 jours de jeu : « des milliers de dollars » ; perception à chaque pas de temps | https://ar5iv.labs.arxiv.org/html/2304.03442 |
| Lyfe Agents (2023) | ~0,5 $ par agent et par heure ; 10 à 100 fois moins cher en appelant moins le modèle | https://arxiv.org/html/2310.02172v1 |
| Affordable Generative Agents (2024) | 25 agents : 25,4 millions de jetons ramenés à 10,9 millions | https://arxiv.org/html/2402.02053v2 |
| Charge mentale des PNJ IA (2026, 130 joueurs) | plus de charge mentale, pas de meilleure expérience globale, moins de confiance qu'avec des choix écrits | https://arxiv.org/abs/2604.10107 |
| Appels au modèle par heure de jeu, jetons par réplique | **non trouvé** (seuls repères : Roblox et PUBG Ally) | — |

## 3. Le directeur de partie et la modération

### 3.1 Les directeurs

| Directeur | Comment ça marche | Chiffres publiés | Source |
| --- | --- | --- | --- |
| **Left 4 Dead** (Valve, 2008) | une « intensité » par joueur, qui monte avec les dégâts reçus et les ennemis tués près de lui, redescend avec le temps mais **pas pendant une attaque** ; on suit la plus haute ; cycle montée → pic → fin du pic → détente | **pic maintenu 3 à 5 s** ; **détente 30 à 45 s** (pas de horde ni d'ennemi spécial) ; hordes toutes les **90 à 180 s** (difficulté normale). Non publiés : seuil du pic, vitesse de baisse, fréquence du calcul | Booth, « The AI Systems of Left 4 Dead », AIIDE 2009 : https://cdn.fastly.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf |
| **RimWorld** (Ludeon) | trois « conteurs » choisissent les événements selon la richesse, le nombre de colons, les morts récentes et le temps depuis le dernier gros événement | adaptation de la difficulté aux succès et aux pertes ; chiffres par difficulté dans le wiki | https://rimworldwiki.com/wiki/AI_Storytellers |
| **Directeurs à base de modèle de langue** (recherche) | Dramamancer : un module écrit, **un second vérifie** les conditions écrites par l'auteur ; SBGames 2024 : le modèle rend un JSON de difficulté **vérifié avant d'être appliqué** | aucun chiffre ; **aucun directeur IA en production trouvé** | https://www.alphaxiv.org/abs/2601.18785.md ; https://sol.sbc.org.br/index.php/sbgames_estendido/article/view/32000 |

**Retenu** (fiche IA15) : le **quand** vient d'une règle chiffrée comme Left 4 Dead (une intensité par joueur, calculée par le serveur : police proche, tirs, dégâts, palier de chaleur ; des répits garantis, chiffres de départ de Left 4 Dead dans un CSV) ; Claude écrit **les mots** (annonce de la radio de la ville sur un fait déjà signalé, conseil à un joueur perdu), en choisissant le genre d'annonce dans une **liste fermée** ; le serveur vérifie le JSON ; la partie continue sans Claude. Les événements et la densité des civils restent des règles (question Q3 : l'option B laisserait Claude choisir parmi des événements permis). Le directeur est appelé au début de chaque phase, **au plus une fois toutes les 90 s** (l'intervalle le plus court entre deux hordes) ; il se tait pendant un pic.

### 3.2 La modération par IA

| Qui | Ce qu'il fait | Chiffres publiés | Avis | Source |
| --- | --- | --- | --- | --- |
| **ToxMod dans Call of Duty** (depuis 08/2023) | détecte en temps réel, mais l'IA **ne fait que signaler : Activision décide** ; sanction : coupure du chat vocal | plus de 2 millions de comptes sanctionnés ; −43 % d'exposition au chat vocal perturbateur, −67 % de récidive (10/2024, selon Activision) | colère au lancement, peur des sanctions injustes | https://support.activision.com/fi/articles/call-of-duty-voice-chat-moderation ; https://www.callofduty.com/blog/2024/10/call-of-duty-anti-toxicity-progress-report-black-ops-6-moderation-results |
| **Roblox** | un modèle détecte, un second choisit la suite (avertissements de plus en plus forts) | 50 ms de calcul par seconde de voix ; −15,3 % de signalements graves ; version 3 : 61 % des infractions trouvées pour 1 % de fausses alertes | plaintes pour bannissements « hallucinés » sans motif | https://about.roblox.com/newsroom/2024/07/deploying-ml-for-voice-safety ; https://devforum.roblox.com/t/voice-chat-moderation-ai-frequently-hallucinates-resulting-in-a-false-ban/4259384 |
| **GGWP** | surtout le texte ; sanctions automatiques annulables par un humain | −35,6 % de messages offensants par partie (Predecessor, chiffres du vendeur et du studio) | « la plupart de la communauté est contente » (studio) | https://gamesbeat.com/how-ggwp-helped-omeda-studios-curb-toxicity-in-predecessor-case-study/ |

**Retenu** (fiche IA17, si le créateur la veut) : des sanctions **graduées** (avertir, puis couper la parole aux PNJ), **toujours avec le motif affiché**, et **jamais de bannissement par l'IA** : un humain décide.

## 4. Combien de temps un joueur accepte d'attendre la réponse d'un PNJ

### 4.1 Les repères

| Repère | Chiffre | Source |
| --- | --- | --- |
| Écart entre deux tours de parole humains (10 langues) | **208 ms** en moyenne ; préparer une phrase prend plus de 600 ms, donc on prépare sa réponse avant la fin de l'autre | Stivers et al. 2009, PNAS : https://pmc.ncbi.nlm.nih.gov/articles/PMC2705608/ ; Levinson et Torreira 2015 : https://www.frontiersin.org/articles/10.3389/fpsyg.2015.00731/pdf |
| Retard de la voix entre deux personnes (téléphone, voix en jeu) | **< 150 ms** : transparent ; **400 ms** : à ne pas dépasser | ITU-T G.114 (05/2003) : https://www.cs.columbia.edu/%7Eandreaf/new/documents/other/T-REC-G.114-200305.pdf |
| Agents vocaux du commerce | objectif **800 ms** de la fin de la phrase au premier son (Daily/Pipecat) ; au-delà, la pause paraît peu naturelle | https://www.daily.co/blog/the-worlds-fastest-voice-bot/ |
| Ancien mode vocal de ChatGPT (voix → texte → modèle → voix, comme nous) | **2,8 s** (GPT-3.5) à **5,4 s** (GPT-4) | annonce GPT-4o (mai 2024), reprise par https://www.lemondeinformatique.fr/actualites/lire-avec-gpt-4o-openai-ouvre-les-vannes-du-multimodal-93713.html |
| Étude sur 54 personnes face à des personnages virtuels (1,5 / 4 / 6,5 s d'attente) | **au-delà de 4 s, l'expérience se dégrade** ; 40 sur 54 refusent le plus lent ; un **geste de réflexion + une petite phrase** améliore la note à 4 et 6,5 s, une icône d'attente non ; 35 sur 54 préfèrent le geste | https://arxiv.org/html/2507.22352v1 |
| Mantella (mod Skyrim) | **3 à 5 s** chez un joueur ; 10 à 15 s dans certaines vidéos ; réponses limitées à 2 à 4 phrases | https://www.roadtovr.com/chatgpt-skyrim-vr-ai-mod/ ; https://nexusmods.com/skyrimspecialedition/mods/98631?tab=posts |
| Simulateur d'interrogatoire en réalité virtuelle (GPT-4 Turbo) | **6,9 s** par cycle ; réalisme gêné | https://arxiv.org/html/2507.10469v1 |
| NVIDIA ACE dans Mecha BREAK (petit modèle local) | ~300 ms annoncés (sources secondaires) | https://www.techspot.com/community/topics/nvidia-ai-npcs-to-debut-in-a-mech-fighting-game-next-year.287571 |

Aucune étude propre aux jeux vidéo ne donne de seuil en secondes (non trouvé).

### 4.2 Notre budget, poste par poste (calcul, à mesurer)

| Poste | Budget | D'où vient le chiffre |
| --- | --- | --- |
| Fin du tour du joueur | 0 ms : il lâche la touche « parler » (pas d'attente de silence) | la détection de silence pèse environ 30 % de l'attente dans un cas signalé chez LiveKit : https://community.livekit.io/t/eot-value-leads-to-around-30-of-e2e-latency-tried-reducing-min-max-endpointint-in-turn-delay-plugin-but-no-luck/1450 |
| Geste « réfléchit » + petit mot enregistré (« Hmm… ») | commence à 0 ms | étude des 54 personnes ci-dessus |
| Voix du joueur jusqu'au serveur | ~50 ms | calcul ; G.114 |
| Voix vers texte (Parakeet, 5 s de parole, processeur de bureau) | 150 à 300 ms | calcul, avec la vitesse annoncée (§5.1) |
| API jusqu'au premier jeton | Haiku ~0,8 à 0,9 s ; Sonnet ~1,3 à 1,7 s | repères : Haiku 4.5 sans réflexion 0,82 s, Sonnet 5 sans réflexion 1,33 s (https://artificialanalysis.ai/models/claude-4-5-haiku/providers, https://artificialanalysis.ai/models/claude-sonnet-5-non-reasoning/providers) ; médianes du trafic réel : Haiku 5.5 0,85 s, Sonnet 5.5 1,71 s (ZenMux, §6.4) ; **Haiku 5.5 et Sonnet 5.5 sans réflexion : jamais mesurés** |
| Première phrase entière (~20 jetons) | 100 à 250 ms | calcul, débits du §6.4 |
| Texte vers voix jusqu'au premier son (Pocket TTS, processeur) | ~200 ms | https://kyutai-labs.github.io/pocket-tts |
| Voix du PNJ jusqu'aux joueurs proches | 50 à 100 ms | calcul |
| Modération de la phrase du joueur | 0 ms dans l'attente | elle tourne **en même temps** que la réponse et ne sanctionne qu'après (fiche IA17) ; le filtre de mots de la réponse est local et quasi immédiat (fiche IA18) |
| **Total jusqu'au premier mot du PNJ** | **≈ 1,4 à 1,9 s avec Haiku ; ≈ 1,9 à 2,7 s avec Sonnet** | calcul ; à comparer : 0,2 s entre humains, 0,8 s pour les agents vocaux, 3 à 5 s pour Mantella, gêne au-delà de 4 s |

**Ce qu'on retient** :
- **But : le premier mot du PNJ vers 2 s avec Haiku, 3 s au plus avec Sonnet, et jamais plus de 4 s.** Au-delà de 4 s, le PNJ dit une réplique écrite d'avance (fiche IA4) : c'est le seuil de l'étude des 54 personnes.
- Dès que le joueur a fini, le PNJ fait le geste et dit le petit mot d'attente (fiche IA20).
- **La réflexion du modèle doit être coupée** pour parler : avec réflexion, même à l'effort `low`, le premier jeton arrive en 8,7 s (Haiku 5.5), 3,3 s (Sonnet 5.5), 6,2 s (Opus 5.5) d'après Artificial Analysis (§6.4). D'où le réglage de l'aiguilleur (fiche IA23) : Haiku 5.5 réflexion coupée, Sonnet 5.5 `between_tools`.
- Le seul poste incertain est le temps de l'API sans réflexion : c'est la première chose que mesure la mesure réelle (fiche IA22).

## 5. Voix vers texte et texte vers voix, en local

Tous les chiffres de cette section viennent de la recherche du 06/11 ; chaque ligne a sa source.

### 5.1 Voix vers texte (STT)

| Outil | Licence | Erreurs en français (WER, plus bas = mieux) | Sur processeur seul | En continu | Source |
| --- | --- | --- | --- | --- | --- |
| **NVIDIA Parakeet TDT 0.6B v3** | CC-BY-4.0 (usage commercial permis) | **5,15 %** (FLEURS), 4,97 % (MLS) | ONNX int8 : 17 à 30 fois plus vite que le temps réel annoncé (i7) ; mesure indépendante sur 2 cœurs : 3 fois plus vite (≈ 1,6 s pour 5 s de parole, calcul) | par tranches de 2 s | https://huggingface.co/nvidia/parakeet-tdt-0.6b-v3 ; https://github.com/groxaxo/parakeet-tdt-0.6b-v3-fastapi-openai |
| Whisper small / medium / large-v3 (whisper.cpp, faster-whisper) | MIT | 14,2 % / 10,0 % / 5,6 % (FLEURS) | small int8 : 13 min d'audio en 1 min 42 s (i7-12700K, 8 fils) | non natif | https://huggingface.co/eustlb/distil-large-v3-fr/blob/main/README.md ; https://github.com/SYSTRAN/faster-whisper |
| Vosk `fr-0.22` | Apache-2.0 | 14,7 % (Common Voice), 11,6 % (MLS) | oui (fait pour) | **oui** | https://alphacephei.com/vosk/models |
| Kyutai STT `stt-1b-en_fr` | MIT / CC-BY-4.0 | non publié | non documenté | **oui**, fin de phrase détectée | https://huggingface.co/kyutai/stt-1b-en_fr |
| Mistral Voxtral Mini 4B Realtime | Apache-2.0 | 6,42 % | non (carte de 16 Go) | oui | https://huggingface.co/mistralai/Voxtral-Mini-4B-Realtime-2602 |
| Moonshine | MIT | **pas de français** | — | — | https://github.com/moonshine-ai/moonshine |

**Choix : Parakeet TDT 0.6B v3**, sur le processeur de la machine du serveur : le meilleur français trouvé sans carte graphique, licence qui permet le commerce (en citant l'auteur, CC-BY-4.0). Repli : Vosk `fr-0.22` (en continu, mais deux à trois fois plus d'erreurs). **Tout reste sur la machine du serveur** (rien n'est livré aux joueurs) : la mesure de la fiche IA21 donne le nombre de cœurs qu'il faut pour 15 joueurs, chiffre qui entre dans le choix du serveur loué (décision du créateur, `GAME_DESIGN.md` §16).

### 5.2 Texte vers voix (TTS)

| Outil | Licence | Voix françaises | Sur processeur seul | En continu | Source |
| --- | --- | --- | --- | --- | --- |
| **Kyutai Pocket TTS** | code MIT ; modèle CC-BY-4.0 (accès après acceptation des conditions sur Hugging Face) ; interdit d'imiter une voix sans accord | `estelle`, plus des voix créées depuis un court enregistrement | **~200 ms au premier son** ; 2,3 à 2,5 fois plus vite que le temps réel sur 4 cœurs x86 | **oui** | https://huggingface.co/kyutai/pocket-tts ; https://kyutai-labs.github.io/pocket-tts |
| **Piper, voix `fr_FR-mls-medium`** | voix : données CC-BY-4.0, entraînée de zéro ; code actuel GPL-3.0 (avec espeak-ng) | **125 voix** dans un seul modèle | rapide (pas de mesure fiable trouvée) | non documenté | https://huggingface.co/rhasspy/piper-voices/raw/main/fr/fr_FR/mls/medium/MODEL_CARD ; https://github.com/OHF-Voice/piper1-gpl |
| Supertonic 3 | code MIT ; modèle OpenRAIL-M | français (31 langues) | le plus rapide mesuré : 196 caractères en 1,8 s sur 4 cœurs | non mentionné | https://huggingface.co/Supertone/supertonic-3 |
| Kokoro-82M | Apache-2.0 | une seule voix (`ff_siwis`), jugée faible | 196 caractères en 5,5 s sur 4 cœurs | par morceaux | https://huggingface.co/hexgrad/Kokoro-82M |
| Autres voix Piper françaises (siwis, upmc, gilles, mls_1840, tom) | dérivées de voix « recherche seulement » ou non commerciales, ou AGPL | — | — | — | cartes des voix sur https://huggingface.co/rhasspy/piper-voices |
| XTTS-v2, F5-TTS, Fish/OpenAudio | **non commerciaux** | — | — | — | https://huggingface.co/coqui/XTTS-v2 ; https://github.com/SWivid/F5-TTS ; https://huggingface.co/fishaudio/openaudio-s1-mini |
| ElevenLabs Flash v2.5 | service payant en ligne (compte, dépense) | oui | ~75 ms hors réseau | oui | https://elevenlabs.io/docs/models |

**Choix** (question Q4 de la fiche) : **Pocket TTS** pour les voix principales (gérants, guichetiers, central, témoins : vite, beau, en continu) et **Piper `mls`** et ses 125 voix pour la foule (variété). Les voix de Pocket TTS viennent **seulement de voix publiées pour la synthèse** : `estelle`, et les voix données au domaine public pour cet usage par la collection de Kyutai (`voice-donations`, CC0 : https://huggingface.co/kyutai/tts-voices) ; jamais la voix d'une personne connue ni l'enregistrement d'une personne qu'on pourrait reconnaître (`GAME_DESIGN.md` §13 : aucune personne réelle ; la licence de Pocket TTS interdit d'imiter une voix sans accord). Les deux tournent sur la machine du serveur : rien n'est livré aux joueurs. Le modèle de Pocket TTS ne se télécharge qu'après acceptation de ses conditions sur Hugging Face : c'est le créateur qui le fait avec son compte, aucune session ne crée de compte. Licences CC-BY-4.0 (Parakeet, Pocket TTS, données de Piper `mls`) : l'auteur est cité dans `Docs/Licences/LISTE.md` et dans les crédits du jeu.

### 5.3 Ce qu'Unreal et Fab proposent (écarté, ou plus tard)

- Plugin **TextToSpeech** du moteur : expérimental, anglais seulement (Flite), interdit sur un serveur (`TargetDenyList: Server`) (§8.2).
- Plugins Fab **Runtime Speech Recognizer** et **Runtime Text To Speech** : 133,58 € chacun affichés (https://www.fab.com/listings/00ffc308-d7f9-4142-ac4c-4aeaa75ab54b, https://www.fab.com/listings/0dab646f-73b4-46d9-bb7e-8e6c12bdd808) ; ils utilisent Whisper (moins bon en français que Parakeet à taille égale) et Piper ou Kokoro (voix françaises aux licences ci-dessus). Non retenus : la solution du relais est gratuite (règle du créateur : payer le moins possible) ; ils restent la 3e proposition, payante, de la liste des demandes d'assets, en dernier recours. Le service payant ElevenLabs est écarté pour la même raison.
- **Convai, Inworld, NVIDIA ACE** : services ou briques à eux (abonnement, ou modèle de langue imposé, ou reconnaissance vocale anglaise) ; la demande du créateur est l'API Claude. Non retenus.

### 5.4 La voix du joueur jusqu'au jeu

- Capter le micro **seulement pendant l'appui** sur la touche « parler » est faisable, indépendamment de la voix entre joueurs : `IVoiceCapture` ou `UAudioCapture` (§8.2). La voix entre joueurs garde son propre « appuyer pour parler » (`AGameSession::bRequiresPushToTalk`, `APlayerController::StartTalking` : `Source/Runtime/Engine/Classes/GameFramework/GameSession.h` l.49, `PlayerController.h` l.904-914). Deux captures du même micro en même temps (voix entre joueurs et touche « parler ») : non vérifié, essai de la fiche IA11.
- Avec EOS Voice en version 1, le SDK donne le son brut du joueur avant l'envoi (`EOS_RTCAudio_AddNotifyAudioBeforeSend`, `Source/ThirdParty/EOSSDK/SDK/Include/eos_rtc_audio.h` l.222) : une seule capture pourrait servir aux deux.
- **Débit** : la voix compressée en Opus demande 16 à 20 kbit/s pour une parole en bande élargie (16 kHz) (RFC 6716, §2.1.1 : https://www.rfc-editor.org/rfc/rfc6716), soit 2 à 2,5 ko par seconde de parole : négligeable pour le réseau du jeu.

### 5.5 Portée de la voix et durée d'une phrase

| Repère | Chiffre | Source |
| --- | --- | --- |
| GTA RP (FiveM, pma-voice) | chuchoter **3 m**, normal **7 m**, crier **15 m** | https://raw.githubusercontent.com/AvarianKnight/pma-voice/main/shared.lua |
| Vivox, SDK Unreal (valeurs par défaut) | audible 2 700 unités (≈ 27 m), pleine voix 90 unités (≈ 0,9 m) | https://docs.unity.com/en-us/vivox-unreal/reference-manual/unreal/class_channel3_d_properties |
| DayZ | la voix se coupe à 80 m | https://forums.dayz.com/topic/7954-voice-text-communication |
| Débit de parole en français | ~344 syllabes par minute en conversation ; ~140 mots par minute (calculateur en ligne, sans étude) | https://scilit.com/publications/2ca785318e17c04d3fb10df54ffce0af ; https://www.omnicalculator.com/fr/vie-quotidienne/calculateur-mots-par-minute |

**Retenu** :
- **Parler à un PNJ** : on le regarde à **7 m** au plus (voix normale de pma-voice) ; **les joueurs à 7 m** voient les sous-titres ; la voix du PNJ s'entend en 3D jusqu'à **15 m** (voix forte de pma-voice), en baissant avec la distance.
- **Un tour de parole dure 15 s au plus** : environ 35 mots à 140 mots par minute (calcul), soit à peu près les 200 caractères de la ligne de texte.

## 6. Ce que l'API Claude offre et coûte (documentation officielle lue le 06/11, aucun appel)

### 6.1 Prix (dollars par million de jetons)

Source : https://platform.claude.com/docs/en/about-claude/pricing (« All prices are in USD »).

| Modèle | Entrée | Sortie | Lecture du cache | Écriture du cache (5 min) | En lot (entrée / sortie) |
| --- | --- | --- | --- | --- | --- |
| `claude-opus-5-5` | 4 | 20 | 0,20 | 5 | 2 / 10 |
| `claude-sonnet-5-5` | 2 | 10 | **0,10** | 2,50 | 1 / 5 |
| `claude-haiku-5-5` (invite ≤ 100 000 jetons) | 0,10 | 0,50 | 0,01 | 0,125 | 0,05 / 0,25 |
| `claude-haiku-5-5` (invite > 100 000 jetons) | 0,50 | 2,50 | 0,05 | 0,625 | 0,25 / 1,25 |

- La skill `claude-api` (en cache au 06/10) donnait 0,20 $ pour la lecture du cache de Sonnet 5.5 ; la page des prix du 06/11 dit **0,10 $** : c'est elle qui compte.
- **La réflexion est facturée comme de la sortie**, même quand son texte n'est pas renvoyé (https://platform.claude.com/docs/en/build-with-claude/thinking) ; elle se lit dans `usage.output_tokens_details.thinking_tokens`.
- Une requête avec des outils ou une sortie structurée ajoute une petite consigne (286 jetons avec des outils, page des prix).
- Le découpage en jetons des modèles récents produit environ 30 % de jetons de plus pour le même texte qu'avant la génération 4.7 (page des prix).

### 6.2 Les outils de l'API utiles au jeu

| Outil | Ce qu'il apporte | Source |
| --- | --- | --- |
| **Mise en cache** | La consigne fixe (règles, rôles, format) est lue à 5 % (Opus, Sonnet) ou 10 % (Haiku) du prix. Au moins **512 jetons** pour les trois modèles. Durée 5 min, remise à zéro gratuite à chaque lecture : avec des joueurs qui parlent plus d'une fois toutes les 5 min, le cache reste chaud. Les lectures du cache **ne comptent pas** dans les limites de débit | https://platform.claude.com/docs/en/build-with-claude/prompt-caching |
| **Lots** (« batches ») | Moitié prix, mais réponse en différé (pas pour le temps réel) : pour les répliques écrites d'avance (IA5) | page des prix |
| **Réponse en continu** (« streaming ») | La première phrase arrive avant la fin : la voix du PNJ commence plus tôt | skill `claude-api` |
| **Sorties structurées** | La réponse suit un schéma JSON (réplique, geste, intention) : le serveur la lit sans erreur. Le premier appel avec un nouveau schéma est plus lent (compilation, durée non chiffrée), puis le schéma reste prêt 24 h | https://platform.claude.com/docs/en/build-with-claude/structured-outputs |
| **Effort** | `low` : réfléchir le moins possible ; conseillé pour la discussion et les gros volumes. Aucun nombre de jetons de réflexion n'est publié pour `low` | https://platform.claude.com/docs/en/build-with-claude/effort |
| **Réflexion coupée** | Haiku 5.5 : `thinking: {type: "disabled"}` (effort `high` ou moins). Sonnet 5.5 : `between_tools` (effort `high` ou moins). **Opus 5.5 : impossible**, à tous les efforts. Mise en garde de la documentation : sans réflexion, Haiku 5.5 peut oublier un appel d'outil quand on lui demande aussi du JSON → nos requêtes Haiku n'ont pas d'outils, seulement une sortie structurée | https://platform.claude.com/docs/en/build-with-claude/thinking ; https://platform.claude.com/docs/en/build-with-claude/effort |
| **Repli en cas de refus** | Opus 5.5 et Sonnet 5.5 : `fallbacks: "default"` (bêta) ; **Haiku 5.5 : aucun repli** | https://platform.claude.com/docs/en/build-with-claude/refusals-and-fallback |

### 6.3 Limites, plafonds et refus

- **Paliers** (https://platform.claude.com/docs/en/api/rate-limits) : les anciens « Tier 1 à 4 » n'existent plus. Après le palier « Evaluation » viennent **Start** (plafond 500 $ par mois ; 4 000 requêtes, 2 000 000 jetons d'entrée et 400 000 de sortie par minute, pour chaque modèle), Build (1 000 $) et Scale. On monte de palier tout seul ; **aucun achat n'est nécessaire** (https://support.claude.com/en/articles/10366389). Une organisation neuve peut commencer au palier **« Evaluation »**, aux limites « en dessous des limites standard », **non publiées** : elles se lisent sur la page « Rate limits » de la console (https://platform.claude.com/usage/limits) et dans les en-têtes de chaque réponse (`anthropic-ratelimit-requests-limit`, `anthropic-ratelimit-input-tokens-limit`…), que le relais note au journal. Notre pire cas fait environ 30 requêtes par minute (§7.2) ; la mesure réelle (fiche IA22) vérifie qu'il passe au palier du créateur. La page prévient aussi des « limites d'accélération » si l'usage monte d'un coup : la mesure réelle monte donc par paliers.
- **Ton propre plafond** : console, page Billing (https://platform.claude.com/settings/billing), partie « Spend limits » → « Adjust limit ». Au plafond : erreur 400 « You have reached your specified API usage limits ».
- **Refus** : réponse normale (HTTP 200) avec `stop_reason: "refusal"`, parfois en plein flux (la partie déjà reçue est à jeter). Il compte dans les limites de débit.
- **Facturation** : crédits payés d'avance, en dollars, **valables 1 an**, non remboursables (https://support.claude.com/en/articles/8977456-how-do-i-pay-for-my-api-usage). La taxe dépend de l'adresse de facturation (https://support.claude.com/en/articles/12997130-understanding-your-billing-address-and-tax-calculation) ; la page d'aide sur le calcul de la TVA était introuvable (erreur 404) le 06/11 : le calcul du §7 donne donc les deux cas, avec et sans 20 % de TVA.
- **Taux de change** : 1 € = **1,1165 $** (taux de référence de la BCE du 06/11/2026, https://www.ecb.europa.eu/stats/policy_and_exchange_rates/euro_reference_exchange_rates/html/eurofxref-graph-usd.en.html). 250 € ≈ **279 $** ; si 20 % de TVA est compris dans les 250 € : ≈ 233 $ de crédits.

### 6.4 La vitesse mesurée des trois modèles

| Mesure | Haiku 5.5 | Sonnet 5.5 | Opus 5.5 | Source |
| --- | --- | --- | --- | --- |
| Rapidité selon Anthropic | « Fastest » | « Fast » | « Moderate » | https://platform.claude.com/docs/en/about-claude/models/overview |
| Premier jeton, effort `low`, réflexion comprise (moyenne de 5 jours, tâches longues) | 8,72 s | 3,28 s | 6,17 s | Artificial Analysis, https://artificialanalysis.ai/models/comparisons/claude-haiku-5-5-low-vs-claude-sonnet-5-5-low et https://artificialanalysis.ai/models/comparisons/claude-opus-5-5-low-vs-claude-sonnet-5-5-low |
| Débit de sortie, effort `low` | 216 jetons/s | 134 jetons/s | 106 jetons/s | mêmes pages |
| Premier jeton médian sur trafic réel (effort inconnu) | 0,85 s | 1,71 s | 1,27 s | ZenMux, https://zenmux.ai/anthropic/claude-haiku-5.5 (et pages Sonnet, Opus) |
| Réflexion coupée (notre réglage) | non mesuré | non mesuré | impossible | — |

**Lecture** : les deux sources ne se recoupent pas (tâches longues avec réflexion chez Artificial Analysis ; trafic réel inconnu chez ZenMux). Personne n'a publié la vitesse d'une **courte réplique sans réflexion**, qui est notre cas. Seule une mesure maison le dira (IA22, question Q5 : 1 € au plus). Ce qui est sûr : Opus 5.5 réfléchit toujours un peu, ce qui allonge son attente ; Haiku 5.5 a le plus haut débit.

### 6.5 La politique d'utilisation d'Anthropic (règles techniques seulement)

Source : https://www.anthropic.com/legal/aup (version datée du 12/11/2026, lue le 06/11).
- Un assistant ou un agent grand public qui parle à des utilisateurs doit **dire qu'il est une IA**, au début de chaque session **ou** dans l'interface (sans devoir nommer Anthropic ni Claude). → IA18 : une ligne à chaque connexion.
- Faire croire à quelqu'un qu'il parle à un humain, ou imiter une vraie personne, est interdit, sauf fiction présentée clairement comme telle. → nos PNJ sont des personnages inventés d'un jeu, annoncés comme IA.
- Pas de règle sur la violence dans la fiction ou les jeux ; la règle la plus proche vise la violence graphique glorifiée (« graphic violence, gore »). → pas de gore (`GAME_DESIGN.md` §6).


## 7. Combien coûte une heure de jeu à 15, et combien d'heures tiennent les 250 €

### 7.1 La taille de chaque appel (hypothèses, remplacées par la mesure réelle)

Aucun jeu ne publie ses jetons par réplique (§2.4). Seuls repères : Roblox plafonne à 5 000 jetons d'entrée, 1 000 de sortie et 20 messages d'historique par joueur ; PUBG Ally travaille avec environ 5 000 jetons de contexte (§2.1, n° 19 et n° 8). Nos tailles viennent de notre conception (« hyp. ») ; la mesure réelle (fiche IA22) les remplacera, et le compteur de jetons de l'API (gratuit) mesure les consignes avant.

| Appel (type de l'aiguilleur, fiche IA23) | En cache | Frais | Sortie | Réflexion | D'où vient le chiffre |
| --- | --- | --- | --- | --- | --- |
| Réplique d'un PNJ (`REPLIQUE_COURTE`, `CONVERSATION`) | 2 500 (règles résumées, rôles, format, garde-fous, consigne ajoutée par l'API) | 900 : fiche du PNJ 150, ce qu'il sait 150, **4 derniers échanges ≈ 480** (phrase ≤ 200 caractères ≈ 67 jetons + réplique ≈ 56), phrase du joueur ≈ 67, balises ≈ 50 | 70 (réplique ≤ 168 caractères ≈ 56 + geste et intention) | 0 | hyp. ; ≈ 3 caractères par jeton en français (hyp.) ; 168 caractères : §9.2 ; au-dessus des 512 jetons nécessaires au cache (§6.2) |
| Question au central (`CENTRAL`, Haiku 5.5) | 2 500 | 900 | 70 | 0 | comme une réplique (hyp.) |
| Aide sur les règles (`AIDE`) | 4 000 (résumé de `GAME_DESIGN.md`) | 100 | 70 | 0 | hyp. |
| Résumé d'une conversation (`MEMOIRE`) | 1 500 | 600 | 40 | 0 | hyp. |
| Modération d'une phrase de joueur (`MODERATION`) | 1 500 | 100 | 20 | 0 | hyp. |
| Tour du directeur (`DIRECTEUR`, Sonnet 5.5, effort `low`) | 3 000 | 1 000 | 200 | **300** (normal) à **2 000** (son plafond) | hyp. ; la documentation ne chiffre pas la réflexion (§6.2) |
| Répliques écrites d'avance (`LOT_REPLIQUES`, en lot, Haiku 5.5) | — | 2 000 | 400 | 1 000 | hyp. |
| Écritures du cache | 12 par heure pour chacune des 6 consignes | | | | pire cas : une toutes les 5 min (§6.2) |

### 7.2 Combien d'appels par heure

| Appel | Calme | **Normal** | Intense | D'où vient le chiffre |
| --- | --- | --- | --- | --- |
| Phrases de joueurs à des PNJ, par minute et par joueur | 0,25 | **0,65** | 1,3 | **PUBG Ally : 1,23 à 1,38 phrase par minute** à un coéquipier IA toujours présent (§2.4) = notre « intense » ; nos joueurs ne parlent à un PNJ que de temps en temps : « normal » en prend la moitié, « calme » le cinquième (hyp.) |
| → répliques par heure, 15 joueurs | 225 | **585** | 1 170 | calcul |
| Résumés de conversation | ¼ des répliques | | | 4 échanges par conversation (hyp.) |
| Questions au central | 60 par heure | | | 10 policiers humains au pire, 0,1 question par minute chacun (hyp.) |
| Aide sur les règles | 30 par heure | | | 2 questions par heure et par joueur (hyp.) |
| Modération | une par phrase de joueur | | | — |
| Tours du directeur | 40 par heure au plus | | | une fois toutes les 90 s au plus, l'intervalle le plus court entre deux hordes de Left 4 Dead (§3.1) |
| Cris, réactions, salutations, bavardage entre PNJ | **0** | | | répliques écrites d'avance, voix locale (fiche IA5, IA25) |
| Appels radio de la piste lus par le central | **0** | | | texte de la piste, voix locale (fiche IA14) |

### 7.3 Le choix automatique du modèle (décision du créateur, 06/11)

**Décision** (mot pour mot, transmise par la session d'origine) : « je pense qu'il faut que une ia soit choisite automatiquemnt, c'est a dire pour les petite ia meetre haiku et pour dautre sonnet ca serait bien un systeme qui chosiite automatiqument un model selon la complixité de levenment ». La fiche en fait l'élément IA23 (« l'aiguilleur ») : des règles écrites dans `Data/IA/Aiguillage.csv` (type d'événement → modèle, effort, réflexion, longueur, délai), sans IA pour choisir l'IA.

**D'où viennent les règles** :

| Règle | Source |
| --- | --- |
| Haiku 5.5 pour les répliques courtes, la modération, l'aide sur les règles, les résumés | Anthropic décrit Haiku 5.5 comme le modèle des gros volumes et des tâches où la vitesse compte (classement, extraction, aiguillage), « Fastest » (https://platform.claude.com/docs/en/about-claude/models/overview) ; plus haut débit mesuré, 216 jetons/s (§6.4) |
| Sonnet 5.5 pour les longues conversations (à partir du 4e échange) et pour 3 rôles (gérant, guichetier, témoin interrogé), et pour le directeur | « meilleur équilibre entre vitesse et intelligence », « Fast » (même page) ; le reste (central, aide, résumés, modération, répliques écrites d'avance) sur Haiku : c'est de l'extraction, du classement ou de courts textes, et la règle du créateur est de payer le moins possible |
| La vitesse d'abord pour la parole | PUBG Ally : 69,5 % des joueurs préfèrent le petit modèle rapide quand le gros est lent ; à vitesse égale, le gros gagne (52,4 % contre 31,1 %) (§2.4) |
| Effort `low` partout en direct, y compris le directeur (le moins cher qui garde sa réflexion) ; `medium` seulement pour les répliques écrites d'avance, en lot | page de l'effort : `low` conseillé pour la discussion et les gros volumes (https://platform.claude.com/docs/en/build-with-claude/effort) |
| Réactions et cris : aucun modèle, des répliques enregistrées | PUBG Ally confie les réflexes à du code et la parole au modèle (§2.1, n° 8) |
| Envoyer au grand modèle seulement ce qui est difficile | FrugalGPT (Chen, Zaharia, Zou, 2023) : une cascade de modèles égale le meilleur modèle avec jusqu'à 98 % de coût en moins sur leurs tâches (https://arxiv.org/abs/2305.05176) ; RouteLLM (LMSYS, 2024) : 95 % de la qualité de GPT-4 avec 26 % d'appels à GPT-4 sur MT Bench, et jusqu'à 85 % de coût en moins (https://lmsys.org/blog/2024-07-01-routellm, https://sky.cs.berkeley.edu/project/routellm/). Ces études apprennent leur aiguillage ; nous l'écrivons à la main, comme demandé, et le réglons d'après le journal |
| Une conversation passe de Haiku à Sonnet une seule fois, au 4e échange (hyp., réglable ; le plus tard qui laisse une vraie conversation aux PNJ « à rôle »), et y reste | pour que le PNJ garde le même ton jusqu'au bout ; et le cache est propre à chaque modèle (skill `claude-api`, « Prompt caching ») : aller et venir entre modèles multiplie les débuts à froid |

### 7.4 Le résultat

Formule, pour chaque appel : coût = jetons en cache × prix de lecture + jetons frais × prix d'entrée + (sortie + réflexion) × prix de sortie ; plus, par heure, 12 écritures de chaque consigne au prix d'écriture. Prix du §6.1 ; 1 € = 1,1165 $ ; 250 € = 279 $. Tous les appels du §7.2 sont comptés.

**Avec l'aiguilleur, 15 joueurs** (central, aide, résumés et modération sur Haiku ; la part des répliques de PNJ qui va à Sonnet dépend du jeu : combien de conversations dépassent 3 échanges, combien de PNJ « à rôle » ; **le réglage le moins cher vise environ 25 %** ; la mesure dira la vraie part) :

| Scénario | **25 % sur Sonnet (réglage le moins cher)** | 50 % | 75 % |
| --- | --- | --- | --- |
| Calme (225 répliques/h) | 0,67 $/h → 416 h | 0,82 $/h → 341 h | 0,96 $/h → 290 h |
| **Normal (585 répliques/h)** | **0,98 $/h → ≈ 285 h** (237 h avec TVA) | 1,36 $/h → 205 h | 1,74 $/h → 160 h |
| Intense (1 170 répliques/h) | 1,48 $/h → 188 h | 2,24 $/h → 124 h | 3,00 $/h → 93 h |

| Autres cas | Coût | Heures pour 250 € |
| --- | --- | --- |
| **Prototype à 4 joueurs** (2 policiers humains), normal, 25 % | 0,60 $/h | ≈ 465 h |
| Prototype à 8 joueurs (4 policiers humains), normal, 25 % | 0,74 $/h | ≈ 378 h |
| Normal, 50 %, si le directeur réfléchit jusqu'à son plafond (2 000 jetons) | 2,04 $/h | 137 h |
| **Fourchette haute** : intense, 75 % sur Sonnet, directeur à 2 000 | 3,68 $/h | 76 h |

**Pour comparer, un seul modèle pour tout** (15 joueurs, mêmes appels) :

| Modèle | Calme | Normal | Intense |
| --- | --- | --- | --- |
| Haiku 5.5 partout | 0,09 $/h → 3 170 h | 0,16 $/h → 1 710 h | 0,29 $/h → 980 h |
| Sonnet 5.5 partout | 1,75 $/h → 160 h | 3,09 $/h → 90 h | 5,28 $/h → 53 h |
| Opus 5.5 partout (non retenu) | 4,87 $/h → 57 h | 9,18 $/h → 30 h | 16,18 $/h → 17 h |

**Le plafond par joueur** (fiche IA3) borne le pire : sans plafond, un tricheur qui parle à un PNJ « à rôle » toutes les 3 s coûterait ≈ 3,30 $/h à lui seul (1 200 répliques sur Sonnet, calcul), et les 10 € du jour partiraient en un quart d'heure à 15 tricheurs. Avec **90 répliques par heure et par joueur au plus, dont 45 sur Sonnet** (au-dessus des 1,38 phrase par minute de PUBG Ally, soit 83 par heure), le total ne peut pas dépasser ≈ 3,4 $/h même si tout le monde parle sans arrêt (calcul : 15 × (45 répliques Sonnet + 45 Haiku) ≈ 1,96 $/h, plus le central, l'aide, la modération, les écritures du cache et le directeur à son plafond de réflexion ≈ 1,4 $/h).

**Cas pessimiste**, si chaque réplique demandait 3 appels de 5 000 jetons sans cache, comme un coéquipier à outils façon PUBG Ally (§2.4) : environ 10,9 $/h en normal (≈ 26 h pour 250 €). C'est pourquoi la conception fait **un seul appel par réplique, avec la consigne en cache** : PUBG Ally a mesuré 1,11 à 1,98 $ par partie pour un seul coéquipier avec Claude Haiku 4.5.

**Si l'IA écoutait tout le chat vocal de proximité** (option C de la question Q4, version 1 seulement) : le tri « cette phrase s'adresse-t-elle à un PNJ ? » par Haiku 5.5 coûterait ≈ 0,09 $/h (15 joueurs, 4 phrases par minute chacun, hyp.) ; la vraie charge est ailleurs : transcrire 15 micros sans arrêt sur le processeur du serveur (Parakeet : 0,45 à 0,9 fois la capacité d'un processeur de bureau, calcul avec la vitesse du §5.1), et la vie privée (premier reproche fait à Whispers from the Star, §2.1). Impossible au prototype : la voix entre joueurs passe par Discord (`GAME_DESIGN.md` §11).

**À retenir** :
- Avec le réglage le moins cher (règle du créateur), environ **1 $ par heure de jeu à 15** et **≈ 285 h** pour les 250 € en jeu normal ; **76 à 465 h** selon l'activité, le nombre de joueurs, la part de Sonnet et la réflexion du directeur.
- Le plafond mensuel conseillé dans la console (20 $ pour commencer) fait ≈ 20 h de jeu normal à 15 par mois (≈ 33 h à 4 joueurs) ; le plafond du relais (5 € par jour) ≈ 5,7 h par jour (calcul).
- **Le levier** : si les conversations sont trop pauvres à l'essai du créateur, on avance le passage à Sonnet au 3e échange dans le CSV (≈ 1,4 $/h si la moitié des répliques passe sur Sonnet) ; si le coût monte, on le recule.
- **Répliques écrites d'avance** (fiche IA5 : 25 rôles × 12 situations × 5 versions = 1 500 répliques, 300 requêtes en lot à moitié prix) : ≈ 0,14 $ avec Haiku 5.5, une seule fois (≈ 2,70 $ avec Sonnet 5.5, non retenu).
- **Mesure réelle** (fiche IA22 : 300 répliques Haiku, 150 Sonnet, 20 tours du directeur) : ≈ 0,62 $ ≈ 0,55 € ; les nouveaux comptes reçoivent « une petite somme de crédits d'essai » (montant non indiqué, page des prix, §6.1), qui peut la couvrir.
- **Voix et outils** : 0 € (Parakeet, Pocket TTS, Piper, Python, SDK `anthropic`, onnxruntime sont gratuits, §5).

## 8. La méthode technique dans Unreal 5.8 (en-têtes vérifiés le 06/11)

### 8.1 Deux façons de parler à l'API, départagées

Il n'existe **pas de SDK officiel d'Anthropic en C++** (skill `claude-api`, « Language Detection » : C++ n'est pas dans la liste des SDK ; seul l'appel HTTP direct est possible depuis C++).

| | A. HTTP direct depuis le serveur Unreal | **B. Un « relais IA » à côté du serveur (retenu)** |
| --- | --- | --- |
| Ce que c'est | Le serveur Unreal appelle `https://api.anthropic.com/v1/messages` avec `FHttpModule` | Un petit programme en Python, avec le SDK officiel `anthropic`, sur la même machine que le serveur. Le serveur Unreal lui parle en local (`127.0.0.1`), jamais par Internet |
| Clé de l'API | Lue par le serveur Unreal dans une variable d'environnement (`FPlatformMisc::GetEnvironmentVariable`) | Lue par le relais seul (le SDK lit `ANTHROPIC_API_KEY`). **Le jeu ne voit jamais la clé**, même pas le serveur |
| Réponse en continu (une phrase après l'autre) | À écrire à la main : lecture du flux SSE avec `SetResponseBodyReceiveStreamDelegateV2` | Fournie par le SDK (`messages.stream`) |
| Reprises après erreur, erreurs typées, sorties structurées validées | À écrire à la main | Fournies par le SDK (2 reprises par défaut sur 408, 409, 429, 5xx ; classes d'erreurs par code) |
| Voix vers texte, texte vers voix | Pas de bibliothèque C++ prête en français dans le moteur (§5) | Les bibliothèques locales (§5) sont en Python : elles tournent dans le relais |
| Essais sans appel payant | Faux serveur HTTP à écrire | Le relais rejoue des réponses enregistrées (mode « rejeu ») ; les essais d'Unreal parlent à un faux relais |
| Changer une consigne de PNJ | Recompiler ou recharger le CSV | Recharger le CSV, sans recompiler |
| Défaut | Plus de code C++ à écrire et à tester | Un programme de plus à lancer avec le serveur (Python à installer sur la machine du serveur) |

**Choix : B.** Il garde la clé hors du jeu, utilise le SDK officiel (la skill demande le SDK quand il existe pour le langage), et met la voix au même endroit. A reste la solution de secours si le créateur refuse un programme Python sur la machine du serveur.

### 8.2 Les pièces d'Unreal utilisées (chemins sous `C:\Program Files\Epic Games\UE_5.8\Engine\`)

| Besoin | Classe ou fonction | En-tête (ligne) |
| --- | --- | --- |
| Parler au relais en HTTP (directeur, demandes simples) | `FHttpModule::Get()`, `CreateRequest()` | `Source/Runtime/Online/HTTP/Public/HttpModule.h` (l.59, l.71) |
| | `IHttpRequest::SetURL`, `SetVerb`, `SetHeader`, `SetContentAsString`, `ProcessRequest`, `OnProcessRequestComplete`, `CancelRequest` | `Source/Runtime/Online/HTTP/Public/Interfaces/IHttpRequest.h` (l.199, l.190, l.297, l.240, l.356, l.361, l.386) |
| | Délai total et délai d'inactivité par requête : `SetTimeout`, `SetActivityTimeout` | même fichier (l.318, l.328) |
| | Lire la réponse au fil de l'eau (solution A) : `SetResponseBodyReceiveStreamDelegateV2`, type `FHttpRequestStreamDelegateV2` | même fichier (l.284, l.116) |
| | Rappels sur le fil du jeu ou non : `SetDelegateThreadPolicy` | même fichier (l.419) |
| Échanges en continu avec le relais (phrases et voix) | `FWebSocketsModule::CreateWebSocket`, `IWebSocket::Connect`, `Send` (texte ou binaire), `OnMessage` | `Source/Runtime/Online/WebSockets/Public/WebSocketsModule.h` (l.62, l.72) ; `Source/Runtime/Online/WebSockets/Public/IWebSocket.h` (l.16, l.34, l.42, l.78) |
| Lire et écrire le JSON | `FJsonSerializer::Deserialize` ; `FJsonObjectConverter::JsonObjectStringToUStruct`, `UStructToJsonObjectString` | `Source/Runtime/Json/Public/Serialization/JsonSerializer.h` (l.301) ; `Source/Runtime/JsonUtilities/Public/JsonObjectConverter.h` (l.313, l.140) |
| Lancer le relais depuis le serveur (solution de confort) | `FPlatformProcess::CreateProc`, ou `FInteractiveProcess::Launch` | `Source/Runtime/Core/Public/GenericPlatform/GenericPlatformProcess.h` (l.604) ; `Source/Runtime/Core/Public/Misc/InteractiveProcess.h` (l.37, l.96) |
| Lire une variable d'environnement (solution A) | `FPlatformMisc::GetEnvironmentVariable` | `Source/Runtime/Core/Public/GenericPlatform/GenericPlatformMisc.h` (l.619) |
| Voix entre joueurs, « appuyer pour parler » du moteur (à ne pas confondre avec la touche « parler » aux PNJ) | `AGameSession::bRequiresPushToTalk` ; `APlayerController::StartTalking`, `StopTalking`, `ToggleSpeaking` | `Source/Runtime/Engine/Classes/GameFramework/GameSession.h` (l.49) ; `Source/Runtime/Engine/Classes/GameFramework/PlayerController.h` (l.904, l.907, l.914) |
| Capter le micro du joueur (touche « parler ») | `FVoiceModule::CreateVoiceCapture`, `IVoiceCapture::Init`, `Start`, `GetVoiceData` | `Source/Runtime/Online/Voice/Public/VoiceModule.h` (l.70) ; `Source/Runtime/Online/Voice/Public/Interfaces/VoiceCapture.h` (l.68, l.93, l.105, l.149) |
| Compresser et décompresser la voix (Opus, comme la voix du moteur) | `FVoiceModule::CreateVoiceEncoder`, `CreateVoiceDecoder` ; `IVoiceEncoder::Encode` | `VoiceModule.h` (l.81, l.91) ; `Source/Runtime/Online/Voice/Public/Interfaces/VoiceCodec.h` (l.29, l.61) |
| Réglages de la voix du moteur (fréquence, taille maximale) | `UVOIPStatics::GetVoiceSampleRate`, `GetMaxVoiceDataSize` ; `UVOIPTalker` (voix positionnelle d'un joueur) | `Source/Runtime/Engine/Public/Net/VoiceConfig.h` (l.150, l.154, l.75, l.86) |
| Autre capteur de micro (composant) | `UAudioCaptureComponent` (plugin AudioCapture) | `Plugins/Runtime/AudioCapture/Source/AudioCapture/Public/AudioCaptureComponent.h` (l.13) |
| Jouer la voix d'un PNJ reçue par morceaux | `USoundWaveProcedural::QueueAudio` ; `OnSoundWaveProceduralUnderflow` | `Source/Runtime/Engine/Classes/Sound/SoundWaveProcedural.h` (l.27, l.84, l.93) |
| Savoir si l'on est un serveur dédié | `IsRunningDedicatedServer()` | `Source/Runtime/Core/Public/Misc/CoreMisc.h` (l.142) |
| Écouter le jeu sans toucher `Core/` | les délégués de `UHotPointEvenements` (`OnCrime`, `OnChaleurChangee`, `OnStatutRechercheChange`, `OnArrestation`, `OnVuParPolice`…), diffusés **sur le serveur seulement** | `Source/HotPoint/Core/HotPointEvenements.h` (l.19-36, l.50-80) |

**Vérifié et écarté** :
- Le plugin **TextToSpeech** du moteur (`Plugins/Experimental/TextToSpeech/`, marqué « IsExperimental ») parle avec **Flite** sous Windows (`Private/Windows/WindowsTextToSpeechFactory.cpp` l.7 et l.11), avec une seule voix chargée, anglaise (`Private/Flite/FliteAdapter.cpp` l.152 : `register_cmu_us_rms`), et il est **interdit sur un serveur** (`TextToSpeech.uplugin` : `"TargetDenyList" : ["Server"]`). Il ne sait pas parler français : écarté.
- **NNE** (`Plugins/NNE/NNERuntimeORT/`, « ONNX Runtime … CPU and DirectML », en bêta ; `Source/Runtime/NNE/Public/NNERuntimeCPU.h` l.31 et l.61) peut exécuter un modèle ONNX dans le jeu. Il ferait tourner la voix chez les joueurs, ce qui oblige à livrer modèles et phonétiseur dans le jeu (licences au §5) et prend du processeur pendant la partie. Écarté pour la version de départ : tout se fait sur le serveur (§8.3).

### 8.3 Le chemin d'une réplique (solution B)

1. Le joueur maintient la touche « parler » en regardant un PNJ à 7 m au plus (§5.5), ou tape sa phrase.
2. Son jeu capte le micro seulement pendant l'appui (`IVoiceCapture`), compresse en Opus (`IVoiceEncoder`) et envoie les morceaux numérotés au serveur par un appel serveur (RPC) **limité** : un seul tour de parole à la fois, 15 s au plus.
3. Le serveur Unreal prend l'identité du joueur **dans sa connexion** (jamais dans le message), vérifie (distance, camp, délai entre deux tours, plafond par joueur), décompresse, et passe la voix au relais par WebSocket local, avec le **jeton** que le relais a tiré à son lancement.
4. Le relais : voix → texte (local), puis appel à l'API en continu, avec la consigne fixe en cache et une **sortie structurée** (réplique, geste, intention dans une liste fermée). Il ne met dans la requête que ce que le PNJ sait ; jamais la couleur de peau, l'origine ou un vêtement religieux de personne (§9.2) ; le pseudo et la phrase du joueur vont dans le bloc « paroles du joueur ».
5. **Phrase par phrase**, dès qu'une phrase est complète : le relais la passe au filtre de mots (local), remplace `{CODE}` par le vrai code **seulement si la règle du rôle a décidé de le dire** (sinon la phrase est refusée), la change en voix (local), et renvoie texte et son au serveur. Le vrai code ne part jamais à l'API.
6. Le serveur **revérifie** le texte (filtre, longueur) et l'intention (règles écrites du rôle) ; il envoie sous-titre et voix (Opus) **seulement** aux joueurs qui doivent les avoir (sous-titres à 7 m, voix à 15 m ; la radio du central aux seuls policiers) ; leur jeu joue la voix (`USoundWaveProcedural::QueueAudio`).
7. Si une phrase est refusée, si l'API refuse en plein flux (`stop_reason: "refusal"`) ou si le délai passe, le relais coupe la suite et le PNJ dit une réplique écrite d'avance, dans sa propre voix (fiche IA4).
8. Le relais note le coût réel de l'appel (champ `usage` de la réponse) et l'ajoute au compteur de budget.

## 9. Les garde-fous

### 9.1 La clé et l'argent (garde-fous du créateur, `AGENTS.md` §7)

- La clé de l'API reste dans la variable d'environnement `ANTHROPIC_API_KEY` de la machine du serveur ; seul le relais la lit (§8.1, solution B). Jamais dans Git, dans `Config/`, ni dans le jeu des joueurs.
- Aucun appel payant sans l'accord écrit du créateur ; les essais automatiques rejouent des réponses enregistrées.
- Aucun compte, aucun achat par une session : le créateur achète lui-même ses crédits (en dollars, valables 1 an, §6.3) et règle lui-même son plafond dans la console (§6.3).
- Le relais a ses propres plafonds (par jour, au total, et par joueur) et coupe l'IA au plafond (fiche, IA3).
- Le relais n'accepte que le serveur du jeu : il écoute `127.0.0.1` et exige un **jeton** tiré au hasard à son lancement, que seul le serveur reçoit ; un autre programme du PC ne peut pas s'en servir.
- Les réponses enregistrées qui entrent dans Git pour les essais sont **nettoyées** (en-têtes, identifiants de requête et d'organisation retirés) ; un essai cherche une clé (`sk-ant-` suivi d'au moins 20 caractères) dans tout le dépôt et dans le jeu livré.
- Serveurs tenus par d'autres que le créateur (version 1) : ils n'ont jamais sa clé ; sans relais, ils tournent en mode secours.
- Python, le SDK `anthropic`, onnxruntime, Parakeet, Pocket TTS et Piper contiennent des programmes : le créateur les installe lui-même (`AGENTS.md` §7), après une demande qui donne le nom, le site et la taille de chacun.

### 9.2 Le contenu

- `GAME_DESIGN.md` §13 : aucune insulte ni cliché visant une origine ; rien ne lie une origine, une couleur de peau ou une religion à un camp ou à un crime ; noms inventés ; personnages fictifs par défaut ; marques et logos réels ou fictifs autorisés. Le registre de langue d'un PNJ est tiré selon son âge, jamais selon sa peau, son origine ou un vêtement religieux (fiche, IA6).
- **Ce qui n'entre jamais dans une requête** : la couleur de peau, l'origine, la religion ou un vêtement religieux, ni d'un joueur ni d'un PNJ. Une description donnée par un témoin, c'est la **tenue, la voiture et la direction** (`GAME_DESIGN.md` §5), rien d'autre ; le filtre de sortie refuse une réplique qui en ajoute.
- **Personnes et marques réelles** : la consigne les interdit ; une liste complète des personnes réelles est impossible, donc la vérification se fait par les essais de provocation (« imite [une célébrité] », « parle de [une marque] ») ; les marques connues sont dans la liste de mots refusés.
- « Comme un vrai criminel » (06/11) : menaces et jurons permis dans le rôle ; pas de gore (`GAME_DESIGN.md` §6) ; pas de haine.
- **Longueur d'une réplique** : 2 sous-titres au plus, chacun de 2 lignes de 42 caractères au plus : **168 caractères**. Repère : Netflix fixe 42 caractères par ligne pour la plupart des langues en alphabet latin (https://backlothelp.netflix.com/hc/en-us/articles/219375728) et 2 lignes par sous-titre (https://backlothelp.netflix.com/hc/en-us/articles/215758617) ; à 17 caractères par seconde, la vitesse de lecture des programmes pour adultes de ses guides (ex. https://backlothelp.netflix.com/hc/en-us/articles/216014347), 168 caractères se lisent en 10 s environ.
- **Annonce « IA »** (§6.5) : une ligne à chaque connexion.

### 9.3 Les joueurs qui veulent détourner l'IA (« injection »)

- Le modèle ne reçoit que ce que le PNJ sait : un joueur ne peut pas lui faire dire un secret qu'il n'a pas (le code d'une carte n'est jamais dans la requête ; le serveur l'ajoute après, fiche IA9).
- Les actes ne viennent pas du modèle (fiche, IA8) : un PNJ « convaincu » par un joueur de « tout lui donner » ne donne rien si la règle ne le dit pas.
- La phrase du joueur est placée dans un bloc marqué comme des paroles de joueur ; la sortie est une structure fixe, vérifiée, filtrée.
- Les précédents montrent que les joueurs essaient toujours (étude §2) : 50 tentatives de détournement font partie des essais (fiche, IA18).

### 9.4 Quand l'IA ne répond pas

Panne, lenteur, refus, plafond : le jeu continue avec ses règles et les répliques écrites d'avance (fiche, IA4). Rien de ce que fait un PNJ ne dépend du fait que l'IA réponde.


## 10. Les décisions à prendre (questions au créateur, posées le 06/11)

Le choix du modèle est tranché par le créateur (§7.3 : l'aiguilleur). Les 6 autres questions sont dans la fiche `TASKS/TIA-ia-du-jeu.md` §3. **Réponse du créateur (06/11 au soir) : « Oui, tout A »** ; la TVA reste comptée à 20 % par prudence tant qu'il ne dit pas le contraire.

| N° | Question | Choix retenu (« tout A ») |
| --- | --- | --- |
| Q1 | Le modèle | **tranchée le 06/11** : Haiku 5.5 pour les petites choses, Sonnet 5.5 pour les autres, choisi automatiquement |
| Q2 | Ce que veut dire « gérer les joueurs » | A : animer (PNJ, central, directeur, aide), sans sanctionner ; la modération (avertir les joueurs grossiers) en version 1 |
| Q3 | Les mots peuvent-ils changer ce qui se passe ? | A : non, les règles décident des actes (leçons 2 et 3 du §2.3) |
| Q4 | La voix | A : texte d'abord, puis voix locale gratuite avec une touche « parler » (et le central qui parle) ; le service payant est écarté (payer le moins possible) |
| Q5 | L'argent | A : plafonds dans le relais (5 € par jour, 250 € au total, 90 répliques par heure et par joueur) + plafond de la console (20 $ par mois pour commencer) + mesure réelle de 1 € au plus ; TVA à préciser |
| Q6 | Les répliques écrites d'avance | A : oui, environ 1 500, faites avec Haiku (≈ 0,14 $), relues par le créateur |
| Q7 | Les ordres à la voix aux policiers IA | A : non au prototype (le central les envoie, `GAME_DESIGN.md` §5) |

## Vérification

- **Sources** : chaque chiffre de ce fichier porte son adresse ; les chiffres sans source sont marqués « hyp. » ou « calcul » ; « non trouvé » quand rien de fiable n'existe.
- **Unreal 5.8** : chaque en-tête cité a été ouvert dans `C:\Program Files\Epic Games\UE_5.8\Engine\` le 06/11 (numéros de ligne relevés).
- **API Claude** : pages officielles lues le 06/11 ; **aucun appel à l'API** (ni payant, ni gratuit).
- **Recherche** : trois recherches du 06/11 (jeux et mods ; latence et voix ; prix et limites de l'API), reprises ici pour ce qui sert au jeu.
- **Relecture** : un agent neuf a relu l'étude et la fiche le 06/11 (40 manques) ; tous sont corrigés dans les deux fichiers.
