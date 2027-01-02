/* Tableau de bord du projet (T00d) : dessine la page à partir du modèle de analyse.js
   et relit Saved/Tableau/donnees.js toutes les minutes, sans recharger la page.
   Tout texte venu des documents est inséré comme texte (jamais comme HTML). */
(function (racine) {
  'use strict';

  const A = racine.TableauAnalyse;
  const G = racine.TableauGraphiques;

  const ETATS = {
    fait: 'Fait',
    a_valider: 'À valider',
    en_cours: 'En cours',
    pause: 'En pause',
    a_faire: 'À faire',
    abandonnee: 'Abandonnée',
  };
  const ORDRE_DES_BARRES = ['fait', 'a_valider', 'en_cours', 'pause', 'a_faire'];
  const MEMOIRE = 'point-chaud.tableau.replis';
  const MEMOIRE_VU = 'point-chaud.tableau.vu';
  const TITRE = racine.document.title;

  let options = null;
  let premierDessinFait = false;
  let modele = null;
  let replis = lireMemoire();
  let vu = lireVu();   // ce qu'on a vu en quittant la page la dernière fois (null à la première visite)
  // Barres, anneau et chiffres glissent d'une lecture à l'autre, sauf si l'ordinateur demande de réduire les animations.
  const animateur = G.creerAnimateur({ reduire: () => !!(racine.matchMedia && racine.matchMedia('(prefers-reduced-motion: reduce)').matches) });

  // ---------- Petits outils ----------

  function el(nom, attributs, ...enfants) {
    const n = document.createElement(nom);
    for (const [cle, valeur] of Object.entries(attributs || {})) {
      if (valeur === null || valeur === undefined || valeur === false) continue;
      if (cle === 'classe') n.className = valeur;
      else n.setAttribute(cle, valeur === true ? '' : String(valeur));
    }
    for (const enfant of enfants.flat(Infinity)) {
      if (enfant !== null && enfant !== undefined && enfant !== false) n.append(enfant);
    }
    return n;
  }

  function svg(nom, attributs) {
    const n = document.createElementNS('http://www.w3.org/2000/svg', nom);
    for (const [cle, valeur] of Object.entries(attributs || {})) n.setAttribute(cle, String(valeur));
    return n;
  }

  const deux = (n) => String(n).padStart(2, '0');

  function dateCourte(secondes) {
    if (!secondes) return 'date inconnue';
    const d = new Date(secondes * 1000);
    return deux(d.getDate()) + '/' + deux(d.getMonth() + 1) + ' à ' + deux(d.getHours()) + ':' + deux(d.getMinutes());
  }

  function duree(secondes) {
    if (secondes < 60) return Math.max(0, Math.round(secondes)) + ' s';
    if (secondes < 3600) return Math.round(secondes / 60) + ' min';
    if (secondes < 86400) return Math.round(secondes / 3600) + ' h';
    return Math.round(secondes / 86400) + ' j';
  }

  const pluriel = (n, mot) => n + ' ' + mot + (n > 1 ? 's' : '');
  // L'unité du plan : des points (une tâche vaut 1 à 3), ou des heures estimées depuis le 29/11 (mots.unite).
  const points = (n) => {
    const arrondi = Math.round(n * 10) / 10;
    if (mots.unite) return String(arrondi).replace('.', ',') + ' ' + mots.unite;
    return String(arrondi).replace('.', ',') + (arrondi > 1 ? ' points' : ' point');
  };
  const maintenantS = () => Date.now() / 1000;

  // « Ahrmad — carte » → pastille d'Ahrmad, puis « — carte ». Un autre journal garde son nom.
  function titreDuPoste(poste) {
    const m = poste.match(/^(Ahrmad|Ibrahim)(?: — (.*))?$/);
    if (!m) return [poste];
    return [pastillePersonne(m[1]), m[2] ? ' — ' + m[2] : null];
  }

  function pastillePersonne(nom) {
    const classe = nom === 'Ahrmad' || nom === 'Ibrahim' ? 'pastille p-' + nom : 'pastille';
    return el('span', { classe: 'personne' }, el('span', { classe, 'aria-hidden': 'true' }), nom);
  }

  // « I (code), A (essai) » → « Ibrahim (code), Ahrmad (essai) ».
  function quiLisible(qui) {
    return qui.replace(/\bA\b/g, 'Ahrmad').replace(/\bI\b/g, 'Ibrahim');
  }

  // La description sans le titre qu'elle répète au début.
  function suiteDeDescription(t) {
    if (!t.description.startsWith(t.titre)) return t.description;
    return t.description.slice(t.titre.length).replace(/^\s*[:,;.—-]\s*/, '');
  }

  function lireMemoire() {
    try { return JSON.parse(racine.localStorage.getItem(MEMOIRE) || '{}') || {}; } catch (e) { return {}; }
  }

  function ecrireMemoire() {
    try { racine.localStorage.setItem(MEMOIRE, JSON.stringify(replis)); } catch (e) { /* mémoire du navigateur indisponible : tant pis */ }
  }

  function lireVu() {
    try { return JSON.parse(racine.localStorage.getItem(MEMOIRE_VU) || 'null'); } catch (e) { return null; }
  }

  // En quittant la page (onglet caché ou fermé), ce qu'on voit devient la référence des pastilles « nouveau ».
  function garderVu() {
    if (!modele) return;
    vu = A.instantane(modele, maintenantS(), vu);
    try { racine.localStorage.setItem(MEMOIRE_VU, JSON.stringify(vu)); } catch (e) { /* mémoire indisponible : gardée le temps de la page */ }
  }

  const pastilleNouveau = (texte) => el('span', { classe: 'nouveau' }, texte || 'nouveau');
  const aChange = (n, cle) => !!n && Object.prototype.hasOwnProperty.call(n.taches, cle);

  // Partie repliable qui garde son état (ouvert ou fermé) d'un dessin à l'autre.
  function repliable(cle, ouvertParDefaut, classe, resume, ...contenu) {
    const d = el('details', { classe, 'data-cle': cle });
    d.open = cle in replis ? replis[cle] : ouvertParDefaut;
    d.addEventListener('toggle', () => { replis[cle] = d.open; ecrireMemoire(); });
    d.append(el('summary', {}, resume), ...contenu);
    return d;
  }

  function avisIllisible(m, parties) {
    const erreurs = m.erreurs.filter((e) => parties.includes(e.partie));
    if (!erreurs.length) return null;
    return el('p', { classe: 'illisible' }, 'Partie illisible : ', erreurs.map((e) => e.message).join(' · '));
  }

  function carte(id, titre, ...contenu) {
    return el('section', { classe: 'carte', 'aria-labelledby': id }, el('h2', { id }, titre), ...contenu);
  }

  // ---------- Barres et anneau ----------

  const enPourcent = (v) => Math.round(v) + ' %';
  const enCases = (n) => pluriel(n, 'case');

  // Un chiffre qui défile de la valeur vue à la nouvelle (graphiques.js) ; pendant 10 s après un changement, l'étiquette
  // de la différence à sa gauche : « +5 % », « −2 % », « +1 case ». ecrireEcart écrit l'écart sans son signe.
  function chiffreVif(cle, valeur, element, ecrire, ecrireEcart, classe, retard) {
    animateur.nombre(element, cle, valeur, ecrire, retard);
    const d = animateur.ecart(cle, valeur);
    let etiquette = null;
    if (d !== null) {
      etiquette = el('span', { classe: d < 0 ? 'delta baisse' : 'delta' }, (d < 0 ? '\u2212' : '+') + ecrireEcart(Math.abs(d)));
      animateur.etiquette(etiquette, cle);
    }
    return el('span', { classe: classe ? 'chiffre-vif ' + classe : 'chiffre-vif' }, etiquette, element);
  }

  // Un segment par état, de flex-grow égal à ses points, qui glisse d'une lecture à l'autre. Un état sans point est un
  // segment « zero », qui ne prend aucune place mais peut glisser jusqu'à zéro ; le dernier avec des points a le bout arrondi.
  function barre(compte, nom, cle, retard) {
    const b = el('div', { classe: 'barre' + (compte.pourcentage >= 100 ? ' complete' : ''), role: 'img', 'aria-label': nom + ' : ' + compte.pourcentage + ' % fait' });
    const valeurs = ORDRE_DES_BARRES.map((etat) => compte.points[etat] || 0);
    const bout = valeurs.reduce((dernier, v, i) => (v ? i : dernier), -1);
    const segments = ORDRE_DES_BARRES.map((etat, i) => (valeurs[i]
      ? el('span', { classe: 'segment seg-' + etat + (i === bout ? ' bout' : ''), tabindex: 0, 'data-bulle': ETATS[etat] + ' : ' + points(valeurs[i]) })
      : el('span', { classe: 'segment seg-' + etat + ' zero' })));
    b.append(...segments);
    animateur.segments(segments, cle, valeurs, retard);
    // Le % a monté depuis la dernière lecture : la barre s'illumine un instant.
    const d = animateur.ecart('pct:' + cle, compte.pourcentage);
    if (d !== null && d > 0) b.classList.add('monte');
    return b;
  }

  // cle : « personne:<nom> » ou « jalon:<code> », pour la barre ; son chiffre est « pct:<cle> ».
  // retard (ms) : la première fois, la barre attend son tour pour se remplir (les barres se remplissent en cascade).
  function ligneAvancement(nom, sousNom, compte, arrets, cle, retard) {
    const morceaux = [
      el('div', { classe: 'ligne-nom' }, nom, sousNom ? el('span', { classe: 'periode' }, sousNom) : null),
      barre(compte, typeof nom === 'string' ? nom : nom.textContent, cle, retard),
      el('div', { classe: 'ligne-chiffre' }, chiffreVif('pct:' + cle, compte.pourcentage, el('strong'), enPourcent, enPourcent, null, retard),
        el('span', { classe: 'chiffres' }, Math.round((compte.points.fait + compte.points.a_valider) * 10) / 10 + ' / ' + compte.total)),
    ];
    for (const arret of arrets || []) morceaux.push(el('p', { classe: 'ligne-arret' }, '→ ', arret));
    return morceaux;
  }

  // « T02e : 4 sur 7 · T02f : 3 sur 4 », puis les fiches sans liste et les numéros sans fiche.
  function detailDesFiches(ligne) {
    if (ligne.choses) return ligne.fiches.map((f) => f.id + ' : ' + (ETATS[f.etat] || f.etat).toLowerCase()).join(' · ');
    return ligne.fiches.map((f) => f.id + ' : ' + f.coches + ' sur ' + f.total)
      .concat(ligne.sansListe.map((id) => id + ' : pas de liste « Terminé quand »'))
      .concat(ligne.manquantes.map((id) => id + ' : pas encore de fiche'))
      .join(' · ');
  }

  // Sous la barre d'une personne, une ligne par tâche en cours : « ↳ Conduite · T02e + T02f », la petite barre des
  // cases cochées de ses fiches et « 7 / 11 cases » ; sans case à compter, la raison, à la place de la barre et du chiffre.
  function lignesEnCours(m, nom) {
    const siennes = m.tachesEnCours.find((p) => p.personne === nom);
    return (siennes ? siennes.lignes : []).map((l) => {
      const libelle = ['\u21B3 ' + l.libelle + ' · ', el('strong', {}, l.ids.join(' + '))];
      if (!l.total) {
        return [el('div', { classe: 'sous-nom sans-chiffre' }, libelle), el('p', { classe: 'sans-barre' }, l.sansListe.length
          ? 'pas de liste « Terminé quand » dans la fiche'
          : 'pas encore de fiche : la barre apparaîtra quand elle sera écrite')];
      }
      const unite = l.choses ? 'chose' : 'case';
      const cases = ' / ' + pluriel(l.total, unite) + (l.choses ? ' faites' : '');
      const petite = el('div', { classe: 'petite-barre', role: 'img', tabindex: 0, 'aria-label': l.libelle + ' · ' + l.ids.join(' + ') + ' : ' + l.coches + cases, 'data-bulle': detailDesFiches(l) });
      const segments = [el('span', { classe: 'segment seg-fait' }), el('span', { classe: 'segment seg-reste' })];
      petite.append(...segments);
      // La ligne est celle d'un journal pour ses tâches du moment : quand il passe à d'autres tâches, leur barre part de
      // zéro, sans étiquette (« −7 cases » laisserait croire que des cases ont été décochées).
      const ligne = l.poste + ' · ' + l.ids.join(' + ');
      animateur.segments(segments, 'tache:' + ligne, [l.coches, l.total - l.coches]);
      return [el('div', { classe: 'sous-nom' }, libelle), petite,
        el('div', { classe: 'sous-chiffre' }, chiffreVif('cases:' + ligne, l.coches, el('strong'), (v) => String(Math.round(v)), l.choses ? (n) => pluriel(n, 'chose') : enCases), cases)];
    });
  }

  // Trois arcs depuis le haut : fait, à valider, puis le reste du tour (la piste). graphiques.js les pose et les fait glisser.
  function anneau(compte) {
    const r = 70;
    const tour = 2 * Math.PI * r;
    const total = compte.total || 1;
    const fait = compte.points.fait / total;
    const valider = compte.points.a_valider / total;
    const cercles = ['arc-fait', 'arc-valider', 'arc-reste'].map((classe) => svg('circle', { cx: 90, cy: 90, r, class: 'arc ' + classe, transform: 'rotate(-90 90 90)' }));
    animateur.arcs(cercles, 'anneau', [fait * tour, valider * tour, Math.max(0, 1 - fait - valider) * tour], tour, 0);
    const dessin = svg('svg', { viewBox: '0 0 180 180', 'aria-hidden': 'true' });
    // Derrière les arcs, une orbite pointillée qui tourne doucement ; devant, la tête lumineuse au bout de l'avancement,
    // qui tourne avec les arcs (même glissement, rotation au lieu d'une longueur).
    const orbite = svg('circle', { cx: 90, cy: 90, r: 84, class: 'orbite' });
    const tete = svg('g', { class: 'tete' });
    tete.append(svg('circle', { cx: 90, cy: 20, r: 9, class: 'tete-halo' }), svg('circle', { cx: 90, cy: 20, r: 4.5, class: 'tete-point' }));
    animateur.rotation(tete, 'anneau:tete', (fait + valider) * 360, 0);
    dessin.append(orbite, ...cercles, tete);
    const faits = compte.points.fait + compte.points.a_valider;
    const boite = el('div', { classe: 'anneau', role: 'img', 'aria-label': mots.tout + ' : ' + compte.pourcentage + ' % fait' },
      dessin,
      el('div', { classe: 'anneau-centre' },
        chiffreVif('pct:global', compte.pourcentage, el('span'), (v) => Math.round(v) + '\u202F%', enPourcent, 'hero'),
        el('span', { classe: 'hero-legende' }, mots.du),
        el('span', { classe: 'hero-legende chiffres', 'data-bulle': 'Dont à valider : ' + points(compte.points.a_valider), tabindex: 0 }, points(faits) + ' sur ' + (mots.unite ? points(compte.total) : compte.total))));
    etincelles(boite, compte.pourcentage);
    return boite;
  }

  // Le % global vient de monter (page visible) : une gerbe d'étincelles part de l'anneau, une fois par nouvelle valeur.
  let dernieresEtincelles = null;
  function etincelles(boite, pourcentage) {
    const d = animateur.ecart('pct:global', pourcentage);
    if (d === null || d <= 0 || document.hidden || dernieresEtincelles === pourcentage) return;
    if (racine.matchMedia && racine.matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    dernieresEtincelles = pourcentage;
    const couleurs = ['var(--fait)', 'var(--valider)', 'var(--encours)', 'var(--bon)', 'var(--attention)'];
    for (let i = 0; i < 26; i++) {
      const angle = (i / 26) * 2 * Math.PI + Math.random() * 0.3;
      const distance = 95 + Math.random() * 55;
      const e = el('span', { classe: 'etincelle', 'aria-hidden': 'true' });
      e.style.setProperty('--x', Math.round(Math.cos(angle) * distance) + 'px');
      e.style.setProperty('--y', Math.round(Math.sin(angle) * distance) + 'px');
      e.style.setProperty('--c', couleurs[i % couleurs.length]);
      e.style.animationDelay = (900 + Math.random() * 250) + 'ms';   // à la fin du glissement de l'anneau
      e.addEventListener('animationend', () => e.remove());
      boite.append(e);
    }
  }

  // Les mots de la page selon l'organisation lue : le plan de PROTOTYPE.md (avant le 12/11) ou les étapes de
  // PROCEDURE.md et les fiches de TASKS/_INDEX.md (depuis). Posés par dessiner() à chaque dessin.
  const MOTS_PROTOTYPE = {
    tout: 'Prototype', du: 'du prototype', siennes: 'ses tâches du plan', parJalon: 'Par jalon',
    dates: '', pointilles: 'où il faut arriver pour chaque arrêt',
    regle: 'Une petite tâche vaut 1 point, une moyenne 2, une grosse 3 ; « à valider » compte comme fait.',
  };
  const MOTS_PROCEDURE = {
    tout: 'Jeu', du: 'du jeu (fiches)', siennes: 'ses fiches', parJalon: 'Par étape (PROCEDURE.md)',
    dates: ', sinon le dernier changement de la fiche', pointilles: 'où il faut arriver pour finir les prochaines étapes',
    regle: 'Chaque fiche de TASKS/_INDEX.md vaut 1 point ; « à valider » (en attente de ton essai) compte comme fait.',
  };
  const MOTS_PRODUCTION = {
    tout: 'Jeu', du: 'du jeu (plan de production)', siennes: 'ses choses du plan', parJalon: 'Par jalon (90_ORDRE-DE-CONSTRUCTION.md)',
    dates: ', sinon le dernier changement du lot', pointilles: 'où il faut arriver pour finir les deux prochains jalons',
    regle: 'Chaque chose des lots (TASKS/PRODUCTION-AAA) vaut ses heures estimées ; une chose en cours compte la part déjà faite.',
    unite: 'h', tache: 'chose', colonneTaille: 'Heures',
  };
  const MOTS_ACTUEL = {
    tout: 'Jeu', du: 'du plan actuel', siennes: 'les choses du plan', parJalon: 'Par partie du plan (TASKS/AVANCEMENT.md)',
    explication: 'Pourcentage du plan actuel construit, jour après jour, d\'après la colonne « Le » de TASKS/AVANCEMENT.md.',
    regle: 'Chaque ligne de TASKS/AVANCEMENT.md vaut 1 ; « à valider » (construit, pas encore essayé par toi) compte comme fait.',
    unite: 'choses', tache: 'chose', colonneTaille: 'Taille',
  };
  let mots = MOTS_PROTOTYPE;

  function legende() {
    return el('div', { classe: 'legende', 'aria-label': 'Légende' },
      ORDRE_DES_BARRES.map((etat) => el('span', {}, el('span', { classe: 'cle seg-' + etat, 'aria-hidden': 'true' }), ETATS[etat])),
      el('span', {}, mots.regle));
  }

  function tableauDesChiffres(av) {
    const lignes = [[mots.tout, av.global]]
      .concat(av.personnes.map((p) => [p.nom, p.compte]))
      .concat(av.jalons.map((j) => [j.code === 'avant' ? j.titre : j.code + ' · ' + j.titre, j.compte]));
    const corps = el('tbody', {}, lignes.map(([nom, c]) => el('tr', {},
      el('td', {}, nom),
      ORDRE_DES_BARRES.map((etat) => el('td', { classe: 'num' }, String(Math.round(c.points[etat] * 10) / 10))),
      el('td', { classe: 'num' }, String(c.total)),
      el('td', { classe: 'num' }, c.pourcentage + ' %'))));
    const tete = el('thead', {}, el('tr', {}, el('th', {}, 'Points'), ORDRE_DES_BARRES.map((etat) => el('th', {}, ETATS[etat])), el('th', {}, 'Total'), el('th', {}, 'Fait')));
    return repliable('chiffres', false, 'tableau-chiffres', 'Les chiffres en tableau', el('div', { classe: 'defile' }, el('table', {}, tete, corps)));
  }

  // ---------- Les parties de la page ----------

  function partieAvancement(m) {
    const contenu = [avisIllisible(m, ['plan', 'taches', 'avancement'])];
    const av = m.avancement;
    if (av) {
      const comptes = av.global.taches;
      const finies = comptes.fait + comptes.a_valider;
      const toutes = ORDRE_DES_BARRES.reduce((s, e) => s + comptes[e], 0);
      contenu.push(
        el('div', { classe: 'avancement-haut' },
          anneau(av.global),
          el('div', {},
            el('p', { classe: 'resume-ligne' }, pluriel(finies, mots.tache || 'tâche') + ' finies ou à valider sur ' + toutes + ' (sans les abandonnées).'),
            el('div', { classe: 'lignes' }, av.personnes.filter((p) => p.compte.total || !mots.unite).map((p, i) => [
              ligneAvancement(pastillePersonne(p.nom), mots.siennes, p.compte, null, 'personne:' + p.nom, 200 + i * 120),
              lignesEnCours(m, p.nom)])))),
        el('h3', { classe: 'sous-titre-carte' }, mots.parJalon),
        el('div', { classe: 'lignes' }, av.jalons.map((j, i) => ligneAvancement(
          el('span', { classe: 'titre' }, j.code === 'avant' ? j.titre : j.code + ' · ' + j.titre),
          j.periode, j.compte, j.arrets, 'jalon:' + j.code, 350 + i * 110))),
        legende(),
        tableauDesChiffres(av));
    }
    return carte('titre-avancement', 'Avancement', contenu);
  }

  // La courbe vient de graphiques.js. Une partie dont elle dépend illisible (plan, tâches, avancement ou courbe) : l'avis
  // seul, sans la phrase « aucune tâche finie », qui serait alors fausse ; la courbe d'avant n'est plus suivie.
  function partieCourbe(m) {
    const avis = avisIllisible(m, ['plan', 'taches', 'avancement', 'courbe']);
    if (avis) G.oublierCourbe();
    return carte('titre-courbe', 'Avancement au fil des jours',
      el('p', { classe: 'aide' }, mots.explication || 'Pourcentage ' + mots.du + ' fait ou à valider, jour après jour. Approximatif : d\'après les dates des tâches terminées dans les journaux' + mots.dates + '. Les pointillés : ' + mots.pointilles + '.'),
      avis || G.dessinerCourbe(m.courbe, { el, svg, repliable }));
  }

  function brancheDuPoste(c) {
    if (!c.branches || !c.branches.length) return null;
    return el('div', { classe: 'poste-branche' }, c.branches.map((b) => el('p', {},
      'Branche ', el('code', {}, b.nom), ' ', el('span', { classe: 'etiquette' }, pluriel(b.avance, 'modification') + ' pas encore dans main'))));
  }

  function lieuDuJournal(c) {
    if (!c.ref || c.ref === 'main') return '';
    return (c.branches || []).some((b) => b.nom === c.ref) ? ', sur cette branche' : ' · sur la branche ' + c.ref;
  }

  function partieMaintenant(m, n) {
    const contenu = [avisIllisible(m, ['journaux', 'maintenant'])];
    contenu.push(el('div', { classe: 'postes' }, m.maintenant.map((c) => el('article', { classe: 'poste' },
      el('h3', {}, titreDuPoste(c.poste), n && n.cartes.includes(c.poste) ? [' ', pastilleNouveau()] : null),
      el('p', { classe: 'poste-titre' }, c.titre),
      repliable('poste:' + c.poste, false, '', 'Lire la suite', el('p', {}, c.texte)),
      brancheDuPoste(c),
      el('p', { classe: 'poste-meta' }, 'Journal modifié le ' + dateCourte(c.date) + lieuDuJournal(c))))));
    if (!m.maintenant.length) contenu.push(el('p', { classe: 'muet' }, 'Aucun journal ne dit ce qui est en cours.'));
    const branches = el('div', { classe: 'branches' }, el('h3', {}, 'Branches pas encore dans main'));
    if (m.branches.length) {
      branches.append(el('ul', {}, m.branches.map((b) => el('li', {},
        pastillePersonne(b.personne), ' ', el('code', {}, b.nom), ' ',
        el('span', { classe: 'etiquette' }, pluriel(b.avance, 'modification') + ' · dernière le ' + dateCourte(b.date))))));
    } else {
      branches.append(el('p', { classe: 'muet petit' }, 'Aucune : tout le travail envoyé est dans main.'));
    }
    contenu.push(branches);
    return carte('titre-maintenant', 'En ce moment', contenu);
  }

  function etapeDeChaine(t) {
    return el('div', { classe: 'etape-chaine' },
      el('span', { classe: 'numero' }, el('span', { classe: 'etat etat-' + t.etat }, el('span', { classe: 'marque', 'aria-hidden': 'true' })), t.cle),
      el('span', { classe: 'titre' }, t.titre),
      el('span', { classe: 'qui' }, t.personnes.map((p) => [pastillePersonne(p), ' · ']), (ETATS[t.etat] || t.etat).toLowerCase()));
  }

  function enCoursDe(m, personne) {
    const siennes = m.taches.filter((t) => t.etat === 'en_cours' && t.personnes.includes(personne));
    return siennes.length ? ' (en cours : ' + siennes.map((t) => t.cle).join(', ') + ')' : '';
  }

  function partieProchaine(m) {
    const avis = avisIllisible(m, ['plan', 'taches', 'prochaine']);
    const section = carte('titre-prochaine', 'Prochaine étape', avis);
    const p = m.prochaine;
    if (!p) {
      if (m.avancement && !avis) section.append(el('p', { classe: 'muet' }, m.planSource === 'procedure' ? 'Toutes les étapes de PROCEDURE.md sont cochées.' : 'Toutes les tâches du plan sont faites.'));
      return section;
    }
    const c = p.cible;
    section.append(el('p', { classe: 'cible' }, el('strong', {}, c.arret || 'Fin de ' + c.code),
      el('span', { classe: 'muet' }, c.code + ' · ' + c.titre + (c.periode ? ' (' + c.periode + ')' : ''))));
    if (c.etape) {   // une étape de PROCEDURE.md : son « Terminé quand » en clair, ses fiches pas finies
      if (c.detail) section.append(el('p', { classe: 'muet' }, c.detail));
      section.append(el('p', { classe: 'reste' }, p.restent.length ? 'Il reste ' + pluriel(p.restent.length, 'fiche') + ' dans cette étape.' : 'Aucune fiche de l\'index dans cette étape.'));
    } else {
      if (c.detail) section.append(repliable('arret:' + c.code, false, 'arret-detail', mots.unite ? 'Ce qui sera vrai à la fin du jalon' : 'Ce qui se passe à cet arrêt', el('p', {}, c.detail)));
      section.append(el('p', { classe: 'reste' }, 'Il reste ' + pluriel(p.restent.length, mots.tache || 'tâche') + (mots.unite ? ' dans ce jalon.' : (c.arret ? ' avant cet arrêt.' : ' dans ce jalon.'))));
    }
    if (p.chaine.length > 1) {
      section.append(el('h3', { classe: 'sous-titre-carte' }, 'Le chemin le plus long : ' + p.chaine.length + ' tâches, l\'une après l\'autre'),
        el('ol', { classe: 'chaine' }, p.chaine.map((t, i) => el('li', {}, i ? el('span', { classe: 'fleche', 'aria-hidden': 'true' }, '\u2192') : null, etapeDeChaine(t)))));
    }
    const autres = p.restent.filter((t) => !(p.chaine.length > 1 && p.chaine.includes(t)));
    if (autres.length && c.etape) {   // une fiche par ligne : ce qu'il faut essayer, avec quel lanceur
      section.append(el('ul', { classe: 'a-finir' }, autres.map((t) => el('li', {}, el('strong', {}, t.cle), ' ' + t.titre))));
    } else if (autres.length) {
      section.append(el('p', { classe: 'autres' }, p.chaine.length > 1 ? 'À finir aussi : ' : 'À finir : ',
        autres.map((t, i) => [i ? ' · ' : '', el('strong', {}, t.cle), ' ' + t.titre])));
    }
    section.append(el('h3', { classe: 'sous-titre-carte' }, mots.unite ? 'Les prochaines à faire' : 'Prêtes à démarrer'),
      el('ul', { classe: 'pretes' }, p.pretes.filter((g) => g.taches.length || !mots.unite).map((g) => el('li', {}, pastillePersonne(g.personne),
        g.taches.length
          ? el('span', { classe: 'liste' }, g.taches.map((t) => el('span', { classe: 'prete' }, el('strong', {}, t.cle), ' ' + t.titre,
            t.conditions.length ? el('span', { classe: 'si' }, ' (si : ' + t.conditions.join(', ') + ')') : null)))
          : el('span', { classe: 'muet' }, 'rien de prêt pour l\'instant', enCoursDe(m, g.personne))))));
    return section;
  }

  function partieAttentes(m, n) {
    const titre = el('span', {}, 'Ce qu\'on attend de toi');
    const section = carte('titre-attentes', titre,
      el('p', { classe: 'aide' }, 'Les questions des journaux encore sans réponse (pour toi ou pour le QG).'),
      avisIllisible(m, ['journaux', 'attentes']));
    section.querySelector('h2').append(el('span', { classe: 'compteur chiffres' }, String(m.attentes.length)));
    if (!m.attentes.length) {
      section.append(el('p', { classe: 'muet' }, 'Rien en attente.'));
      return section;
    }
    section.append(el('ul', { classe: 'attentes' }, m.attentes.map((a) => el('li', {},
      a.bloquant
        ? el('span', { classe: 'bloquant' }, el('span', { classe: 'point', 'aria-hidden': 'true' }), 'Bloquant')
        : el('span', { classe: 'bloquant non-bloquant' }, el('span', { classe: 'point', 'aria-hidden': 'true' }), 'Non bloquant'),
      el('span', { classe: 'quand' }, a.poste + ' · ' + a.quand, n && n.questions.includes(A.cleDeQuestion(a)) ? [' ', pastilleNouveau()] : null),
      el('span', { classe: 'question' }, a.question)))));
    return section;
  }

  // Sous l'état d'une tâche à faire : prête, prête si une condition, ou ce qu'elle attend.
  function puceDemarrage(t) {
    const d = t.demarrage;
    if (!d) return null;
    const si = d.conditions.length ? 'si : ' + d.conditions.join(', ') : '';
    const texte = d.statut === 'attend' ? 'Attend ' + d.attend.join(', ') + (si ? ' ; ' + si : '')
      : d.statut === 'prete_si' ? 'Prête ' + si : 'Prête à démarrer';
    return el('div', { classe: 'demarrage demarrage-' + d.statut }, el('span', { classe: 'point', 'aria-hidden': 'true' }), texte);
  }

  function puceEtat(t, n) {
    const avant = aChange(n, t.cle) ? n.taches[t.cle] : undefined;
    return el('div', {},
      el('span', { classe: 'etat etat-' + t.etat }, el('span', { classe: 'marque', 'aria-hidden': 'true' }), ETATS[t.etat] || t.etat),
      avant === undefined ? null
        : el('div', {}, pastilleNouveau(avant === null ? 'nouvelle' : 'nouveau · avant : ' + (ETATS[avant] || avant).toLowerCase())),
      t.prochaine ? el('div', { classe: 'prochaine' }, '\u25B6\uFE0E Prochaine') : null,
      puceDemarrage(t));
  }

  function ligneDeTache(t, n) {
    const parts = t.parts.length > 1 ? el('div', { classe: 'tache-parts' }, t.parts.map((p) => p.id + ' : ' + (ETATS[p.etat] || p.etat).toLowerCase()).join(' · ')) : null;
    return el('tr', { classe: t.etat === 'abandonnee' ? 'abandonnee' : null },
      el('td', {}, puceEtat(t, n)),
      el('td', { classe: 'chiffres' }, t.cle),
      el('td', {}, el('div', { classe: 'tache-titre' }, t.titre), suiteDeDescription(t) ? el('div', { classe: 'tache-description', title: t.description }, suiteDeDescription(t)) : null, parts),
      el('td', {}, t.qui ? quiLisible(t.qui) : '—'),
      el('td', {}, t.dependDe || '—'),
      el('td', {}, t.taille || '—'),
      el('td', {}, el('div', { classe: 'petit muet' }, t.source), t.phrase ? el('div', { classe: 'tache-phrase', title: t.phrase }, t.phrase) : null));
  }

  function partieTaches(m, n) {
    const section = carte('titre-taches', 'Toutes les tâches', avisIllisible(m, ['plan', 'fiches', 'taches']));
    const jalons = m.avancement ? m.avancement.jalons : [];
    for (const j of jalons) {
      const taches = m.taches.filter((t) => t.jalon === j.code);
      const changees = taches.filter((t) => aChange(n, t.cle)).length;
      const resume = el('span', {}, j.code === 'avant' ? j.titre : j.code + ' · ' + j.titre, ' ',
        el('span', { classe: 'muet' }, (j.periode ? '(' + j.periode + ') · ' : '') + j.compte.pourcentage + ' % · ' + pluriel(taches.length, mots.tache || 'tâche')),
        changees ? [' ', pastilleNouveau(pluriel(changees, 'nouveauté'))] : null);
      const tete = el('thead', {}, el('tr', {}, ['État', 'N°', mots.tache === 'chose' ? 'Chose' : 'Tâche', 'Qui', 'Dépend de', mots.colonneTaille || 'Taille', 'D\'après'].map((n) => el('th', {}, n))));
      section.append(repliable('jalon:' + j.code, j.code !== 'avant' && (!mots.unite || (j.compte.pourcentage > 0 && j.compte.pourcentage < 100)), 'jalon-taches', resume,
        el('div', { classe: 'defile' }, el('table', {}, tete, el('tbody', {}, taches.map((t) => ligneDeTache(t, n)))))));
    }
    return section;
  }

  function partieModifications(m, n) {
    const section = carte('titre-modifications', 'Dernières modifications', avisIllisible(m, ['modifications']));
    if (!m.modifications.length) {
      section.append(el('p', { classe: 'muet' }, 'Aucune modification lue.'));
      return section;
    }
    section.append(el('ol', { classe: 'fil' }, m.modifications.map((c) => el('li', {},
      el('time', {}, dateCourte(c.date)),
      pastillePersonne(c.personne),
      el('span', { classe: 'message' }, n && n.envois.includes(c.sha) ? [pastilleNouveau(), ' '] : null, c.message, c.branche ? el('span', { classe: 'etiquette' }, 'pas encore dans main · ' + c.branche) : null)))));
    return section;
  }

  function partieVision(m) {
    const section = carte('titre-vision', 'La vision', avisIllisible(m, ['vision', 'plan']));
    const v = m.vision;
    if (!v) return section;
    if (v.phrase) section.append(el('blockquote', { classe: 'phrase' }, v.phrase));
    const pourcentage = m.avancement ? m.avancement.global.pourcentage : null;
    section.append(el('ol', { classe: 'etapes' }, v.etapes.map((e) => el('li', { classe: 'etape' + (e.ici ? ' ici' : '') },
      e.ici ? el('span', { classe: 'ici-badge' }, 'Vous êtes ici' + (pourcentage === null ? '' : ' · ' + pourcentage + ' %')) : null,
      el('strong', {}, e.etape),
      el('span', { classe: 'quand' }, e.quand),
      el('span', { classe: 'contenu' }, e.contenu)))));
    if (v.ouEnEst.length) {
      section.append(repliable('ou-en-est', false, 'ou-en-est', 'Où on en est, d\'après le QG', el('ul', {}, v.ouEnEst.map((p) => el('li', {}, p)))));
    }
    return section;
  }

  // ---------- En-tête : voyant de fraîcheur ----------

  function dessinerEntete(m) {
    const f = m.fraicheur;
    const age = maintenantS() - f.collecte;
    let niveau = f.niveau;
    if (!f.collecte || age > A.DONNEES_VIEILLES_S) niveau = 'rouge';
    let texte;
    let icone;
    if (niveau === 'rouge') {
      icone = '!';
      texte = f.collecte ? 'Mise à jour arrêtée depuis ' + duree(age) + ' — relance Tools\\Tableau_de_bord.bat' : 'Mise à jour arrêtée — relance Tools\\Tableau_de_bord.bat';
    } else if (niveau === 'orange') {
      icone = '!';
      texte = 'GitHub injoignable — ' + (f.derniere ? 'données de ' + dateCourte(f.derniere) : 'aucune lecture réussie de GitHub');
    } else {
      icone = '✓';
      texte = 'À jour — GitHub vérifié il y a ' + duree(age);
    }
    const voyant = document.getElementById('voyant');
    voyant.className = 'voyant ' + niveau;
    voyant.title = niveau === 'orange' && f.message ? f.message : '';
    voyant.replaceChildren(el('span', { classe: 'point', 'aria-hidden': 'true' }), el('span', { classe: 'icone', 'aria-hidden': 'true' }, icone), el('span', {}, texte));
    const pourcentage = m.avancement ? ' · ' + m.avancement.global.pourcentage + ' % ' + mots.du : '';
    document.getElementById('sous-titre').textContent = mots.tout + pourcentage + ' · données lues le ' + dateCourte(f.collecte);
    document.getElementById('derniers').replaceChildren(...(m.derniers.length ? ['Dernier envoi :', ...m.derniers.map((d) =>
      el('span', { classe: 'dernier', tabindex: d.date ? '0' : null, 'data-bulle': d.date ? dateCourte(d.date) + ' · ' + d.message : null },
        pastillePersonne(d.personne), d.date ? 'il y a ' + duree(maintenantS() - d.date) : 'aucun dans les derniers envois lus'))] : []));
  }

  function phraseDesNouveautes(n) {
    const morceaux = [];
    const taches = Object.keys(n.taches).length;
    if (n.envois.length) morceaux.push(pluriel(n.envois.length, 'envoi'));
    if (taches) morceaux.push(taches > 1 ? taches + ' tâches ont changé' : '1 tâche a changé');
    if (n.cartes.length) morceaux.push(n.cartes.length > 1 ? n.cartes.length + ' cartes « En ce moment » ont changé' : '1 carte « En ce moment » a changé');
    if (n.questions.length) morceaux.push(n.questions.length > 1 ? n.questions.length + ' nouvelles questions' : '1 nouvelle question');
    return morceaux.join(' · ');
  }

  function dessinerAlertes(m, n) {
    const alertes = [];
    if (m.fraicheur.niveau === 'rouge' && m.fraicheur.collecte) {
      alertes.push(el('div', { classe: 'alerte grave', role: 'note' }, el('p', {},
        el('strong', {}, 'Aucune nouvelle donnée depuis ' + duree(maintenantS() - m.fraicheur.collecte) + '.'),
        ' Relance Tools\\Tableau_de_bord.bat. Si la fenêtre « Tableau de bord - mise a jour » est déjà ouverte (réduite dans la barre des tâches), son dernier message dit ce qui bloque : montre-le à Claude Code.')));
    }
    if (n && n.total) {
      alertes.push(el('div', { classe: 'alerte nouveautes', role: 'note' }, el('p', {},
        el('strong', {}, 'Nouveau depuis ta dernière visite' + (n.depuis ? ' (' + dateCourte(n.depuis) + ')' : '')),
        ' : ' + phraseDesNouveautes(n) + '. Les pastilles « nouveau » les montrent.')));
    }
    const nonEnvoyes = m.fraicheur.nonEnvoyes;
    if (nonEnvoyes > 0) {
      const plusieurs = nonEnvoyes > 1;
      alertes.push(el('div', { classe: 'alerte', role: 'note' },
        el('p', {}, el('strong', {}, pluriel(nonEnvoyes, 'modification') + ' de ce PC ' + (plusieurs ? 'ne sont' : 'n\'est') + ' pas encore envoyée' + (plusieurs ? 's' : '') + ' sur GitHub'),
          ' : l\'autre PC ne les voit pas encore.')));
    }
    if (m.fraicheur.niveau === 'orange' && m.fraicheur.message) {
      alertes.push(el('div', { classe: 'alerte', role: 'note' }, el('p', {}, 'Réponse de Git : ', el('code', {}, m.fraicheur.message))));
    }
    document.getElementById('alertes').replaceChildren(...alertes);
  }

  // Une partie qui ne peut pas se dessiner n'empêche pas les autres de l'être.
  function partieSure(nom, dessin) {
    try {
      return dessin();
    } catch (e) {
      return el('section', { classe: 'carte' }, el('p', { classe: 'illisible' }, 'Partie illisible (' + nom + ') : ' + String((e && e.message) || e)));
    }
  }

  function dessiner(m) {
    const y = racine.scrollY;
    const n = A.nouveautes(m, vu);
    // Les barres, l'anneau et leurs chiffres partent de ce qui a été vu page visible (graphiques.js) ; terminer() les
    // lance une fois dans la page, et pose leurs valeurs finales même si le dessin a échoué en route.
    animateur.commencer(!document.hidden);
    mots = m.planSource === 'actuel' ? MOTS_ACTUEL : m.planSource === 'production' ? MOTS_PRODUCTION : m.planSource === 'procedure' ? MOTS_PROCEDURE : MOTS_PROTOTYPE;
    try {
      dessinerEntete(m);
      dessinerAlertes(m, n);
      const contenu = document.getElementById('contenu');
      // Premier dessin page visible : les cartes entrent l'une après l'autre (pas aux relectures de chaque minute).
      if (!premierDessinFait && !document.hidden) {
        premierDessinFait = true;
        contenu.classList.add('entree');
        racine.setTimeout(() => contenu.classList.remove('entree'), 1600);
      }
      contenu.replaceChildren(
        partieSure('avancement', () => partieAvancement(m)),
        partieSure('avancement au fil des jours', () => partieCourbe(m)),
        partieSure('en ce moment', () => partieMaintenant(m, n)),
        partieSure('prochaine étape', () => partieProchaine(m)),
        partieSure('ce qu\'on attend de toi', () => partieAttentes(m, n)),
        partieSure('toutes les tâches', () => partieTaches(m, n)),
        partieSure('dernières modifications', () => partieModifications(m, n)),
        partieSure('la vision', () => partieVision(m)));
    } finally {
      animateur.terminer();
    }
    // Onglet caché : « (N) » dans son titre pour N envois arrivés depuis qu'on l'a quitté.
    document.title = (document.hidden && n && n.envois.length ? '(' + n.envois.length + ') ' : '') + TITRE;
    racine.scrollTo(0, y);
  }

  function dessinerSansDonnees() {
    document.getElementById('sous-titre').textContent = 'Tableau de bord';
    const voyant = document.getElementById('voyant');
    voyant.className = 'voyant rouge';
    voyant.replaceChildren(el('span', { classe: 'point', 'aria-hidden': 'true' }), el('span', {}, 'Pas encore de données'));
    document.getElementById('contenu').replaceChildren(el('section', { classe: 'carte vide' },
      el('h2', {}, 'Pas encore de données : double-clique sur Tools\\Tableau_de_bord.bat.'),
      el('p', { classe: 'muet' }, 'Il lit GitHub, écrit Saved\\Tableau\\donnees.js, puis cette page se remplit toute seule.')));
  }

  // ---------- Chargement des données ----------

  function charger() {
    const ancien = document.getElementById('script-donnees');
    if (ancien) ancien.remove();
    racine.TABLEAU_DONNEES = undefined;
    const script = el('script', { id: 'script-donnees', src: options.donnees + '?t=' + Date.now() });
    script.addEventListener('load', () => {
      const donnees = racine.TABLEAU_DONNEES;
      if (!donnees) return;                       // fichier incomplet : on garde le dernier dessin
      modele = A.analyser(donnees, maintenantS());
      dessiner(modele);
    });
    script.addEventListener('error', () => { if (!modele) dessinerSansDonnees(); });
    document.head.append(script);
  }

  // ---------- Bulle au survol et au focus ----------

  function installerBulle() {
    const bulle = document.getElementById('bulle');
    const montrer = (cible, x, y) => {
      bulle.textContent = cible.getAttribute('data-bulle');
      bulle.hidden = false;
      const largeur = bulle.offsetWidth;
      bulle.style.left = Math.max(8, Math.min(x + 12, racine.innerWidth - largeur - 8)) + 'px';
      bulle.style.top = Math.max(8, y - bulle.offsetHeight - 10) + 'px';
    };
    document.addEventListener('pointermove', (e) => {
      const cible = e.target.closest && e.target.closest('[data-bulle]');
      if (cible) montrer(cible, e.clientX, e.clientY); else bulle.hidden = true;
    });
    document.addEventListener('focusin', (e) => {
      const cible = e.target.closest && e.target.closest('[data-bulle]');
      if (!cible) { bulle.hidden = true; return; }
      const r = cible.getBoundingClientRect();
      montrer(cible, r.left, r.top);
    });
    document.addEventListener('focusout', () => { bulle.hidden = true; });
    document.addEventListener('scroll', () => { bulle.hidden = true; }, { passive: true });
  }

  function demarrer(choix) {
    options = Object.assign({ donnees: '../../Saved/Tableau/donnees.js', intervalleS: 60 }, choix || {});
    installerBulle();
    charger();
    racine.setInterval(charger, options.intervalleS * 1000);
    racine.setInterval(() => { if (modele) dessinerEntete(modele); }, 10000);
    document.addEventListener('visibilitychange', () => {
      if (document.visibilityState === 'hidden') {
        garderVu();
      } else if (modele) {
        vu = lireVu() || vu;   // un autre onglet du tableau a pu garder plus récent entre-temps
        dessiner(modele);      // retour sur la page : le titre perd son « (N) »
      }
    });
    racine.addEventListener('pagehide', garderVu);
  }

  racine.TableauAffichage = { demarrer };
})(window);
