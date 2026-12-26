// Pagine web servite dall'ESP32. Nessun file esterno: funzionano anche senza internet.
#pragma once
#include <pgmspace.h>

const char PAGINA[] PROGMEM = R"HTML(<!doctype html>
<html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Frigorifero</title>
<style>
:root{color-scheme:light;--sup:#fff;--fondo:#f9f9f9;--testo:#191919;--sec:#666;--griglia:#e7e7e7;--asse:#c2c2c2;--serie:#257de0;--critico:#dc3c3d;--ok:#006c10;--bordo:rgba(11,11,11,.1)}
@media (prefers-color-scheme:dark){:root{color-scheme:dark;--sup:#191919;--fondo:#0b0b0b;--testo:#efefef;--sec:#9c9c9c;--griglia:#303030;--asse:#474747;--serie:#338ced;--ok:#53c556;--bordo:rgba(255,255,255,.1)}}
*{box-sizing:border-box}
body{margin:0;background:var(--fondo);color:var(--testo);font:16px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif}
main{max-width:960px;margin:auto;padding:20px 16px 48px}
h1{font-size:18px;margin:0;font-weight:600}h2{font-size:16px;margin:0 0 12px;font-weight:600}
.card{background:var(--sup);border:1px solid var(--bordo);border-radius:12px;padding:16px;margin-top:16px}
.ora{display:flex;flex-wrap:wrap;align-items:baseline;gap:4px 16px;margin-top:12px}
#temp{font-size:56px;line-height:1.1;font-weight:600}
#stato{font-weight:600}.bene{color:var(--ok)}.male{color:var(--critico)}
.sec{color:var(--sec);font-size:14px}
.filtri{display:flex;flex-wrap:wrap;gap:8px;margin-top:24px}
button,input,select{font:inherit;color:inherit}
button{background:var(--sup);border:1px solid var(--asse);border-radius:8px;padding:8px 12px;min-height:40px;cursor:pointer}
button[aria-pressed=true]{background:var(--testo);color:var(--sup);border-color:var(--testo)}
:focus-visible{outline:2px solid var(--serie);outline-offset:2px}
.num{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:12px;margin-bottom:16px}
.num b{display:block;font-size:22px;font-weight:600}
#grafico{position:relative;transition:opacity .15s}#grafico.attesa{opacity:.5}
svg{display:block;width:100%;height:300px;touch-action:pan-y}
svg text{font-size:12px;fill:var(--sec);font-variant-numeric:tabular-nums}
#tip{position:absolute;top:0;pointer-events:none;background:var(--sup);border:1px solid var(--asse);border-radius:8px;padding:8px 10px;font-size:13px;white-space:nowrap}
#tip b{font-size:16px;display:block}
.leg{display:flex;flex-wrap:wrap;gap:4px 16px;margin-top:8px}
.leg i{display:inline-block;width:18px;margin-right:6px;vertical-align:middle;background:var(--serie)}
.vuoto{color:var(--sec);padding:24px 0;text-align:center}
ul{list-style:none;margin:0;padding:0}
li{display:grid;grid-template-columns:1fr auto;gap:2px 16px;padding:12px 0;border-top:1px solid var(--griglia)}
li:first-child{border-top:0}li b{font-weight:600}li .d{text-align:right;font-weight:600}li .sec:last-child{text-align:right}
details{margin-top:12px}summary{cursor:pointer;color:var(--sec);font-size:14px;padding:6px 0}
.tab{overflow:auto;max-height:320px}table{border-collapse:collapse;width:100%;font-size:14px;font-variant-numeric:tabular-nums}
th,td{padding:6px 8px;text-align:right;border-bottom:1px solid var(--griglia)}th:first-child,td:first-child{text-align:left}
form{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px;align-items:end}
label{font-size:14px;color:var(--sec)}label input{display:block;width:100%;margin-top:4px;padding:8px 10px;min-height:40px;background:var(--fondo);color:var(--testo);border:1px solid var(--asse);border-radius:8px;font-size:16px}
#avviso{background:var(--critico);color:#fff;border-radius:8px;padding:10px 14px;margin-bottom:16px}
a{color:inherit}[hidden]{display:none!important}
</style></head><body><main>
<div id="avviso" role="alert" hidden></div>
<h1>Frigorifero</h1>
<div class="ora"><span id="temp">–</span><span id="stato"></span></div>
<div class="sec" id="limiti"></div>

<div class="filtri" id="filtri" role="group" aria-label="Periodo"></div>

<section class="card"><h2>Temperatura</h2>
<div class="num" id="numeri"></div>
<div id="grafico"></div>
<div class="sec" id="agg"></div>
<div class="leg sec" id="legenda"><span><i style="height:2px"></i>Media</span><span><i style="height:12px;opacity:.22"></i>Tra minima e massima</span></div>
<details><summary>Valori giorno per giorno</summary><div class="tab"><table><thead><tr><th>Giorno</th><th>Minima</th><th>Media</th><th>Massima</th></tr></thead><tbody id="giorni"></tbody></table></div></details>
</section>

<section class="card"><h2>Avvisi <span class="sec" id="conta"></span></h2><ul id="avvisi"></ul></section>

<section class="card"><h2>Impostazioni</h2>
<form id="imp">
<label>Temperatura minima (°C)<input name="min" inputmode="text" required></label>
<label>Temperatura massima (°C)<input name="max" inputmode="text" required></label>
<label>Avvisa dopo (minuti)<input name="ritardo" inputmode="numeric" required></label>
<button>Salva</button></form>
<p class="sec" id="esito" role="status">Le uscite dal range più brevi del ritardo, come l'apertura della porta, non vengono registrate.</p>
<p class="sec"><span id="rete"></span> <a href="/wifi">Cambia rete Wi-Fi</a></p>
</section>
</main>
<script>
const $=id=>document.getElementById(id);
const PERIODI=[[1,'24 ore'],[7,'7 giorni'],[30,'1 mese'],[61,'2 mesi'],[91,'3 mesi'],[182,'6 mesi'],[365,'1 anno']];
let giorni=30,stato=null,storico=null,avvisi=null,richiesta=0;
const gr=(c,d=1)=>(c/100).toLocaleString('it-IT',{minimumFractionDigits:d,maximumFractionDigits:d})+' °C';
const quando=t=>new Date(t*1000).toLocaleString('it-IT',{day:'numeric',month:'short',year:new Date(t*1000).getFullYear()==new Date().getFullYear()?undefined:'numeric',hour:'2-digit',minute:'2-digit'});
function durata(s){if(s<60)return Math.round(s)+' s';const m=Math.round(s/60),g=Math.floor(m/1440),h=Math.floor(m%1440/60);
 return g?g+' g '+h+' h':h?h+' h '+m%60+' min':m+' min'}
const el=(n,t,c)=>{const e=document.createElement(n);if(t!=null)e.textContent=t;if(c)e.className=c;return e};
async function api(u,dati){const r=await fetch(u,dati?{method:'POST',headers:{'X-Frigo':'1'},body:new URLSearchParams(dati)}:{});
 const j=await r.json();if(!r.ok)throw Object.assign(Error(j.errore),{utente:1});return j}
function avvisa(t){$('avviso').hidden=!t;if($('avviso').textContent!=t)$('avviso').textContent=t||''}

const TIPI={1:'▼ Troppo freddo',2:'▲ Troppo caldo',3:'✕ Sensore scollegato',4:'⏻ Dispositivo spento'};

async function aggiornaStato(){
 try{stato=await api('/api/stato')}catch(e){avvisa('ESP32 non raggiungibile. Controlla che sia acceso e collegato al Wi-Fi.');return}
 if(!stato.ora){await api('/api/ora',{t:Math.floor(Date.now()/1000)}).catch(()=>{});setTimeout(carica,1500)}
 avvisa(stato.memoria?'':'Memoria interna non disponibile: lo storico non viene salvato.');
 const f=stato.fuori,s=$('stato');
 $('temp').textContent=stato.t==null?'–':gr(stato.t);
 s.className=f?'male':'bene';
 s.textContent=f?TIPI[f.tipo]+' da '+durata(f.da):stato.t==null?'':'✓ Nel range';
 $('limiti').textContent='Range impostato: da '+gr(stato.min*100)+' a '+gr(stato.max*100);
 $('rete').textContent=stato.rete?'Collegato a '+stato.rete+' · http://'+stato.ip:'Non collegato al Wi-Fi.';
 const m=$('imp');if(!m.dataset.ok){m.dataset.ok=1;for(const k of['min','max','ritardo'])m[k].value=String(stato[k]).replace('.',',')}
 disegnaAvvisi()}

async function carica(){
 const n=++richiesta;$('grafico').classList.add('attesa');
 try{const a=await api('/api/storico?giorni='+giorni),b=await api('/api/avvisi?giorni='+giorni);
  if(n!=richiesta)return;storico=a;avvisi=b;disegna();
  $('agg').textContent=a.p.length?(a.primo>a.da+600?'Dati disponibili dal '+quando(a.primo)+'. ':'')+'Ultimo aggiornamento: '+new Date().toLocaleTimeString('it-IT',{hour:'2-digit',minute:'2-digit'}):'';disegnaAvvisi()}catch(e){}
 if(n==richiesta)$('grafico').classList.remove('attesa')}

function disegnaAvvisi(){
 if(!avvisi)return;const ul=$('avvisi');ul.textContent='';
 const riga=(tipo,d,sotto,picco)=>{const li=el('li');li.append(el('b',TIPI[tipo]),el('span',d,'d'),el('span',sotto,'sec'),el('span',picco,'sec'));ul.append(li)};
 const f=stato&&stato.fuori;
 if(f&&f.attivo)riga(f.tipo,durata(f.da),'In corso, iniziato '+quando(Date.now()/1000-f.da),f.tipo<3?'fino a '+gr(f.picco):'');
 for(const[t,a,b,p,mn,mx,i]of[...avvisi.e].sort((x,y)=>y[1]-x[1]))
  riga(t,durata(b-a),quando(a)+' → '+quando(b)+(i?' (interrotto: ESP32 spento)':''),t<3?'fino a '+gr(p)+' · limite '+gr(t==1?mn:mx):'');
 if(!ul.children.length)ul.append(el('li','Nessun avviso in questo periodo.','vuoto'));
 $('conta').textContent=avvisi.tot?'('+avvisi.tot+(avvisi.tot>avvisi.e.length?', mostrati gli ultimi '+avvisi.e.length:'')+')':''}

function tacche(da,a,larg){
 const n=Math.max(2,Math.floor(larg/80)),r=[],d=new Date(da*1000),G=(a-da)/86400;
 if(G<=2){const m=[10,15,30,60,120,180,240,360].find(m=>G*1440/m<=n)||720;d.setHours(0,0,0,0);
  for(;d/1000<=a;d.setMinutes(d.getMinutes()+m))if(d/1000>=da)r.push([d/1000,d.toLocaleTimeString('it-IT',{hour:'2-digit',minute:'2-digit'})]);return r}
 const g=[1,2,3,5,7,10,14,21,30,45,61,92,122].find(g=>G/g<=n)||183;d.setHours(24,0,0,0);
 for(;d/1000<=a;d.setDate(d.getDate()+g))r.push([d/1000,d.toLocaleDateString('it-IT',{day:'numeric',month:'short'})]);return r}

function disegna(){
 const g=$('grafico'),p=storico.p,num=$('numeri');g.textContent='';num.textContent='';
 $('legenda').hidden=!p.length;$('giorni').textContent='';
 if(!p.length){g.append(el('div','Raccolta dati in corso: il primo punto appare dopo circa un minuto.','vuoto'));return}
 const f0=stato&&stato.fuori,fuori=avvisi.fuori+(f0&&f0.attivo&&f0.tipo<3?Math.min(f0.da,storico.a-storico.da):0);
 for(const[n,v]of[['Minima',gr(storico.min)],['Media',gr(storico.media)],['Massima',gr(storico.max)],['Tempo fuori range',fuori?durata(fuori):'nessuno']]){
  const d=el('div');d.append(el('span',n,'sec'),el('b',v));num.append(d)}
 const mn=stato?stato.min*100:storico.min,mx=stato?stato.max*100:storico.max;
 const W=Math.max(280,g.clientWidth),H=300,L=44,R=12,T=12,B=26;
 let lo=Math.min(storico.min,mn),hi=Math.max(storico.max,mx);const mar=(hi-lo)*.08||50;lo-=mar;hi+=mar;
 const pg=[50,100,200,500,1000,2000,5000].find(s=>(hi-lo)/s<=6)||10000;
 const da=storico.da,a=storico.a,x=t=>L+(t-da)/(a-da)*(W-L-R),y=v=>T+(hi-v)/(hi-lo)*(H-T-B);
 const pt=p.map(q=>({t:Math.min(a,da+(q[0]+.5)*storico.passo),m:q[1],a:q[2],b:q[3]}));
 const NS='http://www.w3.org/2000/svg',svg=document.createElementNS(NS,'svg');
 const s=(n,o,t)=>{const e=document.createElementNS(NS,n);for(const k in o)e.setAttribute(k,o[k]);if(t!=null)e.textContent=t;svg.append(e);return e};
 svg.setAttribute('viewBox','0 0 '+W+' '+H);svg.setAttribute('role','img');svg.setAttribute('tabindex','0');
 svg.setAttribute('aria-label','Grafico della temperatura: minima '+gr(storico.min)+', media '+gr(storico.media)+', massima '+gr(storico.max));
 for(let v=Math.ceil(lo/pg)*pg+0;v<=hi;v+=pg){s('line',{x1:L,x2:W-R,y1:y(v),y2:y(v),stroke:'var(--griglia)'});
  s('text',{x:L-8,y:y(v)+4,'text-anchor':'end'},(v/100+0).toLocaleString('it-IT')+'°')}
 for(const[t,n]of tacche(da,a,W-L-R)){const X=x(t);if(X<L+18||X>W-R-18)continue;s('text',{x:X,y:H-6,'text-anchor':'middle'},n)}
 // Un buco nei dati interrompe la linea, cosi' le ore senza misure restano visibili.
 const tratti=[[]];pt.forEach((q,i)=>{if(i&&q.t-pt[i-1].t>Math.max(900,storico.passo*2.5))tratti.push([]);tratti[tratti.length-1].push(q)});
 const f=n=>n.toFixed(1);
 for(const r of tratti){if(r.length>1)s('path',{fill:'var(--serie)',opacity:.22,d:'M'+r.map(q=>f(x(q.t))+' '+f(y(q.b))).join('L')+'L'+[...r].reverse().map(q=>f(x(q.t))+' '+f(y(q.a))).join('L')+'Z'})}
 for(const[v,n,dy]of[[mx,'Max',-6],[mn,'Min',16]]){s('line',{x1:L,x2:W-R,y1:y(v),y2:y(v),stroke:'var(--critico)','stroke-dasharray':'5 4'});
  s('text',{x:W-R-4,y:y(v)+dy,'text-anchor':'end',stroke:'var(--sup)','stroke-width':3,'paint-order':'stroke'},n+' '+(v/100).toLocaleString('it-IT')+'°')}
 for(const r of tratti){if(r.length>1)s('path',{fill:'none',stroke:'var(--serie)','stroke-width':2,'stroke-linejoin':'round',d:'M'+r.map(q=>f(x(q.t))+' '+f(y(q.m))).join('L')});
  else s('circle',{cx:x(r[0].t),cy:y(r[0].m),r:3,fill:'var(--serie)'})}
 const cr=s('line',{y1:T,y2:H-B,stroke:'var(--asse)',visibility:'hidden'}),pu=s('circle',{r:4,fill:'var(--serie)',stroke:'var(--sup)','stroke-width':2,visibility:'hidden'});
 const tip=el('div');tip.id='tip';tip.hidden=true;g.append(svg,tip);let sel=pt.length-1;
 const mostra=i=>{sel=i;const q=pt[i],X=x(q.t);for(const e of[cr,pu])e.setAttribute('visibility','visible');
  cr.setAttribute('x1',X);cr.setAttribute('x2',X);pu.setAttribute('cx',X);pu.setAttribute('cy',y(q.m));
  tip.textContent='';tip.append(el('b',gr(q.m)),el('div','da '+gr(q.a)+' a '+gr(q.b)),el('div',quando(q.t),'sec'));tip.hidden=false;
  const k=g.clientWidth/W;tip.style.left=Math.max(0,X*k>g.clientWidth/2?X*k-tip.offsetWidth-12:X*k+12)+'px'};
 const via=()=>{tip.hidden=true;for(const e of[cr,pu])e.setAttribute('visibility','hidden')};
 const vicino=ev=>{const b=svg.getBoundingClientRect(),t=da+((ev.clientX-b.left)*W/b.width-L)/(W-L-R)*(a-da);
  let i=0;pt.forEach((q,j)=>{if(Math.abs(q.t-t)<Math.abs(pt[i].t-t))i=j});mostra(i)};
 svg.onpointermove=svg.onpointerdown=vicino;svg.onpointerleave=via;svg.onblur=via;svg.onfocus=()=>{if(svg.matches(':focus-visible'))mostra(sel)};
 svg.onkeydown=e=>{const d={ArrowLeft:-1,ArrowRight:1}[e.key];if(d){e.preventDefault();mostra(Math.max(0,Math.min(pt.length-1,sel+d)))}};
 const gg=new Map();for(const q of pt){const k=new Date(q.t*1000).toLocaleDateString('it-IT',{day:'numeric',month:'short',year:'numeric'});
  const o=gg.get(k)||{a:q.a,b:q.b,s:0,n:0};o.a=Math.min(o.a,q.a);o.b=Math.max(o.b,q.b);o.s+=q.m;o.n++;gg.set(k,o)}
 for(const[k,o]of[...gg].reverse()){const tr=el('tr');tr.append(el('td',k),el('td',gr(o.a)),el('td',gr(o.s/o.n)),el('td',gr(o.b)));$('giorni').append(tr)}}

for(const[g,n]of PERIODI){const b=el('button',n);b.type='button';b.setAttribute('aria-pressed',g==giorni);
 b.onclick=()=>{giorni=g;for(const c of $('filtri').children)c.setAttribute('aria-pressed',c==b);carica()};$('filtri').append(b)}
$('imp').onsubmit=async e=>{e.preventDefault();
 try{const m=e.target;await api('/api/impostazioni',{min:m.min.value,max:m.max.value,ritardo:m.ritardo.value});$('esito').textContent='Impostazioni salvate.';await aggiornaStato();if(storico)disegna()}
 catch(x){$('esito').textContent=x.utente?x.message:'Non salvato: ESP32 non raggiungibile.'}};
let larg=innerWidth;addEventListener('resize',()=>{if(innerWidth!=larg&&storico){larg=innerWidth;disegna()}});
(async()=>{await aggiornaStato();await carica();
 setInterval(aggiornaStato,10000);setInterval(()=>{if(!document.hidden)carica()},60000);
 document.addEventListener('visibilitychange',()=>{if(!document.hidden){aggiornaStato();carica()}})})();
</script></body></html>)HTML";

const char PAGINA_WIFI[] PROGMEM = R"HTML(<!doctype html>
<html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wi-Fi del frigorifero</title>
<style>
:root{color-scheme:light dark}
*{box-sizing:border-box}
body{margin:0;font:16px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif;background:light-dark(#f9f9f9,#0b0b0b);color:light-dark(#191919,#efefef)}
main{max-width:420px;margin:auto;padding:24px 16px}
h1{font-size:22px;margin:0 0 4px}p{margin:0 0 16px}
label{display:block;margin-bottom:14px;font-size:14px}
input,select,button{font:inherit;font-size:16px;width:100%;min-height:46px;padding:8px 12px;margin-top:4px;border-radius:8px;border:1px solid #8888}
label.riga{display:flex;gap:8px;align-items:center}label.riga input{width:20px;min-height:20px;margin:0}
button{background:#2370cd;color:#fff;border:0;cursor:pointer}button:disabled{opacity:.6}
#esito{margin-top:16px;font-weight:600;overflow-wrap:anywhere}[hidden]{display:none!important}
</style></head><body><main>
<h1>Collega il frigorifero al Wi-Fi</h1><p>Scegli la rete e scrivi la password.</p>
<form id="f">
<label>Rete<select id="reti"><option value="">Ricerca in corso…</option></select></label>
<label id="altra" hidden>Nome della rete<input id="nome" maxlength="32" autocapitalize="off" autocorrect="off"></label>
<label>Password<input id="pass" type="password" maxlength="63" autocapitalize="off" autocorrect="off" autocomplete="off"></label>
<label class="riga"><input type="checkbox" id="vedi">Mostra password</label>
<button id="vai">Collega</button></form>
<div id="esito" role="status"></div>
</main><script>
const $=id=>document.getElementById(id),dormi=ms=>new Promise(r=>setTimeout(r,ms));
async function cerca(){
 for(let i=0;i<20;i++){try{const j=await(await fetch('/api/reti')).json();if(j.reti){
  const s=$('reti'),viste=new Set();s.textContent='';
  for(const[n,forza]of j.reti.sort((a,b)=>b[1]-a[1])){if(!n||viste.has(n))continue;viste.add(n);s.append(new Option(n+(forza<-75?' (segnale debole)':''),n))}
  s.append(new Option('Altra rete…','*'));s.onchange();return}}catch(e){}
  await dormi(1000)}
 $('reti').replaceChildren(new Option('Altra rete…','*'));$('reti').onchange()}
$('reti').onchange=()=>$('altra').hidden=$('reti').value!='*';
$('vedi').onchange=()=>$('pass').type=$('vedi').checked?'text':'password';
$('f').onsubmit=async e=>{e.preventDefault();
 const ssid=$('reti').value=='*'?$('nome').value:$('reti').value,o=$('esito');if(!ssid){o.textContent='Scegli una rete.';return}
 $('vai').disabled=true;o.textContent='Collegamento in corso, attendi fino a 30 secondi…';
 let esito='';
 try{const r=await fetch('/api/wifi',{method:'POST',headers:{'X-Frigo':'1'},body:new URLSearchParams({ssid,pass:$('pass').value})});
  if(!r.ok)esito=(await r.json()).errore}catch(e){}
 for(let i=0;i<20&&!esito;i++){await dormi(2000);
  try{const c=new AbortController(),t=setTimeout(()=>c.abort(),4000),j=await(await fetch('/api/wifi',{signal:c.signal})).json();clearTimeout(t);
   if(j.stato=='collegato'&&j.rete==ssid){o.textContent='Collegato! Torna sulla tua rete Wi-Fi e apri http://'+j.nome+'.local oppure http://'+j.ip;return}
   if(j.stato=='fallito'||j.stato=='collegato')esito='Collegamento non riuscito. Controlla la password e che la rete sia a 2,4 GHz.'}catch(e){}}
 o.textContent=esito||'Non riesco a leggere l\'esito. Se la rete Frigo-Setup scompare entro due minuti, il collegamento è riuscito.';
 $('vai').disabled=false};
cerca();
</script></body></html>)HTML";
