// Storico delle temperature e degli avvisi nella memoria interna (LittleFS).
// Un file al mese (/s/AAAAMM), un campione da 10 byte ogni 5 minuti: circa 1 MB l'anno.
#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <time.h>
#include "allarmi.h"

struct __attribute__((packed)) Campione {
  uint32_t t;
  int16_t media, minima, massima;
};
static_assert(sizeof(Campione) == 10, "formato campione");

namespace archivio {

const char *F_EVENTI = "/eventi.bin";
const char *F_ATTIVO = "/attivo.bin";
const int MESI_CONSERVATI = 13;  // oltre al mese in corso
const size_t MAX_EVENTI = 3000;
const int MAX_PUNTI = 480;

int meseDi(uint32_t t) {
  time_t x = t;
  struct tm g;
  gmtime_r(&x, &g);
  return (g.tm_year + 1900) * 12 + g.tm_mon;
}

String fileMese(int m) {
  char b[32];
  snprintf(b, sizeof b, "/s/%04d%02d", m / 12, m % 12 + 1);
  return b;
}

// Primo e ultimo mese presenti; false se non c'e' ancora nulla.
bool estremi(int &primo, int &ultimo) {
  primo = INT_MAX;
  ultimo = -1;
  File d = LittleFS.open("/s");
  if (!d) return false;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    int n = atoi(f.name());
    int m = n / 100 * 12 + n % 100 - 1;
    if (n < 202001) continue;
    primo = min(primo, m);
    ultimo = max(ultimo, m);
  }
  return ultimo >= 0;
}

void pulisci(int meseOra) {
  int a, b;
  while (estremi(a, b) && a < b &&
         (a < meseOra - MESI_CONSERVATI || LittleFS.usedBytes() > LittleFS.totalBytes() / 100 * 88)) {
    if (!LittleFS.remove(fileMese(a))) break;
  }
}

bool begin() {
  if (!LittleFS.begin(true)) return false;
  if (!LittleFS.exists("/s")) LittleFS.mkdir("/s");
  return true;
}

bool salvaCampioni(const Campione *c, int n) {
  int mese = -1;
  bool ok = true;
  File f;
  for (int i = 0; i < n; i++) {
    int m = meseDi(c[i].t);
    if (m != mese) {
      if (f) f.close();
      String nome = fileMese(m);
      if (!LittleFS.exists(nome)) pulisci(m);
      f = LittleFS.open(nome, "a");
      if (!f) return false;
      mese = m;
      // Riallinea il file se una scrittura precedente era rimasta a meta'.
      for (size_t r = f.size() % sizeof(Campione); r && r < sizeof(Campione); r++) f.write((uint8_t)0);
    }
    ok &= f.write((const uint8_t *)&c[i], sizeof(Campione)) == sizeof(Campione);
  }
  if (f) f.close();
  return ok;
}

uint32_t ultimoCampione() {
  int a, b;
  if (!estremi(a, b)) return 0;
  File f = LittleFS.open(fileMese(b));
  size_t n = f ? f.size() / sizeof(Campione) : 0;
  Campione c;
  if (!n || !f.seek((n - 1) * sizeof c) || f.read((uint8_t *)&c, sizeof c) != sizeof c) return 0;
  return c.t;
}

uint32_t primoCampione() {
  int a, b;
  if (!estremi(a, b)) return 0;
  File f = LittleFS.open(fileMese(a));
  Campione c;
  if (!f || f.read((uint8_t *)&c, sizeof c) != sizeof c) return 0;
  return c.t;
}

bool salvaEvento(const Evento &e) {
  File f = LittleFS.open(F_EVENTI, "a");
  if (!f) return false;
  bool ok = f.write((const uint8_t *)&e, sizeof e) == sizeof e;
  size_t n = f.size() / sizeof e;
  f.close();
  if (n > MAX_EVENTI) {  // tiene i 2000 piu' recenti
    File da = LittleFS.open(F_EVENTI), a = LittleFS.open("/eventi.tmp", "w");
    if (da && a) {
      da.seek((n - 2000) * sizeof e);
      Evento x;
      bool copia = true;
      while (da.read((uint8_t *)&x, sizeof x) == sizeof x) copia &= a.write((uint8_t *)&x, sizeof x) == sizeof x;
      da.close();
      a.close();
      if (copia) LittleFS.rename("/eventi.tmp", F_EVENTI);
    }
  }
  return ok;
}

// L'avviso in corso viene salvato a parte, per non perderlo se manca la corrente.
void salvaAttivo(const Evento &e) {
  File f = LittleFS.open(F_ATTIVO, "w");
  if (f) f.write((const uint8_t *)&e, sizeof e);
}
void cancellaAttivo() {
  if (LittleFS.exists(F_ATTIVO)) LittleFS.remove(F_ATTIVO);
}
void recuperaAttivo() {
  if (!LittleFS.exists(F_ATTIVO)) return;
  Evento e;
  File f = LittleFS.open(F_ATTIVO);
  bool ok = f && f.read((uint8_t *)&e, sizeof e) == sizeof e;
  f.close();
  if (ok) {
    e.interrotto = 1;
    salvaEvento(e);
  }
  LittleFS.remove(F_ATTIVO);
}

// Storico ridotto a massimo MAX_PUNTI intervalli, con media, minimo e massimo di ognuno.
String jsonStorico(uint32_t da, uint32_t a) {
  struct Gruppo {
    int32_t somma;
    uint16_t n;
    int16_t mn, mx;
  };
  static Gruppo g[MAX_PUNTI + 1];
  memset(g, 0, sizeof g);
  uint32_t passo = ((a - da) / MAX_PUNTI + 299) / 300 * 300;
  if (passo < 300) passo = 300;

  int64_t somma = 0;
  uint32_t tot = 0;
  int16_t mn = INT16_MAX, mx = INT16_MIN;
  static Campione buf[400];
  int primo, ultimo;
  if (estremi(primo, ultimo)) {
    for (int m = max(primo, meseDi(da)); m <= min(ultimo, meseDi(a)); m++) {
      String nome = fileMese(m);
      if (!LittleFS.exists(nome)) continue;
      File f = LittleFS.open(nome);
      size_t letti;
      while (f && (letti = f.read((uint8_t *)buf, sizeof buf) / sizeof(Campione)) > 0) {
        for (size_t i = 0; i < letti; i++) {
          const Campione &c = buf[i];
          if (c.t < da || c.t > a) continue;
          uint32_t k = (c.t - da) / passo;
          if (k > (uint32_t)MAX_PUNTI) continue;
          Gruppo &x = g[k];
          if (!x.n || c.minima < x.mn) x.mn = c.minima;
          if (!x.n || c.massima > x.mx) x.mx = c.massima;
          x.somma += c.media;
          x.n++;
          somma += c.media;
          tot++;
          mn = min(mn, (int16_t)c.minima);
          mx = max(mx, (int16_t)c.massima);
        }
        yield();
      }
    }
  }

  String s;
  s.reserve(14000);
  s += "{\"da\":" + String(da) + ",\"a\":" + String(a) + ",\"passo\":" + String(passo) + ",\"primo\":" + String(primoCampione());
  if (tot) s += ",\"media\":" + String((int)(somma / (int64_t)tot)) + ",\"min\":" + String(mn) + ",\"max\":" + String(mx);
  s += ",\"p\":[";
  bool primoP = true;
  for (int i = 0; i <= MAX_PUNTI; i++) {
    if (!g[i].n) continue;
    char b[48];
    snprintf(b, sizeof b, "%s[%d,%d,%d,%d]", primoP ? "" : ",", i, (int)(g[i].somma / g[i].n), g[i].mn, g[i].mx);
    s += b;
    primoP = false;
  }
  return s + "]}";
}

// Avvisi nel periodo, dal piu' recente (al massimo 300 in elenco, ma il totale li conta tutti).
String jsonEventi(uint32_t da, uint32_t a) {
  String s;
  s.reserve(20000);
  s += "{\"e\":[";
  uint32_t tot = 0, fuori = 0;
  File f;
  if (LittleFS.exists(F_EVENTI)) f = LittleFS.open(F_EVENTI);
  static Evento buf[64];
  int resto = f ? f.size() / sizeof(Evento) : 0;
  while (resto > 0) {
    int n = min(resto, 64);
    resto -= n;
    if (!f.seek(resto * sizeof(Evento)) || f.read((uint8_t *)buf, n * sizeof(Evento)) != n * sizeof(Evento)) break;
    for (int i = n - 1; i >= 0; i--) {
      const Evento &e = buf[i];
      if (e.fine < da || e.inizio > a) continue;
      if (e.tipo == CALDO || e.tipo == FREDDO) fuori += min(e.fine, a) - max(e.inizio, da);
      if (tot++ >= 300) continue;
      char b[96];
      snprintf(b, sizeof b, "%s[%u,%u,%u,%d,%d,%d,%u]", tot > 1 ? "," : "", e.tipo, (unsigned)e.inizio,
               (unsigned)e.fine, e.picco, e.limMin, e.limMax, e.interrotto);
      s += b;
    }
  }
  return s + "],\"tot\":" + String(tot) + ",\"fuori\":" + String(fuori) + "}";
}

}  // namespace archivio
