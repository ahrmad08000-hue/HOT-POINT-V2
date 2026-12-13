"""Le compteur de budget, les plafonds et le quota par joueur (fiche TIA, IA3).

Le coût vient du champ `usage` de chaque réponse (réflexion comprise : elle est facturée comme de la sortie),
multiplié par Data/IA/Prix.csv. Le total est gardé dans Saved/IA/depenses.csv (hors Git) : heure, type, modèle,
jetons, coût, attente. Aucune phrase de joueur n'y est écrite.
"""
import csv
import datetime
import io
import os
import threading

COLONNES = ["heure", "jour", "type", "modele", "joueur", "entree", "cache_ecrit", "cache_lu", "sortie", "cout_usd", "attente_s"]


def maintenant_local():
    """L'heure du PC (la France pour le créateur) ; zoneinfo n'a pas toujours ses fuseaux sous Windows."""
    try:
        from zoneinfo import ZoneInfo
        return datetime.datetime.now(ZoneInfo("Europe/Paris"))
    except Exception:
        return datetime.datetime.now().astimezone()


class Compteur:
    def __init__(self, reglages, chemin_journal, horloge=maintenant_local):
        self.r = reglages
        self.chemin = chemin_journal
        self.horloge = horloge
        self.verrou = threading.Lock()
        self.bloque = None            # raison si le compteur refuse tout appel
        self.total_usd = 0.0
        self.jour_usd = {}            # {"2026-11-06": dollars}
        self.par_joueur = {}          # {(joueur, heure "2026-11-06T21"): [toutes, sonnet]}
        self._relire()

    # --- argent ---
    def _prix(self, modele, entree_totale):
        p = self.r.prix.get(modele)
        if p is None:
            raise KeyError(f"prix inconnu pour {modele}")
        seuil = p.get("au_dela_jetons") or 0
        if seuil and entree_totale > seuil and f"{modele}_au_dela" in self.r.prix:
            p = self.r.prix[f"{modele}_au_dela"]
        return p

    def cout_usd(self, modele, usage, lot=False):
        """usage : dict avec input_tokens, cache_creation_input_tokens, cache_read_input_tokens, output_tokens."""
        entree = int(usage.get("input_tokens", 0) or 0)
        ecrit = int(usage.get("cache_creation_input_tokens", 0) or 0)
        lu = int(usage.get("cache_read_input_tokens", 0) or 0)
        sortie = int(usage.get("output_tokens", 0) or 0)
        p = self._prix(modele, entree + ecrit + lu)
        prix_entree = p["lot_entree"] if lot else p["entree"]
        prix_sortie = p["lot_sortie"] if lot else p["sortie"]
        return (entree * prix_entree + ecrit * p["ecriture_cache_5min"] + lu * p["lecture_cache"] + sortie * prix_sortie) / 1e6

    def en_euros(self, usd):
        b = self.r.budget
        return usd / float(b["taux_usd_par_eur"]) * (1 + float(b["tva_pct"]) / 100.0)

    # --- journal ---
    def _relire(self):
        if not os.path.exists(self.chemin):
            return
        try:
            with io.open(self.chemin, encoding="utf-8", newline="") as f:
                lecteur = csv.DictReader(f)
                if lecteur.fieldnames != COLONNES:
                    raise ValueError("colonnes inattendues")
                for ligne in lecteur:
                    cout = float(ligne["cout_usd"])
                    self.total_usd += cout
                    self.jour_usd[ligne["jour"]] = self.jour_usd.get(ligne["jour"], 0.0) + cout
        except Exception as e:  # fichier illisible : on ne sait pas ce qui reste, on refuse d'appeler (IA3)
            self.bloque = f"journal des dépenses illisible ({e})"

    def noter(self, type_, modele, joueur, usage, attente_s, lot=False):
        cout = self.cout_usd(modele, usage, lot)
        t = self.horloge()
        jour = t.date().isoformat()
        with self.verrou:
            self.total_usd += cout
            self.jour_usd[jour] = self.jour_usd.get(jour, 0.0) + cout
            os.makedirs(os.path.dirname(self.chemin), exist_ok=True)
            neuf = not os.path.exists(self.chemin)
            with io.open(self.chemin, "a", encoding="utf-8", newline="") as f:
                w = csv.writer(f)
                if neuf:
                    w.writerow(COLONNES)
                w.writerow([t.isoformat(timespec="seconds"), jour, type_, modele, joueur or "",
                            usage.get("input_tokens", 0), usage.get("cache_creation_input_tokens", 0),
                            usage.get("cache_read_input_tokens", 0), usage.get("output_tokens", 0),
                            f"{cout:.6f}", f"{attente_s:.3f}"])
        return cout

    # --- plafonds ---
    def etat(self):
        jour = self.horloge().date().isoformat()
        b = self.r.budget
        jour_eur = self.en_euros(self.jour_usd.get(jour, 0.0))
        total_eur = self.en_euros(self.total_usd)
        return {"jour_eur": jour_eur, "total_eur": total_eur,
                "alerte": jour_eur >= b["plafond_jour_eur"] * b["alerte_pct"] / 100.0
                          or total_eur >= b["plafond_total_eur"] * b["alerte_pct"] / 100.0}

    def peut_appeler(self, joueur=None, sur_sonnet=False):
        """(vrai, None) si l'appel est permis ; sinon (faux, raison). Le quota se compte par joueur et par heure."""
        if self.bloque:
            return False, self.bloque
        b = self.r.budget
        e = self.etat()
        if e["total_eur"] >= b["plafond_total_eur"]:
            return False, "plafond total atteint"
        if e["jour_eur"] >= b["plafond_jour_eur"]:
            return False, "plafond du jour atteint"
        if joueur is not None:
            cle = (joueur, self.horloge().strftime("%Y-%m-%dT%H"))
            toutes, sonnet = self.par_joueur.get(cle, [0, 0])
            if toutes >= b["repliques_par_heure_joueur"]:
                return False, "quota du joueur atteint"
            if sur_sonnet and sonnet >= b["sonnet_par_heure_joueur"]:
                return False, "quota Sonnet du joueur atteint"
        return True, None

    def compter_replique(self, joueur, sur_sonnet):
        cle = (joueur, self.horloge().strftime("%Y-%m-%dT%H"))
        with self.verrou:
            c = self.par_joueur.setdefault(cle, [0, 0])
            c[0] += 1
            if sur_sonnet:
                c[1] += 1
