// Logica degli avvisi: nessuna dipendenza da Arduino, cosi' si puo' provare anche su PC.
#pragma once
#include <stdint.h>

enum TipoEvento : uint8_t { NESSUNO = 0, FREDDO = 1, CALDO = 2, SENSORE = 3, SPENTO = 4 };

struct Limiti {
  float minima;
  float massima;
  uint32_t ritardo;  // secondi fuori range prima di registrare l'avviso
};

// Formato salvato in memoria: 16 byte. Temperature in centesimi di grado.
struct Evento {
  uint32_t inizio;
  uint32_t fine;
  int16_t picco;
  int16_t limMin;
  int16_t limMax;
  uint8_t tipo;
  uint8_t interrotto;  // 1 = l'ESP32 si e' spento durante l'avviso
};
static_assert(sizeof(Evento) == 16, "formato evento");

inline int16_t centesimi(float t) { return (int16_t)(t * 100 + (t < 0 ? -0.5f : 0.5f)); }

class Allarme {
 public:
  uint8_t tipo = NESSUNO;
  bool attivo = false;  // true quando ha superato il ritardo
  uint32_t inizio = 0;
  uint32_t ultimo = 0;
  float picco = 0;

  // Da chiamare a ogni lettura. Ritorna true se si e' concluso un avviso, scritto in "e".
  bool aggiorna(uint32_t ora, float t, const Limiti &l, Evento &e) {
    uint8_t fuori = t > l.massima ? CALDO : t < l.minima ? FREDDO : NESSUNO;
    bool concluso = false;

    if (tipo != NESSUNO) {
      // Isteresi: rientra solo se torna dentro di 0,2 gradi, per non spezzare
      // un unico avviso in tanti quando la temperatura oscilla sul limite.
      float h = (l.massima - l.minima) / 4;
      if (h > 0.2f) h = 0.2f;
      bool ancora = tipo == CALDO ? t > l.massima - h : t < l.minima + h;
      if (!ancora) concluso = chiudi(ora, l, e);
    }
    if (tipo == NESSUNO && fuori != NESSUNO) {
      tipo = fuori;
      inizio = ora;
      picco = t;
      attivo = false;
    }
    if (tipo != NESSUNO) {
      if (tipo == CALDO ? t > picco : t < picco) picco = t;
      if (ora - inizio >= l.ritardo) attivo = true;
      ultimo = ora;
    }
    return concluso;
  }

  bool chiudi(uint32_t fine, const Limiti &l, Evento &e) {
    bool registrare = attivo;
    if (registrare) e = evento(fine, l);
    tipo = NESSUNO;
    attivo = false;
    return registrare;
  }

  Evento evento(uint32_t fine, const Limiti &l) const {
    return Evento{inizio, fine, centesimi(picco), centesimi(l.minima), centesimi(l.massima), tipo, 0};
  }
};
