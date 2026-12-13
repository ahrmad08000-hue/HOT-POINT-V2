/* Tableau de bord du projet (T00d) : la courbe « Avancement au fil des jours », dessinée à la main en SVG, le moteur
   qui fait glisser les barres, l'anneau et leurs chiffres d'une lecture à l'autre, et leurs petits calculs (exportés
   aussi pour les essais Node). Le dessin reçoit el, svg et repliable d'affichage.js.
   Tout texte venu des documents est inséré comme texte (jamais comme HTML). */
(function (racine) {
  'use strict';

  const MAX_DATES = 10;             // dates écrites sous la courbe, au plus
  const HAUTEUR = 240;              // hauteur du dessin (px) ; sa largeur est celle de la page
  const LARGEUR_PROVISOIRE = 760;   // premier dessin, avant de connaître la largeur réelle
  const MARGE = { haut: 12, bas: 30, gauche: 44 };   // autour du tracé (px) ; à droite, la place des libellés
  const ESPACE_DATE = 48;           // deux dates écrites sous la courbe sont au moins à cette distance (px)
  const ECART_LIBELLES = 15;        // deux libellés à droite du tracé ne se rapprochent pas plus (px)

  // Animations : la même durée et la même courbe que la classe « anime » de tableau.html (1,2 s, départ rapide,
  // arrivée douce), pour que les chiffres défilent avec les barres.
  const DUREE_MS = 1200;
  const COURBE = { x1: 0.2, y1: 0.8, x2: 0.2, y2: 1 };   // cubic-bezier(.2, .8, .2, 1)
  const ETIQUETTE_MS = 10000;       // une étiquette de différence reste 10 s…
  const FONDU_MS = 300;             // … dont les 0,3 dernières à s'effacer
  const ESPACE_ARCS = 2;            // entre deux arcs visibles de l'anneau (px)

  let observateur = null;           // suit la largeur de la courbe affichée (il n'y en a qu'une dans la page)
  let regard = null;                // ce qu'on regarde sur la courbe affichée (focus, jour de la bulle), repris au dessin suivant
  let courbeTracee = false;         // la courbe s'est déjà tracée sous les yeux une fois : elle ne le refait pas chaque minute

  // ---------- Petits calculs ----------

  // Une date sur 1, sur 2, sur 3… : le plus petit pas qui laisse au plus 10 dates sous la courbe.
  function pasDesEtiquettes(nombreDeJours) {
    return Math.max(1, Math.ceil(nombreDeJours / MAX_DATES));
  }

  // Le haut de l'échelle, en % : la plus grande valeur plus 10, arrondie à la dizaine au-dessus, au plus 100.
  function echelleDe(valeurs) {
    return Math.min(100, Math.ceil((Math.max(0, ...valeurs) + 10) / 10) * 10);
  }

  // « 1,5 % », « 22 % » : un chiffre après la virgule sous 10 %, aucun au-dessus (comme dans la conception).
  function pourcent(valeur) {
    return String(valeur < 10 ? Math.round(valeur * 10) / 10 : Math.round(valeur)).replace('.', ',') + ' %';
  }

  // Les libellés à droite du tracé (objectifs, valeur du jour) restent à la hauteur de leur valeur, sauf s'ils se
  // chevauchent : ils s'écartent alors vers le bas, puis remontent s'ils passent sous le tracé. y : leur milieu.
  function ecarter(libelles, bas) {
    const tries = libelles.slice().sort((a, b) => a.y - b.y);
    for (let i = 1; i < tries.length; i++) tries[i].y = Math.max(tries[i].y, tries[i - 1].y + ECART_LIBELLES);
    for (let i = tries.length - 1; i >= 0; i--) {
      tries[i].y = Math.min(tries[i].y, i === tries.length - 1 ? bas : tries[i + 1].y - ECART_LIBELLES);
    }
  }

  // ---------- La courbe ----------

  // Le dessin à une largeur donnée (px) : grille et échelle, dates, objectifs en pointillés, aire, trait, point de fin
  // et libellés à droite. Rend aussi de quoi placer le viseur.
  function tracer(courbe, largeur, svg) {
    const jours = courbe.jours;
    const dernier = jours[jours.length - 1];
    const texte = (attributs, contenu) => {
      const t = svg('text', attributs);
      t.textContent = contenu;
      return t;
    };
    // À droite du tracé, la place du plus long libellé : environ 7 px par caractère à 12 px, 9 en gras à 13 px.
    const libelles = courbe.objectifs.map((o) => ({ classe: 'objectif-texte', texte: o.nom + ' · ' + pourcent(o.valeur), valeur: o.valeur, place: 7 }))
      .concat({ classe: 'fin-texte', texte: pourcent(dernier.valeur), valeur: dernier.valeur, place: 9 });
    const { haut, gauche } = MARGE;
    const bas = HAUTEUR - MARGE.bas;
    const droite = Math.max(gauche + 1, largeur - 12 - Math.max(...libelles.map((l) => l.texte.length * l.place)));
    const echelle = echelleDe(courbe.objectifs.map((o) => o.valeur).concat(jours.map((j) => j.valeur)));
    const pasX = (droite - gauche) / (jours.length - 1);
    const x = (i) => gauche + i * pasX;
    const y = (valeur) => bas - (bas - haut) * valeur / echelle;
    const net = (valeur) => Math.round(y(valeur)) + 0.5;   // une ligne de 1 px tombe sur une rangée de pixels
    const ligne = (classe, valeur) => svg('line', { class: classe, x1: gauche, x2: droite, y1: net(valeur), y2: net(valeur) });
    const morceaux = [];
    // Grille pleine tous les 20 % (tous les 10 % si l'échelle s'arrête à 40 % ou moins), l'échelle à gauche.
    const pasGrille = echelle <= 40 ? 10 : 20;
    for (let v = 0; v <= echelle; v += pasGrille) {
      morceaux.push(ligne('grille', v), texte({ class: 'axe', x: gauche - 8, y: y(v), dy: '0.35em', 'text-anchor': 'end' }, pourcent(v)));
    }
    // Une date sur « pas », en partant du jour des données (il a toujours la sienne), assez espacées pour ne pas
    // se toucher, même dans une fenêtre étroite.
    const pas = Math.max(pasDesEtiquettes(jours.length), Math.ceil(ESPACE_DATE / pasX));
    jours.forEach((j, i) => {
      if ((jours.length - 1 - i) % pas === 0) morceaux.push(texte({ class: 'axe', x: x(i), y: bas + 20, 'text-anchor': 'middle' }, j.etiquette));
    });
    courbe.objectifs.forEach((o) => morceaux.push(ligne('objectif', o.valeur)));
    const points = jours.map((j, i) => x(i).toFixed(1) + ',' + y(j.valeur).toFixed(1));
    const viseur = svg('line', { class: 'viseur', y1: haut, y2: bas, visibility: 'hidden' });
    morceaux.push(
      svg('path', { class: 'aire', d: 'M' + points.join('L') + 'L' + droite + ',' + bas + 'L' + gauche + ',' + bas + 'Z' }),
      svg('polyline', { class: 'trait', points: points.join(' '), pathLength: 1 }),
      viseur,
      svg('circle', { class: 'halo-fin', cx: droite, cy: y(dernier.valeur), r: 5 }),
      svg('circle', { class: 'point-fin', cx: droite, cy: y(dernier.valeur), r: 5 }));
    libelles.forEach((l) => { l.y = y(l.valeur); });
    ecarter(libelles, bas);
    libelles.forEach((l) => morceaux.push(texte({ class: l.classe, x: droite + 12, y: l.y, dy: '0.35em' }, l.texte)));
    return { morceaux, viseur, x, gauche, pasX, largeur };
  }

  // « Les chiffres en tableau » (replié) : le pourcentage de chaque jour et les tâches finies ce jour-là.
  function tableauDesJours(jours, el, repliable) {
    const tete = el('thead', {}, el('tr', {}, el('th', {}, 'Jour'), el('th', { classe: 'num' }, 'Avancement'), el('th', {}, 'Finies ce jour-là')));
    const corps = el('tbody', {}, jours.map((j) => el('tr', {},
      el('td', { classe: 'chiffres' }, j.etiquette),
      el('td', { classe: 'num' }, pourcent(j.valeur)),
      el('td', {}, j.finies.length ? j.finies.join(', ') : '—'))));
    return repliable('courbe:chiffres', false, 'tableau-chiffres', 'Les chiffres en tableau', el('div', { classe: 'defile' }, el('table', {}, tete, corps)));
  }

  // La courbe affichée quitte la page (la page redessine tout chaque minute, ou la partie est illisible) : sa largeur
  // n'est plus suivie, et ce qu'on y regardait est oublié.
  function oublierCourbe() {
    if (observateur) observateur.disconnect();
    observateur = null;
    regard = null;
  }

  // La partie « Avancement au fil des jours », sans son titre : la courbe, sa bulle (au survol et au clavier) et
  // « Les chiffres en tableau » ; une phrase à la place tant qu'il y a moins de deux jours à tracer.
  function dessinerCourbe(courbe, outils) {
    const { el, svg, repliable } = outils;
    const avant = regard && regard();   // ce qu'on regardait sur la courbe d'avant, repris plus bas
    oublierCourbe();
    if (!courbe) return el('p', { classe: 'muet' }, 'Aucune tâche finie pour l\'instant : la courbe partira de la première.');
    const jours = courbe.jours;
    if (jours.length < 2) return el('p', { classe: 'muet' }, 'La courbe apparaîtra dès le deuxième jour de travail.');
    const premier = jours[0];
    const dernier = jours[jours.length - 1];
    const dessin = svg('svg', {
      class: 'courbe-dessin', height: HAUTEUR, role: 'img', tabindex: 0,
      'aria-label': 'Avancement au fil des jours : ' + pourcent(premier.valeur) + ' le ' + premier.etiquette + ', '
        + pourcent(dernier.valeur) + ' le ' + dernier.etiquette + courbe.objectifs.map((o) => ' ; ' + o.nom + ' · ' + pourcent(o.valeur)).join('')
        + '. Flèches gauche et droite : un jour après l\'autre.',
    });
    // Bulle propre à la courbe (pas celle de la page) : elle suit le viseur et se lit au clavier.
    const bulle = el('div', { classe: 'bulle-courbe', 'aria-live': 'polite', hidden: true });
    // La première fois, la courbe se trace de gauche à droite (classe « se-trace », retirée une fois le tracé fini, pour
    // qu'un changement de largeur ne le rejoue pas).
    const figure = el('div', { classe: courbeTracee ? 'courbe-figure' : 'courbe-figure se-trace' }, dessin, bulle);
    if (!courbeTracee && !(racine.matchMedia && racine.matchMedia('(prefers-reduced-motion: reduce)').matches)) {
      courbeTracee = true;
      // Le tracé attend que la courbe soit à l'écran (sinon il se jouerait sous la ligne de flottaison, sans être vu).
      const lancer = () => {
        figure.classList.remove('en-attente');
        racine.setTimeout(() => figure.classList.remove('se-trace'), 3200);
      };
      if (racine.IntersectionObserver) {
        figure.classList.add('en-attente');
        const vue = new racine.IntersectionObserver((entrees) => {
          if (!entrees.some((e) => e.isIntersecting)) return;
          vue.disconnect();
          lancer();
        }, { threshold: 0.4 });
        vue.observe(figure);
      } else {
        lancer();
      }
    } else {
      figure.classList.remove('se-trace');
    }
    let trace = null;
    let largeurTracee = 0;
    let choisi = jours.length - 1;   // le jour montré : d'abord le dernier, puis celui du pointeur ou des flèches
    let montre = false;
    let pointeur = null;             // où le pointeur a montré un jour pour la dernière fois (dans la fenêtre)

    function montrer(i) {
      choisi = i;
      montre = true;
      const j = jours[i];
      const x = Math.round(trace.x(i)) + 0.5;   // trait de 1 px net, comme la grille
      trace.viseur.setAttribute('x1', x);
      trace.viseur.setAttribute('x2', x);
      trace.viseur.setAttribute('visibility', 'visible');
      bulle.replaceChildren(el('strong', {}, pourcent(j.valeur)),
        ' · ' + j.etiquette + (j.finies.length ? ' · finies ce jour : ' + j.finies.join(', ') : ''));
      bulle.hidden = false;
      // À gauche du viseur, pour laisser lisibles les libellés de droite ; à droite s'il n'y a pas la place
      // (le dessin provisoire peut être étiré : on mesure). Mesurée tout à gauche : à sa place d'avant, près du bord
      // droit, elle serait plus étroite qu'une fois posée, et recouvrirait le viseur.
      bulle.style.left = '0px';
      const px = x * dessin.getBoundingClientRect().width / trace.largeur;
      const place = bulle.offsetWidth + 12;
      bulle.style.left = (px >= place ? px - place : Math.max(0, Math.min(px + 12, figure.clientWidth - bulle.offsetWidth))) + 'px';
    }

    function cacher() {
      montre = false;
      trace.viseur.setAttribute('visibility', 'hidden');
      bulle.hidden = true;
    }

    function redessiner(largeur) {
      if (!(largeur > 0) || largeur === largeurTracee) return;   // 0 : la courbe a quitté la page
      largeurTracee = largeur;
      trace = tracer(courbe, largeur, svg);
      dessin.setAttribute('viewBox', '0 0 ' + largeur + ' ' + HAUTEUR);
      dessin.replaceChildren(...trace.morceaux);
      if (montre) montrer(choisi);
    }

    // Au survol, ou au doigt, le jour le plus proche du pointeur.
    const jourSous = (clientX) => {
      const r = dessin.getBoundingClientRect();
      const x = (clientX - r.left) * trace.largeur / r.width;
      return Math.max(0, Math.min(jours.length - 1, Math.round((x - trace.gauche) / trace.pasX)));
    };
    const viser = (e) => {
      pointeur = { x: e.clientX, y: e.clientY };
      montrer(jourSous(e.clientX));
    };
    dessin.addEventListener('pointermove', viser);
    dessin.addEventListener('pointerdown', viser);
    dessin.addEventListener('pointerleave', () => { if (document.activeElement !== dessin) cacher(); });
    // Au clavier : Tab sélectionne la courbe, les flèches ← et → changent de jour.
    dessin.addEventListener('focus', () => montrer(choisi));
    dessin.addEventListener('blur', cacher);
    dessin.addEventListener('keydown', (e) => {
      if (e.altKey || e.ctrlKey || e.metaKey) return;   // Alt+← (page précédente) et les autres raccourcis restent au navigateur
      const sens = e.key === 'ArrowLeft' ? -1 : e.key === 'ArrowRight' ? 1 : 0;
      if (!sens) return;
      e.preventDefault();
      montrer(Math.max(0, Math.min(jours.length - 1, choisi + sens)));
    });

    // Tracée à sa largeur réelle (le texte garde sa taille) dès qu'elle est dans la page, puis à chaque changement
    // de largeur de la fenêtre ; d'ici là, un dessin provisoire mis à l'échelle.
    redessiner(LARGEUR_PROVISOIRE);
    if (racine.ResizeObserver) {
      observateur = new racine.ResizeObserver((entrees) => redessiner(Math.round(entrees[0].contentRect.width)));
      observateur.observe(figure);
    }

    // Redessinée pendant qu'on la regardait (chaque minute, retour sur l'onglet) : une fois dans la page, la courbe
    // reprend le focus et la bulle du jour montré, s'il existe encore ; au pointeur, seulement s'il est toujours dessus.
    // Fenêtre quittée, la courbe garde le focus mais a reçu « blur » (bulle cachée) : son jour est gardé quand même.
    regard = () => {
      const focus = racine.document.activeElement === dessin;
      return { focus, jour: montre || focus ? jours[choisi].jour : null, pointeur };
    };
    if (avant && (avant.focus || avant.jour !== null)) {
      const i = jours.findIndex((j) => j.jour === avant.jour);
      racine.queueMicrotask(() => {
        if (!dessin.isConnected) return;
        if (i >= 0) choisi = i;
        pointeur = avant.pointeur;
        if (avant.focus) dessin.focus({ preventScroll: true });   // sa bulle vient avec le focus
        else if (i >= 0 && pointeur && dessin.contains(racine.document.elementFromPoint(pointeur.x, pointeur.y))) montrer(i);
      });
    }
    return el('div', { classe: 'courbe' }, figure, tableauDesJours(jours, el, repliable));
  }

  // ---------- Les animations ----------

  // Un point de la courbe de Bézier qui va de 0 à 1, de points de contrôle a et b, au paramètre s (0 à 1).
  const bezier = (s, a, b) => 3 * (1 - s) * (1 - s) * s * a + 3 * (1 - s) * s * s * b + s * s * s;

  // La part du chemin faite quand la part t de la durée est passée, selon cubic-bezier(.2, .8, .2, 1) : on cherche
  // le paramètre s où x(s) = t (par dichotomie, x croît toujours), puis on rend y(s).
  function courbeDouce(t) {
    if (!(t > 0)) return 0;
    if (t >= 1) return 1;
    let bas = 0;
    let haut = 1;
    for (let i = 0; i < 40; i++) {
      const s = (bas + haut) / 2;
      if (bezier(s, COURBE.x1, COURBE.x2) < t) bas = s; else haut = s;
    }
    return bezier((bas + haut) / 2, COURBE.y1, COURBE.y2);
  }

  const memes = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);

  // La valeur affichée à l'instant t par un glissement { depart, arrivee, debut } (des listes de nombres).
  function position(g, t) {
    const p = courbeDouce((t - g.debut) / DUREE_MS);
    return g.arrivee.map((v, i) => g.depart[i] + (v - g.depart[i]) * p);
  }

  const poserSegments = (elements, valeurs) => elements.forEach((e, i) => { e.style.flexGrow = String(valeurs[i]); });

  // Les arcs d'un anneau, les uns après les autres depuis le haut, chacun sur sa part du tour (les longueurs font le
  // tour), moins un petit espace quand plusieurs se voient ; 0,5 au moins pour un arc qui n'est pas vide.
  function poserArcs(cercles, longueurs, tour) {
    const espace = longueurs.filter((l) => l > 0).length > 1 ? ESPACE_ARCS : 0;
    let debut = 0;
    cercles.forEach((c, i) => {
      c.style.strokeDasharray = (longueurs[i] > 0 ? Math.max(longueurs[i] - espace, 0.5) : 0) + ' ' + tour;
      c.style.strokeDashoffset = String(-debut);
      debut += longueurs[i];
    });
  }

  // Le moteur des animations de la page, qui est redessinée en entier à chaque lecture des données : chaque dessin
  // commence par commencer(visible) et finit par terminer(), une fois ses éléments dans la page. Entre les deux, la
  // page lui confie ses barres, son anneau et ses chiffres, chacun sous une clé (« personne:Ibrahim », « pct:global »).
  // - Il garde en mémoire, sans localStorage, ce qui a été affiché page visible, et fait glisser chaque clé de là à
  //   sa nouvelle valeur. Un dessin fait onglet caché montre les nouvelles valeurs sans les retenir : le changement
  //   s'animera au retour.
  // - La première fois qu'une clé est vue, elle part de zéro, sans étiquette. Rien ne bouge si rien ne change.
  // - Un dessin qui tombe pendant un glissement (retour sur l'onglet, deux lectures rapprochées) le laisse continuer
  //   où il en est : rien ne revient en arrière.
  // - reduire() vrai (« réduire les animations » de l'ordinateur) : ni glissement ni défilement ; les étiquettes restent.
  // horloge (ms) : celle de la page (performance.now) si elle n'est pas donnée ; les essais Node donnent la leur.
  function creerAnimateur({ reduire, horloge }) {
    const memoire = new Map();      // clé → { depart, arrivee, debut } : le dernier glissement affiché page visible
    const etiquettes = new Map();   // clé → { ecart, fin } : la différence à écrire jusqu'à l'instant « fin »
    const dessinVide = () => ({ visible: false, anime: false, glissements: [], chiffres: [] });
    let dessin = dessinVide();
    let chiffres = [];              // les chiffres qui défilent
    let boucle = false;             // une boucle requestAnimationFrame est lancée
    const maintenant = horloge || (() => racine.performance.now());

    // D'où part une clé : de la valeur affichée (la position du moment d'un glissement en cours), ou de « zero » la
    // première fois. Même valeur qu'avant : le glissement en cours continue avec son départ et son début. Sinon, le
    // glissement est neuf : terminer() lui donne son début.
    function partir(cle, valeurs, zero, retard) {
      const t = maintenant();
      const vu = memoire.get(cle);
      // Le retard (cascade) ne vaut que pour une clé vue la première fois, qui part de zéro.
      let g = { depart: valeurs, arrivee: valeurs, debut: t, neuf: true, retard: dessin.anime && !vu ? retard || 0 : 0 };
      if (dessin.anime) {
        if (!vu || vu.arrivee.length !== valeurs.length) g.depart = zero;
        else if (memes(vu.arrivee, valeurs)) g = { depart: vu.depart, arrivee: valeurs, debut: vu.debut, neuf: false };
        else g.depart = position(vu, t);
      }
      return Object.assign(g, { cle, glisse: dessin.anime && t - g.debut < DUREE_MS && !memes(g.depart, valeurs) });
    }

    // La dernière valeur est la piste (ce qui reste à faire) : partir de zéro, c'est tout mettre dans la piste.
    function glisser(elements, cle, valeurs, poser, retard, zeroDonne) {
      const zero = zeroDonne || valeurs.map((v, i) => (i === valeurs.length - 1 ? valeurs.reduce((s, x) => s + x, 0) : 0));
      const g = Object.assign(partir(cle, valeurs, zero, retard), { elements, poser });
      poser(elements, g.glisse ? g.depart : valeurs);
      dessin.glissements.push(g);
    }

    // Une image : chaque chiffre qui défile écrit sa valeur du moment ; la boucle s'arrête quand tous sont arrivés.
    function defiler() {
      const t = maintenant();
      chiffres = chiffres.filter((c) => {
        const arrive = t - c.debut >= DUREE_MS;
        c.element.textContent = c.ecrire(arrive ? c.arrivee[0] : position(c, t)[0]);
        return !arrive;
      });
      if (chiffres.length) racine.requestAnimationFrame(defiler);
      else boucle = false;
    }

    return {
      commencer(visible) {
        dessin = { visible, anime: visible && !reduire(), glissements: [], chiffres: [] };
      },

      // Les segments d'une barre (leur flex-grow) ; la dernière valeur est la piste.
      segments(elements, cle, valeurs, retard) {
        glisser(elements, cle, valeurs, poserSegments, retard);
      },

      // Un élément qui tourne (en degrés, depuis le haut), comme la tête lumineuse au bout de l'anneau.
      rotation(element, cle, degres, retard) {
        glisser([element], cle, [degres], (elements, valeurs) => { elements[0].style.transform = 'rotate(' + valeurs[0] + 'deg)'; }, retard, [0]);
      },

      // Les arcs de l'anneau (stroke-dasharray et stroke-dashoffset) ; la dernière longueur est la piste.
      arcs(cercles, cle, longueurs, tour, retard) {
        glisser(cercles, cle, longueurs, (elements, valeurs) => poserArcs(elements, valeurs, tour), retard);
      },

      // Un chiffre, écrit par ecrire(valeur), qui défile en même temps que les barres.
      nombre(element, cle, valeur, ecrire, retard) {
        const c = Object.assign(partir(cle, [valeur], [0], retard), { element, ecrire });
        element.textContent = ecrire(c.glisse ? position(c, maintenant())[0] : valeur);
        dessin.chiffres.push(c);
      },

      // La différence à écrire à côté du chiffre de cette clé : la valeur moins celle affichée page visible, pendant
      // 10 s après le dessin qui l'a vue changer ; null la première fois, sans changement, ou après 10 s.
      ecart(cle, valeur) {
        const t = maintenant();
        const vu = memoire.get(cle);
        if (dessin.visible && vu && vu.arrivee[0] !== valeur) {
          etiquettes.set(cle, { ecart: valeur - vu.arrivee[0], fin: t + ETIQUETTE_MS });
        }
        const e = etiquettes.get(cle);
        return e && t < e.fin ? e.ecart : null;
      },

      // L'élément qui écrit l'étiquette de cette clé : il s'efface et part au bout de ses 10 s (la page, redessinée
      // entre-temps, en refait un pour le temps qui reste).
      etiquette(element, cle) {
        const e = etiquettes.get(cle);
        if (!e) return;
        const reste = e.fin - maintenant();
        racine.setTimeout(() => element.classList.add('part'), Math.max(0, reste - FONDU_MS));
        racine.setTimeout(() => element.remove(), Math.max(0, reste));
      },

      // Les éléments sont dans la page, à leur valeur de départ : la classe « anime » (transition) et la valeur
      // d'arrivée les font glisser. Un glissement neuf part maintenant, une fois la page en place, et non au moment où
      // le dessin l'a préparé : il ne commence donc pas déjà avancé du temps du dessin et de la mise en page (longs sur
      // un PC chargé), et ses chiffres partent avec lui. Un glissement commencé avant ce dessin reprend où il en est
      // (délai négatif). Page visible, ce qui est affiché devient la référence du dessin suivant.
      terminer() {
        const aGlisser = dessin.glissements.filter((g) => g.glisse);
        if (aGlisser.length) void racine.document.body.offsetWidth;   // la page se met en place à la valeur de départ, d'où part la transition
        const t = maintenant();
        for (const g of dessin.glissements.concat(dessin.chiffres)) if (g.neuf) g.debut = t + (g.retard || 0);
        for (const g of aGlisser) {
          for (const e of g.elements) {
            e.style.transitionDelay = (g.debut - t) + 'ms';
            e.classList.add('anime');
          }
          g.poser(g.elements, g.arrivee);
        }
        chiffres = dessin.chiffres.filter((c) => c.glisse);
        if (chiffres.length && !boucle) {
          boucle = true;
          racine.requestAnimationFrame(defiler);
        }
        if (dessin.visible) {
          for (const g of dessin.glissements.concat(dessin.chiffres)) {
            if (!(g.elements || [g.element]).every((e) => e.isConnected)) continue;   // une partie qui n'a pas pu se dessiner
            memoire.set(g.cle, g.glisse ? { depart: g.depart, arrivee: g.arrivee, debut: g.debut } : { depart: g.arrivee, arrivee: g.arrivee, debut: 0 });
          }
        }
        dessin = dessinVide();
      },
    };
  }

  // ---------- Export ----------

  const TableauGraphiques = { pasDesEtiquettes, echelleDe, dessinerCourbe, oublierCourbe, courbeDouce, creerAnimateur };
  if (typeof module === 'object' && module.exports) module.exports = TableauGraphiques;
  else racine.TableauGraphiques = TableauGraphiques;
})(typeof window !== 'undefined' ? window : globalThis);
