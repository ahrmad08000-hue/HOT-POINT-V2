"""Carte de suivi hors ligne. À produire après inventaire_da12.py."""
import csv
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import inventaire_da12 as I

PAGE = """<!doctype html><html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ville-Neuve · Suivi des bâtiments</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0e151a;color:#f8f2e7;font:15px/1.48 system-ui,sans-serif}
main{width:min(97%,1580px);margin:0 auto;padding:24px;display:grid;grid-template-columns: minmax(0,1fr) 340px;gap:26px}
header{grid-column:1/-1;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid #354146;padding-bottom:16px}
strong,h3{color:#ffca68;text-transform:uppercase;letter-spacing:1.7px;font:700 13px monospace}h1{font-size:clamp(25px,3.8vw,48px);letter-spacing:-.04em;margin:4px 0}
h2{font-size:26px;margin:12px 0 0}p,small,header{color:#b4c3c6}section{min-width:0}svg{width:100%;display:block;background:#101d25;border:1px solid #354146;border-radius:10px}
button,input,select{background:#1b282e;color:inherit;font:inherit;border:1px solid #44575f;border-radius:6px;padding:8px 11px;max-width:100%}button,select,circle{cursor:pointer}
nav{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:12px}input{width:136px}circle:hover{stroke:white;stroke-width:3}
span{color:#99e1d2}b{color:#ffca68}aside{border-left:1px solid #354146;padding-left:23px}
table{width:100%;border-collapse:collapse;font-size:13px}td,th{border-bottom:1px solid #354146;padding:7px 0;text-align:right}td:first-child,th:first-child{text-align:left}
#info{background:#1a2932;padding:12px 19px;border-radius:8px;margin:14px 0}#info p{margin:7px 0;overflow-wrap:anywhere}
@media(max-width:900px){main{grid-template-columns:100%;padding:12px}aside{padding:0;border:0}header{flex-wrap:wrap}}
</style>
<main><header><div><strong>■ Point Chaud &nbsp; / &nbsp; DA12</strong><h1>Ville-Neuve</h1></div>
<div>02 janvier 2027 &nbsp; · &nbsp; Étude des volumes<br>Nord en haut &nbsp; · &nbsp; Centres des bâtiments</div></header>
<section><nav><select id="sect" aria-label="Secteur"></select><select id="mode" aria-label="Filtre">
<option value="tous">Tous les bâtiments</option><option value="proches">Volumes similaires</option>
<option value="ilots">Îlots fermés</option><option value="essai">Témoins des Halles</option></select>
<input type="search" placeholder="BAT_2041" aria-label="Bâtiment" id="rech"><button id="go">Chercher</button>
<button id="reset">Vue générale</button></nav>
<svg id="map" style="aspect-ratio:1800/1170" role="img" aria-label="Plan de la ville avec points sélectionnables" viewBox="-800 -310 1800 1170"></svg>
<p><span>● Données auditées</span> &nbsp; <b>● Intervention locale</b> &nbsp; ● Sélection &nbsp; <span style="color:#ff997a">● Volume voisin à examiner</span></p>
<small>Les traits indiquent les axes routiers et les limites des quartiers. Cliquer sur un point ou chercher son identifiant.
La carte montre les centres et non les emprises. Un volume voisin n’implique pas que les façades soient identiques.</small></section>
<aside><h3 id="nb"></h3><div id="info" aria-live="polite"></div><h3>Couverture des données</h3>
<table><thead><tr><th>Secteur</th><th>Bât.</th><th>Îlots</th><th>Paires</th></tr></thead><tbody id="table"></tbody></table>
<p>Deux interventions ciblées sur 1 018 bâtiments. Aucun bâtiment intégralement validé pendant cette passe.</p>
<small>Les paires rapprochent deux centres du même secteur et de même famille à 35 m au plus, au même nombre de niveaux. Écarts maximums de 1 m en hauteur et 2 m sur chaque dimension au sol.</small></aside></main>
<script>
const [rows,zones,routes,bilan]=PAYLOAD,el=id=>document.getElementById(id),ns="http://www.w3.org/2000/svg";
const map=el("map"),sect=el("sect"),mode=el("mode"),nom=el("rech");
let selection="BAT_2041";
const names=Object.keys(bilan);
sect.add(new Option("Toute la ville",""));
names.forEach((s,i)=>{sect.add(new Option(s,s));const b=bilan[s],tr=el("table").insertRow();
[["Halles","Centre et plage","Gare","Vieille ville et colline","Faubourg du Port","Port et parc de l’Arc"][i],b.total,b.familles.CENTRE_ILOT_FERME||0,b.paires_proches].forEach(t=>tr.insertCell().textContent=t)});
function draw(tag,props){const a=document.createElementNS(ns,tag);Object.entries(props).forEach(([k,v])=>a.setAttribute(k,v));map.append(a);return a}
function show(id){
 selection=id;el("pin")?.remove();const r=rows.find(p=>p.id==id);el("info").replaceChildren();
 if(!r){el("info").textContent="Aucun bâtiment trouvé";return}
 for(const [tag,s] of [["strong",r.id],["h2",r.lieu||r.zone],["p",r.famille+" · "+r.niveaux+" niveaux · "+r.hauteur_m+" m"],
 ["p",r.etat+" · "+r.perimetre],["p","Volumes similaires à proximité · "+(r.alerte_volume||"aucun")],["p",r.suite]]){
 const d=document.createElement(tag);d.textContent=s;el("info").append(d)}

 draw("circle",{id:"pin",cx:r.y_m,cy:-r.x_m,r:13,fill:"none",stroke:"white","stroke-width":2,"pointer-events":"none"})
}
function render(){
 map.replaceChildren();
 const trace=p=>p.map(([x,y])=>y+","+(-x)).join(" ");
 for(const [s,p] of zones)draw("polygon",{points:trace(p),stroke:s===sect.value?"#9ad0c5":"#37515e","stroke-width":1.8,fill:s===sect.value?"#183133":"#15262d"});
 for(const p of routes)draw("polyline",{points:trace(p),fill:"none",stroke:"#405461","stroke-width":2.4});
 const data=rows.filter(r=>(!sect.value||sect.value===r.secteur)&&(mode.value==="tous"||mode.value==="essai"&&r.lieuTemoin||mode.value==="proches"&&r.alerte_volume||mode.value==="ilots"&&r.famille==="CENTRE_ILOT_FERME"));
 el("nb").textContent=data.length+" bâtiments affichés";
 const zoom=!!sect.value||mode.value==="essai";
 if(zoom&&data.length){const x=data.map(r=>+r.y_m),y=data.map(r=>-r.x_m),a=Math.min(...x),b=Math.min(...y);
 map.setAttribute("viewBox",[a-60,b-60,Math.max(...x)-a+120,Math.max(...y)-b+120].join(" "))}
 else map.setAttribute("viewBox","-800 -310 1800 1170");
 for(const r of data){const c=draw("circle",{cx:r.y_m,cy:-r.x_m,r:r.lieuTemoin?8:zoom?4:5,fill:r.lieuTemoin?"#ffca68":r.alerte_volume?"#ff997a":"#99e1d2"});
 c.onclick=()=>show(r.id);const t=document.createElementNS(ns,"title");t.textContent=r.id+" · "+r.famille;c.append(t)}
 show(data.some(r=>r.id===selection)?selection:data[0]?.id)
}
el("go").onclick=()=>{const q=nom.value.trim().toUpperCase(),r=rows.find(r=>r.id===q||q&&r.lieu===q);
 if(!r){show(null);return}selection=r.id;sect.value=r.secteur;mode.value="tous";render()};
nom.onkeydown=e=>{if(e.key==="Enter")el("go").click()};
el("reset").onclick=()=>{sect.value="";mode.value="tous";nom.value="";selection="BAT_2041";render()};
sect.onchange=mode.onchange=render;render();
</script></html>"""


def produire():
    with (I.SORTIE/"batiments.csv").open(encoding="utf-8-sig",newline="") as f:
        rows=[{k:v for k,v in r.items() if k in "secteur zone id famille lieu x_m y_m hauteur_m niveaux etat perimetre alerte_volume suite".split()}
              for r in csv.DictReader(f,delimiter=";")]
    for r in rows:
        r["lieuTemoin"]=r["id"] in ("BAT_1026","BAT_2041")
    plan=I.P.Plan()
    zones=[(s,q["poly"]) for s,noms in I.ZONES.items() for q in plan.quartiers if q["Name"] in noms.split()]
    routes=[[(round(x,1),round(y,1)) for x,y in t.points] for t in plan.troncons]
    bilan=json.loads((I.SORTIE/"inventaire.json").read_text(encoding="utf-8"))["secteurs"]
    payload=json.dumps([rows,zones,routes,bilan],ensure_ascii=False).replace("<","\\u003c")
    (I.SORTIE/"Carte.html").write_text(PAGE.replace("PAYLOAD",payload),encoding="utf-8")


if __name__=="__main__":
    produire()
