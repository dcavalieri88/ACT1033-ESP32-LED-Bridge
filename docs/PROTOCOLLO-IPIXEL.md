# Protocollo iPixel del pannello B.K. Light ACT1033

Note di reverse engineering raccolte studiando i progetti pubblici della
comunita e verificate sul pannello reale ACT1033 64x16. Servono a chi vuole
controllare questo pannello da Android, PC, Home Assistant o ESP32 senza
l'app ufficiale iPixel Color.

## Identificazione

- Prodotto: B.K. Light LED flexible fun screen, codice ACT1033, 64x16 LED
- App ufficiale: iPixel Color (`com.wifiled.ipixels`)
- Nome Bluetooth: `LED_BLE_xxxxxxxx`
- Alimentazione: USB 5V/2A, uso interno
- Una sola connessione Bluetooth alla volta
- Il microcontrollore del pannello non e un ESP32: niente WLED o ESPHome
  dentro il pannello, si controlla dall'esterno via Bluetooth LE

## GATT verificato su ACT1033

Servizi esposti dal pannello reale: `0x1800`, **`0x00FA`**, `0xAE00`.

| Ruolo | Caratteristica | UUID |
|---|---|---|
| Scrittura comandi | FA02 | `0000fa02-0000-1000-8000-00805f9b34fb` |
| Notifiche ACK | FA03 | `0000fa03-0000-1000-8000-00805f9b34fb` |

Attenzione: molti progetti pubblici indicano il servizio `0xFA01`. Su
ACT1033 FA02/FA03 stanno nel servizio `0x00FA`. Non cercare un servizio
fisso: enumera tutti i servizi, trova la coppia FA02/FA03 nello stesso
servizio e usala. MTU negoziata sul pannello reale: 517.

Scritture BLE a blocchi fino a 244 byte, limitati da MTU-3, con risposta.
ACK: notifica di 5 byte che inizia con `0x05`, quarto byte 0, 1 o 3.

## Comandi base

Byte in esadecimale/decimale come implementati e verificati.

```text
Accensione:      [5, 0, 7, 1, 1]
Spegnimento:     [5, 0, 7, 1, 0]
Luminosita:      [5, 0, 4, 0x80, livello]
Orientamento:    [5, 0, 6, 0x80, orientamento]
Info/ora:        [8, 0, 1, 0x80, ora, minuti, secondi, 0]
```

Nota: sul pannello reale il comando info/ora non restituisce ACK, ma la
connessione resta attiva e gli altri comandi funzionano. Non trattarlo come
errore fatale.

Orologio interno:

```text
[11, 0, 6, 1, stile, flag12h, mostraData, anno%100, mese, giorno, giornoSettimana]
```

Stile 1-8. Il giorno della settimana resta in inglese: per l'italiano serve
disegnare data e ora come immagine, come fa questo firmware.

## Immagini: la lezione importante

Intestazione frame immagine PNG, tipo 2:

```text
lunghezzaTotale u16 LE, poi:
[2, 0, opzione, lunghezzaByte u32 LE, crc32 u32 LE, 0, slot]
```

Opzione 0 primo blocco, 2 blocchi successivi. Slot 0 mostra senza salvare
sull'ACT1033 verificato.

**Formato PNG che il pannello accetta:** RGBA, color type 6, alpha 255,
compressione DEFLATE vera. Un PNG RGB color type 2 con dati zlib non
compressi viene ignorato in silenzio: il pannello resta sull'ultima
schermata mentre i comandi brevi funzionano. Con RGBA DEFLATE una schermata
64x16 sta in poche centinaia di byte. Aggiungere una piccola pausa, circa
5 ms, tra i blocchi BLE dell'immagine aiuta la stabilita.

Questo firmware genera il PNG 64x16 internamente, vedi
`include/png_logic.h`, senza librerie immagini.

## Testo, animazioni e slot

- Testo nativo: striscia monocromatica renderizzata a blocchi 8x16 con
  proprieta di animazione, velocita e colori. Questo firmware preferisce
  disegnare tutto come immagine RGBA, piu prevedibile.
- Animazioni interne preset:

```text
[6, 0, 7, 0x80, preset, lingua]
```

Preset 1 verificato su ACT1033; i modelli della famiglia arrivano a 20.

- Riproduzione slot salvati:

```text
lunghezza u16 LE, [0x08, 0x80], conteggio u16 LE, byte slot...
```

- Cancellazione slot selezionati:

```text
lunghezza u16 LE, [0x02, 0x01], conteggio u16 LE, byte slot...
```

Esiste un comando di cancellazione totale trovato nelle analisi pubbliche:
non lo esponiamo e sconsigliamo di usarlo alla cieca. Numero di slot su
ACT1033 non verificato.

## Funzioni trovate ma NON confermate su ACT1033

Presenti in altri modelli della famiglia e nelle analisi dell'app ufficiale,
non verificate su questo pannello. Marcate come tali nel codice di ricerca:

```text
Scoreboard:  [8, 0, 0x0A, 0x80, sinistraHi, sinistraLo, destraHi, destraLo]
Countdown:   [7, 0, 0x0D, 0x80, azione, minuti, secondi]
Cronometro:  [5, 0, 9, 0x80, azione]
Azioni timer: 0 reset, 1 avvia, 2 pausa, 3 riprendi
```

Endianness scoreboard irrisolta. Programmazione contenuti e sveglia
compaiono nelle capacita di alcuni modelli: supporto e protocollo su
ACT1033 sconosciuti. Esiste anche una protezione con password: un pannello
bloccato puo collegarsi e scartare i comandi in silenzio. Non impostare
password senza un piano di recupero.

## Termometro Govee H5075

Lettura passiva dagli annunci BLE, nessuna connessione GATT, account o
cloud: nome `GVH5075_XXXX`, manufacturer ID `0xEC88`. Attenzione agli
offset: i dati utili iniziano dopo company ID e byte di padding; decodificare
dal padding produce temperatura e batteria false. La struttura corretta e
nel codice del firmware e nei test.

## Crediti e fonti

Protocollo ricostruito grazie a questi progetti pubblici, poi verificato e
corretto su hardware reale ACT1033. Nessun codice altrui e stato copiato in
questo repository; i comandi sono fatti di interoperabilita documentati qui
con attribuzione.

- pypixelcolor, lucagoc: https://github.com/lucagoc/pypixelcolor
- ha-ble-led-pixel-display, sphings79:
  https://github.com/sphings79/ha-ble-led-pixel-display
- iPIXEL-Control-PC-App, FRSname:
  https://github.com/FRSname/iPIXEL-Control-PC-App
- iPixel-ESPHome, lucagoc: https://github.com/lucagoc/iPixel-ESPHome
- Analisi APK iPixel Color, ninharp: https://gitea.zukunpht.de/ninharp/ipixel

I pannelli CoolLED1248 sono una famiglia diversa con protocollo diverso:
non usare quei progetti per ACT1033.
