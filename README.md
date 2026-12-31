# ACT1033 ESP32 LED Bridge

![Icona ACT1033 ESP32 LED Bridge](docs/icona-pannello-led.svg)

Firmware ESP32-S3 che rende autonomo un pannello LED Bluetooth **B.K. Light ACT1033 64x16** (protocollo iPixel Color): il modulo si collega al Wi-Fi di casa, parla Bluetooth con il pannello e mostra a rotazione data e ora in italiano, meteo, temperatura e umidita di casa da un termometro Govee H5075 e treni in partenza. Niente telefono acceso, niente app aperta.

> English summary: ESP32-S3 bridge firmware for the B.K. Light ACT1033 64x16 iPixel BLE LED panel. Autonomous rotation with Italian clock, weather, Govee H5075 home temperature/humidity and train departures, local web UI, OTA updates, timers, and experimental Google Home Matter support. Protocol reverse-engineering notes are in [docs/PROTOCOLLO-IPIXEL.md](docs/PROTOCOLLO-IPIXEL.md).

## Funzioni

- Rotazione autonoma: data/ora italiana, meteo Open-Meteo, casa Govee, treni RFI in entrambe le direzioni con binario e ritardo
- Batteria termometro mostrata solo al 10% o sotto
- Timer pannello e fasce treni: 4 regole ciascuno, giorni, orari, festivi italiani
- Interfaccia web locale responsive: sidebar su PC, burger su mobile/tablet, barra Salva, installazione web app/scorciatoia Home
- Aggiornamento OTA con percentuale, fasi e conto alla rovescia riavvio
- Google Home via Matter (sperimentale): accensione, luminosita, temperatura/umidita casa, interruttori Treni, Pausa, Notte
- Ricerca reti Wi-Fi con scelta da elenco, fino a 5 reti note, access point di configurazione `PannelloLED-Setup`
- Bottone **Ruota pannello 180°** in Controlli: ruota tutte le schermate se il pannello viene girato per spostare la presa USB, scelta salvata sul modulo, anteprima Stato ribaltata. Nessun sensore automatico: ACT1033 e scheda Freenove ESP32-S3 usata non hanno accelerometro/giroscopio documentati; possibile futuro sensore esterno di inclinazione fissato al pannello
- Accesso web protetto da password: primo accesso imposta la password, sessione cookie HttpOnly SameSite 7 giorni, logout, uscita da tutti i dispositivi, cambio password, blocco temporaneo dopo tentativi errati

## Hardware

- Pannello B.K. Light ACT1033 64x16, Bluetooth LE, alimentazione 5V/2A: [pannello luminoso a LED Briloner da Action](https://www.action.com/it-it/p/3226274/pannello-luminoso-a-led-briloner/)
- Modulo ESP32 usato in questo progetto, Freenove ESP32-S3-WROOM-1, 16 MB flash, 8 MB PSRAM, doppio USB-C: [modulo ESP32 su Amazon](https://amzn.eu/d/0eTKMVtB)
- Opzionale: termometro Govee H5075 usato in questo progetto, letto passivamente dagli annunci Bluetooth: [termometro Govee H5075 su Amazon](https://amzn.eu/d/0j5riQyt)

Il pannello accetta una sola connessione Bluetooth: chiudi l'app ufficiale e altre app pannello mentre il modulo e collegato.

## Compilazione

Serve PlatformIO.

```bash
pio run -e freenove_esp32s3_n16r8            # firmware normale
pio run -e freenove_esp32s3_n16r8_matter     # firmware con Google Home Matter
```

La prima installazione si fa via USB; gli aggiornamenti successivi via OTA dalla pagina `/update` del modulo.

## Configurazione

1. Alimenta modulo e pannello vicini.
2. Collegati alla rete `PannelloLED-Setup` e apri `http://192.168.4.1`.
3. Scegli la rete Wi-Fi di casa dall'elenco e salva.
4. Ricollegati al Wi-Fi di casa e apri `http://pannelloled.local`.
5. Al primo accesso crea subito la password del modulo (almeno 8 caratteri): protegge pagina, API, comandi, automazioni, rete, aggiornamenti OTA e codice Matter. Solo manifest e icona restano pubblici.

Meteo e stazione treni di default sono un esempio italiano configurato nel codice: adatta coordinate e stazione in `src/main.cpp` alla tua citta.

## Sicurezza e recupero password

La password non e mai salvata in chiaro: in NVS restano solo sale casuale e hash SHA-256 iterato. La sessione usa cookie HttpOnly SameSite=Strict con scadenza 7 giorni; il riavvio del modulo invalida le sessioni. Cambio password e uscita da tutti i dispositivi sono in Sistema, Sicurezza. Dopo 5 tentativi errati l'accesso si blocca temporaneamente con attesa crescente.

La pagina locale resta HTTP sulla rete di casa, non HTTPS: la password ferma chi e sulla rete ma non ha le credenziali, non cifra il traffico. Non esporre il modulo su Internet.

Se dimentichi la password, recupero fisico con tre accensioni rapide:

1. Spegni il modulo.
2. Accendilo, conta circa 5 secondi, spegnilo.
3. Accendilo di nuovo, conta circa 5 secondi, spegnilo.
4. Accendilo la terza volta e lascialo acceso.
5. Apri la pagina del modulo e imposta una nuova password al primo accesso.

Il recupero cancella solo password e sessioni: Wi-Fi, impostazioni, automazioni e abbinamento Matter restano. Se durante la sequenza il modulo resta acceso piu di 20 secondi, il contatore si azzera e devi ricominciare. I riavvii software (OTA, cambio rete, pulsante riavvia) non contano. Chi ha accesso fisico al modulo puo fare questo recupero: e voluto, come il pulsante reset di un router.

## Google Home (Matter, sperimentale)

Il firmware Matter usa VID di test `0xFFF1` e PID `0x8000`. Per abbinarlo serve un progetto di test nella Google Home Developer Console con gli stessi VID/PID e un hub Matter Google, per esempio Nest Hub. Il codice di abbinamento compare nella pagina Sistema del modulo. Il primo avvio Matter mette in pausa la connessione al pannello finche l'abbinamento non e completato; poi il modulo si riavvia e la rotazione riparte.

## Protocollo pannello

Tutto cio che abbiamo scoperto sul protocollo iPixel di questo pannello, comandi, GATT, formato immagini e crediti ai progetti della comunita: [docs/PROTOCOLLO-IPIXEL.md](docs/PROTOCOLLO-IPIXEL.md).

## Licenza

Codice di questo progetto: MIT, vedi [LICENSE](LICENSE). Componenti di terze parti: vedi [NOTICE](NOTICE).

Progetto non ufficiale, non affiliato a B.K. Light, iPixel, Google o Govee.
