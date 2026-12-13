# Audit Unreal Engine 5.9 pour POINT CHAUD

Fait le 11/12/2026. Base de décision : publications d'Epic seulement (notes de version 5.9, documentation, annonces, forum Epic, articles Epic). Le code du jeu a été vérifié sur la branche d'intégration `agent/claude/TM3-ville-neuve` (dernier commit lu : 11/12, 19 h 09).

## 1. Verdict

- **Migrer : oui, c'est faisable.** Aucun blocage trouvé dans notre code.
- Le grand gain de 5.9 : les **outils IA** (MCP élargi, Python élargi). Presque tout est **Experimental** : on s'en sert pour *fabriquer* le jeu, jamais dans le jeu livré.
- Trois vrais risques : les paquets tiers (NarrativePro, pack du joueur, packs Fab), le **quota LFS de GitHub déjà dépassé**, et une migration **à sens unique** (Ibrahim doit suivre).
- Risque long terme : UE6 (voir §5, point 1).

## 2. Ce que 5.9 apporte pour aller plus vite

| Outil | Statut | Pour nous |
| --- | --- | --- |
| **Unreal MCP** (plugin ModelContextProtocol) | Experimental | On l'a déjà. Démarre avec l'éditeur, port 8000 par défaut (réglable), local, sans mot de passe, appels traités un par un. On garde le port 18765. |
| **Boîtes à outils** (toolsets) | Experimental | Objets, matériaux, **Python**, sources, World Partition, Game Features, Input, Navigation, MetaSounds, textures, **performance (profileur CPU/GPU) et Insights**, interface (UMG, MVVM, Common UI), Fab. Utiles d'abord : Python, performance, Insights, interface, navigation. |
| **Python 3.13** et API Python élargie | Stable pour l'API de base | Audio, MetaSounds, modélisation, physique, Niagara, matériaux, PCG, réseau, interface, Sequencer, animation. Les agents peuvent écrire leurs propres outils en Python. Nos 398 scripts de `Tools/` sont à tester. |
| **Unreal Assistant** (ex Epic Developer Assistant) | Experimental | Lance Claude Code dans l'éditeur (protocole ACP). Désactivé par défaut. Fait doublon avec Claude Code + MCP : optionnel. |
| **Fab Agent / FabToolset** | Experimental | Chercher et installer des assets depuis l'agent. Achat ou compte = « oui » écrit d'Ahrmad. |
| **Unreal Canvas** | Experimental | Images, maillages, vidéo avec **ses propres clés** de modèles IA (Epic ne fournit pas les modèles) : coût, donc accord écrit. TRELLIS.2 reste notre générateur 3D. |
| **Lore** (contrôle de version Epic) | Experimental | Serveur local. Aucune raison de quitter Git. |
| **Guided Animation (GaiA)**, MetaHuman Animator pilotable par Python | Experimental | À évaluer pour les gestes d'arrestation (le choix Mixamo est en attente). |
| Web (WebGPU), Gaussian Splats, Dynamic Wind | Experimental | Hors sujet. |

## 3. Ce qui change dans le moteur et touche le jeu

**Réseau et gameplay**
- **Iris** reste Experimental (à activer par choix). La réplication classique n'est pas dépréciée : on reste en classique.
- **Mover** (Experimental) : le format réseau change ; clients et serveurs doivent avoir **la même version du moteur**. Nous n'utilisons pas Mover, mais **NarrativePro en dépend**.
- StateTree (contrôle de fin et de transition), GAS (une fonction renommée avec changement de sens), Mass Characters (Experimental), Common UI et routage des entrées (Beta), navigation : changements de détail, aucun appel concerné trouvé chez nous.

**Rendu**
- **Lumen** : `LumenMinimal` remplacé par des traces « inline » (DXR 1.1 requis) ; `r.LumenScene.GPUDrivenUpdate` supprimé ; les réglages de lancer de rayons par sous-système supprimés (reste `r.Lumen.HardwareRayTracing`).
- **MegaLights** : tracé global SDF supprimé ; deux réglages renommés (`r.LightCulling.*`).
- Ancien lancer de rayons (occlusion, translucidité, ciel, ombres) caché derrière des réglages `.Supported`, éteint par défaut. Nanite plus rapide sans changer le contenu. Nouvelle option de courbe de tons : le contenu existant garde « Filmic ».

**Construction**
- Windows : **Visual Studio 2026 recommandé** (VS 2022 17.14 minimum) ; MSVC 14.50 conseillé (14.38 minimum) ; Windows SDK 10.0.26100.0 ; .NET 10 pour VS 2026.
- LLVM Clang : 18.1.8 minimum, 20.1.8 conseillé. **Linux (serveur dédié) : Clang 20.1.8**, Ubuntu 22.04 ou Rocky/RHEL 9+.
- Bibliothèques : EOS 1.20.0.3, Steam SDK 1.64.
- Code : taille maximale d'une `UStruct` portée de 64 Ko à 12 Mo ; `TEnumAsByte` limité aux enums non scopés ; `TIsArray` et voisins dépréciés ; caches DDC « fichiers » remplacés par Zen/Cloud ; **Python 3.11 retiré** ; plugin `MutablePopulation` retiré ; modules Oculus (LibOVR, OVRPlugin, shaders) retirés.
- Machine conseillée : Windows 11, 32 Go de RAM, carte graphique de 8 Go minimum. Lumen et MegaLights demandent une carte RTX 2000 / RX 6000 ou plus récente : notre RTX 4080 convient.

**Licence** (nouvelle EULA du 10/12) : pas de licence par poste sous 10 M$ de revenu brut sur 12 mois ; redevance inchangée (5 % après le premier million ; 3,5 % en « Launch Everywhere ») ; les agents IA d'un utilisateur sous licence n'ont pas besoin de poste. Le texte complet n'a pas été lu : Ahrmad le lit avant d'accepter.

## 4. Vérification de notre code (recherche par texte)

- **Aucune API retirée ou dépréciée** dans `Source/` et dans nos deux plugins (DriftVehicleKit, DVKPresentation).
- **Aucun réglage retiré** dans `Config/` (Lumen, MegaLights, lancer de rayons). Le projet garde Substrate activé, VSM éteint, Nanite à 2 pixels par arête.
- **Pas de Mover** dans notre code : le joueur utilise le déplacement du pack.
- À changer : `EngineAssociation` (« 5.8 »), `Target.cs` (`BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8`), `NarrativePro.uplugin` (EngineVersion 5.8.0), et **19 fichiers de `Tools/`** qui écrivent `UE_5.8` en dur.
- `Config/DefaultInput.ini` : des noms de touches « OculusTouch » ; sans doute sans effet, à surveiller dans le journal.
- Python : aucun import retiré en 3.12 ou 3.13 dans nos scripts.
- **Limite** : une recherche par texte ne voit ni les Blueprints (`.uasset`) ni le contenu du pack du joueur.

## 5. Risques et critique honnête

1. **UE6 n'aura ni Blueprints ni cadre d'acteurs** (article d'Epic du 20/11 : le jeu s'écrit en Verse et Scene Graph, avec conversion assistée par IA des projets UE5). Epic promet de continuer « des fonctions ciblées, des correctifs et du support » pour UE5, sans date ; l'article ne dit rien du C++. Pas urgent, mais le pack du joueur est en Blueprints : ne pas construire dessus plus que nécessaire.
2. **Presque tout l'outillage IA est Experimental** : l'interface peut changer en 5.9.x ou en 6. Rien du jeu livré ne doit en dépendre (les builds cuits n'exposent que les outils marqués `AIRuntimeCallable`).
3. **Le serveur MCP n'a aucun mot de passe** : le laisser sur la boucle locale. Le texte actuel d'`AGENTS.md` permet de l'exposer au réseau : à revoir par Ahrmad.
4. **Sens unique** : un asset resauvegardé en 5.9 ne s'ouvre plus en 5.8. Et le **quota LFS de GitHub est dépassé** (journal du 29/11) : ne jamais resauvegarder le contenu en masse ; on laisse chaque asset se mettre à jour quand on le modifie.
5. **Paquets tiers** : NarrativePro (compilé pour 5.8.0, dépend de Mover, NetworkPrediction, Mass, GAS), pack du joueur RPG_Engine, packs Fab. Aucune preuve de compatibilité 5.9 : test obligatoire.
6. Des utilisateurs du forum Epic (source non officielle) signalent des régressions de performance en 5.9.0 : mesurer avant/après.
7. **Serveur Linux** : le jour venu, Clang 20.1.8 et moteur compilé depuis le source.

**Leçons publiées par Epic** (article du 09/12 sur la sortie de 5.9 par des agents Claude Code), à titre de suggestions : une page d'accueil lue en premier par chaque agent ; les agents ne publient pas seuls ; chaque correction vient avec un essai qui échouait avant ; « réparer, ne jamais désactiver » ; vérifier par programme ; un appel d'éditeur de plus de 120 s doit passer par une tâche de fond.

## 6. Non vérifié

- Valeurs exactes de `BuildSettingsVersion` et `IncludeOrderVersion` pour 5.9 (à lire dans les avertissements `[Upgrade]` du compilateur).
- Liste des problèmes connus et pas-à-pas de mise à niveau : absents du texte des notes que j'ai pu lire ; à relire sur la page d'Epic.
- Compatibilité 5.9 de NarrativePro, du pack du joueur et des packs Fab.
- Texte complet de l'EULA.
- État des matériaux et des Blueprints du contenu (Substrate, etc.) : seul l'ouverture de l'éditeur le dira.
- Lien entre notre éclairage « Lumen Lite » et le `LumenMinimal` remplacé : à voir à l'image.

## 7. Sources Epic

- Notes de version Unreal Engine 5.9 (dev.epicgames.com, documentation).
- Annonce de sortie sur le forum Epic, 10/12/2026.
- « An update on Blueprints and the path to UE6 », 20/11/2026.
- Nouvelle licence (EULA) d'Unreal Engine, 10/12/2026.
- Documentation : Unreal MCP, Unreal Assistant, Python dans Unreal, Iris, Mover (guide de mise à niveau 5.9), spécifications matérielles 5.9, guide de migration de projet.
- Article d'Epic sur l'équipe d'agents Claude Code qui a livré 5.9 pour le web, 09/12/2026.
