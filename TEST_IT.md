# BTC Purchase Tracker 1.7.0

## Primo avvio

La 1.7.0 usa le preferenze della 1.6.0 e può riaprire lo stesso archivio. Per collaudare un aggiornamento senza toccare i dati originali, crea un **Backup completo** con la 1.6.0, chiudila e usa un profilo di sistema dedicato alle prove. Conserva lo ZIP originale.

Nel profilo di prova crea un archivio EUR in una cartella vuota oppure scegli **Ripristina un backup** e indica una nuova cartella. Per verificare la riapertura automatica, apri prima la copia con la 1.6.0, chiudila e avvia la 1.7.0 con lo stesso profilo.

## Tre modi per registrare un acquisto

| Prova | Risultato atteso |
| --- | --- |
| Apri **Nuovo acquisto** e scrivi i dati | Salvataggio possibile senza JSON o screenshot |
| Scegli **JSON · Aggiungi…** | Allegato disponibile, campi invariati |
| Scegli **Compila da JSON…** | Anteprima e scelta dei campi, nessuna registrazione fino a **Salva** |

I file seguenti sono esempi sintetici nella cartella [tests/fixtures](tests/fixtures). Nessun ordine o pagamento reale.

| File | Ruolo acquirente | Spesa | Satoshi | Identificativo |
| --- | --- | ---: | ---: | --- |
| [order1001-summary.json](tests/fixtures/order1001-summary.json) | taker | 50,00 € | 159.320 | Payment Hash, TX / ID vuoto |
| [order1002-summary.json](tests/fixtures/order1002-summary.json) | maker | 125,40 € | 350.000 | TX / ID, Payment Hash vuoto |

1. Scrivi un importo di prova e apri il primo JSON da **Compila da JSON…**. Verifica che la spesa sia deselezionata. Annulla e controlla che restino i dati manuali senza allegato.
2. Riapri l’anteprima. Seleziona la spesa proposta e controlla data, note e identificativo. Per simulare l’accredito nel test, spunta la conferma. **Compila** aggiorna il modulo. Deselezionando l’opzione per conservare il JSON puoi usare i valori senza allegare il documento.
3. Incolla uno screenshot fittizio con Ctrl+V o Cmd+V, prova **Apri** e poi **Salva**. Riapri l’acquisto, controlla i collegamenti e verifica che sia possibile rileggere il JSON allegato.
4. Ripeti il test con l’esempio on-chain. Con i soli due acquisti e senza filtri, **Piattaforme** deve mostrare RoboSats, due acquisti, 175,40 €, 509.320 sats e il 100% della spesa.
5. Cerca il sito, combina i filtri per identificativo, allegati e date, poi azzerali. Controlla il riepilogo mensile. Prova anche un archivio USD dove gli esempi EUR devono restare solo allegabili.
6. Esegui **Archivio → Verifica integrità…**. Prova un backup ZIP e ripristinalo in una terza cartella. Apri i due allegati dalla tabella. Verifica specialmente su macOS l’apertura e l’annullamento delle finestre di selezione.

Un JSON reale può contenere dati riservati, inclusa la preimage. Non inviarlo per segnalare problemi. Indica sistema, lingua, valuta, passaggio e risultato usando esempi fittizi.

## Esportazioni manuali e backup

1. Premi **Esporta CSV** e poi **Annulla**. Ripeti con **Esporta PDF** e il tasto Esc. In entrambi i casi la finestra deve chiudersi senza aprire il selettore di destinazione.
2. Ripeti entrambe le esportazioni e scegli di continuare. Controlla che i documenti riportino i percorsi degli allegati e che il programma mostri l’avviso anche con soli acquisti senza allegati.
3. Dall’avviso scegli **Backup completo**. Annulla la scelta dello ZIP e verifica che non riparta l’esportazione. Ripeti salvando lo ZIP, ripristinalo in una nuova cartella e apri sia lo screenshot sia il JSON.
4. Modifica un acquisto e riapri l’archivio. Il CSV automatico deve aggiornarsi senza mostrare l’avviso di esportazione.
