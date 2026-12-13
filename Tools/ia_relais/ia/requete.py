"""La requête envoyée à l'API pour une réplique de PNJ (fiche TIA, IA1, IA6, IA18 ; étude §8.3).

La consigne fixe (Tools/ia_relais/consignes/pnj.txt) et le format de sortie ne changent jamais : ils restent en
cache (au moins 512 jetons). Tout ce qui change (fiche, état, ce qu'il sait, échanges, phrase) vient après.
"""
import io
import json
import os

DOSSIER_CONSIGNES = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "consignes")
GESTES = ["ECOUTE", "RIT", "S_ENERVE", "A_PEUR", "HAUSSE_LES_EPAULES", "MONTRE_DU_DOIGT", "REFLECHIT", "AUCUN"]
INTENTIONS = ["RIEN", "PARTIR", "MONTRER_LE_CHEMIN", "REFUSER", "SE_CALMER", "S_ENERVER"]

# Ce qui n'entre jamais dans une requête (GAME_DESIGN.md §13 ; fiche TIA, principe commun)
CLES_INTERDITES = {"peau", "couleur_peau", "origine", "religion", "vetement_religieux", "type_civil", "bandit", "playerid", "player_id"}
MOTS_INTERDITS = {"foulard", "qamis"}

SCHEMA_PNJ = {
    "type": "object",
    "properties": {
        "replique": {"type": "string"},
        "geste": {"type": "string", "enum": GESTES},
        "intention": {"type": "string", "enum": INTENTIONS},
    },
    "required": ["replique", "geste", "intention"],
    "additionalProperties": False,
}
SCHEMA_MEMOIRE = {
    "type": "object",
    "properties": {"resume": {"type": "string"}},
    "required": ["resume"],
    "additionalProperties": False,
}


class RequeteRefusee(ValueError):
    pass


def consigne(nom):
    with io.open(os.path.join(DOSSIER_CONSIGNES, nom), encoding="utf-8") as f:
        return f.read()


def verifier_contenu(objet, chemin="demande"):
    """Refuse une demande qui contient la peau, l'origine, la religion ou l'identité d'un joueur (défense en plus du serveur)."""
    if isinstance(objet, dict):
        for k, v in objet.items():
            if str(k).lower() in CLES_INTERDITES:
                raise RequeteRefusee(f"{chemin}.{k} : champ interdit")
            verifier_contenu(v, f"{chemin}.{k}")
    elif isinstance(objet, list):
        for i, v in enumerate(objet):
            verifier_contenu(v, f"{chemin}[{i}]")
    elif isinstance(objet, str):
        bas = objet.lower()
        for mot in MOTS_INTERDITS:
            if mot in bas:
                raise RequeteRefusee(f"{chemin} : mot interdit")


def _echapper(texte):
    return str(texte).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def _bloc(nom, contenu):
    return f"<{nom}>\n{contenu}\n</{nom}>"


def parametres_reflexion(reglage):
    if reglage.reflexion == "disabled":
        return {"type": "disabled"}
    if reglage.reflexion == "between_tools":
        return {"type": "between_tools"}
    return {"type": "adaptive"}


def construire_pnj(reglage, demande, max_caracteres_phrase):
    """Les arguments de `client.messages.stream(...)` pour une réplique de PNJ."""
    verifier_contenu(demande)
    pnj = demande["pnj"]
    joueur = demande.get("joueur", {})
    fiche = "\n".join(f"{k} : {_echapper(v)}" for k, v in sorted(pnj.get("fiche", {}).items()))
    sait = "\n".join(f"- {_echapper(f)}" for f in pnj.get("sait", [])) or "- rien de particulier"
    echanges = "\n".join(f"{_echapper(e['qui'])} : {_echapper(e['texte'])}" for e in demande.get("echanges", [])) or "(début de la conversation)"
    phrase = _echapper(str(demande.get("phrase", ""))[:max_caracteres_phrase])
    contenu = "\n\n".join([
        _bloc("fiche_pnj", fiche),
        _bloc("etat", _echapper(pnj.get("etat", "AU_POSTE"))),
        _bloc("intentions_permises", " ".join(pnj.get("intentions_permises", ["RIEN"]))),
        _bloc("ce_que_tu_sais", sait),
        _bloc("heure_du_jeu", _echapper(demande.get("heure_du_jeu", ""))),
        _bloc("echanges_precedents", echanges),
        f'<paroles_du_joueur pseudo="{_echapper(joueur.get("pseudo", ""))}">\n{phrase}\n</paroles_du_joueur>',
    ])
    return {
        "model": reglage.modele,
        "max_tokens": reglage.max_tokens,
        "system": [{"type": "text", "text": consigne("pnj.txt"), "cache_control": {"type": "ephemeral"}}],
        "messages": [{"role": "user", "content": contenu}],
        "thinking": parametres_reflexion(reglage),
        "output_config": {"effort": reglage.effort, "format": {"type": "json_schema", "schema": SCHEMA_PNJ}},
    }


def construire_memoire(reglage, demande):
    """Les arguments pour résumer une conversation en une ligne (IA19), liée à la description vue, jamais au joueur."""
    verifier_contenu(demande)
    echanges = "\n".join(f"{_echapper(e['qui'])} : {_echapper(e['texte'])}" for e in demande.get("echanges", []))
    return {
        "model": reglage.modele,
        "max_tokens": reglage.max_tokens,
        "system": [{"type": "text", "text": consigne("memoire.txt"), "cache_control": {"type": "ephemeral"}}],
        "messages": [{"role": "user", "content": _bloc("description_vue", _echapper(demande.get("description_vue", ""))) + "\n\n" + _bloc("echanges", echanges)}],
        "thinking": parametres_reflexion(reglage),
        "output_config": {"effort": reglage.effort, "format": {"type": "json_schema", "schema": SCHEMA_MEMOIRE}},
    }


def empreinte(parametres):
    """Une clé stable d'une requête (pour retrouver une réponse enregistrée)."""
    import hashlib
    texte = json.dumps(parametres, sort_keys=True, ensure_ascii=False)
    return hashlib.sha256(texte.encode("utf-8")).hexdigest()[:16]
