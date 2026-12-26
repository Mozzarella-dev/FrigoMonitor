#include "Arduino.h"
#include "archivio.h"
#include <cmath>
#include <fstream>
int falliti=0;
#define VERIFICA(c) do{bool ok_=(c);printf("%s  %s\n",ok_?"ok  ":"ERR ",#c);if(!ok_)falliti++;}while(0)
int main(){
 Limiti l{2,8,600};
 { // apertura porta: 5 minuti sopra il limite, nessun avviso
  Allarme a;Evento e;int n=0;for(int t=0;t<3600;t+=10)n+=a.aggiorna(t,(t>=1000&&t<1300)?9.f:5.f,l,e);VERIFICA(n==0&&a.tipo==0);}
 { // 30 minuti troppo caldo, picco 11,3
  Allarme a;Evento e{};int n=0;for(int t=0;t<7200;t+=10)n+=a.aggiorna(t,(t>=1000&&t<2800)?(t==2000?11.3f:9.f):5.f,l,e);
  VERIFICA(n==1);VERIFICA(e.tipo==CALDO&&e.inizio==1000&&e.fine==2800&&e.picco==1130&&e.limMax==800);}
 { // troppo freddo, temperature negative
  Allarme a;Evento e{};int n=0;for(int t=0;t<7200;t+=10)n+=a.aggiorna(t,(t>=1000&&t<2800)?-1.5f:5.f,l,e);VERIFICA(n==1&&e.tipo==FREDDO&&e.picco==-150);}
 { // oscilla sul limite: un avviso solo
  Allarme a;Evento e{};int n=0;for(int t=0;t<7200;t+=10)n+=a.aggiorna(t,t>=1000&&t<5000?((t/10)%2?8.1f:7.9f):5.f,l,e);VERIFICA(n==1&&e.fine==5000);}
 { // da caldo a freddo direttamente: due avvisi
  Allarme a;Evento e{};int n=0;for(int t=0;t<9000;t+=10)n+=a.aggiorna(t,t<1000?5.f:t<3000?10.f:t<5000?0.f:5.f,l,e);VERIFICA(n==2);}
 { // esattamente al limite non e' fuori; ritardo zero registra subito
  Allarme a;Evento e{};a.aggiorna(0,8.0f,l,e);VERIFICA(a.tipo==0);Limiti z{2,8,0};a.aggiorna(10,8.1f,z,e);VERIFICA(a.attivo);}

 sf::remove_all("fs");VERIFICA(archivio::begin());VERIFICA(archivio::ultimoCampione()==0);
 VERIFICA(archivio::jsonStorico(1700000000,1700086400).find("\"p\":[]")!=std::string::npos);
 { // primo giorno d'uso: 25 minuti di dati, periodo di un mese
  uint32_t o=(uint32_t)time(nullptr);Campione k[6];for(int i=0;i<6;i++)k[i]={o-1500+i*300-20,(int16_t)(1650+i*9),(int16_t)(1640+i*9),(int16_t)(1665+i*9)};
  archivio::salvaCampioni(k,6);auto s=archivio::jsonStorico(o-30*86400u,o);
  VERIFICA(std::count(s.begin(),s.end(),'[')-1>=1);VERIFICA(s.find("\"primo\":"+std::to_string(k[0].t))!=std::string::npos);
  VERIFICA(s.find("\"da\":"+std::to_string(o-30*86400u))!=std::string::npos);for(int g:{1,7,30,61,91,182,365})std::ofstream("nuovo"+std::to_string(g)+".json")<<archivio::jsonStorico(o-g*86400u,o);
  sf::remove_all("fs");archivio::begin();}
 uint32_t fine=(uint32_t)time(nullptr)/300*300,da=fine-500*86400u;srand(1);
 // 500 giorni: piu' della conservazione, per provare la pulizia. Un campione alla volta costa molto: a blocchi di 288.
 Allarme a;std::vector<Campione> b;size_t usoMax=0;
 for(uint32_t t=da;t<=fine;t+=300){double g=(t-da)/86400.0,o=fmod(g,1);
  float v=4.8f+.5f*sin(g/29)+.7f*sin(o*6.283*9)+(rand()%100-50)/250.f;
  int gi=(int)g;if(gi%23==11&&o>.5&&o<.58)v+=5.5f*sin((o-.5)/.08*3.14);if(gi%61==40&&o>.1&&o<.2)v-=4.5f;
  if(gi==470||gi==471)continue; // buco
  Evento e;if(a.aggiorna(t,v,l,e))archivio::salvaEvento(e);
  int16_t c=centesimi(v);b.push_back({t,c,(int16_t)(c-25),(int16_t)(c+35)});
  if(b.size()==288){if(!archivio::salvaCampioni(b.data(),288))falliti++;b.clear();usoMax=max(usoMax,LittleFS.usedBytes());}}
 archivio::salvaCampioni(b.data(),(int)b.size());
 archivio::salvaEvento(Evento{da+470*86400,da+472*86400,0,0,0,SPENTO,0});
 printf("spazio massimo usato: %zu di %zu\n",usoMax,LittleFS.totalBytes());
 VERIFICA(usoMax<LittleFS.totalBytes()*9/10);
 VERIFICA(archivio::ultimoCampione()==fine);
 int p,u;archivio::estremi(p,u);printf("mesi conservati: %d\n",u-p+1);VERIFICA(u-p==13);
 for(int g:{1,7,30,61,91,182,365}){auto s=archivio::jsonStorico(fine-g*86400u,fine),v=archivio::jsonEventi(fine-g*86400u,fine);
  int n=(int)std::count(s.begin(),s.end(),'[')-1;printf("%d giorni: %d punti, %zu byte\n",g,n,s.size());VERIFICA(n>250&&n<=481);
  std::ofstream("storico"+std::to_string(g)+".json")<<s;std::ofstream("avvisi"+std::to_string(g)+".json")<<v;}
 // avviso in corso recuperato dopo un blackout
 auto conta=[]{return LittleFS.open("/eventi.bin").size()/16;};size_t n0=conta();
 archivio::salvaAttivo(Evento{fine-900,fine-300,950,200,800,CALDO,0});archivio::recuperaAttivo();
 VERIFICA(conta()==n0+1&&!LittleFS.exists("/attivo.bin"));VERIFICA(archivio::jsonEventi(fine-3600,fine).find(",1]")!=std::string::npos);
 // file troncato a meta' record: si riallinea
 {auto f=LittleFS.open(archivio::fileMese(u),"a");f.write((uint8_t)7);f.write((uint8_t)7);f.write((uint8_t)7);}
 Campione c{fine+300,500,480,520};archivio::salvaCampioni(&c,1);VERIFICA(archivio::ultimoCampione()==fine+300);
 // limite del numero di avvisi
 for(int i=0;i<3100;i++)archivio::salvaEvento(Evento{fine,fine+1,0,0,0,CALDO,0});VERIFICA(conta()<=3000&&conta()>=2000);
 // memoria quasi piena: elimina i mesi vecchi invece di bloccarsi
 LittleFS.totale=700000;archivio::pulisci(u);VERIFICA(LittleFS.usedBytes()<=LittleFS.totale/100*88);
 printf(falliti?"FALLITI: %d\n":"TUTTO OK\n",falliti);return falliti;}
