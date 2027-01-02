# BTC Purchase Tracker v1.7.0

## English

### Optional RoboSats import

Enter a purchase manually or choose **Fill from JSON…** to review a RoboSats order summary offline. Select the fields you want, confirm receipt and review the result before saving. Existing entries are unchecked by default. **JSON · Add…** still attaches a file without changing the form.

The reader uses the buyer’s fiat payment and net satoshi. It proposes a Payment Hash for Lightning or a TX / ID for on-chain swaps when available. Sales, different currencies and recognized pending payments cannot fill the form.

Check the amount and payment date yourself. The proposed date is when the price was locked. A summary alone does not prove receipt. Clear **Also attach the original JSON** to use a new file without storing it. Attached files are kept unencrypted and may contain private payment data.

### Other changes

- Paste a screenshot with **Paste**, Ctrl+V or Cmd+V. The PNG is written when you save.
- Reuse site names suggested from the current archive.
- Combine date ranges, attachment types and identifiers with year and search. Totals and charts follow the filters. CSV and PDF exports list all purchases.
- Compare spending, purchase count, satoshi, weighted price per BTC and share of spending under **Platforms**.
- Run **Archive → Check integrity…** to check SQLite and report missing, altered or unlinked attachments and repeated identifiers. The check never repairs or deletes files.
- Before each manual CSV or PDF export, a reminder explains that the file lists attachment paths without including the files themselves. Continue the export, switch to **Full backup** to create a ZIP, or **Cancel**. Automatic CSV updates remain silent.

**Upgrading from 1.6.0** — Create a full ZIP backup and close the previous version. Version 1.7.0 uses the same settings and reopens the last archive if it is available. The SQLite schema and ZIP format are unchanged. Opening an archive refreshes its automatic CSV.

## Italiano

### Importazione facoltativa da RoboSats

Puoi inserire un acquisto a mano oppure scegliere **Compila da JSON…** per leggere in locale il riepilogo di un ordine RoboSats. Seleziona i campi, conferma l’accredito e controlla i dati prima di salvare. I campi già compilati sono deselezionati. **JSON · Aggiungi…** continua ad allegare il documento senza modificare il modulo.

Il lettore usa la spesa e i satoshi netti dell’acquirente. Se disponibili, propone il Payment Hash per Lightning o il TX / ID per gli swap on-chain. La compilazione si blocca in caso di vendita, valuta diversa o pagamento riconosciuto come pendente.

Verifica importo e data dell’accredito. La data proposta indica quando è stato fissato il prezzo. Il riepilogo da solo non prova l’accredito. Per usare i dati di un nuovo file senza conservarlo, deseleziona **Allega anche il JSON originale**. Gli allegati sono conservati in chiaro e possono contenere dati riservati.

### Altre novità

- Incolla uno screenshot con **Incolla**, Ctrl+V o Cmd+V. Il programma scrive il PNG al salvataggio.
- Riutilizza i nomi dei siti suggeriti dall’archivio corrente.
- Combina intervallo di date, tipo di allegato e identificativi con anno e ricerca. Totali e grafici seguono i filtri. CSV e PDF riportano tutti gli acquisti.
- Apri **Piattaforme** per confrontare spesa, numero di acquisti, satoshi, prezzo medio ponderato per BTC e percentuale della spesa.
- Usa **Archivio → Verifica integrità…** per controllare SQLite e individuare allegati mancanti, modificati o scollegati e identificativi ripetuti. Il controllo non modifica né elimina file.
- Prima di ogni esportazione manuale in CSV o PDF, un avviso ricorda che il documento riporta i percorsi degli allegati senza includere i file. Puoi proseguire, scegliere **Backup completo** per creare uno ZIP oppure premere **Annulla**. Il CSV automatico continua ad aggiornarsi senza avvisi.

**Aggiornamento dalla 1.6.0** — Crea un backup ZIP completo e chiudi la versione precedente. La 1.7.0 riutilizza le preferenze e riapre l’ultimo archivio se disponibile. Lo schema SQLite e il formato ZIP restano invariati. All’apertura dell’archivio il programma aggiorna il CSV automatico.

---

# BTC Purchase Tracker v1.6.0

## English

**Attachments and Lightning payments**

- Attach a screenshot and a transaction JSON file to the same purchase, or use either one independently. Click the file type in the **Attachments** column to open it.
- View JSON locally as read-only text. The original bytes are preserved. Supported JSON documents are UTF-8 objects or arrays up to 16 MiB.
- Record an optional **Payment Hash** next to **TX / Transaction ID**. Search and copy both identifiers. The editor warns about duplicates and CSV import skips matching rows.
- Full ZIP backups, restore and folder changes include linked images and JSON documents. CSV and PDF exports show the hash and file references without embedding the attachments.

**Upgrading from 1.5.1** — Create and keep a full backup before updating. Existing archives are upgraded automatically. The new fields start empty. Old CSVs and ZIPs remain readable in 1.6.0. Use 1.6.0 or later on every computer using the updated archive. Version 1.5.1 cannot restore ZIPs containing JSON files.

Review exports before attaching them. The application stores files and backups without encryption.

## Italiano

**Allegati e pagamenti Lightning**

- Collega allo stesso acquisto uno screenshot e un file JSON della transazione, insieme o separatamente. Clicca sul tipo di file nella colonna **Allegati** per aprirlo.
- Consulta il JSON in locale in sola lettura. Il file originale viene conservato integralmente. Sono supportati oggetti e array JSON in UTF-8 fino a 16 MiB.
- Registra il **Payment Hash** facoltativo accanto a **TX / ID transazione**. Puoi cercare e copiare entrambi gli identificativi. In fase di salvataggio compare un avviso per i duplicati, mentre l’importazione CSV salta le righe corrispondenti.
- Backup ZIP, ripristino e cambio cartella includono immagini e JSON associati. CSV e PDF riportano il Payment Hash e i riferimenti ai file senza incorporare gli allegati.

**Aggiornamento dalla 1.5.1** — Crea e conserva un backup completo prima di aggiornare. L’archivio viene aggiornato automaticamente e i nuovi campi sono inizialmente vuoti. La 1.6.0 legge i vecchi CSV e ZIP. Usa la 1.6.0 o una versione successiva su tutti i computer che aprono l’archivio aggiornato. La 1.5.1 non può ripristinare ZIP che contengono file JSON.

Controlla i documenti prima di allegarli. Il programma conserva i file e i backup senza cifratura.
