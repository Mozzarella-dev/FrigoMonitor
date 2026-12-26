// Lettura di un singolo DS18B20 (bus 1-Wire), senza librerie esterne. Solo ESP32 classico, GPIO 0-31.
#pragma once
#include <Arduino.h>

class DS18B20 {
 public:
  explicit DS18B20(uint8_t pin) : pin(pin), mask(1UL << pin) {}

  void begin() {
    pinMode(pin, OUTPUT_OPEN_DRAIN | PULLUP);
    alto();
  }

  // Avvia la misura: il risultato e' pronto dopo 750 ms.
  bool avvia() {
    if (!reset()) return false;
    scrivi(0xCC);  // un solo sensore sul bus
    scrivi(0x44);
    return true;
  }

  bool leggi(float &t) {
    if (!reset()) return false;
    scrivi(0xCC);
    scrivi(0xBE);
    uint8_t d[9];
    for (uint8_t &b : d) b = leggiByte();
    if (crc(d, 8) != d[8] || (d[4] & 0x1F) != 0x1F) return false;
    int16_t raw = (int16_t)((d[1] << 8) | d[0]);
    if (raw == 0x0550) return false;  // 85 gradi: valore di accensione, non una misura
    t = raw / 16.0f;
    return t >= -55 && t <= 125;
  }

 private:
  uint8_t pin;
  uint32_t mask;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

  // In sensore.cpp: girano dalla RAM veloce perche' i tempi sono di pochi microsecondi.
  void alto();
  void basso();
  bool livello();
  bool reset();
  void scriviBit(bool b);
  bool leggiBit();

  void scrivi(uint8_t v) {
    for (int i = 0; i < 8; i++, v >>= 1) scriviBit(v & 1);
  }

  uint8_t leggiByte() {
    uint8_t v = 0;
    for (int i = 0; i < 8; i++) v |= leggiBit() << i;
    return v;
  }

  static uint8_t crc(const uint8_t *d, int n) {
    uint8_t c = 0;
    while (n--) {
      uint8_t b = *d++;
      for (int i = 0; i < 8; i++, b >>= 1) {
        bool x = (c ^ b) & 1;
        c >>= 1;
        if (x) c ^= 0x8C;
      }
    }
    return c;
  }
};
