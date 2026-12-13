// Tests du tableau de bord (T00d) sur l'organisation du 12/11 : les étapes de PROCEDURE.md §3 et l'état de chaque
// fiche dans TASKS/_INDEX.md remplacent le plan de PROTOTYPE.md (supprimé).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
process.env.TZ = 'Europe/Paris';
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const b64 = (texte) => Buffer.from(texte, 'utf8').toString('base64');
const instant = (iso) => Date.parse(iso) / 1000;
const COLLECTE = '2026-11-12T10:00:00+01:00';

const PROCEDURE = `# POINT CHAUD — Ta procédure (créateur)

## 1. Le jeu en 5 lignes

- **Jeu de tir à extraction, police contre bandits** : 7 contre 7.

## 3. Les étapes du projet, dans l'ordre

Coche une étape quand sa ligne « Terminé quand » est vraie. Ne saute pas d'étape.

- [x] **Étape 0 — Vider la file d'essais.** 2 fiches attendent ta note (liste : \`TASKS/_INDEX.md\`, groupe A).
  - Toi : jouer, noter sur 20.
  - Terminé quand : chaque fiche du groupe A a ta note.
- [ ] **Étape 1 — La carte à 2 km²** (fiche \`TM3-ville-neuve\`). Réduire la ville.
  - Toi : un tour en voiture et à pied, note sur 20.
  - Terminé quand : la carte fait 1,8 à 2,2 km² et tu as noté.
- [ ] **Étape 2 — Le style** (fiche \`TSA-style-allege\`). Peut se faire en même temps que l'étape 1.
  - Toi : **choisir une des 3 versions** (arrêt bloquant).
  - Terminé quand : tout le projet est converti.
- [ ] **Étape 3 — Le bâtiment pilote** (fiche \`TBE-batiments-exploitables\`, vague 0).
  - Toi : l'essayer, note sur 20.
  - Terminé quand : note de 18 ou plus.
- [ ] **Étape 5 — La première partie complète.** Deux camps.
  - Toi : jouer une partie à 2 joueurs ou plus, note sur 20.
  - Terminé quand : une partie se joue du début à la fin sans blocage.

## 4. Les phrases à donner à la session chef

- Démarrer une étape.
`;

const INDEX = `# Index des fiches — où en est chaque tâche

## A. Attend l'essai du créateur (note sur 20)

| Fiche | Ce qu'il faut essayer | Lanceur | Étape |
| --- | --- | --- | --- |
| \`T02u-glisse-turbo\` | Turbo doublé (livraison 1) | \`Tools\\Essayer_poursuite.bat\` | 0 |

## B. En cours

| Fiche | État | Étape |
| --- | --- | --- |
| \`TM3-ville-neuve\` | Carte **à ramener à 2 km²** | 1 |
| \`T02q-effets-cameras\` | En pause : photos et lanceur restants | 0 |

## C. Étude faite, code à écrire

| Fiche | Système | Étape |
| --- | --- | --- |
| \`TBE-batiments-exploitables\` | Entrer dans tous les bâtiments | 3 à 7 |

## D. À faire, pas commencé

| Fiche | Système | Étape |
| --- | --- | --- |
| \`T02h-degats-voitures\` | Dégâts, « moteur cassé » | 1 |

## E. Fait côté code

| Fiche | Système |
| --- | --- |
| \`T05b-pistolet-tir-serveur\` | Pistolet, tir décidé par le serveur (4 tests verts) |

## F. Études et méthodes (à lire, rien à exécuter)

- Méthodes : \`TM2-methode-civils\`.
`;

// Une fiche : titre, Statut et Agent ; une liste « Terminé quand » de « coches » cases cochées sur « total ».
function fiche(titre, statut, agent, coches = 0, total = 0) {
  const cases = [];
  for (let i = 0; i < total; i++) cases.push((i < coches ? '- [x] ' : '- [ ] ') + 'critère ' + (i + 1));
  return `# ${titre}

| Champ | Valeur |
| --- | --- |
| Statut | ${statut} |
| Agent | ${agent} |

## Terminé quand

${cases.join('\n')}
`;
}

const journal = (enCours, terminees) => `# Journal

## Tâche en cours

- ${enCours}

## Tâches terminées

| Date | Tâche |
| --- | --- |
${terminees.join('\n')}

## En attente du créateur

| Arrêt | Bloquant ? | Question | Réponse |
| --- | --- | --- | --- |
`;

const FICHIERS = {
  'PROCEDURE.md': PROCEDURE,
  'TASKS/_INDEX.md': INDEX,
  'GAME_DESIGN.md': '# Règles\n\n## 1. Le jeu en une phrase\n\nUn jeu de tir à extraction, police contre bandits.\n',
  'TASKS/_JOURNAL.md': journal('**TM3 — la ville neuve, à ramener à 2 km²** (12/11).', ['| 10/11 | TBE (étude du bâtiment pilote) |']),
  'TASKS/_JOURNAL_COLLAB.md': journal('**22/10 (soir) : T05b terminée côté code et fusionnée**.', ['| 22/10 (soir) | T05b (pistolet) |']),
  'TASKS/T02u-glisse-turbo.md': fiche('T02u — Turbo encore doublé', 'en cours : livraison 1 faite, essai du créateur attendu', "Claude Code d'Ahrmad, session conduite"),
  'TASKS/TM3-ville-neuve.md': fiche('TM3 — Une ville à nous, de zéro', '**À ramener à 2 km²**', "Claude Code, ordinateur d'Ahrmad", 1, 4),
  'TASKS/T02q-effets-cameras.md': fiche('T02q — Effets et caméras', 'en cours', "Claude Code d'Ahrmad"),
  'TASKS/TBE-batiments-exploitables.md': '# TBE — Bâtiments exploitables (plan d\'implémentation)\n\nPas de tableau Statut ici.\n',
  'TASKS/T02h-degats-voitures.md': fiche('T02h — Dégâts des voitures', 'à faire', "Proposition du QG : Claude Code d'Ibrahim"),
  'TASKS/T05b-pistolet-tir-serveur.md': fiche('T05b — Pistolet, tir vérifié par le serveur', '**terminée côté code (22/10)**', "Claude Code d'Ibrahim (ordinateur d'Ibrahim)"),
  'TASKS/TM2-methode-civils.md': '# Méthode des civils\n\nRien à exécuter.\n',
};

const DATES = {
  'PROCEDURE.md': '2026-11-12T09:00:00+01:00',
  'TASKS/_INDEX.md': '2026-11-12T09:00:00+01:00',
  'TASKS/_JOURNAL.md': '2026-11-12T08:00:00+01:00',
  'TASKS/_JOURNAL_COLLAB.md': '2026-10-22T22:00:00+02:00',
  'TASKS/T02u-glisse-turbo.md': '2026-11-03T22:00:00+01:00',
  'TASKS/T05b-pistolet-tir-serveur.md': '2026-11-10T16:00:00+01:00',
};

function journalGit(dates) {
  const parInstant = new Map();
  for (const [chemin, iso] of Object.entries(dates)) {
    const s = instant(iso);
    parInstant.set(s, (parInstant.get(s) || []).concat(chemin));
  }
  return [...parInstant].sort((a, b) => b[0] - a[0]).map(([s, chemins]) => '@' + s + '\n\n' + chemins.join('\n') + '\n').join('\n');
}

function donnees(fichiers, dates = DATES, branches = []) {
  const encoder = (textes) => Object.fromEntries(Object.entries(textes).map(([chemin, texte]) => [chemin, b64(texte)]));
  const resultat = {
    version: 1, collecte: instant(COLLECTE), source: 'github', github: { ok: true, message: '' },
    principale: { nom: 'main', sha: 'abc', date: instant(COLLECTE) },
    branches: [], fichiers: { main: encoder(fichiers) }, dates: { main: b64(journalGit(dates)) },
    commits: { main: '' }, non_envoyes: 0,
  };
  for (const b of branches) {
    resultat.branches.push({ nom: b.nom, sha: 'def', date: instant(b.date), auteur: b64('Ahrmad08'), avance: 1 });
    resultat.fichiers[b.nom] = encoder(b.fichiers || {});
    resultat.dates[b.nom] = b64(journalGit(b.dates || {}));
  }
  return resultat;
}

const modele = (d) => A.analyser(d, instant(COLLECTE));
const etats = (m) => m.taches.map((t) => [t.cle, t.jalon, t.etat, t.personnes.join('+')]);

test('procédure : les étapes de PROCEDURE.md §3, cochées ou non, avec « Toi » et « Terminé quand »', () => {
  const etapes = A.lireEtapesProcedure(PROCEDURE);
  assert.deepEqual(etapes.map((e) => [e.numero, e.titre, e.coche]), [
    [0, 'Vider la file d\'essais', true], [1, 'La carte à 2 km²', false], [2, 'Le style', false],
    [3, 'Le bâtiment pilote', false], [5, 'La première partie complète', false]]);
  assert.equal(etapes[1].toi, 'un tour en voiture et à pied, note sur 20.');
  assert.equal(etapes[2].toi, 'choisir une des 3 versions (arrêt bloquant).');
  assert.equal(etapes[1].termineQuand, 'la carte fait 1,8 à 2,2 km² et tu as noté.');
  assert.throws(() => A.lireEtapesProcedure('# Rien\n'), /PROCEDURE\.md/);
});

test('procédure : l\'index donne l\'état, l\'étape, la personne et le titre de chaque fiche (groupes A à E)', () => {
  const m = modele(donnees(FICHIERS));
  assert.deepEqual(m.erreurs, []);   // TBE et TM2-methode-civils n'ont pas de « Statut » : l'index suffit
  assert.deepEqual(etats(m), [
    ['T05b', 'avant', 'fait', 'Ibrahim'],
    ['T02u', 'Étape 0', 'a_valider', 'Ahrmad'],
    ['T02q', 'Étape 0', 'pause', 'Ahrmad'],
    ['TM3', 'Étape 1', 'en_cours', 'Ahrmad'],
    ['T02h', 'Étape 1', 'a_faire', 'Ahrmad'],   // « Proposition du QG : … d'Ibrahim » : la charge est chez Ahrmad
    ['TBE', 'Étape 3', 'a_faire', 'Ahrmad'],
  ]);
  const t02u = m.taches.find((t) => t.cle === 'T02u');
  assert.equal(t02u.titre, 'Turbo encore doublé');
  assert.match(t02u.source, /_INDEX\.md/);
  assert.match(t02u.description, /Turbo doublé \(livraison 1\).*Essayer_poursuite\.bat/);
  assert.equal(m.taches.find((t) => t.cle === 'TBE').titre, 'Bâtiments exploitables (plan d\'implémentation)');
});

test('procédure : avancement en fiches, par personne et par étape', () => {
  const m = modele(donnees(FICHIERS));
  const g = m.avancement.global;
  assert.deepEqual([g.total, g.points.fait, g.points.a_valider, g.points.en_cours, g.points.pause, g.points.a_faire, g.pourcentage],
    [6, 1, 1, 1, 1, 2, 33]);
  assert.deepEqual(m.avancement.personnes.map((p) => [p.nom, p.compte.total, p.compte.pourcentage]), [['Ahrmad', 5, 20], ['Ibrahim', 1, 100]]);
  assert.deepEqual(m.avancement.jalons.map((j) => [j.code, j.titre, j.compte.total]),
    [['avant', 'Faits côté code', 1], ['Étape 0', 'Vider la file d\'essais', 2], ['Étape 1', 'La carte à 2 km²', 2], ['Étape 3', 'Le bâtiment pilote', 1]]);
  assert.equal(m.planSource, 'procedure');
});

test('procédure : la prochaine étape est la première non cochée, avec ce que le créateur doit faire', () => {
  const m = modele(donnees(FICHIERS));
  const c = m.prochaine.cible;
  assert.deepEqual([c.code, c.titre, c.arret, c.detail, c.etape],
    ['Étape 1', 'La carte à 2 km²', 'Toi : un tour en voiture et à pied, note sur 20.', 'Terminé quand : la carte fait 1,8 à 2,2 km² et tu as noté.', true]);
  assert.deepEqual(m.prochaine.restent.map((t) => t.cle), ['TM3', 'T02h']);
  assert.deepEqual(m.prochaine.chaine, []);
  assert.deepEqual(m.prochaine.pretes.map((p) => [p.personne, p.taches.map((t) => t.cle)]), [['Ahrmad', ['T02h', 'TBE']], ['Ibrahim', []]]);
});

test('procédure : une fiche à essayer reste à finir dans son étape, avec ce qu\'il faut essayer et le lanceur', () => {
  const ouverte = PROCEDURE.replace('- [x] **Étape 0', '- [ ] **Étape 0');
  const m = modele(donnees(Object.assign({}, FICHIERS, { 'PROCEDURE.md': ouverte })));
  assert.equal(m.prochaine.cible.code, 'Étape 0');
  assert.deepEqual(m.prochaine.restent.map((t) => [t.cle, t.titre]), [
    ['T02u', 'à essayer : Turbo doublé (livraison 1) · Tools\\Essayer_poursuite.bat'],
    ['T02q', 'Effets et caméras'],
  ]);
  // Tout coché : plus de prochaine étape
  const finie = PROCEDURE.replace(/- \[ \] \*\*Étape/g, '- [x] **Étape');
  assert.equal(modele(donnees(Object.assign({}, FICHIERS, { 'PROCEDURE.md': finie }))).prochaine, null);
});

test('procédure : une branche envoyée met en cours une fiche « à faire » de l\'index, pas une autre', () => {
  const m = modele(donnees(FICHIERS, DATES, [
    { nom: 'agent/claude/TBE-pilote', date: '2026-11-12T08:30:00+01:00' },
    { nom: 'agent/claude/T05b-retouche', date: '2026-11-12T08:30:00+01:00' },
  ]));
  const etat = (cle) => m.taches.find((t) => t.cle === cle);
  assert.equal(etat('TBE').etat, 'en_cours');
  assert.match(etat('TBE').source, /agent\/claude\/TBE-pilote/);
  assert.equal(etat('T05b').etat, 'fait');
});

test('procédure : l\'index le plus récent compte, branche comprise', () => {
  const plusRecent = INDEX.replace('| `T02h-degats-voitures` | Dégâts, « moteur cassé » | 1 |', '').replace(
    '| `T02q-effets-cameras` | En pause : photos et lanceur restants | 0 |',
    '| `T02q-effets-cameras` | En pause : photos et lanceur restants | 0 |\n| `T02h-degats-voitures` | Dégâts commencés | 1 |');
  const m = modele(donnees(FICHIERS, DATES, [{ nom: 'agent/claude/index-du-jour', date: '2026-11-12T09:30:00+01:00',
    fichiers: { 'TASKS/_INDEX.md': plusRecent }, dates: { 'TASKS/_INDEX.md': '2026-11-12T09:30:00+01:00' } }]));
  assert.equal(m.taches.find((t) => t.cle === 'T02h').etat, 'en_cours');
});

test('procédure : numéros en lettres (TBE, TSA) reconnus dans les journaux quand une fiche les porte', () => {
  assert.deepEqual(A.extraireIds('TBE et TSA, puis TOI et TURBO', ['TBE', 'TSA']), ['TBE', 'TSA']);
  assert.deepEqual(A.extraireIds('TBE et TSA'), []);
  assert.equal(A.lireFiche('# TBE — x\n', 'TASKS/TBE-batiments-exploitables.md').id, 'TBE');
  assert.equal(A.lireFiche('# TB1 — x\n', 'TASKS/TB1-banque.md').id, 'TB1');
  assert.equal(A.idDeBranche('agent/claude/TSA-style'), 'TSA');
  assert.equal(A.idDeBranche('agent/claude/TP1-personnages'), 'TP1');
});

test('procédure : la courbe date les fiches finies par les journaux, sinon par leur fiche ; objectifs des étapes à venir', () => {
  const m = modele(donnees(FICHIERS));
  // T05b : 22/10 (journal d'Ibrahim) ; T02u, à essayer : 03/11 (dernier changement de sa fiche)
  assert.equal(m.courbe.jours[0].etiquette, '22/10');
  assert.deepEqual(m.courbe.jours[0].finies, ['T05b']);
  const t02u = m.courbe.jours.find((j) => j.finies.includes('T02u'));
  assert.equal(t02u.etiquette, '03/11');
  assert.deepEqual(m.courbe.jours.slice(-1).map((j) => [j.etiquette, j.valeur]), [['12/11', 33.3]]);
  // Étape 0 cochée : objectifs de l'étape 1 (avant + 0 + 1 = 5 sur 6) et de la suivante qui a des fiches (étape 3)
  assert.deepEqual(m.courbe.objectifs.map((o) => [o.nom, o.valeur]), [['Étape 1 finie', 83.3], ['Étape 3 finie', 100]]);
});

test('procédure : la vision montre les étapes, « ici » sur la première non cochée', () => {
  const m = modele(donnees(FICHIERS));
  assert.equal(m.vision.phrase, 'Un jeu de tir à extraction, police contre bandits.');
  assert.deepEqual(m.vision.etapes.map((e) => [e.etape, e.contenu, e.quand, e.ici]), [
    ['Étape 0', 'Vider la file d\'essais', 'faite', false],
    ['Étape 1', 'La carte à 2 km²', '', true],
    ['Étape 2', 'Le style', '', false],
    ['Étape 3', 'Le bâtiment pilote', '', false],
    ['Étape 5', 'La première partie complète', '', false]]);
});

test('procédure : sans PROCEDURE.md ni index, le plan reste illisible avec un message clair', () => {
  const sans = Object.assign({}, FICHIERS);
  delete sans['PROCEDURE.md'];
  delete sans['TASKS/_INDEX.md'];
  const m = modele(donnees(sans));
  assert.equal(m.avancement, null);
  assert.ok(m.erreurs.some((e) => e.partie === 'plan' && /PROCEDURE\.md|_INDEX\.md|PROTOTYPE\.md/.test(e.message)));
});

test('procédure : deux fiches au même numéro (TM3-ville-neuve, TM3-fonctions-elements) restent deux tâches distinctes', () => {
  const index = INDEX.replace('| `TBE-batiments-exploitables` | Entrer dans tous les bâtiments | 3 à 7 |',
    '| `TBE-batiments-exploitables` | Entrer dans tous les bâtiments | 3 à 7 |\n| `TM3-fonctions-elements` | Carte vivante, grands coups | 3 |');
  const m = modele(donnees(Object.assign({}, FICHIERS, { 'TASKS/_INDEX.md': index })));
  assert.deepEqual(m.taches.filter((t) => t.jalon === 'Étape 1' || t.jalon === 'Étape 3').map((t) => [t.cle, t.etat]),
    [['TM3', 'en_cours'], ['T02h', 'a_faire'], ['TBE', 'a_faire'], ['TM3-fonctions-elements', 'a_faire']]);
  assert.equal(new Set(m.taches.map((t) => t.cle)).size, m.taches.length);
});
