// Tests des graphiques et barres du tableau de bord (T00d). Les essais partagent les mêmes données : un plan,
// trois journaux et quatre fiches, lus le 20/10/2026 à 10:00 (heure de Paris).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
process.env.TZ = 'Europe/Paris';   // les jours sont ceux du calendrier local : à fixer avant tout calcul de date
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));
const G = require(path.join(__dirname, '..', 'graphiques.js'));

// ---------- Données communes ----------

const b64 = (texte) => Buffer.from(texte, 'utf8').toString('base64');
const instant = (iso) => Date.parse(iso) / 1000;
const COLLECTE = '2026-10-20T10:00:00+02:00';

// 18 points : Déjà faits 3 (T04 est abandonnée), J1 8, J2 4, J3 3.
const PLAN = `## 5. Les tâches

### Déjà faits

| N° | Tâche |
| --- | --- |
| T01, T02 | ✅ Carte grise, voiture Chaos |
| T03 | ✅ Joueur à pied |
| T04 | ❌ Idée abandonnée |

### J1 — La boucle grise (semaines 2 à 5)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T05a | **Santé** | I | — | M |
| T07a | **Policier IA** | I | — | M |
| TM1 | **Carte**, coupée en **TM1a** et **TM1b** | A | — | M + M |

**ARRÊT J1 (bloquant)** : les deux frères jouent 30 minutes.

### J2 — La boucle complète (semaines 6 à 12)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T02e + T02f | **Voiture de référence** | A | — | M |
| T07b | **Policier qui poursuit** | I | — | M |

**ARRÊT J2 (bloquant)** : les deux frères poursuivent un bandit.

### J3 — Style (semaines 13 à 24)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| TS2 | **Style** | A | — | L |
`;

const JOURNAL = `# Journal

## Tâche en cours

- Tâche : **T02e + T02f — conduite**. Plan dans la fiche.

## Tâches terminées

| Date | Tâche |
| --- | --- |
| 14/10 | T01 (carte grise) |
| 15/10 | T02 (voiture en réseau) |
`;

const JOURNAL_CARTE = `# Journal de la carte

## Tâche en cours

- **19/10 : TM1a — la carte. Faite côté carte, à essayer par le créateur.** Paris est la carte du jeu.

## Tâches terminées

| Date | Tâche |
| --- | --- |
`;

const journalCollab = (enCours) => `# Journal d'Ibrahim

## Tâche en cours

- ${enCours}

## Tâches terminées

| Date | Tâche |
| --- | --- |
| 18/10 | T07a (policier IA) |
`;

// Une fiche : le tableau « Statut », une liste de cases (coches faites sur total) sous le titre voulu,
// puis une case hors de la liste, qui ne doit pas compter.
function fiche(numero, statut, coches, total, section = 'Terminé quand') {
  const cases = [];
  for (let i = 0; i < total; i++) cases.push((i < coches ? '- [x] ' : '- [ ] ') + 'critère ' + (i + 1));
  return `# ${numero} — Fiche d'essai

| Champ | Valeur |
| --- | --- |
| Statut | ${statut} |

## ${section}

${cases.join('\n')}

## Rapport

- [ ] une case hors de la liste, qui ne compte pas
`;
}

const FICHIERS = {
  'PROTOTYPE.md': PLAN,
  'TASKS/_JOURNAL.md': JOURNAL,
  'TASKS/_JOURNAL_CARTE.md': JOURNAL_CARTE,
  'TASKS/_JOURNAL_COLLAB.md': journalCollab('Prochaine tâche de cet ordinateur : **T07b — poursuite**'),
  'TASKS/T05a-sante.md': fiche('T05a', 'terminée (19/10)', 2, 2),
  'TASKS/T02e-conduite.md': fiche('T02e', 'en cours', 4, 7),
  'TASKS/T02f-son.md': fiche('T02f', 'en cours', 3, 4),
  'TASKS/TM1-carte.md': fiche('TM1', 'en cours', 0, 2, 'Critères de fin (tous obligatoires)'),
};

// Dernier changement de chaque document.
const DATES = {
  'TASKS/_JOURNAL.md': '2026-10-20T09:00:00+02:00',
  'TASKS/_JOURNAL_CARTE.md': '2026-10-19T20:22:00+02:00',
  'TASKS/T05a-sante.md': '2026-10-19T10:00:00+02:00',
  'TASKS/_JOURNAL_COLLAB.md': '2026-10-18T12:00:00+02:00',
  'PROTOTYPE.md': '2026-10-17T12:00:00+02:00',
  'TASKS/T02e-conduite.md': '2026-10-17T12:00:00+02:00',
  'TASKS/T02f-son.md': '2026-10-17T12:00:00+02:00',
  'TASKS/TM1-carte.md': '2026-10-17T12:00:00+02:00',
};

// Comme « git log --format=@%ct --name-only » : une ligne @<secondes>, puis les fichiers changés à cet instant,
// le plus récent d'abord.
function journalGit(dates) {
  const parInstant = new Map();
  for (const [chemin, iso] of Object.entries(dates)) {
    const s = instant(iso);
    parInstant.set(s, (parInstant.get(s) || []).concat(chemin));
  }
  return [...parInstant].sort((a, b) => b[0] - a[0]).map(([s, chemins]) => '@' + s + '\n\n' + chemins.join('\n') + '\n').join('\n');
}

// Le TABLEAU_DONNEES collecté le 20/10 à 10:00 (« collecte » se change avec Object.assign).
// fichiers : { chemin: texte } de main ; dates : { chemin: date ISO } ;
// branches : [{ nom, date, fichiers, dates }] avec ce que chaque branche change.
function donnees(fichiers, dates, branches = []) {
  const encoder = (textes) => Object.fromEntries(Object.entries(textes).map(([chemin, texte]) => [chemin, b64(texte)]));
  const resultat = {
    version: 1, collecte: instant(COLLECTE), source: 'github', github: { ok: true, message: '' },
    principale: { nom: 'main', sha: 'abc', date: instant(COLLECTE) },
    branches: [], fichiers: { main: encoder(fichiers) }, dates: { main: b64(journalGit(dates)) },
    commits: { main: '' }, non_envoyes: 0,
  };
  for (const b of branches) {
    resultat.branches.push({ nom: b.nom, sha: 'def', date: instant(b.date), auteur: b64('Ahrmad08'), avance: 1 });
    resultat.fichiers[b.nom] = encoder(b.fichiers);
    resultat.dates[b.nom] = b64(journalGit(b.dates));
  }
  return resultat;
}

const modele = (d) => A.analyser(d, instant(COLLECTE));

test('données communes : un modèle lisible, 18 points au plan dont 9 faits ou à valider', () => {
  const m = modele(donnees(FICHIERS, DATES));
  assert.deepEqual(m.erreurs, []);
  const global = m.avancement.global;
  assert.deepEqual([global.total, global.points.fait + global.points.a_valider, global.pourcentage], [18, 9, 50]);
});

// ---------- Les tâches en cours de chacun ----------

test('En ce moment : chaque carte porte son état', () => {
  const m = modele(donnees(FICHIERS, DATES));
  assert.deepEqual(m.maintenant.map((c) => [c.poste, c.etat]), [
    ['Ahrmad — conduite', 'en_cours'], ['Ahrmad — carte', 'a_valider'], ['Ibrahim', 'prochaine']]);
});

test('tâches en cours : une ligne par carte, cases additionnées, morceau, sans fiche', () => {
  const m = modele(donnees(FICHIERS, DATES));
  assert.deepEqual(m.tachesEnCours.map((p) => [p.personne, p.lignes.map((l) => [l.libelle, l.ids, l.coches, l.total, l.manquantes])]),
    [['Ahrmad', [['Conduite', ['T02e', 'T02f'], 7, 11, []], ['Carte', ['TM1a'], 0, 2, []]]],
     ['Ibrahim', [['Prochaine', ['T07b'], 0, 0, ['T07b']]]]]);
  assert.deepEqual(m.tachesEnCours[0].lignes[0].fiches, [{ id: 'T02e', coches: 4, total: 7 }, { id: 'T02f', coches: 3, total: 4 }]);
  assert.deepEqual(m.tachesEnCours[0].lignes.map((l) => l.poste), ['Ahrmad — conduite', 'Ahrmad — carte']);
  assert.deepEqual(m.tachesEnCours[0].lignes[1].fiches, [{ id: 'TM1', coches: 0, total: 2 }]);   // le morceau TM1a prend la fiche de TM1
});

test('tâches en cours : une seule carte s\'appelle « En cours » ; une fiche sans liste est signalée', () => {
  const fichiers = Object.assign({}, FICHIERS, {
    'TASKS/_JOURNAL_COLLAB.md': journalCollab('Tâche : **T07b — poursuite**'),
    'TASKS/T07b-poursuite.md': '# T07b — Poursuite\n\n| Champ | Valeur |\n| --- | --- |\n| Statut | en cours |\n\n## Objectif\n\nPoursuivre.\n',
  });
  const dates = Object.assign({}, DATES, { 'TASKS/T07b-poursuite.md': '2026-10-17T12:00:00+02:00' });
  const m = modele(donnees(fichiers, dates));
  assert.deepEqual(m.erreurs, []);
  const ligne = m.tachesEnCours[1].lignes[0];
  assert.deepEqual([ligne.libelle, ligne.ids, ligne.coches, ligne.total, ligne.manquantes], ['En cours', ['T07b'], 0, 0, []]);
  assert.deepEqual(ligne.sansListe, ['T07b']);
  assert.deepEqual(ligne.fiches, []);
});

test('tâches en cours : une personne qui n\'a plus qu\'une carte voit « En cours », pas le nom de son poste', () => {
  const fichiers = Object.assign({}, FICHIERS);
  delete fichiers['TASKS/_JOURNAL_CARTE.md'];
  const m = modele(donnees(fichiers, DATES));
  assert.deepEqual(m.tachesEnCours[0].lignes.map((l) => [l.poste, l.libelle, l.coches, l.total]), [['Ahrmad — conduite', 'En cours', 7, 11]]);
});

test('tâches en cours : la fiche cochée sur une branche plus récente compte', () => {
  const branche = {
    nom: 'agent/claude/T02e-x', date: '2026-10-20T09:30:00+02:00',
    fichiers: { 'TASKS/T02e-conduite.md': fiche('T02e', 'en cours', 5, 7) },
    dates: { 'TASKS/T02e-conduite.md': '2026-10-20T09:30:00+02:00' },
  };
  const m = modele(donnees(FICHIERS, DATES, [branche]));
  const conduite = m.tachesEnCours[0].lignes[0];
  assert.deepEqual([conduite.libelle, conduite.coches, conduite.total], ['Conduite', 8, 11]);
  assert.deepEqual(conduite.fiches, [{ id: 'T02e', coches: 5, total: 7 }, { id: 'T02f', coches: 3, total: 4 }]);
});

test('tâches en cours : si seule une des fiches existe, la barre la compte et le numéro sans fiche est nommé', () => {
  const fichiers = Object.assign({}, FICHIERS);
  delete fichiers['TASKS/T02f-son.md'];
  const conduite = modele(donnees(fichiers, DATES)).tachesEnCours[0].lignes[0];
  assert.deepEqual([conduite.coches, conduite.total, conduite.manquantes, conduite.sansListe], [4, 7, ['T02f'], []]);
  assert.deepEqual(conduite.fiches, [{ id: 'T02e', coches: 4, total: 7 }]);
});

test('tâches en cours : une fiche qui vaut pour plusieurs numéros n\'est comptée qu\'une fois', () => {
  const fichiers = Object.assign({}, FICHIERS, {
    'TASKS/_JOURNAL_CARTE.md': JOURNAL_CARTE.replace('19/10 : TM1a — la carte', '19/10 : TM1a + TM1b — la carte'),
    'TASKS/TM1-carte.md': fiche('TM1', 'en cours', 1, 2, 'Critères de fin (tous obligatoires)'),
  });
  const carte = modele(donnees(fichiers, DATES)).tachesEnCours[0].lignes[1];
  assert.deepEqual([carte.ids, carte.coches, carte.total, carte.manquantes], [['TM1a', 'TM1b'], 1, 2, []]);
  assert.deepEqual(carte.fiches, [{ id: 'TM1', coches: 1, total: 2 }]);
});

// Pour essayer la recherche de la fiche d'un numéro sans passer par les documents : une carte et des fiches lues.
const CARTE_DES_VOITURES = { poste: 'Ahrmad — voitures', personne: 'Ahrmad', ids: ['T02g1', 'T02g2'], etat: 'en_cours' };
const FICHE_T02G = A.lireFiche(fiche('T02g', 'en cours', 1, 5), 'TASKS/T02g-dix-voitures.md');
const FICHE_T02G1 = A.lireFiche(fiche('T02g1', 'en cours', 3, 4), 'TASKS/T02g1-voiture-quartier.md');

test('tâches en cours : la fiche T02g vaut pour T02g1 et T02g2, et n\'est comptée qu\'une fois', () => {
  const [ahrmad] = A.tachesEnCours([CARTE_DES_VOITURES], [FICHE_T02G], null);
  const [ligne] = ahrmad.lignes;
  assert.deepEqual(ligne.fiches, [{ id: 'T02g', coches: 1, total: 5 }]);
  assert.deepEqual([ligne.coches, ligne.total, ligne.manquantes, ligne.sansListe], [1, 5, [], []]);
});

test('tâches en cours : T02g1, qui a sa propre fiche, ne prend pas celle de T02g (T02g2 la prend)', () => {
  // T02g est avant T02g1, comme dans l'ordre des chemins (« T02g- » vient avant « T02g1 »)
  const [ahrmad] = A.tachesEnCours([CARTE_DES_VOITURES], [FICHE_T02G, FICHE_T02G1], null);
  const [ligne] = ahrmad.lignes;
  assert.deepEqual(ligne.fiches, [{ id: 'T02g1', coches: 3, total: 4 }, { id: 'T02g', coches: 1, total: 5 }]);
  assert.deepEqual([ligne.coches, ligne.total, ligne.manquantes, ligne.sansListe], [4, 9, [], []]);
});

test('tâches en cours : une carte sans numéro de tâche n\'a pas de barre', () => {
  const fichiers = Object.assign({}, FICHIERS, {
    'TASKS/_JOURNAL_CARTE.md': JOURNAL_CARTE.replace(/- \*\*19\/10.*\n/, '- **Aucune tâche en cours.**\n'),
  });
  const m = modele(donnees(fichiers, DATES));
  assert.deepEqual(m.maintenant.map((c) => [c.poste, c.ids]), [['Ahrmad — conduite', ['T02e', 'T02f']], ['Ahrmad — carte', []], ['Ibrahim', ['T07b']]]);
  assert.deepEqual(m.tachesEnCours[0].lignes.map((l) => [l.libelle, l.ids]), [['Conduite', ['T02e', 'T02f']]]);
});

test('tâches en cours : un plan illisible ne cache ni les cartes ni les fiches directes', () => {
  const m = modele(donnees(Object.assign({}, FICHIERS, { 'PROTOTYPE.md': '' }), DATES));
  assert.ok(m.erreurs.some((e) => e.partie === 'plan'));
  // sans plan, un morceau (TM1a) ne retrouve plus la fiche de sa ligne (TM1) ; le reste se lit
  assert.deepEqual(m.tachesEnCours.map((p) => [p.personne, p.lignes.map((l) => [l.libelle, l.coches, l.total, l.manquantes])]),
    [['Ahrmad', [['Conduite', 7, 11, []], ['Carte', 0, 0, ['TM1a']]]], ['Ibrahim', [['Prochaine', 0, 0, ['T07b']]]]]);
});

test('tâches en cours : une personne sans carte a quand même sa place, sans ligne', () => {
  const m = modele(donnees({ 'PROTOTYPE.md': PLAN }, {}));
  assert.deepEqual(m.tachesEnCours, [{ personne: 'Ahrmad', lignes: [] }, { personne: 'Ibrahim', lignes: [] }]);
});

// ---------- La courbe d'avancement ----------

test('courbe : un point par jour, cumul sur le total, dates des journaux, ✅ sans date au premier jour, document daté', () => {
  const m = modele(donnees(FICHIERS, DATES));
  assert.deepEqual(m.erreurs, []);
  // T01 (14/10) et T02 (15/10) : leur ligne dans le journal ; T03, ✅ sans date : le premier jour ; T07a : la ligne du
  // journal d'Ibrahim (18/10) ; T05a : seulement sa fiche, changée le 19/10 ; TM1a : seulement « Tâche en cours » du
  // journal de la carte, changé le 19/10. Total 18 points, T04 (abandonnée) non comptée.
  assert.deepEqual(m.courbe.jours.map((j) => [j.etiquette, j.valeur, j.finies]), [
    ['14/10', 11.1, ['T01', 'T03']], ['15/10', 16.7, ['T02']], ['16/10', 16.7, []], ['17/10', 16.7, []],
    ['18/10', 27.8, ['T07a']], ['19/10', 50, ['T05a', 'TM1a']], ['20/10', 50, []]]);
  // chaque jour est minuit à l'heure de Paris, en secondes
  assert.deepEqual(m.courbe.jours.map((j) => j.jour), ['14', '15', '16', '17', '18', '19', '20'].map((jj) => instant('2026-10-' + jj + 'T00:00:00+02:00')));
});

test('courbe : objectifs des arrêts', () => {
  const m = modele(donnees(FICHIERS, DATES));
  // ARRÊT J1 : Déjà faits (3) + J1 (8) = 11 sur 18 ; ARRÊT J2 : + J2 (4) = 15 sur 18 ; J3, sans arrêt, n'en donne pas
  assert.deepEqual(m.courbe.objectifs.map((o) => [o.nom, o.valeur]), [['ARRÊT J1', 61.1], ['ARRÊT J2', 83.3]]);
});

// De petites données pour les essais qui ont besoin d'autres dates que les données communes : un plan de 4 points
// (T05a et T07a), des journaux dont on donne les lignes « Tâches terminées », et le moment des données.
const PETIT_PLAN = `## 5. Les tâches

### J1 — La boucle grise (semaines 2 à 5)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T05a | **Santé** | I | — | M |
| T07a | **Policier IA** | I | — | M |
`;

const journalDeTermines = (lignes) => `# Journal

## Tâche en cours

- Aucune tâche en cours.

## Tâches terminées

| Date | Tâche |
| --- | --- |
${lignes.join('\n')}
`;

const donneesPetites = (fichiers, collecte, dates = {}) => Object.assign(donnees(fichiers, dates), { collecte: instant(collecte) });
const courbeDe = (d) => A.analyser(d, d.collecte).courbe;
const etiquettesEtValeurs = (courbe) => courbe.jours.map((j) => [j.etiquette, j.valeur, j.finies]);

test('courbe : un point par jour au changement d\'heure', () => {
  // Les données du 27/10 : l'heure d'hiver est arrivée dans la nuit du 24 au 25/10 (25/10 dure 25 heures)
  const d = donneesPetites({ 'PROTOTYPE.md': PETIT_PLAN, 'TASKS/_JOURNAL.md': journalDeTermines(['| 24/10 | T05a (santé) |']) }, '2026-10-27T10:00:00+01:00');
  const m = A.analyser(d, d.collecte);
  assert.deepEqual(m.erreurs, []);
  assert.deepEqual(m.courbe.jours.map((j) => j.etiquette), ['24/10', '25/10', '26/10', '27/10']);
  assert.deepEqual(m.courbe.jours.map((j) => j.jour), [
    instant('2026-10-24T00:00:00+02:00'), instant('2026-10-25T00:00:00+02:00'),
    instant('2026-10-26T00:00:00+01:00'), instant('2026-10-27T00:00:00+01:00')]);
});

test('courbe : rien de fini → null ; un seul jour → un point', () => {
  const rien = modele(donnees({ 'PROTOTYPE.md': PETIT_PLAN }, {}));
  assert.deepEqual(rien.erreurs, []);
  assert.equal(rien.courbe, null);
  const unSeul = courbeDe(donneesPetites({ 'PROTOTYPE.md': PETIT_PLAN, 'TASKS/_JOURNAL.md': journalDeTermines(['| 20/10 | T05a (santé) |']) }, COLLECTE));
  assert.equal(unSeul.jours.length, 1);
  assert.deepEqual(etiquettesEtValeurs(unSeul), [['20/10', 50, ['T05a']]]);
});

test('courbe : une ligne à plusieurs numéros et une tâche coupée en morceaux comptent chaque part à sa date', () => {
  const plan = `## 5. Les tâches

### J1 — La boucle grise (semaines 2 à 5)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T02e + T02f | **Voiture de référence** | A | — | M |
| TM1 | **Carte**, coupée en **TM1a** et **TM1b** | A | — | M + M |
| T07b | **Policier qui poursuit** | I | — | M |
`;
  const journal = journalDeTermines(['| 18/10 | T02e (conduite) |', '| 20/10 | T02f (son) |', '| 19/10 | TM1a (carte) |', '| 20/10 | TM1b (ville) |']);
  const m = A.analyser(donneesPetites({ 'PROTOTYPE.md': plan, 'TASKS/_JOURNAL.md': journal }, COLLECTE), instant(COLLECTE));
  assert.deepEqual(m.erreurs, []);
  // 8 points : la ligne à deux numéros 1 + 1, la carte 2 + 2, T07b 2 (pas fini) ; les deux lignes finies gardent chaque date
  assert.deepEqual(etiquettesEtValeurs(m.courbe), [['18/10', 12.5, ['T02e']], ['19/10', 37.5, ['TM1a']], ['20/10', 75, ['T02f', 'TM1b']]]);
});

test('courbe : une ligne à plusieurs numéros à moitié finie compte la part finie', () => {
  const plan = `## 5. Les tâches

### J2 — La boucle complète (semaines 6 à 12)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T02e + T02f | **Voiture de référence** | A | — | M |
| T07b | **Policier qui poursuit** | I | — | M |
`;
  const m = A.analyser(donneesPetites({ 'PROTOTYPE.md': plan, 'TASKS/_JOURNAL.md': journalDeTermines(['| 20/10 | T02e (conduite) |']) }, COLLECTE), instant(COLLECTE));
  assert.deepEqual(m.erreurs, []);
  // 4 points : la ligne à deux numéros 1 + 1, T07b 2. La ligne n'est qu'en cours (T02f reste à faire), sans morceaux :
  // la part de T02e compte quand même.
  assert.ok(m.courbe, 'pas de courbe : la part finie de la ligne n\'est pas comptée');
  assert.deepEqual(etiquettesEtValeurs(m.courbe), [['20/10', 25, ['T02e']]]);
});

test('courbe : un numéro nommé par plusieurs lignes terminées prend la plus ancienne date', () => {
  const courbe = courbeDe(donneesPetites({
    'PROTOTYPE.md': PETIT_PLAN,
    'TASKS/_JOURNAL.md': journalDeTermines(['| 19/10 | T05a (santé) |']),
    'TASKS/_JOURNAL_COLLAB.md': journalDeTermines(['| 18/10 | T05a (santé) |', '| 20/10 | T07a (policier) |']),
  }, COLLECTE));
  assert.deepEqual(etiquettesEtValeurs(courbe), [['18/10', 50, ['T05a']], ['19/10', 50, []], ['20/10', 100, ['T07a']]]);
});

test('courbe : changement d\'année, les dates de décembre sont celles de l\'année d\'avant', () => {
  const courbe = courbeDe(donneesPetites({
    'PROTOTYPE.md': PETIT_PLAN,
    'TASKS/_JOURNAL.md': journalDeTermines(['| 28/12 | T05a (santé) |', '| 02/01 | T07a (policier) |']),
  }, '2027-01-03T10:00:00+01:00'));
  assert.deepEqual(etiquettesEtValeurs(courbe), [
    ['28/12', 50, ['T05a']], ['29/12', 50, []], ['30/12', 50, []], ['31/12', 50, []],
    ['01/01', 50, []], ['02/01', 100, ['T07a']], ['03/01', 100, []]]);
  assert.equal(courbe.jours[0].jour, instant('2026-12-28T00:00:00+01:00'));
  assert.equal(courbe.jours[4].jour, instant('2027-01-01T00:00:00+01:00'));
});

test('courbe : une date après le jour des données est ramenée à ce jour', () => {
  // « 21/10 » écrit dans un journal lu le 20/10 : la courbe s'arrête au jour des données, tout ce qui est fini y est compté
  const courbe = courbeDe(donneesPetites({ 'PROTOTYPE.md': PETIT_PLAN, 'TASKS/_JOURNAL.md': journalDeTermines(['| 21/10 | T05a (santé) |']) }, COLLECTE));
  assert.deepEqual(etiquettesEtValeurs(courbe), [['20/10', 50, ['T05a']]]);
});

test('courbe : une faute de frappe jusqu\'à 31 jours dans l\'avenir compte au jour des données, sans étirer la courbe', () => {
  // Décision du créateur (20/10) : « 22/10 » ou « 20/11 » écrits par erreur dans un journal lu le 20/10 comptent le 20/10,
  // au lieu d'être lus comme des dates de l'an dernier qui faisaient commencer la courbe un an plus tôt
  const courbe = courbeDe(donneesPetites({
    'PROTOTYPE.md': PETIT_PLAN,
    'TASKS/_JOURNAL.md': journalDeTermines(['| 22/10 | T05a (santé) |', '| 20/11 | T07a (policier) |']),
  }, COLLECTE));
  assert.deepEqual(etiquettesEtValeurs(courbe), [['20/10', 100, ['T05a', 'T07a']]]);
  // Le 30/12, « 02/01 » est le 02/01 qui vient : compté le 30/12, pas en janvier de l'année qui finit
  const finDAnnee = courbeDe(donneesPetites({
    'PROTOTYPE.md': PETIT_PLAN,
    'TASKS/_JOURNAL.md': journalDeTermines(['| 29/12 | T05a (santé) |', '| 02/01 | T07a (policier) |']),
  }, '2026-12-30T10:00:00+01:00'));
  assert.deepEqual(etiquettesEtValeurs(finDAnnee), [['29/12', 50, ['T05a']], ['30/12', 100, ['T07a']]]);
});

test('courbe : un document sans date de modification place le numéro au jour des données', () => {
  // T05a n'est dite faite que par sa fiche, dont la date est inconnue (jamais vue dans l'historique lu)
  const courbe = courbeDe(donneesPetites({
    'PROTOTYPE.md': PETIT_PLAN,
    'TASKS/_JOURNAL.md': journalDeTermines(['| 18/10 | T07a (policier) |']),
    'TASKS/T05a-sante.md': fiche('T05a', 'terminée (19/10)', 2, 2),
  }, COLLECTE));
  assert.deepEqual(etiquettesEtValeurs(courbe), [['18/10', 50, ['T07a']], ['19/10', 50, []], ['20/10', 100, ['T05a']]]);
});

test('courbe : un plan illisible ne laisse ni courbe ni erreur de courbe en plus', () => {
  const m = modele(donnees(Object.assign({}, FICHIERS, { 'PROTOTYPE.md': '' }), DATES));
  assert.equal(m.courbe, null);
  assert.ok(m.erreurs.some((e) => e.partie === 'plan'));
  assert.ok(!m.erreurs.some((e) => e.partie === 'courbe'));
});

test('courbe : sans la date des données, la partie « courbe » est signalée et le reste de la page reste lisible', () => {
  const m = A.analyser(Object.assign(donnees(FICHIERS, DATES), { collecte: 0 }), 0);
  assert.equal(m.courbe, null);
  assert.deepEqual(m.erreurs.map((e) => e.partie), ['courbe']);
  assert.equal(m.avancement.global.pourcentage, 50);
});

// ---------- Le dessin de la courbe (graphiques.js) ----------

test('pas des étiquettes et échelle de la courbe', () => {
  assert.deepEqual([7, 10, 11, 20, 21, 90].map(G.pasDesEtiquettes), [1, 1, 2, 2, 3, 9]);
  assert.equal(G.echelleDe([22.4, 38.8, 59.7]), 70);
  assert.equal(G.echelleDe([12, 25]), 40);
  assert.equal(G.echelleDe([95, 99]), 100);
});

test('pas des étiquettes : une longue histoire garde au plus 10 dates, avec le plus petit pas possible', () => {
  // Une date tous les « pas » jours, le dernier jour compris : floor((n - 1) / pas) + 1 dates.
  const dates = (n, pas) => Math.floor((n - 1) / pas) + 1;
  for (let n = 1; n <= 400; n++) {
    const pas = G.pasDesEtiquettes(n);
    assert.ok(dates(n, pas) <= 10, n + ' jours : ' + dates(n, pas) + ' dates');
    if (pas > 1) assert.ok(dates(n, pas - 1) > 10, n + ' jours : un pas de ' + (pas - 1) + ' suffisait');
  }
});

// ---------- Les animations (graphiques.js) ----------

test('courbe des animations : celle de cubic-bezier(.2, .8, .2, 1) dans Chromium, qui ne recule jamais', () => {
  // Valeurs relevées dans Chromium (Web Animations) pour cette courbe : la transition CSS des barres et le défilement
  // des chiffres avancent donc ensemble.
  const chromium = [[0.05, 0.2022], [0.1, 0.3967], [0.1875, 0.6552], [0.25, 0.7673], [0.5, 0.9461], [0.75, 0.9911], [0.9, 0.9988]];
  for (const [t, attendu] of chromium) assert.ok(Math.abs(G.courbeDouce(t) - attendu) < 0.001, t + ' : ' + G.courbeDouce(t));
  assert.deepEqual([-1, 0, 1, 2].map(G.courbeDouce), [0, 0, 1, 1]);
  for (let i = 1; i <= 100; i++) assert.ok(G.courbeDouce(i / 100) >= G.courbeDouce((i - 1) / 100), 'recule à ' + i / 100);
});

test('animations : la référence est ce qui a été vu page visible ; l\'étiquette reste 10 s, redessins compris', () => {
  // « Réduire les animations » : aucun glissement, donc pas besoin de page ; l'horloge est celle de l'essai (ms).
  let t = 1000;
  const animateur = G.creerAnimateur({ reduire: () => true, horloge: () => t });
  const dessin = (visible, valeur) => {
    const chiffre = { textContent: '', isConnected: true };
    animateur.commencer(visible);
    animateur.nombre(chiffre, 'pct:global', valeur, (v) => v + ' %');
    const ecart = animateur.ecart('pct:global', valeur);
    animateur.terminer();
    return [chiffre.textContent, ecart];
  };
  assert.deepEqual(dessin(true, 22), ['22 %', null], 'première fois : pas d\'étiquette');
  assert.deepEqual(dessin(true, 22), ['22 %', null], 'rien de changé');
  t += 1000;
  assert.deepEqual(dessin(false, 25), ['25 %', null], 'onglet caché : la nouvelle valeur, sans étiquette');
  t += 1000;
  assert.deepEqual(dessin(true, 25), ['25 %', 3], 'au retour : l\'écart avec ce qui a été vu');
  t += 9999;
  assert.deepEqual(dessin(true, 25), ['25 %', 3], 'l\'étiquette reste 10 s, même redessinée');
  t += 1;
  assert.deepEqual(dessin(true, 25), ['25 %', null], 'puis elle s\'en va');
  assert.deepEqual(dessin(true, 23), ['23 %', -2], 'une baisse');
});
