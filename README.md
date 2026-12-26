# HwInfoGraph

Visualizzatore locale C++17 per Windows, basato su Win32 e GDI. La dashboard si apre solo manualmente.

## Uso senza compilazione

Scaricare **Code → Download ZIP**, estrarre la cartella e aprire `HwInfoGraph.exe` su Windows x64. La cartella `logs` è già inclusa. `AutoLog.exe` serve solo per l'automazione descritta sotto; per visualizzare i CSV basta la dashboard.

## Avvio automatico della sola registrazione

Su PC_INTEL, lasciare selezionati in HWiNFO «Esegui automaticamente all'avvio del sistema» e «Visualizza finestra sensori all'avvio», con «Minimizza finestra sensori all'avvio» disattivato. Mantenere la lingua italiana. Non serve la memoria condivisa.

All'accesso di alemo l'attività `HwInfoGraph-AutoLog` esegue con privilegi elevati `C:\Program Files\HwInfoGraph\AutoLog.exe`. Attende fino a 150 secondi la finestra, cerca il pulsante 1437 di HWiNFO64, avvia un nuovo CSV datato e controlla che cresca. Se la registrazione è già attiva esce senza cambiarla. Non riparte se si chiude HWiNFO durante la sessione.

Verifica: `Get-ScheduledTaskInfo HwInfoGraph-AutoLog` in PowerShell. LastTaskResult: 0 riuscito o già attivo, 10 sensori non trovati, 11 percorso, 12 avvio, 13 finestra Salva, 14 crescita file non confermata. In caso di errore controllare il CSV e usare la procedura manuale. Un aggiornamento dell'interfaccia può richiedere modifiche.

Per reinstallare dopo la compilazione eseguire `install.ps1` da PowerShell amministratore con l'account indicato. Lo script è specifico per questo PC e percorso senza spazi. Per disattivare: `Disable-ScheduledTask -TaskName HwInfoGraph-AutoLog` da PowerShell amministratore.

## Registrare una sessione

1. Aprire HWiNFO64 → Stato sensori → Imposta. Verificare intervallo di campionamento 2000 ms e registrazione ogni 1 ciclo.
2. Premere **Avvia registrazione** e salvare un nuovo CSV in `logs`, ad esempio `2026-12-26_121430.csv`. Usare un nome diverso per ogni sessione. Conservare il formato predefinito verificato: UTF-8, data `gg.mm.aaaa`, ora `hh:mm:ss.mmm`, separatore virgola e decimali con punto.
3. Aprire `HwInfoGraph.exe`. All'avvio sceglie l'ultimo nome `.csv` in ordine alfabetico in `logs`. Per cambiare sessione usare **Apri CSV**.
4. Fermare la registrazione in HWiNFO. Chiudere la dashboard lascia attiva la registrazione.

HWiNFO scrive tutti i sensori. Gli ultimi campioni possono andare persi in caso di blocco. Con la configurazione provata il CSV cresce di circa 90–100 MB al giorno. Non viene eliminato automaticamente.

## Grafici

- Cambiare sensore dal menu di ciascun grafico. Il numero identifica la posizione nel CSV fra i sensori con lo stesso nome. Per le GPU verificare la corrispondenza con l'ordine in HWiNFO.
- Valore al cursore e minimo/massimo nell'intervallo. Rotella o menu per lo zoom, trascinamento orizzontale per scorrere, **Ultimi dati** per tornare alla fine del file. Controllare l'ora dell'ultimo campione per sapere se la registrazione avanza.
- Aggiornamento ogni 2 secondi. Riducendo a icona si sospende la lettura; al ripristino recupera i campioni. In memoria rimangono solo orari e tre valori per riga. Cambiare sensore richiede una rilettura progressiva. File molto grandi possono richiedere tempo.

## Compilazione

Con MinGW-w64 (`g++` nel PATH), chiudere la dashboard e lanciare `build.cmd`. Entrambi gli eseguibili sono inclusi nel repository. I CSV sono esclusi da Git.
