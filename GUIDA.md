# Termometro da frigorifero: montaggio e uso

## 1. Collegare il sensore

Fai i collegamenti con l'ESP32 **scollegato dall'USB**.

| DS18B20 | Colore tipico | Pin ESP32 (scritta sulla scheda) |
|---|---|---|
| VCC / VDD | rosso | **3V3** |
| GND | nero | **GND** |
| DATA / DQ | giallo (a volte bianco o blu) | **GPIO 4** (`D4`, `G4`, `IO4` o `4`) |

Metti una **resistenza da 4,7 kΩ tra DATA e 3V3** (fasce giallo-viola-rosso, oppure giallo-viola-nero-marrone):

```
3V3  ----+------------ VCC  (rosso)
         |
       4,7 kΩ
         |
GPIO4 ---+------------ DATA (giallo)

GND  ----------------- GND  (nero)
```

- Se il sensore è su un modulino con 3 pin, la resistenza di solito c'è già.
- Se è il componente nero a 3 piedini, guardando il lato piatto con i piedini in basso l'ordine è: GND, DATA, VCC.
- Non usare il pin 5V / VIN: il segnale danneggerebbe l'ESP32.
- I colori non sono uno standard: controlla la descrizione del tuo sensore. Se scalda subito, scollega: VCC e GND sono invertiti.

## 2. Caricare il programma

1. Apri `FrigoMonitor/FrigoMonitor.ino` con Arduino IDE. Non servono librerie da installare.
2. Collega l'ESP32 con un cavo USB-C **dati** (alcuni cavi fanno solo ricarica).
3. **Strumenti > Scheda > esp32 > ESP32 Dev Module**.
4. **Strumenti > Porta**: scegli la porta COM che compare quando colleghi la scheda.
5. Premi **Carica** (la freccia).

Se resta su `Connecting...`, tieni premuto il tasto **BOOT** finché il caricamento parte. Se non compare nessuna porta COM, prova un altro cavo, poi installa il driver del chip USB della scheda (CP2102 o CH340, è scritto sul chip vicino al connettore).

## 3. Collegarlo al Wi-Fi

1. Dal telefono collegati alla rete **Frigo-Setup**, password **frigo1234**.
2. La pagina di configurazione si apre da sola. Se non succede, apri `http://192.168.4.1/wifi`.
3. Scegli la tua rete, scrivi la password e premi **Collega**. Deve essere una rete a 2,4 GHz.
4. Annota l'indirizzo mostrato, torna sul tuo Wi-Fi e apri `http://frigo.local` oppure quell'indirizzo.

`frigo.local` non funziona su alcuni telefoni Android: usa l'indirizzo numerico e, se puoi, rendilo fisso dal router.

**Cambiare rete:** usa il link in fondo alla pagina, oppure tieni premuto **BOOT** per 5 secondi con l'ESP32 acceso: `Frigo-Setup` riappare per 10 minuti, senza cancellare la rete salvata. Se il Wi-Fi manca per più di 3 minuti, `Frigo-Setup` ricompare da sola.

## 4. Posizionarlo

- L'ESP32 va **fuori** dal frigo. Dentro entra solo il cavo del sensore, dal lato cerniere della guarnizione.
- Tieni la sonda al centro, lontana dalle pareti e dalla ventola.
- Per misurare la temperatura dei cibi e non quella dell'aria, immergi la sonda impermeabile in un bicchiere d'acqua.
- Alimentalo con un caricatore USB da 5 V sempre acceso.

## 5. Come si comporta

- Misura ogni 10 secondi e salva media, minima e massima ogni 5 minuti. Conserva almeno gli ultimi 13 mesi.
- Un avviso viene registrato se la temperatura resta fuori range oltre il ritardo impostato (all'inizio 10 minuti). La durata conta dal primo momento fuori range.
- L'avviso si chiude quando la temperatura rientra di 0,2 °C, così non si spezza in tanti avvisi se oscilla sul limite.
- In elenco compaiono anche i periodi con il dispositivo spento o il sensore scollegato.
- Dopo un blackout l'ora torna da internet, o dal primo telefono che apre la pagina. Nel frattempo le misure restano in memoria temporanea per circa 24 ore.
- Chiunque sia sulla tua rete Wi-Fi può aprire la pagina e cambiare le impostazioni: non esporla su internet.

## 6. Se qualcosa non va

| Problema | Cosa controllare |
|---|---|
| «Sensore scollegato» | I tre fili, la resistenza da 4,7 kΩ, il pin GPIO 4 |
| Pagina non raggiungibile | Usa l'indirizzo numerico; telefono e ESP32 devono essere sulla stessa rete |
| Non si collega al Wi-Fi | Password, rete a 2,4 GHz, distanza dal router |
| Altro | **Strumenti > Monitor seriale** a 115200 baud: scrive indirizzo ed errori |

## Usare più ESP32

Le schede sono tre. Se ne usi più di una, cambia `NOME` e `RETE_SETUP` all'inizio di `FrigoMonitor.ino` prima di caricare ognuna, per esempio `frigo2` e `Frigo2-Setup`.
