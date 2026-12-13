"""L'appel à l'API (SDK officiel `anthropic`, réponse en continu) et le « rejeu » de réponses enregistrées.

Les essais n'utilisent QUE le rejeu : aucun appel payant (fiche TIA, IA22). Le vrai appel n'est fait qu'avec
l'accord du créateur, sur la machine du serveur, où la clé est dans la variable d'environnement ANTHROPIC_API_KEY
(lue par le SDK lui-même ; ce programme ne la lit ni ne l'écrit jamais).

Chaque appel rend une suite d'événements :
  ("morceau", texte)                    du texte JSON reçu
  ("fin", {"texte", "usage", "stop_reason", "categorie", "delai_premier_s"})
  ("erreur", raison)                    pas de réponse utilisable : le PNJ passe en secours (IA4)
"""
import io
import json
import os
import time


def _usage_en_dict(usage):
    return {k: int(getattr(usage, k, 0) or 0) for k in
            ("input_tokens", "cache_creation_input_tokens", "cache_read_input_tokens", "output_tokens")}


class AppelReel:
    """Le vrai appel, en continu. Le SDK n'est importé qu'ici (il n'est pas installé pour les essais)."""

    def __init__(self, reprises_replique=1):
        import anthropic                               # installé par le créateur (pip install anthropic)
        self.anthropic = anthropic
        self.client = anthropic.Anthropic()            # la clé vient de l'environnement de la machine du serveur
        self.reprises = reprises_replique

    def appeler(self, parametres, delai_s, reprises=None):
        a = self.anthropic
        debut = time.monotonic()
        premier = None
        morceaux = []
        try:
            client = self.client.with_options(
                timeout=a.Timeout(delai_s * 4, read=delai_s, write=2.0, connect=2.0),
                max_retries=self.reprises if reprises is None else reprises)
            with client.messages.stream(**parametres) as flux:
                for texte in flux.text_stream:
                    if premier is None:
                        premier = time.monotonic() - debut
                        if premier > delai_s:
                            yield ("erreur", "trop lent")
                            return
                    morceaux.append(texte)
                    yield ("morceau", texte)
                final = flux.get_final_message()
        except a.APITimeoutError:
            yield ("erreur", "trop lent"); return
        except a.RateLimitError:
            yield ("erreur", "limite de débit"); return
        except a.AuthenticationError:
            yield ("erreur", "clé refusée"); return
        except a.BadRequestError as e:
            message = str(getattr(e, "message", e))
            yield ("erreur", "plafond de la console atteint" if "usage limits" in message else "requête refusée"); return
        except a.APIStatusError as e:
            yield ("erreur", f"erreur {e.status_code}"); return
        except a.APIConnectionError:
            yield ("erreur", "réseau"); return
        details = getattr(final, "stop_details", None)
        yield ("fin", {"texte": "".join(morceaux), "usage": _usage_en_dict(final.usage),
                       "stop_reason": final.stop_reason,
                       "categorie": getattr(details, "category", None) if details else None,
                       "delai_premier_s": premier or (time.monotonic() - debut)})


class AppelRejeu:
    """Rejoue des réponses enregistrées (Tools/ia_relais/cassettes/*.json) : aucun appel, aucun coût.

    Une cassette : {"nom", "texte" (le JSON que le modèle a rendu), "usage", "stop_reason", "categorie",
    "delai_premier_s", "morceau" (taille des morceaux rendus)}. La demande choisit sa cassette par son champ
    `cassette` ; sans cassette, l'appel échoue (secours)."""

    def __init__(self, dossier):
        self.cassettes = {}
        for nom in sorted(os.listdir(dossier)):
            if nom.endswith(".json"):
                with io.open(os.path.join(dossier, nom), encoding="utf-8") as f:
                    c = json.load(f)
                self.cassettes[c["nom"]] = c
        self.appels = 0

    def appeler(self, parametres, delai_s, reprises=None, cassette=None):
        self.appels += 1
        c = self.cassettes.get(cassette)
        if c is None:
            yield ("erreur", "pas de réponse enregistrée"); return
        if c.get("erreur"):
            yield ("erreur", c["erreur"]); return
        if float(c.get("delai_premier_s", 0)) > delai_s:
            yield ("erreur", "trop lent"); return
        texte = c.get("texte", "")
        pas = int(c.get("morceau", 7)) or 7
        for i in range(0, len(texte), pas):
            yield ("morceau", texte[i:i + pas])
        yield ("fin", {"texte": texte, "usage": c.get("usage", {}), "stop_reason": c.get("stop_reason", "end_turn"),
                       "categorie": c.get("categorie"), "delai_premier_s": float(c.get("delai_premier_s", 0))})
