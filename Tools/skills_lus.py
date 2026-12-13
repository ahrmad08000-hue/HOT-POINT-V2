"""Contrôle des skills : ce que chaque session a ouvert et annoncé (lecture seule des historiques de Claude Code).

  python -I -B Tools/skills_lus.py [jours]      (2 jours par défaut)

Pour chaque session : les skills de `.claude/skills/` réellement ouverts, ceux annoncés (« Skills utilisés : … ») et ceux
annoncés sans avoir été ouverts depuis le début de la session. Rien n'est écrit ni installé.
"""
import json
import os
import re
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

RACINE = Path(__file__).resolve().parent.parent
SKILLS = sorted((p.name for p in (RACINE / ".claude" / "skills").iterdir() if p.is_dir()), key=len, reverse=True)
HISTOIRES = Path.home() / ".claude" / "projects" / re.sub(r"[^A-Za-z0-9]", "-", str(RACINE))
MOTIF = re.compile(r"(?<![a-z0-9-])(" + "|".join(map(re.escape, SKILLS)) + r")(?![a-z0-9-])")
LECTURE = re.compile(r"\b(cat|sed|head|tail|grep|awk|Get-Content)\b")


def ouverts(outil, entree):
    """Les skills qu'un appel d'outil ouvre (outil Skill, Read, ou lecture dans un terminal)."""
    if outil == "Skill":
        return {entree.get("skill", "")} & set(SKILLS)
    if outil == "Read":
        texte = str(entree.get("file_path", "")).replace("\\", "/")
    elif outil in ("Bash", "PowerShell"):
        texte = str(entree.get("command", "")).replace("\\", "/")
        texte = texte.split("<<")[0]  # un texte écrit dans un fichier n'est pas une lecture
        if not LECTURE.search(texte):
            return set()
    else:
        return set()
    if "skills" not in texte:
        return set()
    if re.search(r"\$\{?\w+\}?/(SKILL\.md|references)", texte):  # boucle « for s in a b c »
        return set(MOTIF.findall(texte))
    return {s for s in SKILLS if re.search(r"(?<![a-z0-9-])" + re.escape(s) + r"/(SKILL\.md|references)", texte)}


def lire(fichier, depuis):
    titre, ouv, annonces, jamais, outils = "", set(), set(), set(), 0
    for ligne in open(fichier, encoding="utf-8", errors="replace"):
        try:
            d = json.loads(ligne)
        except ValueError:
            continue
        if d.get("type") in ("custom-title", "ai-title"):
            titre = d.get("customTitle") or d.get("aiTitle") or titre
        contenu = (d.get("message") or {}).get("content")
        if d.get("type") != "assistant" or not isinstance(contenu, list):
            continue
        recent = d.get("timestamp", "") >= depuis
        for bloc in contenu:
            if bloc.get("type") == "tool_use":
                trouves = ouverts(bloc.get("name", ""), bloc.get("input") or {})
                jamais -= trouves  # annoncé puis ouvert juste après : en règle
                if recent:
                    outils += 1
                    ouv |= trouves
                ouv_total.setdefault(fichier, set()).update(trouves)
            elif bloc.get("type") == "text" and recent:
                for m in re.finditer(r"Skills? (?:utilisés?|lus?)\**\s*:([^\n]{0,300})", bloc["text"]):
                    noms = set(MOTIF.findall(m.group(1)))
                    annonces |= noms
                    jamais |= noms - ouv_total.get(fichier, set())
    return titre, ouv, annonces, jamais, outils


ouv_total = {}


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    jours = float(sys.argv[1]) if len(sys.argv) > 1 else 2
    limite = time.time() - jours * 86400
    depuis = datetime.fromtimestamp(limite, timezone.utc).strftime("%Y-%m-%dT%H:%M")
    fichiers = [f for f in HISTOIRES.glob("*.jsonl") if f.stat().st_mtime >= limite]
    for f in sorted(fichiers, key=lambda f: f.stat().st_mtime, reverse=True):
        titre, ouv, annonces, jamais, outils = lire(f, depuis)
        if outils < 10:
            continue
        print(f"## {titre or '(sans titre)'} [{f.stem[:8]}]")
        print(f"   ouverts  : {', '.join(sorted(ouv)) or 'aucun'}")
        print(f"   annoncés : {', '.join(sorted(annonces)) or 'aucun'}")
        if jamais:
            print(f"   ANNONCÉS SANS ÊTRE OUVERTS : {', '.join(sorted(jamais))}")


if __name__ == "__main__":
    main()
