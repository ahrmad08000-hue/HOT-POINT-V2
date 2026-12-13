#!/usr/bin/env bash
# Tableau de bord du projet (T00d) : lit l'état du projet sur GitHub et écrit Saved/Tableau/donnees.js,
# que la page Tools/tableau/tableau.html relit chaque minute. Lancé par Tools/Tableau_de_bord.bat.
#
# Usage (Git Bash sous Windows, ou bash sous Linux), depuis n'importe quel dossier :
#   bash Tools/tableau/collecter.sh                  une lecture (rien si la boucle tourne déjà)
#   bash Tools/tableau/collecter.sh --boucle 60      une lecture par minute ; une seule boucle à la fois
#   bash Tools/tableau/collecter.sh --boucle-active  code 0 si la boucle tourne, 1 sinon (pour le .bat)
#   bash Tools/tableau/collecter.sh --sans-reseau    sans demander à GitHub (dernières branches connues)
#   bash Tools/tableau/collecter.sh --figer 73bf319 --sortie <fichier>   état d'un commit, sans réseau (tests)
#
# Lecture seule. Le seul accès au réseau range les branches de GitHub dans refs/tableau/* ; --refmap= empêche Git
# de mettre aussi origin/* à jour au passage. Ni FETCH_HEAD ni rangement automatique : rien ne change pour main,
# les branches, origin/*, l'index ou les fichiers, et aucun fichier LFS n'est téléchargé. Le reste ne fait que lire Git.
set -u

# Git Bash lancé depuis Windows (le .bat) : s'assurer que git, base64 et les autres outils sont trouvés.
for d in /mingw64/bin /usr/bin; do
  if [ -d "$d" ]; then case ":$PATH:" in *":$d:"*) ;; *) PATH="$d:$PATH" ;; esac; fi
done

RACINE="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DOSSIER="$RACINE/Saved/Tableau"
SORTIE_PAR_DEFAUT="$DOSSIER/donnees.js"
SORTIE="$SORTIE_PAR_DEFAUT"
VERROU="$DOSSIER/boucle.pid"
DERNIERE_LECTURE="$DOSSIER/derniere_lecture"
JOURS_MAX=14          # une branche sans envoi depuis plus longtemps est ignorée
MAX_COMMITS=30        # derniers envois lus, sur main et sur chaque branche en cours
MAX_HISTOIRE=2000     # envois lus pour dater les documents (le projet en fait plus de 1 000 en trois semaines)
# Depuis le 29/11, le plan est dans TASKS/PRODUCTION-AAA/ : les lots (01_… à 08_…) et l'ordre de construction (90_…).
MOTIF_PRODUCTION='TASKS/PRODUCTION-AAA/(0[1-8]|90)_[^/]+\.md'
VERSION_DU_SCRIPT=4   # à augmenter quand le contenu des données change : force une lecture complète

MODE=une-fois
INTERVALLE=60
RESEAU=1
FIGER=""
while [ $# -gt 0 ]; do
  case "$1" in
    --une-fois) MODE=une-fois ;;
    --boucle) MODE=boucle; INTERVALLE="${2:-60}"; shift ;;
    --boucle-active) MODE=etat ;;
    --sans-reseau) RESEAU=0 ;;
    --figer) FIGER="${2:?commit manquant après --figer}"; RESEAU=0; shift ;;
    --sortie) SORTIE="${2:?fichier manquant après --sortie}"; shift ;;
    *) echo "Option inconnue : $1" >&2; exit 2 ;;
  esac
  shift
done

git_() { git -C "$RACINE" -c core.quotepath=off "$@"; }
b64() { base64 | tr -d '\r\n'; }
heure() { date +%H:%M:%S; }
nombre() { case "${1:-}" in ''|*[!0-9]*) printf '0' ;; *) printf '%s' "$1" ;; esac; }

# ---------- GitHub ----------

recuperer() {
  GITHUB_OK=false
  GITHUB_MESSAGE=""
  if [ "$RESEAU" = 0 ]; then GITHUB_MESSAGE="lecture sans réseau"; return 0; fi
  local delai="" erreur
  if timeout --version >/dev/null 2>&1; then delai="timeout 60"; fi
  if erreur=$(GIT_TERMINAL_PROMPT=0 GCM_INTERACTIVE=never $delai git -C "$RACINE" -c gc.auto=0 -c maintenance.auto=false \
      fetch --quiet --prune --no-tags --no-write-fetch-head --refmap= origin '+refs/heads/*:refs/tableau/*' 2>&1); then
    GITHUB_OK=true
    mkdir -p "$DOSSIER" && date +%s > "$DERNIERE_LECTURE"
  else
    GITHUB_MESSAGE=$(printf '%s\n' "$erreur" | grep -v '^[[:space:]]*$' | tail -n 1)
    [ -n "$GITHUB_MESSAGE" ] || GITHUB_MESSAGE="git fetch a échoué"
  fi
}

# ---------- Références ----------

choisir_references() {
  if [ -n "$FIGER" ]; then
    PRINCIPALE=$(git_ rev-parse --verify --quiet "$FIGER^{commit}") || { echo "Commit introuvable : $FIGER" >&2; return 1; }
    ESPACE=""
    SOURCE=fige
    GITHUB_OK=true
    DERNIERE=$MAINTENANT
    return 0
  fi
  if git_ show-ref --verify --quiet refs/tableau/main; then
    ESPACE=refs/tableau; SOURCE=github
  elif git_ show-ref --verify --quiet refs/remotes/origin/main; then
    ESPACE=refs/remotes/origin; SOURCE=copie-locale
  else
    ESPACE=""; SOURCE=copie-locale
  fi
  if [ -n "$ESPACE" ]; then PRINCIPALE="$ESPACE/main"; else PRINCIPALE=refs/heads/main; fi
  git_ rev-parse --verify --quiet "$PRINCIPALE^{commit}" >/dev/null || { echo "Branche main introuvable dans $RACINE" >&2; return 1; }
  DERNIERE=$(nombre "$(cat "$DERNIERE_LECTURE" 2>/dev/null)")
}

# Ce dont dépendent les données : les branches de GitHub (ou leur copie), celles de ce PC (envois pas encore
# partis), le jour (âge des branches), la source et la version du script. Si rien n'a bougé, inutile de tout relire.
# Son empreinte est rangée dans donnees.js : un fichier écrit autrement (--figer, autre version) est relu en entier.
signature() {
  printf 'version %s\nsource %s\njour %s\nprincipale %s\n' "$VERSION_DU_SCRIPT" "$SOURCE" "$(date +%Y%m%d)" "$PRINCIPALE"
  if [ -n "$ESPACE" ]; then git_ for-each-ref --format='%(refname) %(objectname)' "$ESPACE/" || return 1; fi
  git_ for-each-ref --format='%(refname) %(objectname)' refs/heads/
}

# Branches en cours : des envois absents de main, un ancêtre commun avec main, un envoi de moins de JOURS_MAX jours.
# Une ligne par branche : nom court, référence, sha, date, auteur, envois d'avance, ancêtre commun.
# Une commande Git qui échoue met ECHEC à 1 : la lecture est alors incomplète et l'ancien fichier est gardé.
lire_branches() {
  BRANCHES=()
  [ -n "$ESPACE" ] || return 0
  local ref sha date auteur court avance base code liste
  liste=$(git_ for-each-ref --format='%(refname)%09%(objectname)%09%(committerdate:unix)%09%(authorname)' "$ESPACE/") || { ECHEC=1; return 0; }
  while IFS=$'\t' read -r ref sha date auteur; do
    [ -n "$ref" ] || continue
    court=${ref#"$ESPACE/"}
    case "$court" in main|HEAD|*[!A-Za-z0-9._/-]*) continue ;; esac
    [ $((MAINTENANT - date)) -le $((JOURS_MAX * 86400)) ] || continue
    avance=$(git_ rev-list --count "$PRINCIPALE..$ref" 2>/dev/null) || { ECHEC=1; continue; }
    [ "$avance" -gt 0 ] || continue
    # Code 1 : aucun ancêtre commun avec main, la branche est sautée ; un autre code : Git a échoué.
    base=$(git_ merge-base "$PRINCIPALE" "$ref" 2>/dev/null); code=$?
    if [ "$code" = 1 ]; then continue; elif [ "$code" != 0 ]; then ECHEC=1; continue; fi
    BRANCHES+=("$court"$'\t'"$ref"$'\t'"$sha"$'\t'"$date"$'\t'"$auteur"$'\t'"$avance"$'\t'"$base")
  done <<< "$liste"
}

compter_non_envoyes() {
  NON_ENVOYES=0
  [ "$SOURCE" != fige ] && [ -n "$ESPACE" ] || return 0
  NON_ENVOYES=$(git_ rev-list --count --since=$JOURS_MAX.days --branches --not --glob="$ESPACE/*" 2>/dev/null) || { NON_ENVOYES=0; ECHEC=1; }
}

# ---------- Fichier de données ----------

lecture_incomplete() {
  echo "$(heure)  lecture incomplète (une commande Git a échoué) : l'ancien tableau est gardé" >&2
  return 1
}

encoder_objet() {
  git_ show "$1" | b64
  [ "${PIPESTATUS[0]}" = 0 ] || ECHEC=1
}

encoder_log() {
  git_ log "$@" | b64
  [ "${PIPESTATUS[0]}" = 0 ] || ECHEC=1
}

documents_de() {
  local liste
  liste=$(git_ ls-tree --name-only "$1" -- TASKS/ TASKS/PRODUCTION-AAA/ PROCEDURE.md PROTOTYPE.md GAME_DESIGN.md) || return 1
  printf '%s\n' "$liste" | grep -E "^(TASKS/[^/]+\.md|$MOTIF_PRODUCTION|PROCEDURE\.md|PROTOTYPE\.md|GAME_DESIGN\.md)\$"
  return 0
}

nom_sur() { case "$1" in *'"'*|*'\'*) return 1 ;; *) return 0 ;; esac; }

ecrire_fichiers() {
  local premier=1 chemin ligne court ref sha date auteur avance base liste change_sur_main etat
  liste=$(documents_de "$PRINCIPALE") || ECHEC=1
  printf '"fichiers": {\n  "main": {'
  while IFS= read -r chemin; do
    [ -n "$chemin" ] && nom_sur "$chemin" || continue
    [ $premier = 1 ] || printf ','
    premier=0
    printf '\n    "%s": "' "$chemin"; encoder_objet "$PRINCIPALE:$chemin"; printf '"'
  done <<< "$liste"
  printf '\n  }'
  for ligne in "${BRANCHES[@]+"${BRANCHES[@]}"}"; do
    IFS=$'\t' read -r court ref sha date auteur avance base <<< "$ligne"
    printf ',\n  "%s": {' "$court"
    premier=1
    # --no-renames : une fiche renommée apparaît comme supprimée (D, écrite null) sous son ancien nom.
    change_sur_main=$(git_ diff --no-renames --name-only "$base" "$PRINCIPALE" -- TASKS/) || ECHEC=1
    liste=$(git_ diff --no-renames --name-status "$base" "$ref" -- TASKS/) || ECHEC=1
    while IFS=$'\t' read -r etat chemin; do
      [[ "$chemin" =~ ^TASKS/[^/]+\.md$ || "$chemin" =~ ^$MOTIF_PRODUCTION$ ]] && nom_sur "$chemin" || continue
      # Changé aussi sur main depuis le départ de la branche : la version de main reste, jusqu'à la fusion.
      printf '%s\n' "$change_sur_main" | grep -qxF -- "$chemin" && continue
      [ $premier = 1 ] || printf ','
      premier=0
      if [ "$etat" = D ]; then
        printf '\n    "%s": null' "$chemin"
      else
        printf '\n    "%s": "' "$chemin"; encoder_objet "$ref:$chemin"; printf '"'
      fi
    done <<< "$liste"
    printf '\n  }'
  done
  printf '\n},\n'
}

ecrire_journaux_git() {
  local ligne court ref sha date auteur avance base
  local format_commits='%H%x09%ct%x09%an%x09%s'
  printf '"dates": {\n  "main": "'
  encoder_log -n $MAX_HISTOIRE --no-renames --format=@%ct --name-only "$PRINCIPALE" -- TASKS/ PROCEDURE.md PROTOTYPE.md GAME_DESIGN.md
  printf '"'
  for ligne in "${BRANCHES[@]+"${BRANCHES[@]}"}"; do
    IFS=$'\t' read -r court ref sha date auteur avance base <<< "$ligne"
    printf ',\n  "%s": "' "$court"; encoder_log --no-renames --format=@%ct --name-only "$base..$ref" -- TASKS/; printf '"'
  done
  printf '\n},\n"commits": {\n  "main": "'
  encoder_log -n $MAX_COMMITS --format="$format_commits" "$PRINCIPALE"
  printf '"'
  for ligne in "${BRANCHES[@]+"${BRANCHES[@]}"}"; do
    IFS=$'\t' read -r court ref sha date auteur avance base <<< "$ligne"
    printf ',\n  "%s": "' "$court"; encoder_log -n $MAX_COMMITS --format="$format_commits" "$PRINCIPALE..$ref"; printf '"'
  done
  printf '\n},\n'
}

ecrire_donnees() {
  local empreinte="$1" premier=1 ligne court ref sha date auteur avance base sha_main date_main
  local tmp="$SORTIE.$$.tmp"
  [ "$ECHEC" = 0 ] || { lecture_incomplete; return 1; }
  mkdir -p "$(dirname "$SORTIE")" || return 1
  sha_main=$(git_ rev-parse "$PRINCIPALE") || ECHEC=1
  date_main=$(git_ log -1 --format=%ct "$PRINCIPALE") || ECHEC=1
  {
    printf '// Données du tableau de bord, écrites par Tools/tableau/collecter.sh : ne pas modifier à la main.\n'
    printf 'window.TABLEAU_DONNEES = {\n"version": 1,\n"collecte": %s,\n"source": "%s",\n"empreinte": "%s",\n' "$MAINTENANT" "$SOURCE" "$empreinte"
    printf '"github": {"ok": %s, "message": "%s", "derniere": %s},\n' "$GITHUB_OK" "$(printf '%s' "$GITHUB_MESSAGE" | b64)" "$(nombre "$DERNIERE")"
    printf '"principale": {"nom": "main", "sha": "%s", "date": %s},\n' "$sha_main" "$(nombre "$date_main")"
    printf '"branches": ['
    for ligne in "${BRANCHES[@]+"${BRANCHES[@]}"}"; do
      IFS=$'\t' read -r court ref sha date auteur avance base <<< "$ligne"
      [ $premier = 1 ] || printf ','
      premier=0
      printf '\n  {"nom": "%s", "sha": "%s", "date": %s, "auteur": "%s", "avance": %s}' \
        "$court" "$sha" "$(nombre "$date")" "$(printf '%s' "$auteur" | b64)" "$(nombre "$avance")"
    done
    printf '\n],\n'
    ecrire_fichiers
    ecrire_journaux_git
    printf '"non_envoyes": %s\n};\n' "$(nombre "$NON_ENVOYES")"
  } > "$tmp" || ECHEC=1
  if [ "$ECHEC" != 0 ]; then
    rm -f "$tmp"
    lecture_incomplete
    return 1
  fi
  mv -f "$tmp" "$SORTIE"
}

# Rien n'a bougé : seules l'heure des données et l'état de GitHub changent (~25 programmes par lecture au lieu de ~250).
rafraichir_entete() {
  local tmp="$SORTIE.$$.tmp" message
  message=$(printf '%s' "$GITHUB_MESSAGE" | b64)
  sed -e "s|^\"collecte\": [0-9]*,\$|\"collecte\": $MAINTENANT,|" \
      -e "s|^\"github\": .*\$|\"github\": {\"ok\": $GITHUB_OK, \"message\": \"$message\", \"derniere\": $(nombre "$DERNIERE")},|" \
      "$SORTIE" > "$tmp" || { rm -f "$tmp"; return 1; }
  grep -q "^\"collecte\": $MAINTENANT,\$" "$tmp" || { rm -f "$tmp"; return 1; }
  mv -f "$tmp" "$SORTIE"
}

une_lecture() {
  local actuelle empreinte=""
  ECHEC=0
  recuperer
  MAINTENANT=$(date +%s)   # l'heure des données : après la lecture de GitHub, même lente
  choisir_references || return 1
  if [ -z "$FIGER" ]; then
    # Empreinte que Git n'a pas pu calculer : vide, donc pas de raccourci et tout est relu.
    if actuelle=$(signature); then empreinte=$(printf '%s\n' "$actuelle" | git_ hash-object --stdin) || empreinte=""; fi
    if [ -n "$empreinte" ] && [ -f "$SORTIE" ] && grep -qxF "\"empreinte\": \"$empreinte\"," "$SORTIE" && rafraichir_entete; then
      return 0
    fi
  fi
  lire_branches
  compter_non_envoyes
  ecrire_donnees "$empreinte"
}

boucle_vivante() {
  local pid
  pid=$(cat "$VERROU" 2>/dev/null) || return 1
  case "$pid" in ''|*[!0-9]*) return 1 ;; esac
  # Après un redémarrage, les numéros sont repris : le verrou peut porter celui du programme qui demande,
  # ou celui d'un autre programme. Il faut que ce soit une boucle de ce script, et pas soi-même.
  [ "$pid" != "$$" ] || return 1
  kill -0 "$pid" 2>/dev/null || return 1
  if [ -r "/proc/$pid/cmdline" ]; then
    tr '\0' ' ' < "/proc/$pid/cmdline" 2>/dev/null | grep -q 'collecter\.sh.* --boucle [0-9]' || return 1
  fi
  return 0
}

prendre_verrou() {
  boucle_vivante && return 1
  rm -f "$VERROU"
  ( set -o noclobber; printf '%s\n' "$$" > "$VERROU" ) 2>/dev/null
}

annoncer() {
  if [ "$GITHUB_OK" = true ]; then echo "$(heure)  GitHub lu, tableau à jour"; else echo "$(heure)  GitHub injoignable : $GITHUB_MESSAGE"; fi
}

if [ "$MODE" = etat ]; then
  boucle_vivante
  exit $?
fi

git_ rev-parse --git-dir >/dev/null 2>&1 || { echo "Pas de dépôt Git dans $RACINE" >&2; exit 1; }

if [ "$MODE" = boucle ]; then
  mkdir -p "$DOSSIER"
  if ! prendre_verrou; then echo "La mise à jour du tableau de bord tourne déjà."; exit 0; fi
  trap 'rm -f "$VERROU"' EXIT
  trap 'exit 0' INT TERM HUP
  echo "Tableau de bord : mise à jour toutes les $INTERVALLE s. Fermer cette fenêtre arrête la mise à jour."
  while :; do
    if une_lecture; then annoncer; else echo "$(heure)  lecture impossible (voir ci-dessus)"; fi
    sleep "$INTERVALLE"
  done
fi

if [ -z "$FIGER" ] && [ "$SORTIE" = "$SORTIE_PAR_DEFAUT" ] && boucle_vivante; then
  echo "La mise à jour automatique tourne déjà : rien à faire."
  exit 0
fi
une_lecture || exit 1
annoncer
