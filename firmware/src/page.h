#pragma once
#include <Arduino.h>
// Site web de la balance, servi tel quel par l'ESP32 (aucune ressource externe).
static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Balance à filament</title>
<style>
:root{--fond:#14171a;--carte:#1e2327;--trait:#343b41;--texte:#f1f3f4;--doux:#a5afb7;--accent:#ff9d4d;--ok:#6fcf97;--bas:#ff7a6b}
*{box-sizing:border-box}
body{margin:0;background:var(--fond);color:var(--texte);font:16px/1.45 system-ui,sans-serif}
main,header{max-width:1040px;margin:auto;padding:16px}
header{display:flex;align-items:center;gap:12px;padding-bottom:0}
h1{font-size:18px;margin:0;flex:1}h2{font-size:17px;margin:0}
button,input,select{font:inherit;color:inherit}
button{min-height:44px;padding:0 16px;border:1px solid var(--trait);border-radius:10px;background:var(--carte);cursor:pointer}
button:hover{border-color:var(--doux)}
button.p{background:var(--accent);border-color:var(--accent);color:#1c1206;font-weight:600}
button.d{color:var(--bas)}
:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
.direct{background:var(--carte);border:1px solid var(--trait);border-radius:16px;padding:20px;display:flex;flex-wrap:wrap;gap:8px 28px;align-items:center}
.poids{font-size:clamp(52px,14vw,84px);font-weight:700;line-height:1;font-variant-numeric:tabular-nums}
.poids small{font-size:.36em;color:var(--doux);font-weight:500}
.quoi{flex:1;min-width:200px}.quoi b{display:block;font-size:19px}
.doux{color:var(--doux);font-size:14px}
.avis{margin-top:12px;padding:14px 16px;border-radius:12px;border:1px solid var(--accent);display:flex;flex-wrap:wrap;gap:12px;align-items:center}
.avis span{flex:1;min-width:200px}
.titre{display:flex;align-items:center;gap:12px;margin:28px 0 12px}.titre h2{flex:1}
#liste{display:grid;gap:12px;grid-template-columns:repeat(auto-fill,minmax(min(100%,300px),1fr))}
.b{text-align:left;padding:16px;display:grid;grid-template-columns:52px 1fr auto;gap:4px 14px;align-items:center;border-radius:14px;height:auto}
.b.act{border-color:var(--accent)}
.b svg{grid-row:span 2}.b .g{font-size:22px;font-weight:700;font-variant-numeric:tabular-nums;white-space:nowrap}
.b .n{font-weight:600;overflow-wrap:anywhere}.b .doux{grid-column:2/4}
.bas{color:var(--bas)}
.vide{border:1px dashed var(--trait);border-radius:14px;padding:28px;text-align:center;color:var(--doux);grid-column:1/-1}
dialog{background:var(--carte);color:var(--texte);border:1px solid var(--trait);border-radius:16px;padding:20px;width:min(520px,calc(100vw - 24px));max-height:calc(100dvh - 24px);overflow:auto}
dialog::backdrop{background:#000a}
form,.pile{display:grid;gap:14px}.deux{display:grid;grid-template-columns:1fr 1fr;gap:14px}
label{display:grid;gap:5px;font-size:14px;color:var(--doux);align-content:start}
input,select{width:100%;min-height:44px;padding:8px 12px;border-radius:10px;border:1px solid var(--trait);background:var(--fond);color:var(--texte);font-size:16px}
input[type=color]{padding:4px}
.act2{display:flex;flex-wrap:wrap;gap:10px;justify-content:flex-end}.act2 .d{margin-right:auto}
#toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:var(--texte);color:#14171a;padding:12px 18px;border-radius:10px;max-width:calc(100vw - 32px);opacity:0;pointer-events:none;transition:opacity .2s}
#toast.v{opacity:1}
section{border-top:1px solid var(--trait);padding-top:14px}
code{overflow-wrap:anywhere;color:var(--accent)}
.hist{width:100%;height:120px}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<header><h1>Balance à filament</h1><button id="bReg">Réglages</button></header>
<main>
<div class="direct"><div class="poids"><span id="poids">--</span> <small>g</small></div>
<div class="quoi"><b id="quoi">Connexion…</b><span class="doux" id="detail"></span></div></div>
<div id="avis"></div>
<div class="titre"><h2>Mes bobines <span class="doux" id="total"></span></h2><button class="p" id="bAjout">Ajouter</button></div>
<div id="liste"></div>
</main>
<dialog id="dBob"><form id="fBob"><h2 id="tBob"></h2>
<svg class="hist" id="hist" hidden></svg>
<div class="deux"><label>Matière<input name="matiere" list="mat" maxlength="20" required></label>
<label>Marque<input name="marque" maxlength="30"></label></div>
<datalist id="mat"><option>PLA<option>PLA+<option>PETG<option>ABS<option>ASA<option>TPU<option>PA<option>PC</datalist>
<div class="deux"><label>Nom de la couleur<input name="couleurNom" maxlength="24"></label>
<label>Couleur<input name="couleur" type="color" value="#808080"></label></div>
<div class="deux"><label>Filament neuf (g)<input name="net" type="number" min="1" max="5000" step="1" required></label>
<label>Alerte sous (g)<input name="seuil" type="number" min="0" max="5000" step="1" required></label></div>
<label>Poids de la bobine vide (g)<input name="tare" type="number" min="0" max="2000" step="1" required></label>
<div class="act2" style="justify-content:start"><button type="button" id="bNeuve">Calculer : bobine neuve posée</button><button type="button" id="bVide">Peser : bobine vide posée</button></div>
<div class="doux" id="uidTxt"></div>
<div id="zDeduire" class="deux"><label>Retirer du filament (g)<input id="gDed" type="number" min="1" max="5000"></label><label>&nbsp;<button type="button" id="bDed">Retirer</button></label></div>
<div class="act2"><button type="button" class="d" id="bSup">Supprimer</button><button type="button" data-fermer>Annuler</button><button class="p">Enregistrer</button></div>
</form></dialog>
<dialog id="dAss"><div class="pile"><h2>Associer l'étiquette</h2><span class="doux">Une bobine Bambu Lab a deux puces : associe les deux à la même bobine.</span><label>Bobine<select id="sAss"></select></label>
<div class="act2"><button data-fermer>Annuler</button><button class="p" id="bAssOk">Associer</button></div></div></dialog>
<dialog id="dReg"><div class="pile"><h2>Réglages</h2>
<div class="pile"><b>Étalonnage</b><span class="doux">1. Plateau vide, fais le zéro. 2. Pose un objet dont tu connais le poids exact, idéalement autour de 1 kg. 3. Saisis son poids et étalonne.</span>
<div class="deux"><label>&nbsp;<button id="bZero">Faire le zéro</button></label><label>Poids de l'objet (g)<input id="gRef" type="number" min="50" max="5000"></label></div><button id="bEta">Étalonner</button></div>
<section><form id="fMq"><b>Home Assistant (MQTT)</b>
<div class="deux"><label>Adresse du serveur<input name="mqttHote" maxlength="60" placeholder="192.168.1.10"></label><label>Port<input name="mqttPort" type="number" min="1" max="65535"></label></div>
<div class="deux"><label>Utilisateur<input name="mqttUser" maxlength="60" autocomplete="off"></label><label>Mot de passe<input name="mqttPass" type="password" maxlength="100" autocomplete="new-password"></label></div>
<span class="doux">Pour retirer du filament depuis Home Assistant, publie <code>{"grammes": 85}</code> sur <code id="sujet"></code></span>
<button class="p">Enregistrer</button></form></section>
<section><form id="fMaj"><b>Mise à jour du programme</b><label>Fichier firmware.bin<input id="fichier" type="file" accept=".bin" required></label>
<label>Code affiché dans Réglages, Ouvrir le site<input id="code" type="password" maxlength="8" autocomplete="off" required></label><button>Mettre à jour</button></form></section>
<section class="act2"><button onclick="location='/api/export.csv'">Exporter l'historique</button><button data-fermer>Fermer</button></section>
</div></dialog>
<div id="toast" role="status"></div>
<script>
const $=i=>document.getElementById(i);let bobines=[],etat={},edition=0,uidEd='',cle='',tAvis='';
// Tout texte saisi passe par textContent : jamais interprété comme du HTML.
function el(t,c,x){const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;return e}
function toast(t){$('toast').textContent=t;$('toast').classList.add('v');clearTimeout(toast.t);toast.t=setTimeout(()=>$('toast').classList.remove('v'),3500)}
async function api(u,d){const o=d===undefined?{}:{method:'POST',headers:{'X-Balance':'1','Content-Type':'application/json'},body:JSON.stringify(d)};
 const r=await fetch(u,o),j=await r.json();if(!r.ok)throw Error(j.erreur||'Erreur');return j}
async function agir(f,m){try{await f();if(m)toast(m);await charger();return true}catch(e){toast(e.message==='Failed to fetch'?'La balance ne répond pas':e.message);return false}}
const nom=b=>[b.matiere,b.couleurNom].filter(Boolean).join(' ');
const ko=g=>g>=1000?(g/1000).toLocaleString('fr-FR',{maximumFractionDigits:2})+' kg':Math.round(g)+' g';
function quand(t){return t?new Date(t*1000).toLocaleDateString('fr-FR',{day:'numeric',month:'short'}):''}
function anneau(b){const s='http://www.w3.org/2000/svg',v=document.createElementNS(s,'svg');v.setAttribute('viewBox','0 0 52 52');v.setAttribute('width',52);v.setAttribute('aria-hidden','true');
 const p=Math.max(0,Math.min(1,b.restant/b.net)),L=2*Math.PI*21;
 for(const[r,w,c,d]of[[21,8,'#343b41',''],[21,8,/^#[0-9a-f]{6}$/i.test(b.couleur)?b.couleur:'#888',(p*L)+' '+L],[25.4,.8,'#6b757d','']]){const k=document.createElementNS(s,'circle');
 k.setAttribute('cx',26);k.setAttribute('cy',26);k.setAttribute('r',r);k.setAttribute('fill','none');k.setAttribute('stroke',c);k.setAttribute('stroke-width',w);if(d)k.setAttribute('stroke-dasharray',d);k.setAttribute('transform','rotate(-90 26 26)');v.append(k)}return v}
function dessiner(){const l=$('liste');l.replaceChildren();
 $('total').textContent=bobines.length?'· '+ko(bobines.reduce((s,b)=>s+b.restant,0)):'';
 if(!bobines.length){l.append(el('div','vide','Aucune bobine. Pose une bobine avec son étiquette NFC, ou ajoute-la à la main.'));return}
 [...bobines].sort((a,b)=>(b.id===etat.active)-(a.id===etat.active)||nom(a).localeCompare(nom(b))).forEach(b=>{const c=el('button','b'+(b.id===etat.active?' act':'')),bas=b.restant<b.seuil;
 c.append(anneau(b),el('span','n',nom(b)),el('span','g'+(bas?' bas':''),Math.round(b.restant)+' g'),
 el('span','doux',[b.marque,b.id===etat.active?'active':'',bas?'stock bas':'',b.pesee?'pesée le '+quand(b.pesee):'jamais pesée'].filter(Boolean).join(' · ')));
 c.onclick=()=>ouvrir(b);l.append(c)})}
async function charger(){bobines=await api('/api/bobines');dessiner()}
async function suivre(){try{const e=await api('/api/etat');etat=e;const b=bobines.find(x=>x.id===e.posee),surPlateau=e.poids>20;
 const net=b&&surPlateau?Math.max(0,e.poids-b.tare):e.poids;
 $('poids').textContent=!e.capteur||!e.etalonnee?'--':Math.round(net)||0;
 $('quoi').textContent=!e.capteur?'Capteur de poids non détecté':!e.etalonnee?'Balance à étalonner':b?nom(b):surPlateau?'Bobine non reconnue':'Pose une bobine';
 $('detail').textContent=!e.capteur?'Vérifie les fils du HX711.':!e.etalonnee?'Ouvre les réglages pour commencer.':e.message||(b&&surPlateau?(e.pesee?'Filament restant, enregistré':e.stable?'':'Stabilisation…'):b?'Reconnue, pose-la dans les fentes':surPlateau?'Poids total. Passe l\'étiquette devant le repère NFC, ou choisis la bobine sur l\'écran.':!e.nfc?'Lecteur NFC non détecté':e.mqttRegle&&!e.mqtt?'Home Assistant non connecté':'');
 if(e.inconnue!==tAvis){tAvis=e.inconnue;const a=$('avis');a.replaceChildren();if(tAvis){const d=el('div','avis');d.append(el('span','','Nouvelle étiquette détectée : '+tAvis));const n=el('button','p','Créer la bobine'),s=el('button','','Associer');n.onclick=()=>ouvrir(null,e.inconnue);s.onclick=()=>{$('sAss').replaceChildren(...bobines.map(b=>{const o=el('option','',nom(b)+(b.marque?' ('+b.marque+')':''));o.value=b.id;return o}));$('dAss').showModal()};d.append(n);if(bobines.length)d.append(s);a.append(d)}}
 const k=e.active+'|'+e.posee+'|'+e.pesee+'|'+e.message;if(k!==cle){cle=k;await charger()}
 }catch(_){$('quoi').textContent='La balance ne répond pas';$('detail').textContent='Nouvel essai en cours…'}setTimeout(suivre,1000)}
function ouvrir(b,uid){const f=$('fBob');f.reset();edition=b?b.id:0;uidEd=uid||'';$('tBob').textContent=b?nom(b):'Nouvelle bobine';
 const d=b||{net:1000,seuil:150,tare:'',couleur:'#808080'};for(const k of['matiere','marque','couleurNom','couleur','net','seuil','tare'])f.elements[k].value=d[k]??'';
 $('uidTxt').textContent=uidEd?'Étiquette '+uidEd+' : elle sera associée.':b?(b.tags.length?'Étiquettes : '+b.tags.join(', '):'Aucune étiquette. Présente-la au lecteur pour l\'associer.'):'';
 $('bSup').hidden=!b;$('zDeduire').hidden=!b;$('hist').hidden=true;$('dBob').showModal();if(b)courbe(b)}
async function courbe(b){try{const t=await(await fetch('/api/histo?id='+b.id)).text();const v=t.trim().split('\n').filter(Boolean).map(l=>+l.split(',')[2]);if(v.length<2||edition!==b.id)return;
 const s=$('hist'),m=Math.max(b.net,...v),n='http://www.w3.org/2000/svg',W=480,H=120;s.setAttribute('viewBox','0 0 '+W+' '+H);s.setAttribute('preserveAspectRatio','none');s.replaceChildren();
 const p=document.createElementNS(n,'polyline');p.setAttribute('points',v.map((y,i)=>(i/(v.length-1)*(W-8)+4)+','+(H-6-y/m*(H-12))).join(' '));p.setAttribute('fill','none');p.setAttribute('stroke','#ff9d4d');p.setAttribute('stroke-width',2.5);p.setAttribute('vector-effect','non-scaling-stroke');s.append(p);
 s.setAttribute('role','img');s.setAttribute('aria-label','Filament restant au fil des pesées');s.hidden=false}catch(_){}}
document.querySelectorAll('[data-fermer]').forEach(b=>b.onclick=()=>b.closest('dialog').close());
$('bAjout').onclick=()=>ouvrir(null);
$('fBob').onsubmit=async e=>{e.preventDefault();const f=e.target.elements,d={id:edition,uid:uidEd};for(const k of['matiere','marque','couleurNom','couleur'])d[k]=f[k].value.trim();for(const k of['net','seuil','tare'])d[k]=+f[k].value;if(await agir(()=>api('/api/bobines',d),'Bobine enregistrée'))$('dBob').close()};
function pretAPeser(){if(!etat.capteur||!etat.etalonnee){toast('Étalonne d\'abord la balance');return false}if(!etat.stable||etat.poids<20){toast('Pose la bobine et attends que le poids se stabilise');return false}return true}
$('bNeuve').onclick=()=>{if(!pretAPeser())return;const f=$('fBob').elements,t=Math.round(etat.poids-f.net.value);if(t<0)return toast('Le poids posé est inférieur au filament neuf indiqué');f.tare.value=t};
$('bVide').onclick=()=>{if(pretAPeser())$('fBob').elements.tare.value=Math.round(etat.poids)};
$('bDed').onclick=async()=>{const g=+$('gDed').value;if(!(g>0))return toast('Indique une quantité');if(await agir(()=>api('/api/deduire',{id:edition,grammes:g}),g+' g retirés'))$('dBob').close()};
$('bSup').onclick=async()=>{if(confirm('Supprimer cette bobine de la liste ?')&&await agir(()=>api('/api/supprimer',{id:edition}),'Bobine supprimée'))$('dBob').close()};
$('bAssOk').onclick=async()=>{if(await agir(()=>api('/api/associer',{id:+$('sAss').value,uid:tAvis}),'Étiquette associée'))$('dAss').close()};
$('bReg').onclick=async()=>{$('dReg').showModal();try{const c=await api('/api/config'),f=$('fMq').elements;f.mqttHote.value=c.mqttHote;f.mqttPort.value=c.mqttPort;f.mqttUser.value=c.mqttUser;f.mqttPass.value='';f.mqttPass.placeholder=c.mqttPassRegle?'Déjà enregistré':'';$('sujet').textContent=c.sujet}catch(e){toast(e.message)}};
$('bZero').onclick=()=>agir(()=>api('/api/zero',{}),'Zéro fait');
$('bEta').onclick=()=>agir(()=>api('/api/etalonner',{poids:+$('gRef').value}),'Balance étalonnée');
$('fMq').onsubmit=e=>{e.preventDefault();const f=e.target.elements;agir(()=>api('/api/config',{mqttHote:f.mqttHote.value.trim(),mqttPort:+f.mqttPort.value||1883,mqttUser:f.mqttUser.value.trim(),mqttPass:f.mqttPass.value}),'Réglages enregistrés')};
$('fMaj').onsubmit=async e=>{e.preventDefault();const d=new FormData();d.append('maj',$('fichier').files[0]);toast('Mise à jour en cours, ne débranche pas la balance');
 try{const r=await fetch('/api/maj',{method:'POST',body:d,headers:{'X-Balance':'1',Authorization:'Basic '+btoa('admin:'+$('code').value.trim().toUpperCase())}});const j=await r.json();if(!r.ok)throw Error(j.erreur);toast('Mise à jour réussie, la balance redémarre');setTimeout(()=>location.reload(),12000)}catch(x){toast(x.message==='Failed to fetch'?'Envoi interrompu':x.message)}};
charger().catch(()=>{}).then(suivre);
</script></body></html>)HTML";
