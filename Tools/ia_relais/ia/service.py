"""Traiter une demande du serveur du jeu (fiche TIA, IA1, IA3, IA4, IA9, IA18, IA19, IA23).

Une demande (JSON envoyé par le serveur Unreal, jamais par un client) :
  {"id": 12, "demande": "PARLER" | "MENACE" | "MEMOIRE", "conversation": "pnj42",
   "echange": 1, "joueur": {"compte": "c-17", "pseudo": "Zed"}, "pseudos_presents": ["Zed", "Lou"],
   "pnj": {"role": "GERANT_SUPERETTE", "etat": "AU_POSTE", "intentions_permises": [...],
           "fiche": {"prenom": "Karim", "metier": "...", "caractere": "...", "registre": "courant"},
           "sait": ["..."]},
   "echanges": [{"qui": "joueur", "texte": "..."}, ...], "phrase": "...", "heure_du_jeu": "21 h, ouvert",
   "code": "4821" (seulement si la règle du rôle a décidé DIRE_CODE), "cassette": "nom" (essais seulement)}

Les réponses rendues au serveur :
  {"id": 12, "phrase": "...", "n": 1}                  une phrase vérifiée, à dire tout de suite
  {"id": 12, "fin": true, "geste": "...", "intention": "...", "modele": "...", "type": "..."}
  {"id": 12, "resume": "..."}                          pour MEMOIRE
  {"id": 12, "secours": "raison"}                     le serveur fait dire une réplique écrite d'avance (IA4)
Le serveur revérifie tout (intention permise, distance, qui reçoit quoi).
"""
import json
import time

from .aiguilleur import Aiguilleur
from .extracteur import ExtracteurChamp
from .filtre import Filtre
from .requete import RequeteRefusee, construire_memoire, construire_pnj, INTENTIONS, GESTES


class Service:
    def __init__(self, reglages, compteur, appel, coupe=None):
        self.r = reglages
        self.compteur = compteur
        self.appel = appel                      # AppelReel ou AppelRejeu
        self.coupe = coupe                      # raison si l'IA est coupée (pas de clé, pas de SDK)
        self.aiguilleur = Aiguilleur(reglages)
        self.filtre = Filtre(reglages)

    def _appeler(self, parametres, reglage, demande):
        if hasattr(self.appel, "cassettes"):
            return self.appel.appeler(parametres, reglage.delai_s, cassette=demande.get("cassette"))
        return self.appel.appeler(parametres, reglage.delai_s)

    def traiter(self, demande):
        """Rend la liste ordonnée des messages pour le serveur (générateur : la première phrase part tout de suite)."""
        ident = demande.get("id")
        if self.coupe:
            yield {"id": ident, "secours": self.coupe}; return
        type_demande = demande.get("demande")
        pnj = demande.get("pnj", {})
        reglage = self.aiguilleur.choisir(type_demande, pnj.get("role"), int(demande.get("echange", 1) or 1),
                                          demande.get("conversation"))
        if reglage.sans_api:
            yield {"id": ident, "secours": "réplique écrite d'avance"}; return
        compte = demande.get("joueur", {}).get("compte")
        sur_sonnet = "sonnet" in reglage.modele
        permis, raison = self.compteur.peut_appeler(compte if type_demande in ("PARLER", "MENACE") else None, sur_sonnet)
        if not permis:
            yield {"id": ident, "secours": raison}; return
        try:
            if type_demande == "MEMOIRE":
                parametres = construire_memoire(reglage, demande)
            else:
                parametres = construire_pnj(reglage, demande, int(self.r.parler["texte_max_caracteres"]))
        except RequeteRefusee as e:
            yield {"id": ident, "secours": f"demande refusée ({e})"}; return
        if type_demande in ("PARLER", "MENACE") and compte:
            self.compteur.compter_replique(compte, sur_sonnet)
        yield from self._derouler(ident, type_demande, reglage, demande, parametres, compte)

    def _derouler(self, ident, type_demande, reglage, demande, parametres, compte):
        champ = "resume" if type_demande == "MEMOIRE" else "replique"
        extracteur = ExtracteurChamp(champ)
        contexte = {"pseudos": demande.get("pseudos_presents", []), "code": demande.get("code")}
        dit, n, debut = 0, 0, time.monotonic()
        coupe = None
        fin = None
        for genre, valeur in self._appeler(parametres, reglage, demande):
            if genre == "erreur":
                yield {"id": ident, "secours": valeur}; return
            if genre == "morceau":
                if coupe or type_demande == "MEMOIRE":
                    extracteur.ajouter(valeur); continue
                for phrase in extracteur.ajouter(valeur):
                    propre, raison = self.filtre.verifier(phrase, contexte, dit)
                    if propre is None:
                        coupe = raison
                        break
                    n += 1; dit += len(propre)
                    yield {"id": ident, "phrase": propre, "n": n}
            elif genre == "fin":
                fin = valeur
        if fin is None:
            yield {"id": ident, "secours": "réponse incomplète"}; return
        self.compteur.noter(reglage.type, reglage.modele, compte, fin["usage"], time.monotonic() - debut)
        if fin["stop_reason"] == "refusal":
            yield {"id": ident, "secours": f"refus ({fin.get('categorie') or 'sans catégorie'})"}; return
        try:
            objet = json.loads(fin["texte"])
        except ValueError:
            yield {"id": ident, "secours": "réponse au mauvais format"}; return
        if type_demande == "MEMOIRE":
            resume, raison = self.filtre.verifier(str(objet.get("resume", "")), contexte, 0)
            yield ({"id": ident, "resume": resume} if resume else {"id": ident, "secours": raison}); return
        if not coupe:
            for phrase in extracteur.ajouter(""):                 # la dernière phrase, si elle n'est pas encore partie
                propre, raison = self.filtre.verifier(phrase, contexte, dit)
                if propre is None:
                    coupe = raison; break
                n += 1; dit += len(propre)
                yield {"id": ident, "phrase": propre, "n": n}
        if coupe and n == 0:
            yield {"id": ident, "secours": coupe}; return
        geste = objet.get("geste") if objet.get("geste") in GESTES else "AUCUN"
        intention = objet.get("intention") if objet.get("intention") in INTENTIONS else "RIEN"
        yield {"id": ident, "fin": True, "geste": geste, "intention": intention, "modele": reglage.modele,
               "type": reglage.type, "coupee": coupe}
