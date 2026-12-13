// Essais de collecter.sh contre un faux GitHub (un dépôt nu local) : lecture seule, branches lues, verrou.
// Lancer : node --test "Tools/tableau/tests/*.test.js" (il faut bash et git).
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const vm = require('node:vm');
const { execFileSync, spawn, spawnSync } = require('node:child_process');

const SCRIPT = path.join(__dirname, '..', 'collecter.sh');
const DEBUT = Math.floor(Date.now() / 1000) - 3600;

const PLAN = '## 5. Les tâches\n\n### J0 — Essai (semaine 1)\n\n| N° | Tâche | Qui | Dépend de | Taille |\n| --- | --- | --- | --- | --- |\n| T07b | **Policier qui poursuit** | I | — | M |\n';
const JOURNAL = '## Tâche en cours\n\n- Prochaine tâche : **T07b — policier**.\n\n## Tâches terminées\n\n| Date | Tâche |\n| --- | --- |\n';

function git(dossier, args, date) {
  const env = Object.assign({}, process.env, {
    GIT_AUTHOR_NAME: 'IbrahimTO', GIT_AUTHOR_EMAIL: 'i@exemple.fr',
    GIT_COMMITTER_NAME: 'IbrahimTO', GIT_COMMITTER_EMAIL: 'i@exemple.fr',
  });
  if (date) env.GIT_AUTHOR_DATE = env.GIT_COMMITTER_DATE = '@' + date + ' +0000';
  return execFileSync('git', ['-C', dossier, ...args], { encoding: 'utf8', env, stdio: ['ignore', 'pipe', 'pipe'] }).trim();
}

function ecrire(dossier, chemin, texte) {
  fs.mkdirSync(path.dirname(path.join(dossier, chemin)), { recursive: true });
  fs.writeFileSync(path.join(dossier, chemin), texte);
}

// Un envoi daté (les dates comptent pour choisir entre main et une branche).
function envoyer(dossier, branche, minute, message) {
  git(dossier, ['add', '-A']);
  git(dossier, ['commit', '-q', '-m', message], DEBUT + minute * 60);
  git(dossier, ['push', '-q', 'origin', branche]);
}

// Un faux GitHub, le PC « B » qui y envoie, et le PC « A » (chemin avec espace) qui lit le tableau de bord.
function monter() {
  const racine = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau github-'));
  const nu = path.join(racine, 'github.git');
  execFileSync('git', ['init', '-q', '--bare', '--initial-branch=main', nu]);
  const b = path.join(racine, 'PC B');
  execFileSync('git', ['clone', '-q', nu, b], { stdio: 'ignore' });
  git(b, ['checkout', '-q', '-B', 'main']);
  ecrire(b, '.gitignore', 'Saved/\n');   // comme le vrai projet
  ecrire(b, 'PROTOTYPE.md', PLAN);
  ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL);
  envoyer(b, 'main', 0, 'départ');
  const a = path.join(racine, 'PC A', 'HotPoint');
  execFileSync('git', ['clone', '-q', nu, a], { stdio: 'ignore' });
  fs.mkdirSync(path.join(a, 'Tools', 'tableau'), { recursive: true });
  fs.copyFileSync(SCRIPT, path.join(a, 'Tools', 'tableau', 'collecter.sh'));
  return { racine, a, b };
}

function collecter(a, ...options) {
  const sortie = execFileSync('bash', [path.join(a, 'Tools', 'tableau', 'collecter.sh'), ...options], { encoding: 'utf8' });
  const contexte = { window: {} };
  vm.runInNewContext(fs.readFileSync(path.join(a, 'Saved', 'Tableau', 'donnees.js'), 'utf8'), contexte);
  return { sortie, donnees: JSON.parse(JSON.stringify(contexte.window.TABLEAU_DONNEES)) };
}

// Un faux « git » placé devant le vrai : il note chaque appel, peut ralentir le fetch ou faire échouer une commande.
const VRAI_GIT = execFileSync('bash', ['-c', 'command -v git'], { encoding: 'utf8' }).trim();
function fauxGit(racine) {
  const dossier = path.join(racine, 'faux-git');
  fs.mkdirSync(dossier, { recursive: true });
  fs.writeFileSync(path.join(dossier, 'git'), [
    '#!/usr/bin/env bash',
    'printf "%s\\n" "$*" >> "$JOURNAL_GIT"',
    'case " $* " in *" fetch "*) [ -n "${GIT_LENT:-}" ] && sleep "$GIT_LENT" ;; esac',
    'if [ -n "${GIT_ECHEC:-}" ]; then case "$*" in *"$GIT_ECHEC"*) exit 128 ;; esac; fi',
    'exec "' + VRAI_GIT + '" "$@"',
    '',
  ].join('\n'), { mode: 0o755 });
  const journal = path.join(racine, 'appels-git.txt');
  return {
    env: (extra) => Object.assign({}, process.env, { PATH: dossier + path.delimiter + process.env.PATH, JOURNAL_GIT: journal }, extra || {}),
    appels: () => (fs.existsSync(journal) ? fs.readFileSync(journal, 'utf8').split('\n').filter(Boolean) : []),
    oublier: () => fs.rmSync(journal, { force: true }),
  };
}

function lancer(a, options, env) {
  return spawnSync('bash', [path.join(a, 'Tools', 'tableau', 'collecter.sh'), ...options], { encoding: 'utf8', env: env || process.env });
}

function lireDonnees(a) {
  const contexte = { window: {} };
  vm.runInNewContext(fs.readFileSync(path.join(a, 'Saved', 'Tableau', 'donnees.js'), 'utf8'), contexte);
  return JSON.parse(JSON.stringify(contexte.window.TABLEAU_DONNEES));
}

function reflog(dossier, ref) {
  try { return git(dossier, ['reflog', 'show', '--format=%H %gs', ref]); } catch (e) { return ''; }
}

test('la lecture de GitHub ne touche ni origin/* ni leur historique', () => {
  const { racine, a, b } = monter();
  try {
    const origine = git(a, ['rev-parse', 'refs/remotes/origin/main']);
    const historique = reflog(a, 'refs/remotes/origin/main');
    const statut = git(a, ['status', '-sb']);
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 20/10 | T05a (santé) |\n');
    envoyer(b, 'main', 1, 'journal sur main');
    const { donnees } = collecter(a);
    assert.equal(donnees.source, 'github');
    assert.equal(donnees.principale.sha, git(b, ['rev-parse', 'HEAD']));
    assert.equal(git(a, ['rev-parse', 'refs/remotes/origin/main']), origine);
    assert.equal(reflog(a, 'refs/remotes/origin/main'), historique);
    assert.equal(git(a, ['status', '-sb']), statut);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('PROCEDURE.md et TASKS/_INDEX.md sont lus et datés (organisation du 12/11)', () => {
  const { racine, a, b } = monter();
  try {
    ecrire(b, 'PROCEDURE.md', '# Procédure\n');
    ecrire(b, 'TASKS/_INDEX.md', '# Index\n');
    ecrire(b, 'PRODUCTION.md', '# Plan de production\n');   // pas lu : le tableau n'en a pas besoin
    envoyer(b, 'main', 1, 'procédure et index');
    const { donnees } = collecter(a);
    const lus = Object.keys(donnees.fichiers.main);
    assert.ok(lus.includes('PROCEDURE.md') && lus.includes('TASKS/_INDEX.md'), lus.join(', '));
    assert.ok(!lus.includes('PRODUCTION.md'));
    assert.match(Buffer.from(donnees.dates.main, 'base64').toString('utf8'), /^PROCEDURE\.md$/m);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('branches lues : seulement les récentes non fusionnées, et sans les documents que main a changés depuis', () => {
  const { racine, a, b } = monter();
  try {
    git(b, ['checkout', '-q', '-b', 'agent/collab/T07b-poursuite']);
    ecrire(b, 'TASKS/T07b-poursuite.md', '| Statut | en cours |\n');
    envoyer(b, 'agent/collab/T07b-poursuite', 1, 'fiche T07b');
    git(b, ['checkout', '-q', 'main']);
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 20/10 | T05a (santé) |\n');
    envoyer(b, 'main', 2, 'journal sur main');
    git(b, ['branch', '-q', 'agent/claude/T06a-deja-dans-main']);
    git(b, ['push', '-q', 'origin', 'agent/claude/T06a-deja-dans-main']);
    git(b, ['checkout', '-q', 'agent/collab/T07b-poursuite']);
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 21/10 | une ligne de la branche, écrite après |\n');
    envoyer(b, 'agent/collab/T07b-poursuite', 3, 'journal sur la branche, plus tard');
    git(b, ['checkout', '-q', '-b', 'agent/collab/T05b-ancienne', 'main']);
    ecrire(b, 'TASKS/T05b-pistolet.md', '| Statut | en cours |\n');
    git(b, ['add', '-A']);
    git(b, ['commit', '-q', '-m', 'vieille branche'], DEBUT - 30 * 86400);
    git(b, ['push', '-q', 'origin', 'agent/collab/T05b-ancienne']);

    const { donnees } = collecter(a);
    assert.deepEqual(donnees.branches.map((x) => [x.nom, x.avance]), [['agent/collab/T07b-poursuite', 2]]);
    assert.equal(Buffer.from(donnees.branches[0].auteur, 'base64').toString('utf8'), 'IbrahimTO');
    assert.deepEqual(Object.keys(donnees.fichiers['agent/collab/T07b-poursuite']), ['TASKS/T07b-poursuite.md']);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('un verrou laissé par une boucle disparue ne bloque pas la mise à jour ; une vraie boucle oui', async () => {
  const { racine, a } = monter();
  const autre = spawn('sleep', ['30']);
  let boucle = null;
  try {
    const verrou = path.join(a, 'Saved', 'Tableau', 'boucle.pid');
    fs.mkdirSync(path.dirname(verrou), { recursive: true });
    fs.writeFileSync(verrou, autre.pid + '\n');
    assert.equal(lancer(a, ['--boucle-active']).status, 1);
    assert.match(collecter(a).sortie, /GitHub lu/);

    boucle = spawn('bash', [path.join(a, 'Tools', 'tableau', 'collecter.sh'), '--boucle', '1', '--sans-reseau'], { stdio: 'ignore' });
    for (let i = 0; i < 50 && !(fs.existsSync(verrou) && fs.readFileSync(verrou, 'utf8').trim() === String(boucle.pid)); i++) {
      await new Promise((r) => setTimeout(r, 100));
    }
    const une = execFileSync('bash', [path.join(a, 'Tools', 'tableau', 'collecter.sh')], { encoding: 'utf8' });
    assert.match(une, /tourne déjà/);
    const deuxieme = execFileSync('bash', [path.join(a, 'Tools', 'tableau', 'collecter.sh'), '--boucle', '1'], { encoding: 'utf8' });
    assert.match(deuxieme, /tourne déjà/);
    assert.equal(lancer(a, ['--boucle-active']).status, 0);
  } finally {
    autre.kill();
    if (boucle) {
      const fin = new Promise((r) => boucle.on('exit', r));
      boucle.kill('SIGTERM');
      await fin;
    }
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('l\'heure des données est prise après la lecture de GitHub, même lente', () => {
  const { racine, a } = monter();
  try {
    const faux = fauxGit(racine);
    const debut = Math.floor(Date.now() / 1000);
    const r = lancer(a, [], faux.env({ GIT_LENT: '2' }));
    assert.equal(r.status, 0, r.stderr);
    assert.ok(lireDonnees(a).collecte >= debut + 2);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une commande Git qui échoue pendant l\'écriture garde l\'ancien fichier', () => {
  const { racine, a, b } = monter();
  try {
    collecter(a);
    const fichier = path.join(a, 'Saved', 'Tableau', 'donnees.js');
    const avant = fs.readFileSync(fichier, 'utf8');
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 20/10 | T05a (santé) |\n');
    envoyer(b, 'main', 1, 'un envoi : la lecture doit tout relire');
    const faux = fauxGit(racine);
    const r = lancer(a, [], faux.env({ GIT_ECHEC: ':PROTOTYPE.md' }));
    assert.notEqual(r.status, 0);
    assert.match(r.stdout + r.stderr, /incompl/);
    assert.equal(fs.readFileSync(fichier, 'utf8'), avant);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une erreur de Git sur une fiche de branche ne la fait pas passer pour supprimée', () => {
  const { racine, a, b } = monter();
  try {
    git(b, ['checkout', '-q', '-b', 'agent/collab/T07b-poursuite']);
    ecrire(b, 'TASKS/T07b-poursuite.md', '| Statut | en cours |\n');
    envoyer(b, 'agent/collab/T07b-poursuite', 1, 'fiche T07b');
    collecter(a);
    const fichier = path.join(a, 'Saved', 'Tableau', 'donnees.js');
    const avant = fs.readFileSync(fichier, 'utf8');
    ecrire(b, 'TASKS/T07b-poursuite.md', '| Statut | en cours |\n\nUn pas de plus.\n');
    envoyer(b, 'agent/collab/T07b-poursuite', 2, 'fiche T07b, suite');
    const faux = fauxGit(racine);
    const r = lancer(a, [], faux.env({ GIT_ECHEC: 'T07b-poursuite:TASKS/T07b-poursuite.md' }));
    assert.notEqual(r.status, 0);
    assert.equal(fs.readFileSync(fichier, 'utf8'), avant);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une fiche renommée sur une branche ne reste pas en double', () => {
  const { racine, a, b } = monter();
  try {
    // Une vraie fiche est longue : changer son statut la laisse assez semblable pour que Git y voie un renommage.
    const corps = Array.from({ length: 20 }, (_, i) => 'Ligne ' + i + ' de la fiche du policier IA.').join('\n');
    ecrire(b, 'TASKS/T07a-repere.md', '| Statut | à faire |\n' + corps);
    envoyer(b, 'main', 1, 'fiche T07a');
    git(b, ['checkout', '-q', '-b', 'agent/collab/T07a-policier']);
    git(b, ['mv', 'TASKS/T07a-repere.md', 'TASKS/T07a-policier.md']);
    ecrire(b, 'TASKS/T07a-policier.md', '| Statut | en cours |\n' + corps);
    envoyer(b, 'agent/collab/T07a-policier', 2, 'fiche renommée');
    const { donnees } = collecter(a);
    const fichiers = donnees.fichiers['agent/collab/T07a-policier'];
    assert.equal(fichiers['TASKS/T07a-repere.md'], null);
    assert.equal(typeof fichiers['TASKS/T07a-policier.md'], 'string');
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('rien n\'a bougé : la lecture ne relit pas les documents, et relit tout dès qu\'un envoi arrive', () => {
  const { racine, a, b } = monter();
  try {
    const faux = fauxGit(racine);
    assert.equal(lancer(a, [], faux.env()).status, 0);
    assert.ok(faux.appels().some((x) => / show /.test(' ' + x + ' ')));
    const premier = lireDonnees(a);
    faux.oublier();
    assert.equal(lancer(a, [], faux.env()).status, 0);
    assert.deepEqual(faux.appels().filter((x) => / (show|ls-tree|log|diff) /.test(' ' + x + ' ')), []);
    const second = lireDonnees(a);
    assert.ok(second.collecte >= premier.collecte);
    assert.deepEqual(Object.assign({}, second, { collecte: 0, github: null }), Object.assign({}, premier, { collecte: 0, github: null }));
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 20/10 | T05a (santé) |\n');
    envoyer(b, 'main', 3, 'nouvel envoi');
    faux.oublier();
    assert.equal(lancer(a, [], faux.env()).status, 0);
    assert.equal(lireDonnees(a).principale.sha, git(b, ['rev-parse', 'HEAD']));
    assert.ok(faux.appels().some((x) => / show /.test(' ' + x + ' ')));
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une empreinte que Git n\'a pas pu calculer ne fait pas garder de vieilles données', () => {
  const { racine, a } = monter();
  try {
    const faux = fauxGit(racine);
    const sansBranchesDuPC = faux.env({ GIT_ECHEC: 'refs/heads/' });   // seule l'empreinte lit refs/heads/
    assert.equal(lancer(a, [], sansBranchesDuPC).status, 0);
    assert.equal(lireDonnees(a).non_envoyes, 0);
    ecrire(a, 'TASKS/_JOURNAL.md', JOURNAL);
    git(a, ['add', '-A']);
    git(a, ['commit', '-q', '-m', 'un envoi pas encore parti']);
    assert.equal(lancer(a, [], sansBranchesDuPC).status, 0);
    assert.equal(lireDonnees(a).non_envoyes, 1);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une lecture figée écrite à la place des vraies données n\'est pas gardée par le raccourci', () => {
  const { racine, a, b } = monter();
  try {
    const depart = git(b, ['rev-parse', 'HEAD']);
    ecrire(b, 'TASKS/_JOURNAL_COLLAB.md', JOURNAL + '| 20/10 | T05a (santé) |\n');
    envoyer(b, 'main', 1, 'un envoi après le départ');
    collecter(a);
    assert.equal(lancer(a, ['--figer', depart]).status, 0);   // sans --sortie : écrit dans Saved/Tableau/donnees.js
    assert.equal(lireDonnees(a).source, 'fige');
    assert.equal(lancer(a, []).status, 0);
    const d = lireDonnees(a);
    assert.equal(d.source, 'github');
    assert.equal(d.principale.sha, git(b, ['rev-parse', 'HEAD']));
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('une commande Git qui échoue avant l\'écriture (branches, envois pas partis) garde l\'ancien fichier, et la suite relit tout', () => {
  const { racine, a, b } = monter();
  try {
    collecter(a);
    const fichier = path.join(a, 'Saved', 'Tableau', 'donnees.js');
    git(b, ['checkout', '-q', '-b', 'agent/collab/T07b-poursuite']);
    ecrire(b, 'TASKS/T07b-poursuite.md', '| Statut | en cours |\n');
    envoyer(b, 'agent/collab/T07b-poursuite', 1, 'fiche T07b');
    const faux = fauxGit(racine);
    for (const panne of ['rev-list --count refs/tableau/main..', 'merge-base refs/tableau/main', 'for-each-ref --format=%(refname)%09', '--not --glob=refs/tableau/*']) {
      const avant = fs.readFileSync(fichier, 'utf8');
      const r = lancer(a, [], faux.env({ GIT_ECHEC: panne }));
      assert.notEqual(r.status, 0, panne);
      assert.equal(fs.readFileSync(fichier, 'utf8'), avant, panne);
    }
    assert.equal(lancer(a, []).status, 0);
    assert.deepEqual(lireDonnees(a).branches.map((x) => x.nom), ['agent/collab/T07b-poursuite']);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});

test('un verrou périmé qui porte le numéro du programme qui demande ne passe pas pour une boucle', () => {
  const { racine, a } = monter();
  try {
    const verrou = path.join(a, 'Saved', 'Tableau', 'boucle.pid');
    fs.mkdirSync(path.dirname(verrou), { recursive: true });
    const script = path.join(a, 'Tools', 'tableau', 'collecter.sh');
    // « exec » garde le numéro : le verrou porte alors celui du programme qui demande (comme après un redémarrage).
    const r = spawnSync('bash', ['-c', 'echo $$ > "$1"; exec bash "$2" --boucle-active', '_', verrou, script], { encoding: 'utf8' });
    assert.equal(r.status, 1);
    const lecture = spawnSync('bash', ['-c', 'echo $$ > "$1"; exec bash "$2"', '_', verrou, script], { encoding: 'utf8' });
    assert.equal(lecture.status, 0, lecture.stderr);
    assert.match(lecture.stdout, /GitHub lu/);
  } finally {
    fs.rmSync(racine, { recursive: true, force: true });
  }
});
