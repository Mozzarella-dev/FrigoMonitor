// Impulsi del bus 1-Wire.
#include "sensore.h"
#include "soc/gpio_reg.h"

void IRAM_ATTR DS18B20::alto() { REG_WRITE(GPIO_OUT_W1TS_REG, mask); }
void IRAM_ATTR DS18B20::basso() { REG_WRITE(GPIO_OUT_W1TC_REG, mask); }
bool IRAM_ATTR DS18B20::livello() { return REG_READ(GPIO_IN_REG) & mask; }

bool IRAM_ATTR DS18B20::reset() {
  basso();
  delayMicroseconds(500);
  portENTER_CRITICAL(&mux);
  alto();
  delayMicroseconds(70);
  bool presente = !livello();
  portEXIT_CRITICAL(&mux);
  delayMicroseconds(430);
  return presente && livello();  // se resta basso il filo e' in corto
}

void IRAM_ATTR DS18B20::scriviBit(bool b) {
  portENTER_CRITICAL(&mux);
  basso();
  delayMicroseconds(b ? 6 : 65);
  alto();
  delayMicroseconds(b ? 64 : 10);
  portEXIT_CRITICAL(&mux);
}

bool IRAM_ATTR DS18B20::leggiBit() {
  portENTER_CRITICAL(&mux);
  basso();
  delayMicroseconds(3);
  alto();
  delayMicroseconds(9);
  bool b = livello();
  portEXIT_CRITICAL(&mux);
  delayMicroseconds(55);
  return b;
}
