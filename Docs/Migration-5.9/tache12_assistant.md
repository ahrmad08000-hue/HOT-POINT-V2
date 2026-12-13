# Tâche 12 — Unreal Assistant contre Claude Code (12/12, 16 h)

Skills utilisés : `ue-mcp` (règle « lecture seule d'abord » : aucune écriture, aucune carte chargée, rien de sauvegardé ; éditeur partagé avec la session Migration, appels faits quand il était libre).

## Tâche (lecture seule)
« Dans `/Game/VilleNeuve`, combien de maillages statiques, et quels sont les 5 plus lourds en triangles ? »
Référence : 217 StaticMesh (tâche 4).

## Méthode
- Éditeur 5.9 ouvert (PID 22364), MCP `unreal-mcp` 18765. Attente au début : l'éditeur faisait une longue tâche de la Migration (~2 min, non comptées).
- **Claude** : recherche de l'outil Python de l'éditeur, puis registre des ressources (étiquette `Triangles`, sans charger les maillages) ; contre-preuve en chargeant 2 maillages (`get_num_triangles(0)`).
- **Unreal Assistant** : la boîte MCP `AIAssistantEditor.AIAssistantToolset` n'a que 2 outils de contexte (`GetProjectContext`, `GetDockedContext`), pas de question possible. La question a donc été envoyée à l'Assistant lui-même par son API Python officielle (`unreal.AIAssistantInstance.get().send_text_message_and_get_reply`), même texte, nouvelle conversation, délai max 7 min. Sa réponse a été vérifiée en exécutant son script. Aucune demande de connexion, de clé ni de crédits n'est apparue.

## Mesures
| | Claude Code (MCP) | Unreal Assistant (panneau 5.9) |
|---|---|---|
| Temps | ~45 s (15:59:49 → 16:00:32, 5 appels) | 29,9 s pour sa réponse |
| Réponse directe | Oui : 217 ; top 5 ci-dessous | **Non** : « je ne peux pas inspecter ton projet depuis ce panneau » ; donne un script à coller + méthode à la main |
| Justesse | Juste (registre = chargement réel sur 2 maillages) | Son script, exécuté par moi : juste (217, même top 5) ; il faut le lancer soi-même |
| Étapes / corrections | 1 correction (`print` ne revient pas : renvoyer la valeur finale) | 0 correction, mais 1 étape laissée à l'humain (coller, lancer, lire le journal) |

Top 5 (LOD0) : `SM_VN_Sol_10` 54 862 ; `SM_VN_Decor_Mer_Cote` 50 028 ; `SM_VN_Sol_12` 48 919 ; `SM_VN_Sol_11` 43 206 ; `SM_VN_Batiments_10` 31 245.

Remarques : l'Assistant ajoute une bonne mise en garde (pour Nanite, `Triangles` peut être le maillage de repli) et propose lui-même de brancher un agent externe (Claude Code, Codex…) dans son panneau, si **All Toolsets** est actif. Son envoi ouvre/focalise le panneau dans l'éditeur partagé (rien d'autre modifié).

## Verdict (3 lignes)
1. Unreal Assistant (30 s) n'a pas accès au projet : il ne répond pas, il donne un script juste à lancer soi-même.
2. Claude par le MCP (45 s) répond directement et juste (217 maillages, top 5 vérifié dans l'éditeur).
3. On garde Claude pour agir dans Unreal ; l'Assistant sert d'aide-mémoire (documentation, scripts), gratuit et sans connexion ici.
