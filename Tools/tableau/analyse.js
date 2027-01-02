/* Tableau de bord du projet (T00d) : lecture des documents et calculs, sans rien dessiner.
   Utilisé par la page (tableau.html) et par les tests (node --test "Tools/tableau/tests/*.test.js").
   Seul ce fichier connaît le format des documents (PROCEDURE.md, TASKS/_INDEX.md, fiches, journaux ; avant le 12/11,
   PROTOTYPE.md) : voir LISEZMOI.md. */
(function (racine) {
  'use strict';

  // ---------- Réglages ----------

  // Points d'une tâche selon sa taille dans PROTOTYPE.md §5 ; « Déjà faits » : par numéro. Depuis le 12/11 (index des
  // fiches, sans tailles comparables), chaque fiche vaut FICHE.
  const POINTS = { S: 1, M: 2, L: 3, M_PLUS_M: 4, AUTRE: 2, DEJA_FAIT: 1, FICHE: 1 };

  // Nom affiché de chaque journal (les autres journaux s'appellent « Journal X »).
  const POSTES = {
    '_JOURNAL.md': 'Ahrmad — conduite',
    '_JOURNAL_CARTE.md': 'Ahrmad — carte',
    '_JOURNAL_COLLAB.md': 'Ibrahim',
  };

  // Les mêmes depuis le 12/11 (PROCEDURE.md et TASKS/_INDEX.md) : _JOURNAL.md est celui de la session chef.
  const POSTES_PROCEDURE = {
    '_JOURNAL.md': 'Ahrmad — chef',
    '_JOURNAL_COLLAB.md': 'Ibrahim',
  };

  // Le titre d'un point de « Tâche en cours » est son premier passage en gras, s'il commence assez tôt.
  const DEBUT_MAX_DU_TITRE = 150;

  // Personnes des barres d'avancement, dans l'ordre d'affichage.
  const PERSONNES = ['Ahrmad', 'Ibrahim'];

  // Au-delà, les données sont « vieilles » : la mise à jour automatique est arrêtée.
  // 60 s entre deux lectures + 60 s de délai pour GitHub + 60 s avant que la page ne relise, et de la marge.
  const DONNEES_VIEILLES_S = 300;

  // Nombre de modifications affichées.
  const MAX_MODIFICATIONS = 15;

  // Une date « jj/mm » de journal tombe au plus ce nombre de jours après le jour des données : un peu dans l'avenir, c'est
  // une faute de frappe (la courbe la compte au jour des données) ; plus loin, c'est une date de l'année d'avant.
  const AVANCE_MAX_JOURS = 31;

  // ---------- Texte ----------

  function decoderBase64(b64) {
    if (b64 == null) return '';
    const binaire = atob(b64);
    const octets = new Uint8Array(binaire.length);
    for (let i = 0; i < binaire.length; i++) octets[i] = binaire.charCodeAt(i);
    return new TextDecoder('utf-8').decode(octets);
  }

  // Pour comparer : minuscules, sans accents, sans gras ni code, espaces simples.
  function normaliser(texte) {
    return String(texte == null ? '' : texte)
      .normalize('NFD').replace(/[\u0300-\u036f]/g, '')
      .toLowerCase()
      .replace(/\*\*|`/g, '')
      .replace(/\s+/g, ' ')
      .trim();
  }

  // Pour afficher : sans marques Markdown.
  function nettoyer(texte) {
    return String(texte == null ? '' : texte)
      .replace(/\[([^\]]*)\]\([^)]*\)/g, '$1')
      .replace(/\*\*|`/g, '')
      .replace(/\s+/g, ' ')
      .trim();
  }

  // Un numéro de tâche : T02u, TM3e, TB1, T02e-r… Les numéros tout en lettres (TBE, TSA) ne sont reconnus dans un texte
  // que s'ils sont « connus » (une fiche les porte) : sinon « TOI » ou « TON » d'un titre en capitales en seraient.
  const MOTIF_ID = /\bT[A-Z]?\d{1,3}(?:[a-z]\d?)?(?:-(?:r|fin))?\b/g;

  function extraireIds(texte, connus) {
    const brut = String(texte == null ? '' : texte);
    const trouves = [...brut.matchAll(MOTIF_ID)].map((m) => [m.index, m[0]]);
    const lettres = (connus || []).filter((id) => /^T[A-Z]+$/.test(id));
    if (lettres.length) {
      for (const m of brut.matchAll(new RegExp('\\b(?:' + lettres.join('|') + ')\\b', 'g'))) trouves.push([m.index, m[0]]);
    }
    const ids = [];
    for (const [, id] of trouves.sort((a, b) => a[0] - b[0])) if (!ids.includes(id)) ids.push(id);
    return ids;
  }

  // Le numéro au début d'un nom de fiche ou de branche (« TBE-batiments-exploitables » → TBE), ou null.
  function idDuNom(nom) {
    const m = String(nom).match(/^(T[A-Z]?\d{1,2}(?:[a-z]\d?)?(?:-(?:r|fin))?|T[A-Z]{2,3})(?=-|\.md$|$)/);
    return m ? m[1] : null;
  }

  // ---------- Markdown ----------

  function lireSections(md, niveau) {
    const sections = [];
    let courante = null;
    let dansCode = false;
    for (const ligne of String(md == null ? '' : md).split(/\r?\n/)) {
      if (/^\s*```/.test(ligne)) dansCode = !dansCode;
      const titre = dansCode ? null : ligne.match(/^(#{1,6}) (.*)$/);
      if (titre && titre[1].length === niveau) {
        courante = { titre: nettoyer(titre[2]), corps: '' };
        sections.push(courante);
        continue;
      }
      if (titre && titre[1].length < niveau) {
        courante = null;
        continue;
      }
      if (courante) courante.corps += ligne + '\n';
    }
    return sections;
  }

  // Cellules d'une ligne de tableau ; un « | » entre accents graves ou précédé de « \ » ne coupe pas.
  function cellules(ligne) {
    let texte = ligne.trim();
    if (texte.startsWith('|')) texte = texte.slice(1);
    if (texte.endsWith('|') && !texte.endsWith('\\|')) texte = texte.slice(0, -1);
    const resultat = [];
    let courante = '';
    let dansCode = false;
    for (let i = 0; i < texte.length; i++) {
      const c = texte[i];
      if (c === '\\' && texte[i + 1] === '|') { courante += '|'; i++; continue; }
      if (c === '`') dansCode = !dansCode;
      if (c === '|' && !dansCode) { resultat.push(courante.trim()); courante = ''; continue; }
      courante += c;
    }
    resultat.push(courante.trim());
    return resultat;
  }

  function lireTableau(corps) {
    const lignes = String(corps == null ? '' : corps).split(/\r?\n/);
    const estLigne = (l) => /^\s*\|/.test(l);
    const estSeparation = (l) => /^\s*\|?\s*:?-{3,}/.test(l);
    const debut = lignes.findIndex((l, i) => estLigne(l) && i + 1 < lignes.length && estSeparation(lignes[i + 1]));
    if (debut < 0) return [];
    const entetes = cellules(lignes[debut]).map(nettoyer);
    const rangs = [];
    for (let i = debut + 2; i < lignes.length && estLigne(lignes[i]); i++) {
      const valeurs = cellules(lignes[i]);
      const rang = {};
      entetes.forEach((entete, j) => { rang[entete] = valeurs[j] || ''; });
      rangs.push(rang);
    }
    return rangs;
  }

  // Valeur de la première colonne dont le nom (normalisé) commence par « debut ».
  function colonne(rang, debut) {
    const cle = Object.keys(rang).find((k) => normaliser(k).startsWith(debut));
    return cle === undefined ? '' : rang[cle];
  }

  // Textes des points de premier niveau (« - ») d'un texte, lignes suivantes comprises.
  function points(corps) {
    const resultat = [];
    let courant = null;
    for (const ligne of String(corps == null ? '' : corps).split(/\r?\n/)) {
      if (/^[-*] /.test(ligne)) {
        courant = ligne.slice(2);
        resultat.push(courant);
      } else if (courant !== null && ligne.trim() !== '' && !/^\s*[|#>]/.test(ligne)) {
        resultat[resultat.length - 1] += ' ' + ligne.trim();
      } else {
        courant = null;
      }
    }
    return resultat;
  }

  // ---------- États ----------

  const GROUPES_ETAT = [
    ['fait', /\b(terminee?s?|faite?s?|finie?s?|a relire)\b/],
    ['en_cours', /\b(en cours|reprise|commencee?)\b/],
    ['pause', /\b(en pause|bloquee?s?|arret bloquant|en attente)\b/],
    ['a_faire', /\b(a faire|proposee|validee)\b/],
  ];
  const MOTS_EN_COURS = GROUPES_ETAT.find(([nom]) => nom === 'en_cours')[1];
  const RESERVES = /\b(cote code|a relire|a essayer|a valider|sauf|en attente|essai a la main|a faire)\b/;

  function aDesReserves(texte) {
    return RESERVES.test(normaliser(texte));
  }

  function classerTexte(texte) {
    const n = normaliser(texte);
    let etat = null;
    let position = Infinity;
    for (const [nom, motif] of GROUPES_ETAT) {
      const m = motif.exec(n);
      if (m && m.index < position) { etat = nom; position = m.index; }
    }
    if (etat === 'fait' && aDesReserves(n)) return 'a_valider';
    return etat;
  }

  // ---------- Plan (PROTOTYPE.md) ----------

  function pointsDeTaille(taille) {
    const t = normaliser(taille);
    if (t === 's') return POINTS.S;
    if (/^m ?\+ ?m$/.test(t)) return POINTS.M_PLUS_M;
    if (t === 'm') return POINTS.M;
    if (/^l\b/.test(t)) return POINTS.L;
    return POINTS.AUTRE;
  }

  function personnesDeQui(qui) {
    const n = normaliser(qui);
    if (n.startsWith('les deux')) return ['Ahrmad', 'Ibrahim'];
    if (n.startsWith('i')) return ['Ibrahim'];
    if (n.startsWith('a')) return ['Ahrmad'];
    return [];
  }

  // Titre d'une cellule « Tâche » : son premier passage en gras, sinon le texte avant « : » ou « ( ».
  function titreDeCellule(brut) {
    const gras = brut.match(/^\s*\*\*(.+?)\*\*/);
    if (gras) return nettoyer(gras[1]);
    return nettoyer(brut).split(/ : | \(/)[0];
  }

  function lireLigneDeJalon(rang, jalon) {
    const cle = nettoyer(colonne(rang, 'n°'));
    const ids = extraireIds(cle);
    const brut = colonne(rang, 'tache');
    const taille = nettoyer(colonne(rang, 'taille'));
    const qui = nettoyer(colonne(rang, 'qui'));
    const morceau = ids.length === 1 ? new RegExp('^' + ids[0] + '[a-z]$') : null;
    return {
      cle, ids,
      titre: titreDeCellule(brut),
      description: nettoyer(brut),
      qui, personnes: personnesDeQui(qui),
      dependDe: nettoyer(colonne(rang, 'depend')),
      taille, points: pointsDeTaille(taille),
      morceaux: morceau ? extraireIds(brut).filter((id) => morceau.test(id)) : [],
      jalon, marque: null,
    };
  }

  function lireLigneDejaFaite(rang) {
    const cle = nettoyer(colonne(rang, 'n°'));
    const ids = extraireIds(cle);
    const brut = colonne(rang, 'tache');
    const marque = brut.match(/^\s*(✅|❌)\uFE0F?\s*/);
    const reste = marque ? brut.slice(marque[0].length) : brut;
    return {
      cle, ids,
      titre: titreDeCellule(reste),
      description: nettoyer(reste),
      qui: '', personnes: [], dependDe: '', taille: '',
      points: ids.length * POINTS.DEJA_FAIT,
      morceaux: [], jalon: 'avant', marque: marque ? marque[1] : null,
    };
  }

  function lirePlan(md) {
    const sections = lireSections(md, 2);
    const section = (numero) => sections.find((s) => s.titre.startsWith(numero + '.'));
    const taches = section('5');
    if (!taches) throw new Error('PROTOTYPE.md : section « 5. Les tâches » introuvable');
    const etapesSec = section('1');
    const ouEnEstSec = section('2');
    const plan = {
      jalons: [],
      dejaFaits: [],
      etapes: etapesSec ? lireTableau(etapesSec.corps).map((r) => ({
        etape: nettoyer(colonne(r, 'etape')),
        contenu: nettoyer(colonne(r, 'contenu')),
        quand: nettoyer(colonne(r, 'quand')),
      })) : [],
      ouEnEst: ouEnEstSec ? points(ouEnEstSec.corps).map(nettoyer) : [],
    };
    for (const sous of lireSections(taches.corps, 3)) {
      if (normaliser(sous.titre).startsWith('deja faits')) {
        plan.dejaFaits = lireTableau(sous.corps).map(lireLigneDejaFaite).filter((t) => t.ids.length);
        continue;
      }
      const jalon = sous.titre.match(/^(J\d+)\s*[—–-]\s*(.*)$/);
      if (!jalon) continue;
      const periode = jalon[2].match(/\s*\(([^()]*)\)\s*$/);
      const lignes = lireTableau(sous.corps).map((r) => lireLigneDeJalon(r, jalon[1])).filter((t) => t.ids.length);
      if (!lignes.length) continue;
      plan.jalons.push({
        code: jalon[1],
        titre: periode ? jalon[2].slice(0, periode.index).trim() : jalon[2].trim(),
        periode: periode ? periode[1].trim() : '',
        arrets: sous.corps.split(/\r?\n/).filter((l) => /^\*\*ARR[ÊE]T/.test(l)).map(nettoyer),
        taches: lignes,
      });
    }
    if (!plan.jalons.length) throw new Error('PROTOTYPE.md : aucun jalon avec des tâches dans la section 5');
    // Un numéro qui a sa propre ligne (T10a à côté de T10) n'est pas un morceau.
    const lignes = plan.dejaFaits.concat(...plan.jalons.map((j) => j.taches));
    const numeros = new Set([].concat(...lignes.map((t) => t.ids)));
    for (const t of lignes) t.morceaux = t.morceaux.filter((id) => !numeros.has(id));
    return plan;
  }

  // ---------- Plan depuis le 12/11 (PROCEDURE.md et TASKS/_INDEX.md) ----------

  // État d'une fiche selon son groupe dans l'index (A attend l'essai du créateur, B en cours, C étude faite et code
  // à écrire, D pas commencée, E faite côté code). Le groupe F (études, méthodes) n'a pas de tâches.
  const ETAT_DU_GROUPE = { A: 'a_valider', B: 'en_cours', C: 'a_faire', D: 'a_faire', E: 'fait' };

  // Les étapes de PROCEDURE.md §3 : « - [ ] **Étape N — Titre.** … », puis ses lignes « Toi : » et « Terminé quand : ».
  function lireEtapesProcedure(md) {
    const section = lireSections(md, 2).find((s) => /^3\./.test(s.titre));
    if (!section) throw new Error('PROCEDURE.md : section « 3. Les étapes du projet » introuvable');
    const etapes = [];
    let courante = null;
    for (const ligne of section.corps.split(/\r?\n/)) {
      const m = ligne.match(/^[-*] \[([ xX])\]\s+\*\*[ÉE]tape\s+(\d+)\s*[—–-]\s*(.+?)\*\*/u);
      if (m) {
        courante = { numero: Number(m[2]), titre: nettoyer(m[3]).replace(/[\s.]+$/, ''), coche: m[1] !== ' ', toi: '', termineQuand: '' };
        etapes.push(courante);
        continue;
      }
      if (/^\S/.test(ligne)) { courante = null; continue; }
      const sous = courante && ligne.match(/^\s+[-*]\s+(Toi|Termin[ée] quand)\s*:\s*(.+)$/u);
      if (sous) courante[sous[1] === 'Toi' ? 'toi' : 'termineQuand'] = nettoyer(sous[2]);
    }
    if (!etapes.length) throw new Error('PROCEDURE.md : aucune ligne « - [ ] **Étape N — …** » dans la section 3');
    return etapes;
  }

  // Les fiches des groupes A à E de l'index : nom, groupe, première étape citée (« 3 à 7 » → 3) et autres colonnes.
  function lireIndex(md) {
    const lignes = [];
    for (const s of lireSections(md, 2)) {
      const groupe = s.titre.match(/^([A-E])\.\s/);
      if (!groupe) continue;
      for (const r of lireTableau(s.corps)) {
        const nom = nettoyer(colonne(r, 'fiche')).replace(/\.md$/, '');
        if (!nom) continue;
        const etape = nettoyer(colonne(r, 'etape')).match(/\d+/);
        const autres = Object.keys(r).filter((k) => !/^(fiche|etape)/.test(normaliser(k))).map((k) => nettoyer(r[k])).filter(Boolean);
        lignes.push({ nom, groupe: groupe[1], etape: etape ? Number(etape[0]) : null, description: autres.join(' · ') });
      }
    }
    if (!lignes.length) throw new Error('TASKS/_INDEX.md : aucune fiche dans les groupes A à E');
    return lignes;
  }

  // Le plan, de la même forme que celui de PROTOTYPE.md : un jalon par étape (code « Étape N »), chaque fiche de l'index
  // dans l'étape qu'elle cite (sans étape : « avant », c'est-à-dire « Faits côté code »), un point par fiche. L'état vient
  // de l'index (etatIndex) ; la personne, du champ « Agent » de la fiche (Ibrahim s'il y est nommé, sauf une simple
  // « Proposition du QG » : sa charge a été reprise par Ahrmad) ; le titre, de la 1re ligne « # » de la fiche.
  function lirePlanProcedure(procedure, index, fiches) {
    const etapes = lireEtapesProcedure(procedure);
    const jalons = etapes.map((e) => ({
      code: 'Étape ' + e.numero, numero: e.numero, titre: e.titre, periode: '', arrets: [],
      coche: e.coche, toi: e.toi, termineQuand: e.termineQuand, taches: [],
    }));
    const dejaFaits = [];
    const pris = new Set();
    for (const l of lireIndex(index)) {
      const fiche = fiches.find((f) => nomDeFichier(f.chemin) === l.nom + '.md') || null;
      // Deux fiches au même numéro (TM3-ville-neuve, TM3-fonctions-elements) : la seconde garde son nom entier.
      let id = idDuNom(l.nom) || l.nom;
      if (pris.has(id)) id = l.nom;
      pris.add(id);
      let etat = ETAT_DU_GROUPE[l.groupe];
      if (etat === 'en_cours' && /\ben pause\b/.test(normaliser(l.description))) etat = 'pause';
      const agent = fiche && fiche.agent ? normaliser(fiche.agent) : '';
      const personne = agent.includes('ibrahim') && !agent.startsWith('proposition') ? 'Ibrahim' : 'Ahrmad';
      const tache = {
        cle: id, ids: [id], titre: (fiche && fiche.titre) || l.nom, description: l.description,
        qui: personne, personnes: [personne], dependDe: '', taille: '', points: POINTS.FICHE, morceaux: [],
        jalon: 'avant', marque: null, etatIndex: etat, groupe: l.groupe, chemin: fiche ? fiche.chemin : 'TASKS/' + l.nom + '.md',
      };
      if (l.etape === null) { dejaFaits.push(tache); continue; }
      let jalon = jalons.find((j) => j.numero === l.etape);
      if (!jalon) {   // une étape citée par l'index mais absente de PROCEDURE.md
        jalon = { code: 'Étape ' + l.etape, numero: l.etape, titre: '', periode: '', arrets: [], coche: false, toi: '', termineQuand: '', taches: [] };
        jalons.push(jalon);
      }
      tache.jalon = jalon.code;
      jalon.taches.push(tache);
    }
    jalons.sort((a, b) => a.numero - b.numero);
    const actuelle = jalons.find((j) => !j.coche) || null;
    return {
      source: 'procedure',
      jalons, dejaFaits,
      etapes: jalons.map((j) => ({ etape: j.code, contenu: j.titre, quand: j.coche ? 'faite' : '', ici: j === actuelle })),
      ouEnEst: [],
    };
  }

  // ---------- Plan depuis le 29/11 (TASKS/PRODUCTION-AAA/) ----------

  // Le dossier de production : les jalons J1 à J5 et leur ordre dans 90_ORDRE-DE-CONSTRUCTION.md, les « choses finies »
  // dans la section (j) de chaque lot (01_… à 08_…), numérotées « 02.11 », « 02.2 bis », « 08.15a ». Une chose vaut
  // ses heures estimées. Son état vient des lignes datées du journal (« … FAITE », « VERT », « PAS FINI ») et, à défaut,
  // de la colonne « État » de son lot (seul le lot 02 en a une) ; les tableaux des lots ne sont pas tenus à jour.
  const ORDRE_PRODUCTION = 'TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md';
  const MOTIF_LOT = /^TASKS\/PRODUCTION-AAA\/(0[1-8])_[^/]+\.md$/;
  const MOTIF_CHOSE = /\b(0[1-8])\.(\d{1,2})([a-c])?(?:\s(bis|ter))?\b/g;
  const ORDRE_DES_JALONS = ['J1', 'J2', 'J3', 'J4', 'J5', 'Après', 'Autres'];

  // « 12,5 → 5 » → { avant: 12.5, reste: 5 } ; « 10 » → { avant: 10, reste: null } ; rien de lisible : null.
  function lireHeures(texte) {
    // « faite par lot 07 n° 7, 0 h » : comptée dans l'autre lot, 0 h ici (le 7 est un numéro, pas des heures).
    if (/(?:^|[^\d,.])0 h\b/.test(nettoyer(texte))) return { avant: 0, reste: null };
    const nombres = [...nettoyer(texte).matchAll(/(\d+(?:[.,]\d+)?)/g)].map((m) => Number(m[1].replace(',', '.')));
    if (!nombres.length) return null;
    const fleche = /→|->/.test(String(texte));
    return { avant: nombres[0], reste: fleche && nombres.length > 1 ? nombres[1] : null };
  }

  const cleDeChose = (lot, n, lettre, suffixe) => lot + '.' + n + (lettre || '') + (suffixe ? ' ' + suffixe : '');

  // Les numéros de choses d'un texte, dans l'ordre, avec les suites « 02.6 à 02.9 », « 07.8–07.10 » (même lot) :
  // les numéros connus entre les deux bornes (sans « bis »). connus : les clés du plan (sans elles, pas de suite).
  function chosesDuTexte(texte, connus) {
    const brut = String(texte == null ? '' : texte).replace(/`/g, '');
    const trouves = [];
    const ajouter = (cle) => { if (!trouves.includes(cle)) trouves.push(cle); };
    const tous = [...brut.matchAll(MOTIF_CHOSE)];
    tous.forEach((m, i) => {
      ajouter(cleDeChose(m[1], Number(m[2]), m[3], m[4]));
      const suivant = tous[i + 1];
      if (!suivant || !connus || suivant[1] !== m[1]) return;
      const entre = brut.slice(m.index + m[0].length, suivant.index);
      if (!/^\s*(?:à|–|—|-)\s*$/.test(entre)) return;
      // Rang d'un numéro : 15 < 15a < 15b < 15c < 16.
      const rang = (n, lettre) => Number(n) * 10 + (lettre ? lettre.charCodeAt(0) - 96 : 0);
      const de = rang(m[2], m[3]);
      const a = rang(suivant[2], suivant[3]);
      for (const cle of connus) {
        const c = cle.match(/^(\d\d)\.(\d+)([a-c])?$/);
        if (c && c[1] === m[1] && rang(c[2], c[3]) > de && rang(c[2], c[3]) < a) ajouter(cle);
      }
    });
    return trouves;
  }

  function jalonDeColonne(texte) {
    const n = normaliser(texte);
    if (!n || /^[—–-]+$/.test(n)) return null;
    if (/montrable/.test(n)) return 'J5';
    if (/salon/.test(n)) return 'J4';
    if (/7 ?c\.? ?7|avec ia/.test(n)) return 'J3';
    if (/2 ?pc|premiere/.test(n)) return 'J2';
    if (/joueur/.test(n)) return 'J1';
    if (/^apres/.test(n)) return 'Après';
    return null;
  }

  // Les jalons de 90_ORDRE-DE-CONSTRUCTION.md (tableau « Les jalons ») et l'ordre des choses de chacun.
  function lireOrdreProduction(md, connus) {
    const sections = lireSections(md, 2);
    const jalons = [];
    const tableau = sections.find((s) => normaliser(s.titre).startsWith('les jalons'));
    for (const r of tableau ? lireTableau(tableau.corps) : []) {
      const nom = nettoyer(colonne(r, 'jalon'));
      const m = nom.match(/^(J\d)\s*[—–-]\s*(.+)$/);
      const code = m ? m[1] : (normaliser(nom).startsWith('apres') ? 'Après' : null);
      if (!code) continue;
      const heures = lireHeures(colonne(r, 'heures'));
      jalons.push({
        code, titre: m ? m[2] : 'Après la version montrable', vrai: nettoyer(colonne(r, 'ce qui est vrai')),
        preuve: nettoyer(colonne(r, 'preuve')), heures: heures ? heures.avant : null, ordre: [],
      });
    }
    if (!jalons.length) throw new Error('90_ORDRE-DE-CONSTRUCTION.md : tableau « Les jalons » introuvable');
    const ranger = (code, texte) => {
      const j = jalons.find((x) => x.code === code);
      if (!j) return;
      for (const cle of chosesDuTexte(texte, connus)) if (!j.ordre.includes(cle)) j.ordre.push(cle);
    };
    for (const s of sections) {
      const t = s.titre.match(/^(J\d)\s*[—–-]/);
      if (t) { ranger(t[1], s.corps); continue; }
      if (!/^J\d,/.test(s.titre)) continue;   // « J3, J4, J5 » : une puce « **J3** : … » par jalon
      for (const p of points(s.corps)) {
        const code = p.match(/^\*\*(J\d)\*\*/);
        if (code) ranger(code[1], p);
      }
    }
    return jalons;
  }

  // Les choses de la section (j) d'un lot : clé, titre, heures, état écrit dans le lot, dépendances, jalon de sa colonne.
  function lireLot(md, lot) {
    const section = lireSections(md, 2).find((s) => /^\(j\)/.test(s.titre));
    if (!section) return [];
    const choses = [];
    for (const r of lireTableau(section.corps)) {
      const numero = nettoyer(Object.values(r)[0]).match(/^(\d{1,2})([a-c])?(?:\s(bis|ter))?$/);
      if (!numero) continue;
      const heures = lireHeures(colonne(r, 'heures'));
      if (!heures || !(heures.avant > 0)) continue;   // « faite par lot 07, 0 h » : comptée dans l'autre lot
      const brut = colonne(r, 'chose');
      choses.push({
        cle: cleDeChose(lot, Number(numero[1]), numero[2], numero[3]),
        titre: titreDeCellule(brut), description: nettoyer(brut),
        heures, etatLot: nettoyer(colonne(r, 'etat')), dependDe: nettoyer(colonne(r, 'depend')),
        jalonColonne: jalonDeColonne(colonne(r, 'jalon')),
      });
    }
    return choses;
  }

  // Ce que les lignes datées du journal disent de chaque chose : { cle: { etat, phrase, jour } }. Une phrase (coupée aux
  // « ; » et aux points) qui dit FAIT, FAITE(S) ou VERT(E) en capitales finit ses choses, sauf celles qui suivent
  // « Reste », « Pas fait », « À voir »… ; « 1re partie », « en partie : » ou « PAS FINI » juste après une chose la met
  // en cours. Un « fait » l'emporte sur un « en cours », d'une ligne à l'autre.
  function signesDuJournal(lignes, connus, collecte) {
    const signes = {};
    const noter = (cle, etat, phrase, jour) => {
      const avant = signes[cle];
      if (avant && (avant.etat === 'fait' || etat !== 'fait')) {
        if (avant.etat === etat && jour !== null && (avant.jour === null || jour < avant.jour)) Object.assign(avant, { phrase, jour });
        return;
      }
      signes[cle] = { etat, phrase, jour };
    };
    for (const ligne of lignes) {
      const jour = lireDateJour(ligne, collecte);
      const phrase = nettoyer(ligne);
      for (const morceau of ligne.split(/;|\.\s+(?=[A-ZÀ-Ý`*])/)) {
        const coupe = morceau.search(/\b(Reste|Restent|Pas faite?s?|Pas commencée?s?|À voir|Vu hors|Non fait)\b/);
        const utile = coupe >= 0 ? morceau.slice(0, coupe) : morceau;
        const fini = /\b(FAITE?S?|VERTE?S?)\b/.test(utile);
        const ids = chosesDuTexte(utile, connus);
        ids.forEach((cle, i) => {
          const debut = utile.replace(/`/g, '').indexOf(cle.split(' ')[0]);
          const suivant = i + 1 < ids.length ? utile.replace(/`/g, '').indexOf(ids[i + 1].split(' ')[0], debut + 1) : -1;
          const apres = utile.replace(/`/g, '').slice(debut, suivant > debut ? suivant : undefined);
          if (/\b1re partie\b|\ben partie\s*:|PAS FINI|\bpas commencée?\b/.test(apres)) noter(cle, 'en_cours', phrase, jour);
          else if (fini) noter(cle, 'fait', phrase, jour);
        });
      }
    }
    return signes;
  }

  // Les lignes datées d'un journal d'une page (section « Lignes »), dans l'ordre du fichier.
  function lignesDuJournal(md) {
    const s = lireSections(md, 2).find((x) => normaliser(x.titre).startsWith('lignes'));
    return s ? points(s.corps) : [];
  }

  // Le plan, de la même forme que les autres : un jalon par Jx (dans l'ordre), chaque chose dans le jalon qui la cite
  // dans 90_ORDRE-DE-CONSTRUCTION.md, sinon celui de sa colonne « Jalon », sinon « Autres ».
  function lirePlanProduction(docs, journal, collecte) {
    const lots = Object.keys(docs).filter((c) => MOTIF_LOT.test(c)).sort();
    const choses = [];
    for (const chemin of lots) {
      const lot = chemin.match(MOTIF_LOT)[1];
      for (const c of lireLot(docs[chemin].texte, lot)) choses.push(Object.assign(c, { chemin }));
    }
    if (!choses.length) throw new Error('TASKS/PRODUCTION-AAA : aucune chose dans les sections (j) des lots');
    const connus = choses.map((c) => c.cle);
    const ordre = lireOrdreProduction(docs[ORDRE_PRODUCTION].texte, connus);
    const signes = signesDuJournal(lignesDuJournal(journal), connus, collecte);
    const jalons = ORDRE_DES_JALONS.map((code) => {
      const j = ordre.find((x) => x.code === code);
      return {
        code, numero: ORDRE_DES_JALONS.indexOf(code),
        titre: j ? j.titre : 'Choses des lots sans jalon dans l\'ordre de construction',
        periode: j && j.heures ? String(j.heures).replace('.', ',') + ' h estimées' : '',
        arrets: [], vrai: j ? j.vrai : '', preuve: j ? j.preuve : '', ordre: j ? j.ordre : [], taches: [],
      };
    });
    const jalonDe = (c) => {
      const cite = jalons.find((j) => j.ordre.includes(c.cle));
      return cite || jalons.find((j) => j.code === (c.jalonColonne || 'Autres'));
    };
    for (const c of choses) {
      const jalon = jalonDe(c);
      jalon.taches.push({
        cle: c.cle, ids: [c.cle], titre: c.titre, description: c.description,
        qui: 'Ahrmad', personnes: ['Ahrmad'], dependDe: c.dependDe,
        taille: String(c.heures.avant).replace('.', ',') + ' h', points: c.heures.avant, heures: c.heures,
        morceaux: [], jalon: jalon.code, marque: null, chemin: c.chemin, production: true,
        etatLot: c.etatLot, signeJournal: signes[c.cle] || null,
      });
    }
    for (const j of jalons) {   // dans l'ordre de 90_ORDRE-DE-CONSTRUCTION.md, puis dans l'ordre des lots
      const rang = (t) => { const i = j.ordre.indexOf(t.cle); return i < 0 ? Infinity : i; };
      j.taches.sort((a, b) => rang(a) - rang(b));
    }
    const pleins = jalons.filter((j) => j.taches.length);
    return {
      source: 'production', collecte,
      jalons: pleins, dejaFaits: [],
      etapes: pleins.map((j) => ({ etape: j.code, contenu: j.titre, quand: j.periode, ici: false })),
      ouEnEst: [],
    };
  }

  // Depuis le 02/01/2027 : TASKS/AVANCEMENT.md, une ligne par chose du plan actuel (GDD maître, GDD complet,
  // mécaniques, graphismes). Des sections « ## J1 · Titre » et un tableau N° | Chose | État | Le | Preuve ou reste.
  // Chaque chose vaut 1 point ; son état est celui écrit, sans rien deviner ailleurs.
  const AVANCEMENT = 'TASKS/AVANCEMENT.md';
  const ETATS_ECRITS = { 'fait': 'fait', 'a essayer': 'a_valider', 'en cours': 'en_cours', 'a faire': 'a_faire', 'abandonne': 'abandonnee' };

  function lirePlanActuel(md, collecte) {
    const jalons = [];
    const vus = new Set();
    for (const s of lireSections(md, 2)) {
      const m = s.titre.match(/^(J\d+)\s*[·—–-]\s*(.+)$/);
      if (!m) continue;
      const taches = lireTableau(s.corps).map((r) => {
        const cle = nettoyer(colonne(r, 'n'));
        const ecrit = nettoyer(colonne(r, 'etat'));
        const etat = ETATS_ECRITS[normaliser(ecrit)];
        if (!etat) throw new Error(AVANCEMENT + ' : état « ' + ecrit + ' » inconnu à la ligne ' + cle);
        if (vus.has(cle)) throw new Error(AVANCEMENT + ' : « ' + cle + ' » écrit deux fois');
        vus.add(cle);
        const titre = nettoyer(colonne(r, 'chose'));
        return {
          cle, ids: [cle], titre, description: titre, qui: 'Ahrmad', personnes: ['Ahrmad'], dependDe: '',
          taille: '1', points: 1, morceaux: [], jalon: m[1], marque: null, chemin: AVANCEMENT, production: true,
          etatEcrit: etat, jourEcrit: lireDateJour(colonne(r, 'le'), collecte), phrase: nettoyer(colonne(r, 'preuve')),
        };
      });
      if (taches.length) {
        jalons.push({ code: m[1], numero: jalons.length, titre: m[2], periode: '', arrets: [], vrai: '', preuve: '', ordre: [], taches });
      }
    }
    if (!jalons.length) throw new Error(AVANCEMENT + ' : aucune section « ## J1 · … » avec un tableau');
    return {
      source: 'production', actuel: true, collecte, jalons, dejaFaits: [],
      etapes: jalons.map((j) => ({ etape: j.code, contenu: j.titre, quand: '', ici: false })),
      ouEnEst: [],
    };
  }

  // L'état d'une chose : le journal d'abord, puis la colonne « État » de son lot. Une chose dite faite dans son lot mais
  // avec des heures restantes (« 3 → 1 ») est en cours, pour la part déjà faite.
  function etatProduction(tache, collecte) {
    if (tache.etatEcrit) {
      return {
        etat: tache.etatEcrit, signe: { source: 'TASKS/AVANCEMENT.md', phrase: tache.phrase },
        parts: [{ id: tache.cle, etat: tache.etatEcrit, points: tache.points }], jour: tache.jourEcrit,
      };
    }
    const s = tache.signeJournal;
    const h = tache.heures;
    const parts = (etat, faites) => {
      if (faites > 0 && faites < tache.points) {
        return [{ id: tache.cle + ' (fait)', etat: 'fait', points: faites }, { id: tache.cle + ' (reste)', etat, points: tache.points - faites }];
      }
      return [{ id: tache.cle, etat, points: tache.points }];
    };
    if (s && s.etat === 'fait') {
      return { etat: 'fait', signe: { source: 'journal (TASKS/_JOURNAL.md)', phrase: s.phrase }, parts: parts('fait', 0), jour: s.jour };
    }
    const lot = classerTexte(tache.etatLot);
    const jourLot = lireDateJour(tache.etatLot, collecte);
    const dejaFait = h.reste !== null ? h.avant - h.reste : 0;
    const signeLot = { source: 'lot ' + nomDeFichier(tache.chemin), phrase: tache.etatLot };
    if (lot === 'fait' || lot === 'a_valider') {
      if (h.reste) return { etat: 'en_cours', signe: signeLot, parts: parts('en_cours', dejaFait), jour: jourLot };
      return { etat: lot, signe: signeLot, parts: parts(lot, 0), jour: jourLot };
    }
    if (s && s.etat === 'en_cours') {
      return { etat: 'en_cours', signe: { source: 'journal (TASKS/_JOURNAL.md)', phrase: s.phrase }, parts: parts('en_cours', dejaFait), jour: s.jour };
    }
    if (lot === 'en_cours' || lot === 'pause') return { etat: lot, signe: signeLot, parts: parts(lot, dejaFait), jour: jourLot };
    return { etat: 'a_faire', signe: tache.etatLot ? signeLot : null, parts: parts('a_faire', 0), jour: null };
  }

  // La prochaine étape : le premier jalon pas fini, ce qui y reste (dans l'ordre de construction), et les trois
  // prochaines choses à faire de ce jalon.
  function prochaineEtapeProduction(plan, taches) {
    const jalon = plan.jalons.find((j) => jalonAtteint(j.code, taches) === false);
    if (!jalon) return null;
    const restent = taches.filter((t) => t.jalon === jalon.code && !reglee(t.etat));
    const suivantes = restent.filter((t) => t.etat === 'a_faire').slice(0, 3).map((t) => Object.assign({}, t, { conditions: [] }));
    return {
      cible: {
        code: jalon.code, titre: jalon.titre, periode: jalon.periode,
        arret: jalon.preuve ? 'Preuve : ' + jalon.preuve : null, detail: jalon.vrai ? 'Ce qui est vrai à la fin : ' + jalon.vrai : '',
      },
      restent, chaine: [],
      pretes: PERSONNES.map((personne) => ({ personne, taches: personne === 'Ahrmad' ? suivantes : [] })),
    };
  }

  // ---------- Journaux ----------

  function posteDuJournal(chemin, postes = POSTES) {
    const nom = String(chemin).split('/').pop();
    if (postes[nom]) return postes[nom];
    return ('Journal ' + nom.replace(/^_JOURNAL_?/, '').replace(/\.md$/, '').replace(/_/g, ' ')).trim();
  }

  // Les numéros d'un titre sont ceux placés avant le premier tiret (« T02e + T02f — … ») ;
  // sans tiret, seul le premier compte : « … (attend T08a) » ne met pas T08a en cours.
  function numerosDuTitre(titre, connus) {
    const tiret = titre.search(/\s[—–-]\s/);
    const avant = tiret >= 0 ? extraireIds(titre.slice(0, tiret), connus) : [];
    return avant.length ? avant : extraireIds(titre, connus).slice(0, 1);
  }

  function lireEnCours(corps, connus) {
    const point = points(corps)[0];
    if (point === undefined) return null;
    const gras = point.match(/\*\*(.+?)\*\*/);
    const titre = nettoyer(gras && gras.index < DEBUT_MAX_DU_TITRE ? gras[1] : point.slice(0, 120));
    let etat = 'en_cours';
    if (normaliser(point).startsWith('prochaine')) etat = 'prochaine';
    // « Faite… à essayer » : à valider ; mais un titre qui dit aussi « en cours » reste en cours.
    else if (['fait', 'a_valider'].includes(classerTexte(titre)) && !MOTS_EN_COURS.test(normaliser(titre))) etat = 'a_valider';
    return { titre, texte: nettoyer(point), ids: numerosDuTitre(titre, connus), etat };
  }

  // La ligne datée la plus récente d'un journal d'une page (la première du fichier à date égale), comme « tâche en
  // cours » : son titre en gras, ses choses (« 02.11 ») ou ses numéros de fiche (« TJ1 »). Heure lue quand elle y est.
  function derniereLigne(lignes, options) {
    const reference = options.collecte || Date.now() / 1000;
    let meilleure = null;
    for (const ligne of lignes) {
      const jour = lireDateJour(ligne, reference);
      if (jour === null) continue;
      const heure = ligne.match(/^\**\s*\d{1,2}\/\d{1,2}[^—–]*?\b(\d{1,2}) h(?: (\d{2}))?/);
      const soir = /^\**\s*\d{1,2}\/\d{1,2}\s*(?:,\s*)?(soir|nuit)/i.test(ligne);
      const instant = jour + (heure ? Number(heure[1]) * 3600 + Number(heure[2] || 0) * 60 : (soir ? 23 * 3600 : 0));
      if (!meilleure || instant > meilleure.instant) meilleure = { ligne, instant };
    }
    if (!meilleure) return null;
    const gras = meilleure.ligne.match(/\*\*(.+?)\*\*/);
    const titre = nettoyer(gras && gras.index < DEBUT_MAX_DU_TITRE ? gras[1] : meilleure.ligne.slice(0, 140));
    const choses = chosesDuTexte(meilleure.ligne, options.choses);
    return {
      titre, texte: nettoyer(meilleure.ligne),
      ids: choses.length ? choses : numerosDuTitre(titre, options.connus),
      etat: 'en_cours',
    };
  }

  // options : postes (le nom de chaque journal, POSTES par défaut) et connus (numéros en lettres, voir extraireIds).
  function lireJournal(md, chemin, options = {}) {
    const sections = lireSections(md, 2);
    const trouver = (debut) => sections.filter((s) => normaliser(s.titre).startsWith(debut));
    const enCours = trouver('tache en cours')[0];
    const terminees = [];
    for (const s of trouver('taches terminees')) {
      for (const r of lireTableau(s.corps)) {
        const cellule = colonne(r, 'tache');
        const ids = extraireIds(cellule.split('(')[0], options.connus);
        if (ids.length) terminees.push({ ids, texte: nettoyer(cellule), date: nettoyer(colonne(r, 'date')), reserves: aDesReserves(cellule) });
      }
    }
    const attentes = [];
    for (const s of trouver('en attente')) {
      for (const r of lireTableau(s.corps)) {
        const reponse = nettoyer(colonne(r, 'reponse'));
        attentes.push({
          quand: nettoyer(Object.values(r)[0]),
          bloquant: normaliser(colonne(r, 'bloquant')).startsWith('oui'),
          question: nettoyer(colonne(r, 'question')),
          reponse,
          ouverte: reponse === '' || reponse.startsWith('('),
        });
      }
    }
    // Depuis le 29/11, le journal tient en une page : « Bloquant », « Attendu du créateur », puis des « Lignes » datées
    // (les plus récentes ne sont pas toujours en haut). Ce qui est en cours : la ligne de la date la plus récente.
    if (!enCours && trouver('lignes').length) {
      for (const [debut, bloquant] of [['bloquant', true], ['attendu', false]]) {
        for (const s of trouver(debut)) {
          for (const p of points(s.corps)) {
            attentes.push({ quand: s.titre.replace(/\s*\(.*\)\s*$/, ''), bloquant, question: nettoyer(p), reponse: '', ouverte: true });
          }
        }
      }
      return {
        chemin, poste: posteDuJournal(chemin, options.postes), enCours: derniereLigne(lignesDuJournal(md), options),
        terminees, attentes, manque: [], unePage: true,
      };
    }
    const manque = [['tache en cours', 'Tâche en cours'], ['taches terminees', 'Tâches terminées']]
      .filter(([debut]) => !trouver(debut).length).map(([, nom]) => nom);
    return {
      chemin, poste: posteDuJournal(chemin, options.postes), enCours: enCours ? lireEnCours(enCours.corps, options.connus) : null,
      terminees, attentes, manque,
    };
  }

  // ---------- Fiches ----------

  // Une case à cocher : « - [ ] », « - [x] » ou « - [X] », retrait possible (sous-cases), puis un espace ou la fin de ligne
  // (« - [x](lien) » est un lien, pas une case).
  const MOTIF_CASE = /^\s*-\s+\[([ xX])\](?=\s|$)/;

  // Les cases de la section « Terminé quand » (ou « Critères de fin ») d'une fiche, sous-cases comprises.
  // Les cases des autres sections et des exemples entre ``` ne comptent pas ; null sans section ou sans case.
  function lireCriteres(md) {
    let coches = 0;
    let total = 0;
    for (const section of lireSections(md, 2)) {
      const titre = normaliser(section.titre);
      if (!titre.startsWith('termine quand') && !titre.startsWith('criteres de fin')) continue;
      let dansCode = false;
      for (const ligne of section.corps.split(/\r?\n/)) {
        if (/^\s*```/.test(ligne)) { dansCode = !dansCode; continue; }
        const m = dansCode ? null : ligne.match(MOTIF_CASE);
        if (m) { total++; if (m[1] !== ' ') coches++; }
      }
    }
    return total ? { coches, total } : null;
  }

  // Le statut (tableau « | Statut | … | » ou « Statut : … » des 40 premières lignes), l'agent (tableau « | Agent | … | »)
  // et le titre (la 1re ligne « # », sans le numéro qui l'ouvre : « # T02u — Turbo » → « Turbo »).
  function lireFiche(md, chemin) {
    const lignes = String(md == null ? '' : md).split(/\r?\n/);
    let statut = null;
    let agent = null;
    for (const ligne of lignes.slice(0, 40)) {
      if (/^\s*\|/.test(ligne)) {
        const c = cellules(ligne);
        if (statut === null && normaliser(c[0]) === 'statut' && c.length > 1) statut = nettoyer(c[1]);
        if (agent === null && normaliser(c[0]) === 'agent' && c.length > 1) agent = nettoyer(c[1]);
        continue;
      }
      const citation = statut === null ? ligne.match(/(?:^|[^\p{L}])\**Statut\**\s*:\s*(.+)$/iu) : null;
      if (citation) statut = nettoyer(citation[1]);
    }
    const h1 = lignes.find((l) => /^# /.test(l));
    const titre = h1 ? nettoyer(h1.slice(2)).replace(/^T[A-Za-z0-9+ -]*?\s[—–]\s/, '') : null;
    return {
      chemin, id: idDuNom(nomDeFichier(chemin)), statut, etat: statut === null ? null : classerTexte(statut),
      criteres: lireCriteres(md), titre, agent,
    };
  }

  // ---------- Versions des documents ----------

  // Sortie de « git log --format=@%ct --name-only » → { chemin: date du dernier changement }.
  function datesDesFichiers(b64) {
    const dates = {};
    let date = 0;
    for (const ligne of decoderBase64(b64).split(/\r?\n/)) {
      const t = ligne.trim();
      if (!t) continue;
      if (t[0] === '@') { date = Number(t.slice(1)) || 0; continue; }
      if (!(t in dates)) dates[t] = date;
    }
    return dates;
  }

  // Pour chaque document, la version la plus récente entre main et les branches en cours.
  function choisirDocuments(donnees) {
    const principale = (donnees.principale && donnees.principale.nom) || 'main';
    const fichiers = donnees.fichiers || {};
    const dates = donnees.dates || {};
    const datesMain = datesDesFichiers(dates[principale]);
    const docs = {};
    for (const [chemin, b64] of Object.entries(fichiers[principale] || {})) {
      if (b64 !== null) docs[chemin] = { texte: decoderBase64(b64), ref: principale, date: datesMain[chemin] || 0 };
    }
    const branches = (donnees.branches || []).slice().sort((a, b) => (a.date || 0) - (b.date || 0));
    for (const branche of branches) {
      const datesBranche = datesDesFichiers(dates[branche.nom]);
      for (const [chemin, b64] of Object.entries(fichiers[branche.nom] || {})) {
        const date = datesBranche[chemin] || branche.date || 0;
        const actuelle = docs[chemin] ? docs[chemin].date : (datesMain[chemin] || 0);
        if (date <= actuelle) continue;
        docs[chemin] = { texte: b64 === null ? null : decoderBase64(b64), ref: branche.nom, date };
      }
    }
    for (const chemin of Object.keys(docs)) if (docs[chemin].texte === null) delete docs[chemin];
    return docs;
  }

  // ---------- Personnes et branches ----------

  function idDeBranche(nom) {
    return idDuNom(String(nom).split('/').pop());
  }

  function personneDeAuteur(nom) {
    if (/ibrahim/i.test(nom)) return 'Ibrahim';
    if (/ahrmad/i.test(nom)) return 'Ahrmad';
    return 'QG / Claude';
  }

  function personneDeBranche(nom) {
    if (String(nom).startsWith('agent/collab/')) return 'Ibrahim';
    if (String(nom).startsWith('agent/claude/')) return 'Ahrmad';
    return 'QG / Claude';
  }

  // ---------- États des tâches ----------

  function nomDeFichier(chemin) {
    return String(chemin).split('/').pop();
  }

  // Une fiche vaut pour son numéro, et pour ce numéro suivi d'un chiffre (T02g → T02g1, T02g2).
  function ficheVautPour(fiche, id) {
    return fiche.id === id || (id.startsWith(fiche.id) && /^\d$/.test(id.slice(fiche.id.length)));
  }

  // Tous les signes qui parlent d'un numéro, du plus sûr au moins sûr. « chemin » : le document d'où vient le signe
  // (journal ou fiche) ; une branche n'en a pas.
  function signesPour(id, journaux, fiches, branches) {
    const signes = [];
    for (const j of journaux) {
      for (const t of j.terminees) {
        if (t.ids.includes(id)) signes.push({ type: t.reserves ? 'a_valider' : 'fait', source: 'journal ' + j.poste + ' (tâches terminées)', phrase: t.texte, chemin: j.chemin });
      }
    }
    for (const f of fiches) {
      if (f.id && f.etat && ficheVautPour(f, id)) signes.push({ type: f.etat, source: 'fiche ' + nomDeFichier(f.chemin), phrase: f.statut, chemin: f.chemin });
    }
    for (const b of branches) {
      if (idDeBranche(b.nom) === id) signes.push({ type: 'en_cours', source: 'branche ' + b.nom, phrase: (b.avance || 0) + ' modification(s) pas encore dans main' });
    }
    for (const j of journaux) {
      if (j.enCours && j.enCours.ids.includes(id)) signes.push({ type: j.enCours.etat, source: 'journal ' + j.poste + ' (tâche en cours)', phrase: j.enCours.titre, chemin: j.chemin });
    }
    return signes;
  }

  function combiner(signes) {
    const faits = signes.filter((s) => s.type === 'fait' || s.type === 'a_valider');
    if (faits.length) {
      const reserve = faits.find((s) => s.type === 'a_valider');
      return { etat: reserve ? 'a_valider' : 'fait', prochaine: false, signe: reserve || faits[0] };
    }
    for (const type of ['en_cours', 'pause']) {
      const signe = signes.find((s) => s.type === type);
      if (signe) return { etat: type, prochaine: false, signe };
    }
    const annonce = signes.find((s) => s.type === 'prochaine');
    if (annonce) return { etat: 'a_faire', prochaine: true, signe: annonce };
    return { etat: 'a_faire', prochaine: false, signe: signes.find((s) => s.type === 'a_faire') || null };
  }

  const estFait = (etat) => etat === 'fait' || etat === 'a_valider';

  function etatDeLigne(tache, journaux, fiches, branches) {
    const resultat = (etat, prochaine, signe, parts) => Object.assign({}, tache, {
      etat, prochaine,
      source: signe ? signe.source : 'aucun document',
      phrase: signe ? signe.phrase : '',
      parts,
    });
    // Depuis le 12/11, l'index fait foi ; seule une branche envoyée met en cours une fiche qu'il dit à faire.
    if (tache.etatIndex) {
      const branche = tache.etatIndex === 'a_faire' ? branches.find((b) => idDeBranche(b.nom) === tache.ids[0]) : null;
      const etat = branche ? 'en_cours' : tache.etatIndex;
      const signe = branche
        ? { source: 'branche ' + branche.nom, phrase: (branche.avance || 0) + ' modification(s) pas encore dans main' }
        : { source: 'index (TASKS/_INDEX.md, groupe ' + tache.groupe + ')', phrase: tache.description };
      return resultat(etat, false, signe, [{ id: tache.cle, etat, points: tache.points }]);
    }
    if (tache.marque === '❌') {
      return resultat('abandonnee', false, { source: 'plan (PROTOTYPE.md, déjà faits)', phrase: tache.description }, []);
    }
    if (tache.marque === '✅') {
      const etat = aDesReserves(tache.description) ? 'a_valider' : 'fait';
      return resultat(etat, false, { source: 'plan (PROTOTYPE.md, déjà faits)', phrase: tache.description }, [{ id: tache.cle, etat, points: tache.points }]);
    }
    // Une ligne à plusieurs numéros (« T02e-r + T02f-r ») n'a pas de signe propre : chaque numéro compte pour sa part.
    const plusieurs = tache.ids.length > 1;
    const propre = combiner(plusieurs ? [] : signesPour(tache.ids[0], journaux, fiches, branches));
    const elements = tache.morceaux.length ? tache.morceaux : (plusieurs ? tache.ids : []);
    if (estFait(propre.etat) || !elements.length) {
      return resultat(propre.etat, propre.prochaine, propre.signe, [{ id: tache.cle, etat: propre.etat, points: tache.points }]);
    }
    const part = tache.points / elements.length;
    const morceaux = elements.map((id) => Object.assign({ id, points: part }, combiner(signesPour(id, journaux, fiches, branches))));
    const faits = morceaux.filter((m) => estFait(m.etat));
    let etat = propre.etat;
    if (faits.length === morceaux.length) etat = faits.some((m) => m.etat === 'a_valider') ? 'a_valider' : 'fait';
    else if (faits.length || morceaux.some((m) => m.etat === 'en_cours')) etat = 'en_cours';
    const parlant = morceaux.find((m) => m.signe && m.etat !== 'a_faire');
    const prochaine = etat === 'a_faire' && (propre.prochaine || morceaux.some((m) => m.prochaine));
    return resultat(etat, prochaine, parlant ? parlant.signe : propre.signe,
      morceaux.map((m) => ({ id: m.id, etat: m.etat, points: m.points })));
  }

  function etatsDesTaches(plan, journaux, fiches, branches) {
    const lignes = plan.dejaFaits.concat(...plan.jalons.map((j) => j.taches));
    if (plan.source === 'production') {   // pas de dépendances lisibles (« 2, 2 bis ; lot 05 n° 5 ») : pas de « prête »
      return lignes.map((t) => {
        const e = etatProduction(t, plan.collecte);
        return Object.assign({}, t, {
          etat: e.etat, prochaine: false, source: e.signe ? e.signe.source : 'aucun document', phrase: e.signe ? e.signe.phrase : '',
          parts: e.parts, jourFini: e.jour, demarrage: null,
        });
      });
    }
    const taches = lignes.map((t) => etatDeLigne(t, journaux, fiches, branches));
    for (const t of taches) t.demarrage = demarrageDe(t, taches);
    return taches;
  }

  // ---------- Prêtes ou bloquées ----------

  // La colonne « Dépend de », morceau par morceau : numéros de tâche, jalons (« J2 »), arrêts (« ARRÊT J1 »),
  // et sinon une condition que la page ne peut pas vérifier (« images d'Ahrmad »). « — » ou « aucune » : rien.
  function lireDependances(texte) {
    const liens = [];
    for (const brut of String(texte || '').split(',')) {
      const morceau = nettoyer(brut);
      if (!morceau || /^[—–-]+$/.test(morceau) || /^(aucune?|rien|neant|sans objet)$/.test(normaliser(morceau))) continue;
      const trouves = [];
      for (const m of morceau.matchAll(/\b(ARR[ÊE]T\s+)?(J\d+)\b/gi)) {
        const jalon = m[2].toUpperCase();
        trouves.push({ type: 'jalon', jalon, texte: (m[1] ? 'ARRÊT ' : '') + jalon });
      }
      for (const id of extraireIds(morceau)) trouves.push({ type: 'tache', id, texte: id });
      liens.push(...(trouves.length ? trouves : [{ type: 'condition', texte: morceau }]));
    }
    return liens;
  }

  // Une dépendance faite, à valider ou abandonnée ne retient plus rien.
  const reglee = (etat) => estFait(etat) || etat === 'abandonnee';

  function ligneDuNumero(id, taches) {
    return taches.find((t) => t.ids.includes(id) || t.morceaux.includes(id)) || null;
  }

  // État d'un numéro cité comme dépendance : sa ligne, sa part dans une ligne à plusieurs numéros, ou son morceau.
  function etatDuNumero(id, taches) {
    const ligne = ligneDuNumero(id, taches);
    if (!ligne) return null;
    if ((ligne.ids.length === 1 && ligne.ids[0] === id) || reglee(ligne.etat)) return ligne.etat;
    const part = ligne.parts.find((p) => p.id === id);
    return part ? part.etat : ligne.etat;
  }

  // Un jalon (ou son arrêt) est atteint quand toutes ses tâches sont faites ou à valider ; null s'il n'est pas au plan.
  // La page ne peut pas savoir si l'essai de l'arrêt a eu lieu.
  function jalonAtteint(code, taches) {
    const siennes = taches.filter((t) => t.jalon === code);
    if (!siennes.length) return null;
    return siennes.every((t) => reglee(t.etat));
  }

  // Ce qu'une tâche à faire attend encore ; null si elle n'est pas à faire (faite, en cours, en pause).
  function demarrageDe(tache, taches) {
    if (tache.etat !== 'a_faire') return null;
    const attend = [];
    const conditions = [];
    for (const lien of lireDependances(tache.dependDe)) {
      if (lien.type === 'condition') {
        conditions.push(lien.texte);
      } else if (lien.type === 'jalon') {
        const atteint = jalonAtteint(lien.jalon, taches);
        if (atteint === null) conditions.push(lien.texte + ' (absent du plan)');
        else if (!atteint) attend.push(lien.texte);
      } else if (ligneDuNumero(lien.id, taches) !== tache) {   // une tâche citée comme sa propre dépendance : ignorée
        const etat = etatDuNumero(lien.id, taches);
        if (etat === null) conditions.push(lien.id + ' (absent du plan)');
        else if (!reglee(etat)) attend.push(lien.id);
      }
    }
    return { statut: attend.length ? 'attend' : (conditions.length ? 'prete_si' : 'prete'), attend, conditions };
  }

  // Les lignes du plan qu'une tâche attend encore (un jalon cité compte pour toutes ses tâches pas faites).
  function lignesAttendues(tache, taches) {
    const liste = [];
    for (const lien of lireDependances(tache.dependDe)) {
      if (lien.type === 'tache') {
        const ligne = ligneDuNumero(lien.id, taches);
        if (ligne && !reglee(etatDuNumero(lien.id, taches))) liste.push(ligne);
      } else if (lien.type === 'jalon') {
        liste.push(...taches.filter((x) => x.jalon === lien.jalon && !reglee(x.etat)));
      }
    }
    return [...new Set(liste)].filter((x) => x !== tache);
  }

  // La prochaine étape : le premier arrêt pas encore atteint (sinon la fin du premier jalon pas fini), les tâches
  // qui y mènent encore (dans l'ordre où les faire), la plus longue chaîne parmi elles et les tâches prêtes, par personne.
  function prochaineEtape(plan, taches) {
    const pasFinis = plan.jalons.filter((j) => jalonAtteint(j.code, taches) === false);
    const jalon = pasFinis.find((j) => j.arrets.length) || pasFinis[0];
    if (!jalon) return null;
    const avant = new Map(taches.map((t) => [t, lignesAttendues(t, taches)]));
    const restent = new Set();
    const ajouter = (t) => {
      if (restent.has(t) || reglee(t.etat)) return;
      restent.add(t);
      avant.get(t).forEach(ajouter);
    };
    taches.filter((t) => t.jalon === jalon.code).forEach(ajouter);
    // Dans l'ordre du plan, chaque tâche après celles qu'elle attend (une boucle dans le plan n'arrête rien).
    const ordre = [];
    const aPlacer = taches.filter((t) => restent.has(t));
    while (ordre.length < aPlacer.length) {
      const libre = (t) => !ordre.includes(t) && avant.get(t).every((d) => ordre.includes(d) || !restent.has(d));
      ordre.push(aPlacer.find(libre) || aPlacer.find((t) => !ordre.includes(t)));
    }
    const chaines = new Map();
    const chaineVers = (t, vues) => {
      if (chaines.has(t)) return chaines.get(t);
      if (vues.has(t)) return [];
      vues.add(t);
      let meilleure = [];
      for (const d of avant.get(t)) {
        const c = restent.has(d) ? chaineVers(d, vues) : [];
        if (c.length > meilleure.length) meilleure = c;
      }
      vues.delete(t);
      chaines.set(t, meilleure.concat([t]));
      return chaines.get(t);
    };
    let chaine = [];
    for (const t of ordre) {
      const c = chaineVers(t, new Set());
      if (c.length > chaine.length) chaine = c;
    }
    const [arret, ...detail] = jalon.arrets.length ? jalon.arrets[0].split(' : ') : [];
    return {
      cible: { code: jalon.code, titre: jalon.titre, periode: jalon.periode, arret: arret || null, detail: detail.join(' : ') },
      restent: ordre,
      chaine,
      pretes: PERSONNES.map((personne) => ({
        personne,
        taches: taches.filter((t) => t.demarrage && t.demarrage.statut !== 'attend' && t.personnes.includes(personne))
          .map((t) => Object.assign({}, t, { conditions: t.demarrage.conditions })),
      })),
    };
  }

  // Depuis le 12/11 : la première étape non cochée de PROCEDURE.md, ce que le créateur y fait (« Toi : »), quand elle est
  // finie, et ses fiches pas encore faites (une fiche à essayer y reste : c'est le créateur qui la juge ; elle dit quoi
  // essayer et avec quel lanceur). Pas de dépendances dans l'index, donc pas de chaîne.
  function prochaineEtapeProcedure(plan, taches) {
    const jalon = plan.jalons.find((j) => !j.coche);
    if (!jalon) return null;
    return {
      cible: {
        code: jalon.code, titre: jalon.titre, periode: '', etape: true,
        arret: jalon.toi ? 'Toi : ' + jalon.toi : null, detail: jalon.termineQuand ? 'Terminé quand : ' + jalon.termineQuand : '',
      },
      restent: taches.filter((t) => t.jalon === jalon.code && t.etat !== 'fait')
        .map((t) => (t.groupe === 'A' ? Object.assign({}, t, { titre: 'à essayer : ' + t.description }) : t)),
      chaine: [],
      pretes: PERSONNES.map((personne) => ({
        personne,
        taches: taches.filter((t) => t.demarrage && t.demarrage.statut !== 'attend' && t.personnes.includes(personne))
          .map((t) => Object.assign({}, t, { conditions: t.demarrage.conditions })),
      })),
    };
  }

  // ---------- Avancement ----------

  const ETATS_COMPTES = ['fait', 'a_valider', 'en_cours', 'pause', 'a_faire'];

  function compteVide() {
    const zeros = () => Object.fromEntries(ETATS_COMPTES.map((e) => [e, 0]));
    return { points: zeros(), total: 0, pourcentage: 0, taches: zeros() };
  }

  function ajouterAuCompte(compte, tache) {
    for (const p of tache.parts) {
      compte.points[p.etat] += p.points;
      compte.total += p.points;
    }
    compte.taches[tache.etat] += 1;
  }

  const arrondir = (x) => Math.round(x * 100) / 100;

  function finirCompte(compte) {
    for (const etat of ETATS_COMPTES) compte.points[etat] = arrondir(compte.points[etat]);
    compte.total = arrondir(compte.total);
    const faits = compte.points.fait + compte.points.a_valider;
    compte.pourcentage = compte.total ? Math.round(100 * faits / compte.total) : 0;
    return compte;
  }

  function calculerAvancement(taches) {
    const comptees = taches.filter((t) => t.etat !== 'abandonnee');
    const global = compteVide();
    const personnes = PERSONNES.map((nom) => ({ nom, compte: compteVide() }));
    const jalons = [];
    for (const t of comptees) {
      ajouterAuCompte(global, t);
      for (const p of personnes) if (t.personnes.includes(p.nom)) ajouterAuCompte(p.compte, t);
      let jalon = jalons.find((j) => j.code === t.jalon);
      if (!jalon) { jalon = { code: t.jalon, compte: compteVide() }; jalons.push(jalon); }
      ajouterAuCompte(jalon.compte, t);
    }
    finirCompte(global);
    personnes.forEach((p) => finirCompte(p.compte));
    jalons.forEach((j) => finirCompte(j.compte));
    return { global, personnes, jalons };
  }

  function infosDuJalon(plan, code) {
    if (code === 'avant' && plan.source === 'procedure') return { code, titre: 'Faits côté code', periode: 'sans étape', arrets: [] };
    if (code === 'avant') return { code, titre: 'Déjà faits', periode: 'avant le découpage', arrets: [] };
    const j = plan.jalons.find((x) => x.code === code);
    return { code, titre: j ? j.titre : code, periode: j ? j.periode : '', arrets: j ? j.arrets : [], vrai: j ? j.vrai || '' : '' };
  }

  // ---------- Courbe d'avancement ----------

  const deuxChiffres = (n) => String(n).padStart(2, '0');
  const auDixieme = (x) => Math.round(x * 10) / 10;

  // Minuit, à l'heure locale, du jour du calendrier qui contient cet instant (en secondes).
  function minuitDuJour(secondes) {
    const d = new Date(secondes * 1000);
    return new Date(d.getFullYear(), d.getMonth(), d.getDate()).getTime() / 1000;
  }

  // Minuit, à l'heure locale, de la première date « jj/mm » d'un texte (en secondes) ; null s'il n'y en a pas.
  // C'est le jour le plus récent qui tombe au plus AVANCE_MAX_JOURS après celui de la référence (le moment des données) :
  // un journal ne parle pas de l'avenir, une date un peu en avance est une faute de frappe (« 22/10 » lu le 20/10, ou
  // « 02/01 » lu le 30/12), et « 28/12 » lu en janvier est de l'année d'avant.
  function lireDateJour(texte, reference) {
    const m = String(texte == null ? '' : texte).match(/\b(\d{1,2})\/(\d{1,2})\b/);
    if (!m) return null;
    const jour = Number(m[1]);
    const mois = Number(m[2]);
    const ref = new Date(reference * 1000);
    const limite = new Date(ref.getFullYear(), ref.getMonth(), ref.getDate() + AVANCE_MAX_JOURS).getTime();
    for (const annee of [ref.getFullYear() + 1, ref.getFullYear(), ref.getFullYear() - 1]) {
      const date = new Date(annee, mois - 1, jour);
      if (date.getMonth() !== mois - 1 || date.getDate() !== jour) continue;   // une date qui n'existe pas (31/02)
      if (date.getTime() <= limite) return date.getTime() / 1000;
    }
    return null;
  }

  // Ce que la courbe compte, numéro par numéro : les parts finies d'une ligne coupée (morceaux, ligne à plusieurs
  // numéros), chacune pour ses points ; sinon, si la ligne est finie, ses numéros à parts égales (« T01, T02 » ✅ :
  // un point chacun). Une ligne abandonnée ou pas finie ne donne rien.
  function unitesFinies(tache) {
    if (tache.parts.some((p) => p.id !== tache.cle)) {
      return tache.parts.filter((p) => estFait(p.etat)).map((p) => ({ id: p.id, points: p.points }));
    }
    if (!estFait(tache.etat)) return [];
    return tache.ids.map((id) => ({ id, points: tache.points / tache.ids.length }));
  }

  // Le jour (minuit local) où un numéro fait ou à valider a été fini, dans cet ordre :
  // 1. la plus ancienne date des lignes « Tâches terminées » des journaux qui le nomment ;
  // 2. pour une ligne ✅ de « Déjà faits » : null, la courbe la place à son premier jour (faite avant le tableau) ;
  // 3. le jour de la dernière modification du document qui le dit fait (fiche ou journal), une approximation :
  //    une fiche retouchée après coup place le numéro trop tard ;
  // 4. à défaut, le jour des données.
  function jourDuNumero(id, tache, { journaux, fiches, docs, collecte }) {
    const dates = [];
    for (const j of journaux) {
      for (const t of j.terminees) {
        const jour = t.ids.includes(id) ? lireDateJour(t.date, collecte) : null;
        if (jour !== null) dates.push(jour);
      }
    }
    if (dates.length) return Math.min(...dates);
    if (tache.marque === '✅') return null;
    if (tache.production) {   // depuis le 29/11 : la date de la ligne du journal (ou du lot), sinon le dernier changement du lot
      if (tache.jourFini !== null && tache.jourFini !== undefined) return tache.jourFini;
      const lot = docs[tache.chemin];
      return minuitDuJour(lot && lot.date > 0 ? lot.date : collecte);
    }
    if (tache.etatIndex) {   // depuis le 12/11 : le dernier changement de sa fiche
      const fiche = docs[tache.chemin];
      return minuitDuJour(fiche && fiche.date > 0 ? fiche.date : collecte);
    }
    const signe = combiner(signesPour(id, journaux, fiches, [])).signe;
    const doc = signe && signe.chemin ? docs[signe.chemin] : null;
    return minuitDuJour(doc && doc.date > 0 ? doc.date : collecte);
  }

  // Un objectif par jalon qui a un arrêt : la part du plan à avoir finie pour y arriver, c'est-à-dire « Déjà faits » et
  // tous les jalons jusqu'à lui (J3, mené en parallèle de J2, n'entre donc pas dans l'ARRÊT J2).
  function objectifsDesArrets(plan, avancement) {
    if (plan.actuel) return [];   // les parties du plan avancent en parallèle : pas d'objectif cumulé
    const totalDe = (code) => {
      const jalon = avancement.jalons.find((j) => j.code === code);
      return jalon ? jalon.compte.total : 0;
    };
    let points = totalDe('avant');
    const objectifs = [];
    // Depuis le 12/11 : la fin de la prochaine étape non cochée qui a des fiches, et de la suivante (« Étape 1 finie »).
    if (plan.source === 'production') {   // la fin des deux prochains jalons pas finis
      for (const jalon of plan.jalons) {
        points += totalDe(jalon.code);
        const compte = avancement.jalons.find((j) => j.code === jalon.code);
        if (!compte || compte.compte.pourcentage >= 100 || objectifs.length === 2) continue;
        objectifs.push({ nom: jalon.code + ' fini', valeur: auDixieme(100 * points / avancement.global.total) });
      }
      return objectifs;
    }
    if (plan.source === 'procedure') {
      for (const jalon of plan.jalons) {
        points += totalDe(jalon.code);
        if (jalon.coche || !totalDe(jalon.code) || objectifs.length === 2) continue;
        objectifs.push({ nom: jalon.code + ' finie', valeur: auDixieme(100 * points / avancement.global.total) });
      }
      return objectifs;
    }
    for (const jalon of plan.jalons) {
      points += totalDe(jalon.code);
      if (jalon.arrets.length) objectifs.push({ nom: 'ARRÊT ' + jalon.code, valeur: auDixieme(100 * points / avancement.global.total) });
    }
    return objectifs;
  }

  // La courbe « Avancement au fil des jours » : un point par jour du calendrier, du premier jour où quelque chose a été
  // fini jusqu'au jour des données. Valeur : les points faits ou à valider à la fin du jour, en % du total actuel du plan
  // (abandonnées non comptées), arrondis au dixième ; finies : les numéros finis ce jour-là, dans l'ordre du plan.
  // null quand rien n'est fini.
  function courbeAvancement(entree) {
    const { taches, avancement, plan, collecte } = entree;
    // Le jour des données dit jusqu'où tracer et de quelle année sont les « jj/mm » : sans lui, rien à dessiner.
    if (!(collecte > 0)) throw new Error('date des données inconnue');
    const total = avancement.global.total;
    const dernier = minuitDuJour(collecte);
    const unites = [];
    for (const tache of taches) {
      for (const u of unitesFinies(tache)) {
        const jour = jourDuNumero(u.id, tache, entree);
        // Une date après le jour des données (« 21/10 » lu le 20/10) compte ce jour-là : la courbe finit sur tout le fait.
        unites.push({ id: u.id, points: u.points, jour: jour === null ? null : Math.min(jour, dernier) });
      }
    }
    if (!unites.length || !total) return null;
    const datees = unites.filter((u) => u.jour !== null).map((u) => u.jour);
    const premier = datees.length ? Math.min(...datees) : dernier;
    for (const u of unites) if (u.jour === null) u.jour = premier;
    const jours = [];
    let faits = 0;
    let date = new Date(premier * 1000);
    while (date.getTime() / 1000 <= dernier) {
      const jour = date.getTime() / 1000;
      const finies = unites.filter((u) => u.jour === jour);
      faits += finies.reduce((somme, u) => somme + u.points, 0);
      jours.push({
        jour,
        etiquette: deuxChiffres(date.getDate()) + '/' + deuxChiffres(date.getMonth() + 1),
        valeur: auDixieme(100 * faits / total),
        finies: finies.map((u) => u.id),
      });
      // Le jour suivant du calendrier, pas « + 86 400 s » : le jour du changement d'heure dure 23 ou 25 heures.
      date = new Date(date.getFullYear(), date.getMonth(), date.getDate() + 1);
    }
    return { jours, objectifs: objectifsDesArrets(plan, avancement) };
  }

  // ---------- Modifications, vision, fraîcheur ----------

  // Sortie de « git log --format=%H%x09%ct%x09%an%x09%s ».
  function lireCommits(b64, branche) {
    return decoderBase64(b64).split(/\r?\n/).filter(Boolean).map((ligne) => {
      const [sha, date, auteur, ...message] = ligne.split('\t');
      return { sha, date: Number(date), personne: personneDeAuteur(auteur || ''), message: message.join('\t'), branche };
    }).filter((c) => c.sha && c.date);
  }

  function lireModifications(donnees) {
    const principale = (donnees.principale && donnees.principale.nom) || 'main';
    const commits = donnees.commits || {};
    const vus = new Set();
    const toutes = [];
    const garder = (c) => { if (!vus.has(c.sha)) { vus.add(c.sha); toutes.push(c); } };
    lireCommits(commits[principale], null).forEach(garder);
    for (const b of donnees.branches || []) lireCommits(commits[b.nom], b.nom).forEach(garder);
    return toutes.sort((a, b) => b.date - a.date).slice(0, MAX_MODIFICATIONS);
  }

  function lireVision(jeu, plan) {
    const s1 = lireSections(jeu, 2).find((s) => s.titre.startsWith('1.'));
    const paragraphes = s1 ? s1.corps.split(/\n\s*\n/).map((p) => p.trim()) : [];
    const phrase = paragraphes.find((p) => p && !/^[>|#-]/.test(p));
    return {
      phrase: phrase ? nettoyer(phrase) : '',
      etapes: (plan ? plan.etapes : []).map((e, i) => Object.assign({}, e, { ici: 'ici' in e ? e.ici : i === 0 })),
      ouEnEst: plan ? plan.ouEnEst : [],
    };
  }

  function calculerFraicheur(donnees, instant) {
    const collecte = Number(donnees.collecte) || 0;
    const ageS = Math.max(0, Math.round(instant - collecte));
    const github = donnees.github || {};
    let message = '';
    try { message = github.message ? decoderBase64(github.message) : ''; } catch (e) { message = ''; }
    let niveau = 'vert';
    if (!collecte || ageS > DONNEES_VIEILLES_S) niveau = 'rouge';
    else if (github.ok !== true) niveau = 'orange';
    return {
      collecte, ageS, niveau, message,
      derniere: Number(github.derniere) || 0,
      source: donnees.source || '',
      nonEnvoyes: Number(donnees.non_envoyes) || 0,
    };
  }

  // ---------- En ce moment ----------

  function personneDuPoste(poste) {
    const m = String(poste).match(/^(Ahrmad|Ibrahim)\b/);
    return m ? m[1] : null;
  }

  // Une carte par journal qui dit ce qui est en cours, avec la branche en cours de son poste :
  // une branche de la même personne qui porte un numéro de la carte, ou toutes ses branches si elle n'a qu'une carte.
  function cartesDuMoment(journaux, branches) {
    const avecEnCours = journaux.filter((j) => j.enCours);
    const cartesDe = (personne) => avecEnCours.filter((j) => personneDuPoste(j.poste) === personne).length;
    return avecEnCours.map((j) => {
      const personne = personneDuPoste(j.poste);
      const siennes = branches.filter((b) => personne && b.personne === personne
        && (cartesDe(personne) === 1 || j.enCours.ids.includes(idDeBranche(b.nom))));
      return {
        poste: j.poste, personne, ids: j.enCours.ids, titre: j.enCours.titre, texte: j.enCours.texte,
        etat: j.enCours.etat, date: j.date, ref: j.ref, branches: siennes,
      };
    });
  }

  // La fiche qui vaut pour un numéro : la sienne d'abord, puis celle qui vaut pour son numéro suivi d'un chiffre.
  function ficheQuiVautPour(id, fiches) {
    return fiches.find((f) => f.id === id) || fiches.find((f) => f.id && ficheVautPour(f, id)) || null;
  }

  // La fiche d'un numéro de carte. Un morceau (TM1a) n'a pas la sienne : il prend celle de sa ligne du plan,
  // au premier numéro de cette ligne (TM1). Seul un vrai morceau le fait : T02f d'une ligne « T02e + T02f »
  // n'emprunte pas la fiche de T02e, il est signalé sans fiche.
  function ficheDuNumero(id, fiches, plan) {
    const directe = ficheQuiVautPour(id, fiches);
    if (directe) return directe;
    const ligne = plan ? plan.jalons.flatMap((j) => j.taches).find((t) => t.morceaux.includes(id)) : null;
    return ligne ? ficheQuiVautPour(ligne.ids[0], fiches) : null;
  }

  // « Conduite », « Carte » : le poste après le tiret, quand la personne a plusieurs cartes ;
  // sinon « Prochaine » pour la carte qui annonce la prochaine tâche, et « En cours » pour les autres.
  function libelleDeCarte(carte, plusieurs) {
    const apresTiret = String(carte.poste).match(/\s[—–-]\s+(.+)$/);
    const nom = plusieurs && apresTiret ? apresTiret[1].trim() : '';
    if (nom) return nom[0].toUpperCase() + nom.slice(1);
    return carte.etat === 'prochaine' ? 'Prochaine' : 'En cours';
  }

  // Les cases des fiches des numéros d'une carte, additionnées ; la barre ne compte que les fiches qui ont une liste.
  // Une fiche qui vaut pour plusieurs numéros compte une fois, sous son propre numéro (TM1 pour TM1a et TM1b).
  // « manquantes » : les numéros de la carte sans fiche ; « sansListe » : les fiches (leur numéro) sans liste de cases.
  function ligneDeCarte(carte, plusieurs, fiches, plan) {
    const trouvees = [];
    const manquantes = [];
    for (const id of carte.ids) {
      const fiche = ficheDuNumero(id, fiches, plan);
      if (!fiche) manquantes.push(id);
      else if (!trouvees.includes(fiche)) trouvees.push(fiche);
    }
    const avecListe = trouvees.filter((f) => f.criteres);
    return {
      poste: carte.poste,
      libelle: libelleDeCarte(carte, plusieurs),
      ids: carte.ids.slice(),
      fiches: avecListe.map((f) => ({ id: f.id, coches: f.criteres.coches, total: f.criteres.total })),
      manquantes,
      sansListe: trouvees.filter((f) => !f.criteres).map((f) => f.id),
      coches: avecListe.reduce((somme, f) => somme + f.criteres.coches, 0),
      total: avecListe.reduce((somme, f) => somme + f.criteres.total, 0),
    };
  }

  // Les petites barres sous celles des personnes : pour chacune, une ligne par carte « En ce moment » qui nomme une tâche
  // (une carte sans numéro n'a rien à mesurer). Le libellé tient compte de toutes ses cartes, avec ou sans numéro.
  function tachesEnCours(cartes, fiches, plan) {
    return PERSONNES.map((personne) => {
      const siennes = cartes.filter((c) => c.personne === personne);
      return {
        personne,
        lignes: siennes.filter((c) => c.ids.length).map((c) => ligneDeCarte(c, siennes.length > 1, fiches, plan)),
      };
    });
  }

  // Depuis le 29/11 : sous la barre d'Ahrmad, les choses de la dernière ligne du journal, faites ou non.
  function tachesEnCoursProduction(cartes, taches) {
    return PERSONNES.map((personne) => ({
      personne,
      lignes: cartes.filter((c) => c.personne === personne && c.ids.length).map((c) => {
        const siennes = c.ids.map((id) => taches.find((t) => t.cle === id)).filter(Boolean);
        return {
          poste: c.poste, libelle: 'Dernière ligne du journal', ids: c.ids.slice(), choses: true,
          fiches: siennes.map((t) => ({ id: t.cle, coches: estFait(t.etat) ? 1 : 0, total: 1, etat: t.etat })),
          manquantes: c.ids.filter((id) => !siennes.some((t) => t.cle === id)), sansListe: [],
          coches: siennes.filter((t) => estFait(t.etat)).length, total: siennes.length,
        };
      }),
    }));
  }

  // ---------- Nouveautés ----------

  const VERSION_INSTANTANE = 1;
  const AUTEURS = PERSONNES.concat(['QG / Claude']);
  const cleDeQuestion = (a) => a.poste + ' | ' + normaliser(a.question);
  const possede = (objet, cle) => Object.prototype.hasOwnProperty.call(objet, cle);
  const objetSimple = (x) => x !== null && typeof x === 'object' && !Array.isArray(x);

  // Ce qu'on a vu en quittant la page (gardé par le navigateur). Quand une partie est illisible, on ajoute ce qu'on
  // voit à ce qu'on en avait vu avant : rien n'est re-marqué quand elle redevient lisible, ni à chaque visite.
  function instantane(modele, vuLe, ancien) {
    const avant = ancien && ancien.version === VERSION_INSTANTANE ? ancien : null;
    const illisible = (parties) => !!avant && modele.erreurs.some((e) => parties.includes(e.partie));
    const liste = (parties, cle, valeur) => (illisible(parties) && Array.isArray(avant[cle]) ? [...new Set(avant[cle].concat(valeur))] : valeur);
    const table = (parties, cle, valeur) => (illisible(parties) && objetSimple(avant[cle]) ? Object.assign({}, avant[cle], valeur) : valeur);
    return {
      version: VERSION_INSTANTANE,
      vuLe,
      envois: liste(['modifications'], 'envois', modele.modifications.map((c) => c.sha)),
      etats: table(['plan', 'taches'], 'etats', Object.fromEntries(modele.taches.map((t) => [t.cle, t.etat]))),
      cartes: table(['journaux', 'maintenant'], 'cartes', Object.fromEntries(modele.maintenant.map((c) => [c.poste, c.titre]))),
      questions: liste(['journaux', 'attentes'], 'questions', modele.attentes.map(cleDeQuestion)),
    };
  }

  // Ce qui a changé depuis ce qu'on a vu : null à la première visite, ou si la mémoire est d'une autre version ou abîmée.
  // Une tâche absente de ce qu'on a vu est nouvelle (ancien état null), sauf si on n'avait vu aucune tâche.
  // Un ancien état qui n'est pas un mot (mémoire abîmée) ne marque rien.
  function nouveautes(modele, vu) {
    if (!vu || vu.version !== VERSION_INSTANTANE || !Array.isArray(vu.envois) || !Array.isArray(vu.questions)
      || !objetSimple(vu.etats) || !objetSimple(vu.cartes)) return null;
    const envois = modele.modifications.map((c) => c.sha).filter((sha) => !vu.envois.includes(sha));
    const taches = {};
    const tachesVues = Object.keys(vu.etats).length > 0;
    for (const t of modele.taches) {
      const avant = possede(vu.etats, t.cle) ? vu.etats[t.cle] : undefined;
      if (avant === undefined) { if (tachesVues) taches[t.cle] = null; }
      else if (typeof avant === 'string' && avant !== t.etat) taches[t.cle] = avant;
    }
    const cartes = modele.maintenant.filter((c) => !possede(vu.cartes, c.poste) || vu.cartes[c.poste] !== c.titre).map((c) => c.poste);
    const questions = modele.attentes.map(cleDeQuestion).filter((q) => !vu.questions.includes(q));
    return {
      depuis: Number(vu.vuLe) || 0, envois, taches, cartes, questions,
      total: envois.length + Object.keys(taches).length + cartes.length + questions.length,
    };
  }

  // Le dernier envoi lu de chacun, sur main et sur les branches en cours (date 0 si aucun).
  function derniersEnvois(donnees) {
    const principale = (donnees.principale && donnees.principale.nom) || 'main';
    const commits = donnees.commits || {};
    const tous = lireCommits(commits[principale], null);
    for (const b of donnees.branches || []) tous.push(...lireCommits(commits[b.nom], b.nom));
    return AUTEURS.map((personne) => {
      const dernier = tous.filter((c) => c.personne === personne).sort((x, y) => y.date - x.date)[0];
      return dernier ? { personne, date: dernier.date, message: dernier.message, branche: dernier.branche }
        : { personne, date: 0, message: '', branche: null };
    });
  }

  // ---------- Le modèle complet ----------

  const ORDRE_DES_POSTES = Object.keys(POSTES);
  const rangDuJournal = (chemin) => {
    const i = ORDRE_DES_POSTES.indexOf(nomDeFichier(chemin));
    return i < 0 ? ORDRE_DES_POSTES.length : i;
  };

  function analyser(donnees, instant) {
    const d = donnees || {};
    const erreurs = [];
    const essayer = (partie, fn, defaut) => {
      try { return fn(); } catch (e) { erreurs.push({ partie, message: String((e && e.message) || e) }); return defaut; }
    };
    const docs = essayer('plan', () => choisirDocuments(d), {});
    const texte = (chemin) => (docs[chemin] ? docs[chemin].texte : '');
    const fiches = Object.keys(docs)
      .filter((c) => /^TASKS\/T[^/]*\.md$/.test(c))
      .map((c) => essayer('fiches', () => lireFiche(docs[c].texte, c), null))
      .filter(Boolean);
    // Depuis le 12/11 : les étapes de PROCEDURE.md et l'état des fiches dans TASKS/_INDEX.md ; avant, PROTOTYPE.md.
    const procedure = !!(docs['PROCEDURE.md'] || docs['TASKS/_INDEX.md']);
    // Depuis le 29/11 : le dossier TASKS/PRODUCTION-AAA/ (l'index ne range plus les fiches en groupes A à E).
    const production = !!docs[ORDRE_PRODUCTION] && !/^## [A-E]\. /m.test(texte('TASKS/_INDEX.md'));
    const collecte = Number(d.collecte) || 0;
    const postes = procedure ? POSTES_PROCEDURE : POSTES;
    const connus = [...new Set(fiches.map((f) => f.id).filter((id) => id && /^T[A-Z]+$/.test(id)))];
    const plan = essayer('plan', () => {
      if (docs[AVANCEMENT]) return lirePlanActuel(texte(AVANCEMENT), collecte);
      if (production) return lirePlanProduction(docs, texte('TASKS/_JOURNAL.md'), collecte);
      if (procedure) return lirePlanProcedure(texte('PROCEDURE.md'), texte('TASKS/_INDEX.md'), fiches);
      if (!docs['PROTOTYPE.md']) throw new Error('PROCEDURE.md et TASKS/_INDEX.md introuvables (et pas de PROTOTYPE.md)');
      return lirePlan(texte('PROTOTYPE.md'));
    }, null);
    const choses = plan && plan.source === 'production' && !plan.actuel ? plan.jalons.flatMap((j) => j.taches.map((t) => t.cle)) : null;
    if (plan && plan.source === 'production') {   // « Où on en est » : les puces de « État au … » du journal
      const etat = lireSections(texte('TASKS/_JOURNAL.md'), 2).find((s) => normaliser(s.titre).startsWith('etat au'));
      plan.ouEnEst = etat ? points(etat.corps).map(nettoyer) : [];
    }
    const journaux = Object.keys(docs)
      .filter((c) => /^TASKS\/_JOURNAL[^/]*\.md$/.test(c))
      .sort((a, b) => rangDuJournal(a) - rangDuJournal(b) || a.localeCompare(b))
      .map((c) => essayer('journaux', () => Object.assign(lireJournal(docs[c].texte, c, { postes, connus, collecte, choses }), { date: docs[c].date, ref: docs[c].ref }), null))
      .filter(Boolean);
    for (const j of journaux) {
      if (postes[nomDeFichier(j.chemin)] && j.manque.length) {
        erreurs.push({ partie: 'journaux', message: j.chemin + ' : « ' + j.manque.join(' » et « ') + ' » introuvable' });
      }
    }
    // Avec l'index, le « Statut » des fiches ne sert plus à l'avancement : une fiche sans Statut n'est pas une erreur.
    for (const f of procedure ? [] : fiches) {
      if (f.id && f.statut === null) erreurs.push({ partie: 'fiches', message: f.chemin + ' : ligne « Statut » introuvable' });
    }
    const branches = (d.branches || []).map((b) => ({ nom: b.nom, personne: personneDeBranche(b.nom), avance: Number(b.avance) || 0, date: Number(b.date) || 0 }));
    const taches = plan ? essayer('taches', () => etatsDesTaches(plan, journaux, fiches, branches), []) : [];
    const calcul = plan ? essayer('avancement', () => calculerAvancement(taches), null) : null;
    const avancement = calcul ? {
      global: calcul.global,
      personnes: calcul.personnes,
      jalons: calcul.jalons.map((j) => Object.assign(infosDuJalon(plan, j.code), { compte: j.compte })),
    } : null;
    const prochaine = plan
      ? essayer('prochaine', () => (plan.source === 'production' ? prochaineEtapeProduction(plan, taches)
        : plan.source === 'procedure' ? prochaineEtapeProcedure(plan, taches) : prochaineEtape(plan, taches)), null)
      : null;
    // Sans plan ni avancement, pas de courbe (l'erreur de ces parties est déjà signalée).
    const courbe = plan && avancement
      ? essayer('courbe', () => courbeAvancement({ taches, journaux, fiches, docs, avancement, plan, collecte: Number(d.collecte) || 0 }), null)
      : null;
    const cartes = essayer('maintenant', () => cartesDuMoment(journaux, branches), []);
    // Calculées à part des cartes : si ce calcul échoue, les cartes restent, et chaque personne garde sa place, sans ligne.
    const tachesDeChacun = essayer('maintenant', () => (plan && plan.source === 'production'
      ? tachesEnCoursProduction(cartes, taches).map((p) => (plan.actuel ? { personne: p.personne, lignes: p.lignes.filter((l) => l.total) } : p))
      : tachesEnCours(cartes, fiches, plan)), tachesEnCours([], [], null));
    const attentes = essayer('attentes', () => {
      const ouvertes = [];
      for (const j of journaux) {
        for (const a of j.attentes) {
          if (a.ouverte) ouvertes.push({ poste: j.poste, quand: a.quand, bloquant: a.bloquant, question: a.question });
        }
      }
      return ouvertes;
    }, []);
    const modifications = essayer('modifications', () => lireModifications(d), []);
    const derniers = essayer('modifications', () => derniersEnvois(d), []);
    // Depuis le 29/11 : « Vous êtes ici » sur le premier jalon pas fini.
    if (plan && plan.source === 'production') plan.etapes.forEach((e) => { e.ici = !!prochaine && e.etape === prochaine.cible.code; });
    const vision = essayer('vision', () => lireVision(texte('GAME_DESIGN.md'), plan), null);
    return {
      fraicheur: calculerFraicheur(d, instant),
      planSource: plan ? (plan.actuel ? 'actuel' : plan.source || 'prototype') : null,
      avancement, courbe, taches, prochaine, maintenant: cartes, tachesEnCours: tachesDeChacun,
      branches, attentes, modifications, derniers, vision, erreurs,
    };
  }

  // ---------- Export ----------

  const TableauAnalyse = {
    POINTS, POSTES, PERSONNES, DONNEES_VIEILLES_S,
    decoderBase64, normaliser, nettoyer, extraireIds,
    lireSections, lireTableau, classerTexte, aDesReserves,
    lirePlan, lireEtapesProcedure, lirePlanProcedure, lireJournal, lireFiche, lireCriteres,
    lirePlanProduction, lirePlanActuel, chosesDuTexte, signesDuJournal, lireHeures,
    choisirDocuments, idDeBranche, personneDeAuteur, personneDeBranche,
    etatsDesTaches, lireDependances, prochaineEtape, calculerAvancement, lireDateJour, courbeAvancement, tachesEnCours,
    analyser, instantane, nouveautes, cleDeQuestion,
  };
  if (typeof module === 'object' && module.exports) module.exports = TableauAnalyse;
  else racine.TableauAnalyse = TableauAnalyse;
})(typeof window !== 'undefined' ? window : globalThis);
