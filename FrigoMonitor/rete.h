// Wi-Fi: configurazione da telefono, riconnessione automatica e rete di emergenza.
#pragma once
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>

uint32_t mono();  // secondi dall'accensione

namespace rete {

DNSServer dns;
String ssid, pass;            // rete salvata
String nuovaSsid, nuovaPass;  // rete in prova, salvata solo se funziona
const char *nomeHost, *apNome, *apPass;
bool apAcceso = false, provando = false, eraConnesso = false, fallito = false;
uint32_t inizioProva = 0, prossima = 0, connessoDa = 0, persaDa = 0, apFino = 0;

bool connesso() { return WiFi.status() == WL_CONNECTED; }

void accendiAP() {
  if (apAcceso) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apNome, apPass);
  dns.start(53, "*", WiFi.softAPIP());
  apAcceso = true;
  Serial.printf("Rete di configurazione: %s  password: %s  http://%s\n", apNome, apPass,
                WiFi.softAPIP().toString().c_str());
}

void spegniAP() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apAcceso = false;
}

void prova(const String &s, const String &p) {
  WiFi.scanDelete();
  WiFi.disconnect();
  WiFi.begin(s.c_str(), p.length() ? p.c_str() : nullptr);
  provando = true;
  inizioProva = mono();
}

void begin(const char *host, const char *ap, const char *apPw) {
  nomeHost = host;
  apNome = ap;
  apPass = apPw;
  Preferences pr;
  pr.begin("frigo");
  ssid = pr.getString("ssid", "");
  pass = pr.getString("pass", "");
  pr.end();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setHostname(nomeHost);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (ssid.length()) prova(ssid, pass);
  else accendiAP();
}

void configura(const String &s, const String &p) {
  nuovaSsid = s;
  nuovaPass = p;
  apFino = 0;
  fallito = false;
  eraConnesso = false;
  accendiAP();  // resta raggiungibile anche se la nuova password e' sbagliata
  prova(s, p);
}

// Riapre la rete di configurazione per 10 minuti, senza cancellare quella salvata.
void riapriSetup() {
  apFino = mono() + 600;
  accendiAP();
}

void loop() {
  uint32_t ora = mono();
  if (apAcceso) dns.processNextRequest();

  // Subito dopo un cambio rete lo stato puo' essere ancora quello vecchio: si aspetta e si controlla l'SSID.
  if (connesso() && (!nuovaSsid.length() || (ora - inizioProva >= 3 && WiFi.SSID() == nuovaSsid))) {
    if (!eraConnesso) {
      eraConnesso = true;
      provando = false;
      connessoDa = ora;
      if (nuovaSsid.length()) {
        ssid = nuovaSsid;
        pass = nuovaPass;
        Preferences pr;
        pr.begin("frigo");
        pr.putString("ssid", ssid);
        pr.putString("pass", pass);
        pr.end();
        nuovaSsid = nuovaPass = "";
      }
      MDNS.end();
      if (MDNS.begin(nomeHost)) MDNS.addService("http", "tcp", 80);
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      Serial.printf("Connesso a %s: http://%s.local oppure http://%s\n", ssid.c_str(), nomeHost,
                    WiFi.localIP().toString().c_str());
    }
    // Lascia il tempo di leggere l'indirizzo sul telefono, poi spegne la rete di configurazione.
    if (apAcceso && ora - connessoDa > 90 && ora >= apFino) spegniAP();
    return;
  }

  if (eraConnesso) {
    eraConnesso = false;
    persaDa = ora;
    prossima = ora;
  }
  if (provando && ora - inizioProva > 20) {
    provando = false;
    WiFi.disconnect();
    if (nuovaSsid.length()) {
      fallito = true;
      nuovaSsid = nuovaPass = "";
    }
    // Con un telefono collegato riprova di rado, perche' ogni tentativo disturba la connessione.
    prossima = ora + (apAcceso && WiFi.softAPgetStationNum() ? 300 : 30);
  }
  if (!provando && ssid.length() && ora >= prossima && WiFi.scanComplete() != WIFI_SCAN_RUNNING) prova(ssid, pass);
  if (!apAcceso && (!ssid.length() || ora - persaDa > 180)) accendiAP();
}

const char *stato() {
  if (nuovaSsid.length()) return "provo";
  if (connesso()) return "collegato";
  if (fallito) return "fallito";
  return provando ? "provo" : "scollegato";
}

}  // namespace rete
