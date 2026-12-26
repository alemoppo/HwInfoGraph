# HwInfoGraph

Visualizzatore locale C++17 per Windows, basato su Win32 e GDI. Non installa servizi e non si avvia con Windows.

## Registrare una sessione

1. Aprire HWiNFO64 → Stato sensori → Imposta. Verificare intervallo di campionamento 2000 ms e registrazione ogni 1 ciclo.
2. Premere **Avvia registrazione** e salvare un nuovo CSV in `logs`, ad esempio `2026-12-26_121430.csv`. Usare un nome diverso per ogni sessione. Conservare il formato predefinito verificato: UTF-8, data `gg.mm.aaaa`, ora `hh:mm:ss.mmm`, separatore virgola e decimali con punto.
3. Aprire `HwInfoGraph.exe`. All'avvio sceglie l'ultimo nome `.csv` in ordine alfabetico in `logs`. Per cambiare sessione usare **Apri CSV**.
4. Fermare la registrazione in HWiNFO. Chiudere la dashboard lascia attiva la registrazione. Dopo un riavvio è necessario avviarla di nuovo manualmente.

HWiNFO scrive tutti i sensori. Gli ultimi campioni possono andare persi in caso di blocco. Con la configurazione provata il CSV cresce di circa 90–100 MB al giorno. Non viene eliminato automaticamente.

## Grafici

- Cambiare sensore dal menu di ciascun grafico. Il numero identifica la posizione nel CSV fra i sensori con lo stesso nome. Per le GPU verificare la corrispondenza con l'ordine in HWiNFO.
- Valore al cursore e minimo/massimo nell'intervallo. Rotella o menu per lo zoom, trascinamento orizzontale per scorrere, **Ultimi dati** per tornare alla fine del file. Controllare l'ora dell'ultimo campione per sapere se la registrazione avanza.
- Aggiornamento ogni 2 secondi. Riducendo a icona si sospende la lettura; al ripristino recupera i campioni. In memoria rimangono solo orari e tre valori per riga. Cambiare sensore richiede una rilettura progressiva. File molto grandi possono richiedere tempo.

## Compilazione

Con MinGW-w64 (`g++` nel PATH), chiudere la dashboard e lanciare `build.cmd`. L'eseguibile è autonomo. I CSV e il binario locale sono esclusi da Git.
