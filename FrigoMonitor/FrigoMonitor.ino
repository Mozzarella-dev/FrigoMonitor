/*
  FrigoMonitor - termometro da frigorifero con storico e avvisi
  Scheda: ESP32 Dev Module (ESP-WROOM-32)   Sensore: DS18B20
  Non servono librerie aggiuntive, basta il supporto "esp32 by Espressif".
*/
#include <WebServer.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>
#include <sys/time.h>

#include "allarmi.h"
#include "archivio.h"
#include "pagina.h"
#include "rete.h"
#include "sensore.h"

// ---------- Impostazioni che puoi cambiare ----------
const uint8_t PIN_SENSORE = 4;             // filo DATA del DS18B20
const char *NOME = "frigo";                // indirizzo: http://frigo.local (diverso per ogni ESP32)
const char *RETE_SETUP = "Frigo-Setup";    // rete Wi-Fi di configurazione
const char *PASSWORD_SETUP = "frigo1234";  // almeno 8 caratteri
// ----------------------------------------------------

const uint8_t PIN_BOOT = 0;             // tasto BOOT: 5 secondi per riaprire la rete di configurazione
const uint32_t INTERVALLO_LETTURA = 10;  // secondi
const uint32_t INTERVALLO_SALVATAGGIO = 300;

static_assert(PIN_SENSORE < 32, "Usa un GPIO da 0 a 31");

WebServer server(80);
DS18B20 sensore(PIN_SENSORE);
Limiti limiti = {2, 8, 600};
Allarme allarme;

float temperatura = NAN;
bool sensoreOk = false, memoriaOk = false;
int errori = 0;
uint32_t guastoDa = 0;  // prima lettura fallita, secondi dall'accensione

// Finche' non si conosce l'ora, campioni e avvisi restano in RAM con il tempo dall'accensione.
Campione coda[288];
int nCoda = 0;
Evento codaEventi[32];
int nEventi = 0;
bool avvioRegistrato = false;

int64_t sommaT = 0;
int nT = 0;
int16_t minT, maxT;

uint32_t mono() { return esp_timer_get_time() / 1000000; }
bool oraValida() { return time(nullptr) > 1700000000; }
uint32_t epoca(uint32_t m) { return (uint32_t)time(nullptr) - (mono() - m); }

void accodaEvento(const Evento &e) {
  if (nEventi == 32) memmove(codaEventi, codaEventi + 1, sizeof(Evento) * --nEventi);
  codaEventi[nEventi++] = e;
}

void accodaCampione() {
  if (!nT) return;
  if (nCoda == 288) memmove(coda, coda + 1, sizeof(Campione) * --nCoda);
  coda[nCoda++] = Campione{mono(), (int16_t)(sommaT / nT), minT, maxT};
  sommaT = nT = 0;
}

void scriviCode() {
  if (!oraValida() || !memoriaOk) return;
  if (!avvioRegistrato) {
    avvioRegistrato = true;
    uint32_t ultimo = archivio::ultimoCampione(), avvio = epoca(0);
    if (ultimo && avvio > ultimo && avvio - ultimo > 900)
      archivio::salvaEvento(Evento{ultimo, avvio, 0, 0, 0, SPENTO, 0});
  }
  if (nCoda) {
    for (int i = 0; i < nCoda; i++) coda[i].t = epoca(coda[i].t);
    if (!archivio::salvaCampioni(coda, nCoda)) Serial.println("Errore di scrittura dello storico");
    nCoda = 0;
    if (allarme.attivo) salvaAllarmeAttivo();
  }
  for (int i = 0; i < nEventi; i++) {
    Evento e = codaEventi[i];
    e.inizio = epoca(e.inizio);
    e.fine = epoca(e.fine);
    archivio::salvaEvento(e);
  }
  if (nEventi && !allarme.attivo) archivio::cancellaAttivo();
  nEventi = 0;
}

void salvaAllarmeAttivo() {
  if (!oraValida() || !memoriaOk) return;
  Evento e = allarme.evento(epoca(allarme.ultimo), limiti);
  e.inizio = epoca(allarme.inizio);
  archivio::salvaAttivo(e);
}

void letturaRiuscita(float t) {
  uint32_t ora = mono();
  if (guastoDa && errori >= 3) accodaEvento(Evento{guastoDa, ora, 0, 0, 0, SENSORE, 0});
  errori = 0;
  guastoDa = 0;
  sensoreOk = true;
  temperatura = t;

  int16_t c = centesimi(t);
  if (!nT || c < minT) minT = c;
  if (!nT || c > maxT) maxT = c;
  sommaT += c;
  nT++;

  Evento e;
  bool eraAttivo = allarme.attivo;
  if (allarme.aggiorna(ora, t, limiti, e)) accodaEvento(e);
  if (allarme.attivo && !eraAttivo) salvaAllarmeAttivo();
}

void letturaFallita() {
  if (!errori) guastoDa = max(mono(), (uint32_t)1);
  if (errori < 1000) errori++;
  if (errori == 3) {
    sensoreOk = false;
    temperatura = NAN;
    Evento e;
    if (allarme.tipo != NESSUNO && allarme.chiudi(allarme.ultimo, limiti, e)) accodaEvento(e);
    Serial.println("DS18B20 non risponde: controlla i collegamenti e la resistenza da 4,7k");
  }
}

void gestisciSensore() {
  static bool inMisura = false;
  static uint32_t avviata = 0, prossima = 0;
  uint32_t ms = millis();
  if (inMisura) {
    if (ms - avviata < 800) return;
    inMisura = false;
    float t;
    if (sensore.leggi(t)) letturaRiuscita(t);
    else letturaFallita();
  } else if ((int32_t)(ms - prossima) >= 0) {
    prossima = ms + INTERVALLO_LETTURA * 1000;
    avviata = ms;
    if (sensore.avvia()) inMisura = true;
    else letturaFallita();
  }
}

// ---------- Pagine web ----------

String jsonTesto(const String &s) {
  String r = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') r += '\\';
    if ((uint8_t)c >= 32) r += c;
  }
  return r + "\"";
}

void inviaJson(const String &s, int codice = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(codice, "application/json", s);
}

void errore(const char *testo) { inviaJson("{\"errore\":\"" + String(testo) + "\"}", 400); }

// Le modifiche arrivano solo dalle nostre pagine: un altro sito non puo' aggiungere questa intestazione.
bool autorizzata() {
  if (server.header("X-Frigo") == "1") return true;
  server.send(403, "text/plain", "Richiesta non valida");
  return false;
}

bool numero(const char *nome, float &v) {
  String s = server.arg(nome);
  s.trim();
  s.replace(',', '.');
  char *fine;
  v = strtof(s.c_str(), &fine);
  return s.length() && !*fine && isfinite(v);
}

void apiStato() {
  String s = "{\"t\":" + (isnan(temperatura) ? String("null") : String(centesimi(temperatura)));
  s += ",\"min\":" + String(limiti.minima, 1) + ",\"max\":" + String(limiti.massima, 1);
  s += ",\"ritardo\":" + String(limiti.ritardo / 60);
  s += ",\"ora\":" + String(oraValida() ? (uint32_t)time(nullptr) : 0);
  s += ",\"memoria\":" + String(memoriaOk ? "true" : "false");
  s += ",\"acceso\":" + String(mono());
  s += ",\"rete\":" + jsonTesto(rete::connesso() ? WiFi.SSID() : String(""));
  s += ",\"ip\":" + jsonTesto(WiFi.localIP().toString());
  if (allarme.tipo != NESSUNO)
    s += ",\"fuori\":{\"tipo\":" + String(allarme.tipo) + ",\"attivo\":" + String(allarme.attivo ? "true" : "false") +
         ",\"da\":" + String(mono() - allarme.inizio) + ",\"picco\":" + String(centesimi(allarme.picco)) + "}";
  else if (!sensoreOk && errori >= 3)
    s += ",\"fuori\":{\"tipo\":3,\"attivo\":true,\"da\":" + String(mono() - guastoDa) + ",\"picco\":0}";
  inviaJson(s + "}");
}

void periodo(uint32_t &da, uint32_t &a) {
  int giorni = constrain(server.arg("giorni").toInt(), 1L, 366L);
  a = time(nullptr);
  da = a - giorni * 86400UL;
}

void apiStorico() {
  if (!oraValida() || !memoriaOk) return inviaJson("{\"p\":[]}");
  uint32_t da, a;
  periodo(da, a);
  inviaJson(archivio::jsonStorico(da, a));
}

void apiAvvisi() {
  if (!oraValida() || !memoriaOk) return inviaJson("{\"e\":[],\"tot\":0,\"fuori\":0}");
  uint32_t da, a;
  periodo(da, a);
  inviaJson(archivio::jsonEventi(da, a));
}

void apiImpostazioni() {
  if (!autorizzata()) return;
  float mn, mx, r;
  if (!numero("min", mn) || !numero("max", mx) || !numero("ritardo", r)) return errore("Inserisci tre numeri validi.");
  if (mn < -55 || mx > 125 || mx - mn < 0.5f) return errore("La massima deve superare la minima di almeno 0,5 gradi.");
  if (r < 0 || r > 1440) return errore("Il ritardo va da 0 a 1440 minuti.");
  limiti = {mn, mx, (uint32_t)lroundf(r) * 60};
  Preferences p;
  p.begin("frigo");
  p.putFloat("min", limiti.minima);
  p.putFloat("max", limiti.massima);
  p.putUInt("ritardo", limiti.ritardo);
  p.end();
  apiStato();
}

// Senza internet l'ora arriva dal telefono o dal PC che apre la pagina.
void apiOra() {
  if (!autorizzata()) return;
  uint32_t t = strtoul(server.arg("t").c_str(), nullptr, 10);
  if (!oraValida() && t > 1700000000UL) {
    timeval tv = {(time_t)t, 0};
    settimeofday(&tv, nullptr);
  }
  inviaJson("{}");
}

void apiReti() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) {
    if (!rete::provando) WiFi.scanNetworks(true);
    n = WIFI_SCAN_RUNNING;
  }
  if (n < 0) return inviaJson("{\"attendi\":true}");
  String s = "{\"reti\":[";
  for (int i = 0; i < n; i++)
    s += String(i ? "," : "") + "[" + jsonTesto(WiFi.SSID(i)) + "," + WiFi.RSSI(i) + "," +
         (WiFi.encryptionType(i) != WIFI_AUTH_OPEN) + "]";
  WiFi.scanDelete();
  inviaJson(s + "]}");
}

void apiWifiStato() {
  inviaJson("{\"stato\":\"" + String(rete::stato()) + "\",\"rete\":" + jsonTesto(WiFi.SSID()) + ",\"ip\":\"" +
            WiFi.localIP().toString() + "\",\"nome\":\"" + NOME + "\"}");
}

void apiWifiSalva() {
  if (!autorizzata()) return;
  String s = server.arg("ssid"), p = server.arg("pass");
  if (!s.length() || s.length() > 32) return errore("Scegli una rete.");
  if (p.length() && (p.length() < 8 || p.length() > 63)) return errore("La password deve avere da 8 a 63 caratteri.");
  inviaJson("{}");
  delay(300);  // la risposta deve partire prima che il Wi-Fi cambi canale
  rete::configura(s, p);
}

bool daReteSetup() { return rete::apAcceso && server.client().localIP() == WiFi.softAPIP(); }

void paginaPrincipale() {
  // Il telefono apre da solo la pagina di configurazione appena si collega a Frigo-Setup.
  if (daReteSetup() && (!rete::ssid.length() || server.hostHeader() != WiFi.softAPIP().toString())) {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/wifi");
    return server.send(302, "text/plain", "");
  }
  server.send_P(200, "text/html; charset=utf-8", PAGINA);
}

void nonTrovata() {
  if (daReteSetup()) return paginaPrincipale();
  server.send(404, "text/plain", "Pagina non trovata");
}

void gestisciTasto() {
  // La linea BOOT e' comandata anche dalla porta USB del PC, quindi qui non si cancella mai nulla.
  static uint32_t premutoDa = 0;
  static bool fatto = false;
  if (digitalRead(PIN_BOOT) == HIGH) {
    premutoDa = 0;
    fatto = false;
    return;
  }
  if (!premutoDa) premutoDa = millis() | 1;
  if (!fatto && millis() - premutoDa > 5000) {
    fatto = true;
    rete::riapriSetup();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nFrigoMonitor");
  pinMode(PIN_BOOT, INPUT_PULLUP);
  sensore.begin();

  Preferences p;
  p.begin("frigo");
  limiti.minima = p.getFloat("min", 2);
  limiti.massima = p.getFloat("max", 8);
  limiti.ritardo = p.getUInt("ritardo", 600);
  p.end();

  memoriaOk = archivio::begin();  // la prima volta formatta la memoria: puo' volerci un po'
  if (memoriaOk) archivio::recuperaAttivo();
  else Serial.println("Memoria interna non disponibile: lo storico non verra' salvato");

  rete::begin(NOME, RETE_SETUP, PASSWORD_SETUP);

  static const char *intestazioni[] = {"X-Frigo"};
  server.collectHeaders(intestazioni, 1);
  server.on("/", HTTP_GET, paginaPrincipale);
  server.on("/wifi", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", PAGINA_WIFI); });
  server.on("/api/stato", HTTP_GET, apiStato);
  server.on("/api/storico", HTTP_GET, apiStorico);
  server.on("/api/avvisi", HTTP_GET, apiAvvisi);
  server.on("/api/impostazioni", HTTP_POST, apiImpostazioni);
  server.on("/api/ora", HTTP_POST, apiOra);
  server.on("/api/reti", HTTP_GET, apiReti);
  server.on("/api/wifi", HTTP_GET, apiWifiStato);
  server.on("/api/wifi", HTTP_POST, apiWifiSalva);
  server.onNotFound(nonTrovata);
  server.begin();

  // Se il programma si blocca per 60 secondi l'ESP32 si riavvia da solo.
  esp_task_wdt_config_t wdt = {.timeout_ms = 60000, .idle_core_mask = 0, .trigger_panic = true};
  esp_task_wdt_reconfigure(&wdt);
  enableLoopWDT();
}

void loop() {
  static uint32_t prossimoSalvataggio = 60;  // il primo punto arriva dopo un minuto
  gestisciSensore();
  rete::loop();
  server.handleClient();
  gestisciTasto();
  if (mono() >= prossimoSalvataggio) {
    prossimoSalvataggio += INTERVALLO_SALVATAGGIO;
    accodaCampione();
  }
  if (nCoda || nEventi) scriviCode();
  delay(2);
}
