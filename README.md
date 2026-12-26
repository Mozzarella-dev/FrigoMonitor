# FrigoMonitor

Termometro da frigorifero con ESP32 e sensore DS18B20. Storico, avvisi e pagina web stanno tutti sull'ESP32: non servono cloud, server o Home Assistant.

- **Grafico** delle ultime 24 ore, 7 giorni, 1, 2, 3, 6 mesi e 1 anno
- **Avvisi** quando la temperatura esce dal range: inizio, fine, durata e temperatura peggiore
- **Limiti e ritardo** modificabili dalla pagina
- **Wi-Fi** configurabile dal telefono o dal PC
- **Storico** di almeno 13 mesi, una misura ogni 5 minuti, conservato anche senza corrente

## Cosa serve

- ESP32 classico (ESP-WROOM-32) con 4 MB di flash
- Sensore DS18B20 e resistenza da 4,7 kΩ (di solito già presente sui modulini)
- Arduino IDE con il supporto "esp32 by Espressif" (provato con la 3.3.13). Nessun'altra libreria.

| DS18B20 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DATA | GPIO 4 |

## Per iniziare

1. Apri `FrigoMonitor/FrigoMonitor.ino` in Arduino IDE.
2. Scegli la scheda **ESP32 Dev Module** e premi **Carica**.
3. Collegati alla rete `Frigo-Setup` (password `frigo1234`) e apri `http://192.168.4.1/wifi`.

Collegamenti, uso e soluzione dei problemi sono nella [guida](GUIDA.md).

La password di `Frigo-Setup` è pubblica: cambiala in `FrigoMonitor.ino` prima di caricare. La pagina web non ha password, quindi non esporla su internet.

## Cartelle

| Cartella | Contenuto |
|---|---|
| `FrigoMonitor/` | Firmware e pagina web |
| `Custodia/` | Custodia da stampare in 3D (OpenSCAD e STL) |
| `test/` | Prove di avvisi e storico su PC Windows (`prova.bat`, con Visual Studio Build Tools 2019) e finto ESP32 per provare la pagina (`node server.js`, dopo `prova.bat`) |

## Custodia: autore e licenza

La custodia deriva da [ESP32 Case DevKit V1 (Elegoo) – Snap Fit Enclosure](https://makerworld.com/en/models/2975057) di **Slayzzor**, con licenza [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/). Modifiche: vano chiuso di 21 mm sotto la scheda e foro per il cavo della sonda. I file in `Custodia/` mantengono la stessa licenza.

## Limiti

Il DS18B20 ha una precisione di circa ±0,5 °C. Non è uno strumento certificato: per farmaci o vaccini non sostituisce un registratore omologato.
