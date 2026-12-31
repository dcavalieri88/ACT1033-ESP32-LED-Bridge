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

Meteo e stazione treni di default sono un esempio italiano configurato nel codice: adatta coordinate e stazione in `src/main.cpp` alla tua citta.

## Google Home (Matter, sperimentale)

Il firmware Matter usa VID di test `0xFFF1` e PID `0x8000`. Per abbinarlo serve un progetto di test nella Google Home Developer Console con gli stessi VID/PID e un hub Matter Google, per esempio Nest Hub. Il codice di abbinamento compare nella pagina Sistema del modulo. Il primo avvio Matter mette in pausa la connessione al pannello finche l'abbinamento non e completato; poi il modulo si riavvia e la rotazione riparte.

## Protocollo pannello

Tutto cio che abbiamo scoperto sul protocollo iPixel di questo pannello, comandi, GATT, formato immagini e crediti ai progetti della comunita: [docs/PROTOCOLLO-IPIXEL.md](docs/PROTOCOLLO-IPIXEL.md).

## Licenza

Codice di questo progetto: MIT, vedi [LICENSE](LICENSE). Componenti di terze parti: vedi [NOTICE](NOTICE).

Progetto non ufficiale, non affiliato a B.K. Light, iPixel, Google o Govee.
