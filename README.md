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

> **Stato:** integrazione sperimentale, compilata e preparata per la prova, ma **non ancora confermata su hardware reale con un hub Google**. Finche un abbinamento completo non viene verificato sul campo, considerala una funzione da provare con cautela e tieni pronto un firmware precedente per il rollback.

Il firmware Matter espone il pannello come luce regolabile e aggiunge sensori di temperatura e umidita di casa, piu tre interruttori: **Treni sul pannello**, **Pausa pannello** e **Notte pannello**. Google Home non riceve un display di testo libero: i comandi vocali possono accendere, spegnere, regolare e attivare queste funzioni predefinite, non dettare frasi arbitrarie da mostrare sul pannello.

### Cosa serve

1. Il firmware compilato con l'ambiente Matter `freenove_esp32s3_n16r8_matter`.
2. Un hub Google compatibile con Matter sulla rete Wi-Fi di casa, per esempio un Nest Hub.
3. La stessa rete domestica per hub, telefono e modulo ESP32. Il modulo usa il Wi-Fi a 2,4 GHz.
4. Un account Google per la Developer Console e per l'app Google Home. Deve essere lo stesso account in entrambi i passaggi.
5. La password del modulo gia impostata, oppure da impostare subito al primo accesso dopo l'installazione.

### 1. Crea il progetto di test nella Developer Console

Il firmware usa identificativi di test Matter: Vendor ID `0xFFF1` e Product ID `0x8000`. Google Home accetta questo dispositivo di prova solo se nella Developer Console esiste un'integrazione con gli stessi valori.

1. Apri la [Google Home Developer Console](https://console.home.google.com/) con l'account Google che userai anche nell'app Google Home.
2. Crea un nuovo progetto e dagli un nome riconoscibile, per esempio `pannello-led-casa`.
3. Nel progetto crea una nuova integrazione Matter.
4. Come nome prodotto usa un nome chiaro, per esempio `Pannello LED Bridge`.
5. Come tipo di dispositivo scegli **Light**.
6. Inserisci Vendor ID `0xFFF1` e Product ID `0x8000`, esattamente come nel firmware.
7. Se la console chiede immagini del prodotto, lascia le immagini generiche proposte. Non servono loghi o foto reali per la prova domestica.
8. Se chiede il nome del pacchetto Android, lascialo vuoto quando il campo e facoltativo.
9. Completa le istruzioni di configurazione con risposte coerenti con questo hardware: rete Wi-Fi a 2,4 GHz se richiesta, nessuna luce che lampeggia per segnalare la configurazione e nessun reset tramite accensioni ripetute. Il recupero password con tre accensioni riguarda solo la pagina locale e non e il reset Matter.
10. Salva l'integrazione.
11. Fermati dopo il salvataggio. **Non premere Next: Test**, non avviare certificazione, pubblicazione o procedure a pagamento. Per l'uso personale di prova basta il progetto salvato.
12. Non riutilizzare la stessa coppia VID/PID di test per altri progetti Matter personali diversi: Google puo confondere le integrazioni. Questo progetto deve restare dedicato a questo bridge.

### 2. Installa il firmware Matter sul modulo

1. Compila la variante Matter:

   ```bash
   pio run -e freenove_esp32s3_n16r8_matter
   ```

2. Se il modulo ha gia un firmware del progetto, carica il file OTA Matter dalla pagina `/update` del modulo. Per la prima installazione usa invece la procedura USB prevista dal progetto.
3. Attendi la fine del caricamento, l'installazione e il conto alla rovescia del riavvio. Non togliere alimentazione durante l'aggiornamento.
4. Dopo il riavvio apri la pagina locale del modulo. Se e il primo accesso, imposta subito la password personale del modulo. Se la password esiste gia, accedi normalmente.
5. Controlla in **Sistema** che la versione installata sia quella Matter attesa.

Al primo avvio Matter non ancora abbinato, il modulo entra in fase di abbinamento e mette temporaneamente in pausa la connessione Bluetooth al pannello. Il pannello puo quindi restare fermo sull'ultima schermata oppure non aggiornarsi: in questa fase e normale. La pagina locale e il codice di abbinamento devono invece restare raggiungibili.

### 3. Recupera codice o QR dal modulo

1. Apri la pagina locale del modulo e accedi con la sua password.
2. Vai in **Sistema**, poi nella scheda **Tecnico**.
3. Trova la sezione Matter e copia il codice manuale di abbinamento, oppure usa il QR mostrato o collegato dalla pagina.
4. Non condividere codice o QR con altre persone e non pubblicarli in screenshot, issue o repository. Chi li possiede puo tentare l'abbinamento finche il dispositivo e in fase di configurazione.

Se `http://pannelloled.local` non si apre durante la fase Matter, il nome locale mDNS puo non rispondere. In quel caso apri la pagina usando l'indirizzo IP numerico assegnato al modulo dal router, per esempio nella forma `http://192.168.1.50`. Sostituisci l'esempio con l'indirizzo reale del tuo modulo, visibile nell'elenco dispositivi del router. Lo stesso indirizzo numerico puo servire anche per `/update` in caso di rollback.

### 4. Aggiungi il dispositivo in Google Home

1. Assicurati che l'hub Nest sia acceso, aggiornato e collegato alla rete di casa.
2. Sul telefono apri l'app Google Home con **lo stesso account Google** usato nella Developer Console.
3. Seleziona la casa corretta.
4. Tocca il pulsante per aggiungere un dispositivo e scegli l'aggiunta di un dispositivo Matter o compatibile con Matter, secondo le voci mostrate dalla versione dell'app.
5. Inquadra il QR del modulo, oppure scegli l'inserimento manuale e digita il codice mostrato in **Sistema, Tecnico**.
6. Se Google Home avvisa che il dispositivo non e certificato, verifica di stare abbinando proprio il tuo modulo e prosegui solo se l'app offre l'opzione per continuare con un dispositivo di prova.
7. Assegna il dispositivo alla stanza desiderata e completa la procedura nell'app.
8. Quando l'abbinamento finisce, lascia modulo e pannello alimentati e attendi il riavvio automatico del modulo. Non interromperlo.
9. Dopo il riavvio, la connessione Bluetooth al pannello deve riprendere e la rotazione delle schermate deve ripartire. Controlla anche che la pagina locale torni raggiungibile e richieda normalmente la password.

### 5. Rinomina i dispositivi e prova i comandi

Google Home puo mostrare nomi generici o separare le funzioni in piu dispositivi. Rinominali subito con nomi brevi e inequivocabili, per esempio:

1. **Pannello LED** per accensione e luminosita.
2. **Temperatura casa** per il sensore di temperatura.
3. **Umidita casa** per il sensore di umidita.
4. **Treni sul pannello** per forzare la schermata treni fuori dalle fasce programmate.
5. **Pausa pannello** per fermare la rotazione sulla schermata corrente.
6. **Notte pannello** per portare la luminosita al 10% e ripristinarla allo spegnimento dell'interruttore.

Esempi di comandi vocali da provare dopo la rinomina:

1. "Hey Google, accendi Pannello LED."
2. "Hey Google, spegni Pannello LED."
3. "Hey Google, imposta Pannello LED al 50%."
4. "Hey Google, accendi Treni sul pannello."
5. "Hey Google, spegni Treni sul pannello."
6. "Hey Google, accendi Pausa pannello."
7. "Hey Google, accendi Notte pannello."
8. "Hey Google, che temperatura c'e in Temperatura casa?"

La formulazione accettata puo variare con lingua, stanza e nomi assegnati. Se un comando accende anche altre luci della stanza, usa il nome completo del dispositivo o spostalo in una stanza logica separata.

### Problemi frequenti

**Il pannello resta fermo durante l'abbinamento.** E atteso nella prima fase Matter: il Bluetooth viene riservato alla configurazione e la connessione al pannello e in pausa. Completa l'abbinamento e attendi il riavvio automatico. Se invece la pagina locale non risponde affatto, controlla alimentazione, rete Wi-Fi e indirizzo IP numerico.

**Google Home non trova il dispositivo.** Controlla di usare lo stesso account della Developer Console, di avere salvato l'integrazione con VID `0xFFF1`, PID `0x8000` e tipo **Light**, e che hub, telefono e modulo siano sulla stessa rete domestica. Verifica anche che il modulo sia ancora in fase di abbinamento e che codice o QR siano quelli correnti mostrati in **Sistema, Tecnico**.

**`pannelloled.local` non si apre.** Durante Matter il nome mDNS puo non rispondere. Usa l'indirizzo IP numerico del modulo assegnato dal router. Non serve cambiare la configurazione di rete del modulo solo per questo sintomo.

**L'abbinamento finisce ma la rotazione non riparte.** Attendi prima il riavvio automatico e qualche decina di secondi per la riconnessione Bluetooth. Controlla che l'app ufficiale del pannello sia chiusa, perche il pannello accetta una sola connessione Bluetooth. Poi verifica stato, password e versione firmware nella pagina locale.

**I nomi in Google Home sono generici o duplicati.** Rinomina ogni funzione come indicato sopra prima di provare i comandi vocali. Se restano vecchi dispositivi di prove precedenti, rimuovi solo quelli chiaramente obsoleti e ripeti l'abbinamento con un codice corrente.

**Vuoi annullare la prova.** Dalla pagina locale protetta da password usa la funzione di reset o nuovo abbinamento Matter solo se intendi davvero rifare la configurazione. In alternativa fai rollback caricando dalla pagina `/update`, eventualmente tramite indirizzo IP numerico, il firmware precedente noto funzionante. Ricorda che versioni molto vecchie del progetto possono non avere la protezione con password: dopo un rollback del genere non lasciare il modulo esposto sulla rete senza valutare il rischio.

## Protocollo pannello

Tutto cio che abbiamo scoperto sul protocollo iPixel di questo pannello, comandi, GATT, formato immagini e crediti ai progetti della comunita: [docs/PROTOCOLLO-IPIXEL.md](docs/PROTOCOLLO-IPIXEL.md).

## Licenza

Codice di questo progetto: MIT, vedi [LICENSE](LICENSE). Componenti di terze parti: vedi [NOTICE](NOTICE).

Progetto non ufficiale, non affiliato a B.K. Light, iPixel, Google o Govee.
