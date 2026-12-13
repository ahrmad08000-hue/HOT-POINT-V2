/* POINT CHAUD — arbres de compétences proposés (fiche TASKS/TL2-salon-maquette.md §2).
   Règle : 1 point par niveau (niveaux 2 à 30 = 29 points) ; 1 point par rang, maîtrise 3 points.
   Portes : rangée 2 = 3 points dans la branche et niveau 6 ; rangée 3 = 6 points et niveau 12 ; maîtrise = 10 points et niveau 20.
   Une branche pleine coûte 15 points : avec 29 points on remplit une branche et presque une autre, jamais les trois. */
(function(){
const ARBRES = {
 voleur: [
  {nom:'CROCHETAGE', ic:'crochet', sous:'la discrétion', noeuds:[
   {id:'doigts', r:1, nom:'Doigts de fée', ic:'crochet', rangs:3, effet:'Crocheter : −0,5 s par rang (6 s → 4,5 s)'},
   {id:'lynx', r:1, nom:'Œil de lynx', ic:'oeil', rangs:2, effet:'Voir les dispositifs d\'un lieu (caméra, alarme, garde) à 8 m, puis 15 m'},
   {id:'velours', r:2, nom:'Pas de velours', ic:'personne', rangs:2, effet:'Accroupi : la jauge de repérage des policiers IA monte 10 % moins vite par rang'},
   {id:'circuit', r:2, nom:'Coupe-circuit', ic:'cle', rangs:2, effet:'Neutraliser un dispositif : −20 % de temps par rang'},
   {id:'propres', r:3, nom:'Mains propres', ic:'flamme', rangs:2, effet:'Chaleur des actes discrets −10 % par rang'},
   {id:'tire', r:3, nom:'Vol à la tire', ic:'poing', rangs:1, effet:'Vol en douce sur un civil : 1 s au lieu de 2'},
   {id:'fantome', r:4, nom:'Fantôme', ic:'masque', rangs:1, cout:3, effet:'Après un coup sans alerte, ta tenue n\'est pas signalée pendant 60 s'}]},
  {nom:'CONDUITE', ic:'voiture', sous:'la fuite', noeuds:[
   {id:'demarreur', r:1, nom:'Démarreur', ic:'cle', rangs:3, effet:'Voler une voiture garée : −0,4 s par rang (2 s → 0,8 s)'},
   {id:'turbo', r:1, nom:'Turbo nerveux', ic:'fleche', rangs:2, effet:'Recharge du turbo +8 % par rang'},
   {id:'carrosserie', r:2, nom:'Carrosserie', ic:'bouclier', rangs:2, effet:'Ta voiture encaisse 8 % de chocs en plus par rang ; « moteur cassé » reste la règle'},
   {id:'cascadeur', r:2, nom:'Cascadeur', ic:'courir', rangs:2, effet:'Sauter d\'une voiture lancée : −5 de dégâts par rang (10 → 0)'},
   {id:'plaques', r:3, nom:'Fausses plaques', ic:'plaqueauto', rangs:1, effet:'Changer de voiture remplit la moitié de la barre « oubli » (au lieu d\'un tiers)'},
   {id:'antivol', r:3, nom:'Antivol coupé', ic:'croix', rangs:2, effet:'Traceur GPS d\'une voiture volée coupé après 20 s, puis 10 s'},
   {id:'echappee', r:4, nom:'Échappée belle', ic:'route', rangs:1, cout:3, effet:'Hors de vue 10 s en voiture : les caméras de carrefour ne te signalent plus pendant 30 s'}]},
  {nom:'FORCE', ic:'poing', sous:'le portage et l\'équipe', noeuds:[
   {id:'dos', r:1, nom:'Dos solide', ic:'sac', rangs:2, effet:'+1 case de sac par rang (6 → 8)'},
   {id:'souffle', r:1, nom:'Souffle', ic:'courir', rangs:3, effet:'Endurance +5 % par rang (50 → 57,5)'},
   {id:'mains', r:2, nom:'Mains fortes', ic:'lingot', rangs:2, effet:'Objet lourd en main : vitesse 70 % → 78 % → 85 %'},
   {id:'pince', r:2, nom:'Pince-monseigneur', ic:'pdb', rangs:2, effet:'Forcer (Maj + E) : −0,4 s par rang (2 s → 1,2 s)'},
   {id:'lanceur', r:3, nom:'Lanceur', ic:'haut', rangs:1, effet:'Lancer ton sac 40 % plus loin'},
   {id:'freres', r:3, nom:'Frère d\'armes', ic:'menottes', rangs:2, effet:'Libérer ou relever un allié : −1 s par rang (5 s → 3 s)'},
   {id:'chef', r:4, nom:'Chef de bande', ic:'groupe', rangs:1, cout:3, effet:'Alliés à moins de 15 m : +10 % d\'XP sur le coup et crochetage −15 %'}]}
 ],
 police: [
  {nom:'ENQUÊTE', ic:'loupe', sous:'la piste', noeuds:[
   {id:'rapports', r:1, nom:'Rapports rapides', ic:'radio', rangs:3, effet:'Signalements traités 10 % plus vite par rang'},
   {id:'limier', r:1, nom:'Œil du limier', ic:'oeil', rangs:2, effet:'Étiquette rouge vue à 55 m, puis 60 m (50 m de base)'},
   {id:'zone', r:2, nom:'Zone serrée', ic:'cible', rangs:2, effet:'Rayon du point chaud −5 % par rang'},
   {id:'interro', r:2, nom:'Interrogatoire', ic:'personne', rangs:2, effet:'Interroger un témoin : 3 s → 2 s → 1 s ; il donne tenue et direction'},
   {id:'releve', r:3, nom:'Relevé express', ic:'loupe', rangs:1, effet:'Relever les douilles en 1 s au lieu de 2'},
   {id:'lecteur', r:3, nom:'Lecteur de plaques', ic:'plaqueauto', rangs:2, effet:'Lit la plaque d\'une voiture signalée à 20 m, puis 30 m'},
   {id:'profileur', r:4, nom:'Profileur', ic:'insigne', rangs:1, cout:3, effet:'Une fois par 20 min, le prochain signalement arrive avec un rayon divisé par 2'}]},
  {nom:'POURSUITE', ic:'voiture', sous:'la course', noeuds:[
   {id:'souffleflic', r:1, nom:'Souffle de flic', ic:'courir', rangs:3, effet:'Endurance +5 % par rang'},
   {id:'plaqueur', r:1, nom:'Plaqueur', ic:'poing', rangs:2, effet:'Portée du plaquage : 1,5 m → 1,7 m → 1,9 m'},
   {id:'herses', r:2, nom:'Herses', ic:'herse', rangs:2, effet:'Pose −0,5 s par rang ; une 3e herse au rang 2'},
   {id:'poursuite', r:2, nom:'Conduite de poursuite', ic:'voiture', rangs:2, effet:'Turbo de service : recharge +8 % par rang'},
   {id:'marquage', r:3, nom:'Marquage', ic:'epingle', rangs:1, effet:'Un bandit vu reste marqué 6 s pour tes coéquipiers (3 s de base)'},
   {id:'barrage', r:3, nom:'Barrage éclair', ic:'barrage', rangs:2, effet:'Pose du barrage : 4 s → 3 s → 2 s'},
   {id:'etau', r:4, nom:'Étau', ic:'menottes', rangs:1, cout:3, effet:'Deux policiers à moins de 30 m du bandit : menottage −1 s'}]},
  {nom:'INTERVENTION', ic:'menottes', sous:'l\'arrestation', noeuds:[
   {id:'menottes', r:1, nom:'Menottes rapides', ic:'menottes', rangs:3, effet:'Menotter : −0,4 s par rang (4 s → 2,8 s)'},
   {id:'secours', r:1, nom:'Secouriste', ic:'soin', rangs:2, effet:'Relever un collègue : −1 s par rang (5 s → 3 s)'},
   {id:'prise', r:2, nom:'Prise ferme', ic:'poing', rangs:2, effet:'Après un plaquage raté, le bandit redevient plaquable 1 s plus tôt par rang'},
   {id:'ajustees', r:2, nom:'Plaques ajustées', ic:'plaque', rangs:2, effet:'Plaque de rechange posée en 2,5 s, puis 2 s (3 s de base)'},
   {id:'garde', r:3, nom:'Garde à vue', ic:'horloge', rangs:1, effet:'À 10 m d\'un menotté : un voleur met 7 s à le libérer au lieu de 5'},
   {id:'nego', r:3, nom:'Négociateur', ic:'billet', rangs:2, effet:'Prime d\'arrestation +10 % par rang (argent propre)'},
   {id:'chefeq', r:4, nom:'Chef d\'équipe', ic:'groupe', rangs:1, cout:3, effet:'Coéquipiers à moins de 15 m : menottage −0,5 s et soins +10 %'}]}
 ]
};
const PORTES={1:{pts:0,niv:2},2:{pts:3,niv:6},3:{pts:6,niv:12},4:{pts:10,niv:20}};

/* état : {id: rangs pris}, niveau du joueur, id sélectionné */
function arbre(camp, pris, niveau, sel){
  const coul = camp==='police'?'#2F9BFF':'#FF7A3D';
  let html='';
  ARBRES[camp].forEach((b,bi)=>{
    const ptsB=b.noeuds.reduce((t,n)=>t+(pris[n.id]||0)*(n.cout||1),0);
    let s=`<div class="branche" style="left:${8+bi*478}px"><div class="bh"><div style="display:flex;align-items:center;gap:12px">${ic(b.ic,34,coul)}<div><b>${b.nom}</b><span>${b.sous}</span></div></div><div class="chiffre" style="font-size:30px;white-space:nowrap">${ptsB}<span class="t3" style="font-size:20px;display:inline"> / 15</span></div></div>`;
    s+=`<svg class="liens" width="470" height="900" viewBox="0 0 470 900">`;
    const pos=(n)=>{ const cy=140+(n.r-1)*190; if(n.r===4) return [235,cy]; const rang=b.noeuds.filter(m=>m.r===n.r); return [rang.indexOf(n)?345:125, cy]; };
    b.noeuds.forEach(n=>{ if(n.r>1){ const [x,y]=pos(n); b.noeuds.filter(m=>m.r===n.r-1).forEach(m=>{ const [x0,y0]=pos(m); if(n.r===4||x0===x){ const ok=(pris[m.id]||0)>0; const ya=y0+(m.r===4?0:96), yb=y-(n.r===4?54:46); s+=`<path d="M${x0} ${ya} C${x0} ${ya+70} ${x} ${yb-70} ${x} ${yb}" stroke="${ok?coul:'rgba(255,255,255,.2)'}" stroke-width="${ok?5:3}" fill="none"/>`; } }); } });
    s+=`</svg>`;
    [2,3,4].forEach(r=>{ const p=PORTES[r]; const ouvert=ptsB>=p.pts&&niveau>=p.niv; const y=140+(r-1)*190-80; s+=`<div class="porte${ouvert?' ok':''}" style="top:${y}px">${ouvert?ic('check',16,'#3DDC5A'):ic('cadenas',16,'#8E99B0')}<span>${p.pts} points dans la branche · niveau ${p.niv}</span></div>`; });
    b.noeuds.forEach(n=>{
      const [x,y]=pos(n); const pr=pris[n.id]||0; const p=PORTES[n.r]; const porteOk=ptsB>=p.pts&&niveau>=p.niv;
      const etat = pr>=n.rangs?'plein':(pr>0?'partiel':(porteOk?'dispo':'ferme'));
      const maitrise=n.r===4;
      s+=`<div class="noeud ${etat}${maitrise?' maitrise':''}${sel===n.id?' sel':''}" style="left:${x}px;top:${y}px;--c:${coul}"><div class="rond">${ic(n.ic,maitrise?44:36,etat==='plein'?'#0B0F1A':(etat==='ferme'?'#5A6378':'#FFFFFF'))}${etat==='ferme'?`<span class="cad">${ic('cadenas',14,'#C9D1E0')}</span>`:''}</div>`;
      s+=`<div class="pips">${Array.from({length:n.rangs},(_,i)=>`<i class="${i<pr?'on':''}"></i>`).join('')}</div><div class="nn">${n.nom}</div><div class="nc">${maitrise?'maîtrise · 3 points':`${pr} / ${n.rangs}`}</div></div>`;
    });
    html+=s+'</div>';
  });
  return html;
}
window.ARBRES=ARBRES; window.PORTES=PORTES; window.arbre=arbre;
})();
