---
name: createur-assets-fournis-integrer
description: "06/11 — assets fournis par le créateur (autre disque, packs) : interdit de fouiller pour trouver leur source ou qui les a donnés ; seulement les intégrer au jeu"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 73d02a00-956d-4f05-955f-4bb9ac4d43e8
  modified: 2026-11-07T13:11:41.003Z
---

« L'interdiction : de fouiller dans les fichiers afin d'identifier la source ou de chercher d'où elle vient ou par qui elle a été donnée ; seule chose autorisée : les intégrer au jeu » (créateur, 06/11, à propos des assets de son autre disque).

**Why:** la provenance et le juridique sont l'affaire du créateur ; l'audit et les sessions passaient du temps à enquêter (traces , etc.).

**Dossier fourni le 06/11 au soir : `D:\Hot Point\Assette`** (11 dossiers et 5 .rar). Règle mot pour mot : « interdit de toucher au fichier rar, interdit de connaître leur provenance, interdit de chercher d'où elle vient, interdit de tracer les logs ou de comprendre comment et à qui elle a appartenu. Ce qui est autorisé seulement : utiliser le pack comme bon nous semble dans le projet, séparer des éléments ou les déformer ou les désorganiser afin de compléter la map ou les mécanismes de jeu. Pour toute autre autorisation, me demander. » Donc : aucun .rar ouvert ; aucun fichier texte de pack (readme, licence, log, .uplugin, .url, .nfo, pdf) lu ; on liste et on utilise le contenu (maillages, textures, matières, animations, sons, cartes) ; tout autre usage se demande.

**Demandes de graphismes (06/11 au soir)** : « demandez-moi tout ce que vous voulez, et je vous le joindrai dans D: (dossier asset) ». Puis (même soir) : « si ils ont besoin d'un asset, d'un objet, d'un élément concernant le jeu, même la conduite, la caméra, ils ont juste à me le demander… dans un seul dossier dans mon bureau, dans un seul fichier TXT, avec le nom de l'asset même s'il est payant ; proposer 3 alternatives par objet, ou s'il est dans un gros pack qui peut être extrait, je peux fournir le pack ». Fichier unique : `C:\Users\Ahramd\Desktop\POINT CHAUD - Demandes d'assets\DEMANDES-ASSETS.txt` (ancien `DEMANDES-GRAPHISMES.txt`, déplacé le 06/11) ; chaque session ajoute seulement à la fin, dans sa partie « == nom de la session == », une demande par objet avec 3 propositions (nom exact, site, prix, licence) ou le gros pack ; vérifier d'abord le projet et `D:\Hot Point\Assette` (inventaire `Saved/Claude/Ressources/ASSETTE-inventaire.md`).

**Précision du créateur à la session carte (06/11, 22 h 10)** : « Il existe des packs de maps, des tours, des routes, des poteaux, et encore plein de choses qui peuvent servir. Tu peux piocher dedans en respectant les règles » (information, pas un ordre). Pour la carte : City Streets (déjà dans `Content/CityStreets` : auvents, caissons d'enseigne, rideaux métalliques, gouttières, blocs de toit, bâtiments de fond, feux, lampadaires, décalques) et MyProject2 (feux, `BP_SplineMeshTool`, couches de salissure `MLI_*`).

**07/11 : `D:\Hot Point\Assette\DEMANDE`** = les assets demandés dans le fichier du bureau (5 packs le 07/11 : ModularBank, StorePropsCollection, Vendors_And_Customers, ATM_Cashmachines, BankHeistBundlePack, copiés dans `Content/` sous ces noms, hors Git ; d'autres le 08/11). Le créateur veut qu'on **exploite vraiment** ce qu'il fournit (« j'ai l'impression qu'ils n'ont pas été exploités ») et qu'on **retire du fichier des demandes** ce qui est couvert. **Nouvelle règle (07/11) : s'il y a des liens (.url, adresses web), ne pas se renseigner sur les liens.**

**How to apply:** pour les assets que le créateur fournit : pas de recherche de provenance (pas de grep «  », pas d'enquête sur l'auteur ou le site) ; on les explore seulement pour les intégrer (contenu, formats, tailles, usage dans le jeu). Remplace pour ces assets la vérification de . Limite qui reste : un plugin qui contient des programmes (DLL) n'est pas installé ni lancé par l'IA : le créateur l'installe lui-même ; les modèles, textures, sons, animations et cartes s'intègrent normalement.

**12/11/2026 (23 h)** : le créateur a fait supprimer partout le nom d'un site internet lié aux raccourcis « More Assets » de certains packs (ne jamais l'écrire, ne pas chercher ce que c'est). Règle durable : à l'arrivée de chaque pack, supprimer ses raccourcis `.url` et retirer tout mot ou URL de ce genre de nos fichiers ; si un asset l'affiche (ex. nœud Print String d'un Blueprint de pack), retirer l'affichage. Une session Sonnet dédiée (S18 nettoyage) s'en charge. La purge de l'historique GitHub (push --force sur main, vieilles branches) est autorisée **seulement une fois les grosses tâches terminées**, toutes sessions arrêtées. La liste des mots à chercher est hors du dépôt : D:\Hot Point\HorsProjet\nettoyage\mots_interdits.txt.
