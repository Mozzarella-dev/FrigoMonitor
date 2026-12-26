// Finto ESP32: serve le pagine vere di pagina.h con i dati prodotti da prova.exe
const http=require('http'),fs=require('fs'),path=require('path'),q=f=>path.join(__dirname,f);
let st={min:2,max:8,ritardo:10},wifi='scollegato',ssid='',scan=0;
http.createServer((r,s)=>{const u=new URL(r.url,'http://x'),h=fs.readFileSync(q('../FrigoMonitor/pagina.h'),'utf8').split('R"HTML(').slice(1).map(x=>x.split(')HTML"')[0]);
 const j=(o,c=200)=>{s.writeHead(c,{'content-type':'application/json'});s.end(typeof o=='string'?o:JSON.stringify(o))};
 let b='';r.on('data',d=>b+=d).on('end',()=>{const p=new URLSearchParams(b),g=u.searchParams.get('giorni');
 if(r.method=='POST'&&r.headers['x-frigo']!='1')return j({},403);
 const stato=()=>({t:930,...st,ora:1,memoria:true,acceso:99,rete:'Casa "test"',ip:'192.168.1.50',fuori:{tipo:2,attivo:true,da:1500,picco:965}});
 switch(r.method+u.pathname){
 case'GET/':case'GET/wifi':s.writeHead(200,{'content-type':'text/html; charset=utf-8'});return s.end(h[u.pathname=='/'?0:1]);
 case'GET/api/stato':return j(stato());
 case'GET/api/storico':return j(fs.readFileSync(q(process.env.NUOVO?'nuovo'+g+'.json':'storico'+g+'.json'),'utf8'));
 case'GET/api/avvisi':return j(fs.readFileSync(q('avvisi'+g+'.json'),'utf8'));
 case'POST/api/impostazioni':{const n=k=>+p.get(k).replace(',','.');if(!(n('max')-n('min')>=.5))return j({errore:'La massima deve superare la minima di almeno 0,5 gradi.'},400);st={min:n('min'),max:n('max'),ritardo:n('ritardo')};return j(stato())}
 case'GET/api/reti':return j(scan++%2?{reti:[['Vicino',-82,1],['Casa <b>',-50,1],['Casa <b>',-60,1]]}:{attendi:true});
 case'POST/api/wifi':ssid=p.get('ssid');wifi='provo';setTimeout(()=>wifi=p.get('pass')=='giusta123'?'collegato':'fallito',2500);return j({});
 case'GET/api/wifi':return j({stato:wifi,rete:ssid,ip:'192.168.1.50',nome:'frigo'});
 }j({},404)})}).listen(8123,'127.0.0.1');
