# HwInfoGraph

Il codice originale è distribuito con [licenza MIT](LICENSE). HWiNFO è un prodotto indipendente, da installare separatamente. Le licenze dei runtime sono incorporate in entrambi gli EXE: usa `.\HwInfoGraph.exe --licenses | Out-Host` o `.\AutoLog.exe --licenses | Out-Host` e conserva gli avvisi nella distribuzione. `build.cmd` richiede MinGW-w64 e PowerShell e controlla licenze e DLL.

Dashboard per Windows x64 che visualizza i CSV di HWiNFO64. Permette di confrontare tre sensori nel tempo, consultare registrazioni precedenti e seguire un file mentre HWiNFO lo aggiorna.

## Avvio rapido

1. Su GitHub scegli **Code → Download ZIP** ed estrai l'archivio in una cartella scrivibile.
2. Avvia **`HwInfoGraph.exe`**. Entrambi gli eseguibili sono inclusi: non serve un compilatore.
3. Premi **Apri CSV** e seleziona una registrazione di HWiNFO. Per leggere un file esistente puoi lasciare HWiNFO chiuso.
4. Scegli un sensore dal menu sopra ciascun grafico. I numeri indicano la posizione nel CSV e possono cambiare da un computer all'altro.

### Comandi dei grafici

| Azione | Comando |
|---|---|
| Leggere il valore a un dato orario | Sposta il puntatore sul grafico |
| Cambiare intervallo da 1 minuto a 24 ore | Usa la rotella o il menu in alto |
| Esplorare lo storico | Trascina orizzontalmente |
| Tornare ai campioni più recenti | Premi **Ultimi dati** |

Minimo e massimo si riferiscono all'intervallo visibile. La dashboard controlla il CSV ogni 2 secondi. Quando è ridotta a icona sospende la lettura e recupera i campioni al ripristino. Cambiare sensore richiede una rilettura del file.

## Registrare nuovi dati

1. Apri **Stato sensori** in [HWiNFO64](https://www.hwinfo.com/download/). Per un campione ogni 2 secondi imposta il campionamento a **2000 ms** e la registrazione ogni **1 ciclo**.
2. Premi **Avvia registrazione** e salva un nuovo CSV nella cartella `logs` accanto a `HwInfoGraph.exe`. Usa un nome come `2026-01-31_143000.csv`.
3. All'apertura la dashboard seleziona l'ultimo file `.csv` in ordine alfabetico in `logs`. Se è già aperta su un altro file, usa **Apri CSV**.

Il formato verificato è UTF-8 con data `gg.mm.aaaa`, ora `hh:mm:ss.mmm`, campi separati da virgole e punto decimale. Se il grafico rimane vuoto, controlla il formato e verifica che nel file ci siano righe di dati oltre all'intestazione.

HWiNFO continua a registrare anche a dashboard chiusa. Per interrompere la scrittura usa **Arresta registrazione** in HWiNFO. I CSV non vengono eliminati automaticamente.

## Registrazione automatica all'accesso (facoltativa)

`AutoLog.exe` avvia la registrazione tramite i pulsanti di HWiNFO e poi termina. La dashboard resta chiusa. L'automazione è progettata per l'interfaccia italiana di HWiNFO64 8.70 e richiede la finestra Windows **Salva con nome** in italiano. Altre lingue o versioni possono richiedere modifiche ad `AutoLog.cpp`.

### Installazione

1. Verifica che HWiNFO sia installato in `%ProgramW6432%\HWiNFO64` e che la registrazione manuale funzioni.
2. Nelle impostazioni di HWiNFO attiva **Esegui automaticamente all'avvio del sistema** e **Visualizza finestra sensori all'avvio**. Lascia disattivata **Minimizza finestra sensori all'avvio**. Non serve la memoria condivisa.
3. Dall'account che userà HWiNFO, apri PowerShell a 64 bit come amministratore nella cartella estratta ed esegui:

   ```powershell
   .\install.ps1
   ```

Lo script copia `AutoLog.exe` in `%ProgramFiles%\HwInfoGraph`, crea o aggiorna l'attività pianificata `HwInfoGraph-AutoLog` con privilegi elevati per l'account corrente e la avvia subito. I CSV restano nella cartella `logs` del progetto. Se sposti il progetto, esegui nuovamente lo script.

All'accesso AutoLog attende fino a 150 secondi la finestra dei sensori. Se la registrazione è già attiva, esce senza interromperla. Altrimenti salva un nuovo CSV con data e ora e verifica che cresca. Se chiudi e riapri HWiNFO durante la sessione, riavvia manualmente la registrazione.

### Diagnostica e disattivazione

In PowerShell come amministratore:

```powershell
# Controlla l'esito dell'ultima esecuzione
Get-ScheduledTaskInfo -TaskName HwInfoGraph-AutoLog

# Disattiva l'automazione agli accessi successivi
Disable-ScheduledTask -TaskName HwInfoGraph-AutoLog
```

| `LastTaskResult` a esecuzione conclusa | Significato |
|---|---|
| 0 | Registrazione avviata o già attiva |
| 2 | Parametri o ambiente non validi |
| 10 | Finestra dei sensori non disponibile |
| 11 | Percorso di destinazione non valido o file già presente |
| 12 | Impossibile premere il pulsante di avvio |
| 13 | Impossibile compilare o confermare la finestra di salvataggio |
| 14 | Crescita del CSV non confermata |

## Compilazione dai sorgenti

Il progetto usa C++17, Win32 e GDI. Installa MinGW-w64 con `g++` nel `PATH`, chiudi la dashboard ed esegui `build.cmd` per rigenerare entrambi gli eseguibili. Se usi l'attività pianificata, riesegui `install.ps1` per aggiornare anche la copia installata di AutoLog.
