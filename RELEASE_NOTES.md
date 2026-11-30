# BTC Purchase Tracker v1.4.0

## English

BTC Purchase Tracker 1.4.0 lets you keep order details and a screenshot with each
purchase, alongside your existing amounts and purchase-price history.

- Add optional multiline **Notes** for order IDs, coordinators, payment references or other details. Read the full note on hover and find it with global search or the Notes filter.
- Associate one **PNG, JPEG or BMP screenshot** with a purchase. The app saves its own copy and opens it from the table using your default image viewer.
- Create a **Full backup** ZIP containing a consistent database snapshot and every referenced screenshot.
- Restore a ZIP directly from the bilingual first-setup screen, including after an application reset. The restored database supplies its currency automatically.
- Restore ZIP backups through **Database → Restore backup…** into a new folder. Previous SQLite backups are also accepted.
- Export and import notes and relative screenshot references through CSV, including multiline text. PDF reports include notes and file references.
- Contact the developer from **Info → BTC Purchase Tracker**, using the clickable email address or **Copy email** button.
- The **BTC** label supports recording purchases received on-chain or through Lightning. EUR/USD databases and Italian/English interface options are supported.

Existing databases are upgraded automatically. Databases containing purchases
receive a pre-upgrade SQLite backup. CSV files from previous versions remain importable.

For a complete transfer, use Full backup or copy the database and Allegati folder
together. CSV files carry text and image references. The ZIP format is unencrypted,
uncompressed and limited to archives smaller than 4 GiB. Replaced or detached image
copies are retained on disk; full backups contain the images referenced by their
database snapshot. See README.md for restore steps and compatibility details.

## Italiano

BTC Purchase Tracker 1.4.0 permette di conservare dettagli dell’ordine e uno
screenshot per ogni acquisto, insieme agli importi e allo storico dei prezzi.

- Aggiungi **Note** facoltative su più righe per ID ordine, coordinatore, riferimenti del pagamento e altri dettagli. Leggi il testo completo passando il mouse e ritrovalo con la ricerca globale o il filtro Note.
- Associa uno **screenshot PNG, JPEG o BMP** all’acquisto. Il programma ne conserva una copia e lo apre dalla tabella con il visualizzatore predefinito.
- Crea un **Backup completo** in ZIP con una copia coerente del database e tutti gli screenshot associati.
- Ripristina direttamente uno ZIP dalla schermata bilingue di prima configurazione, anche dopo un reset. La valuta viene recuperata automaticamente dal database.
- Recupera lo ZIP da **Database → Ripristina backup…** in una nuova cartella. Sono accettati anche i precedenti backup SQLite.
- Esporta e importa tramite CSV note e riferimenti relativi agli screenshot, anche con testo su più righe. Il report PDF comprende note e riferimenti ai file.
- Contatta lo sviluppatore da **Info → BTC Purchase Tracker**, tramite indirizzo email cliccabile o pulsante **Copia email**.
- L’etichetta **BTC** comprende gli acquisti ricevuti on-chain o tramite Lightning. Sono supportati i database EUR/USD e l’interfaccia italiano/inglese.

I database esistenti vengono aggiornati automaticamente. Se contengono acquisti,
prima dell’aggiornamento viene creata una copia SQLite di sicurezza.
I CSV delle versioni precedenti restano importabili.

Per trasferire tutto usa Backup completo oppure copia insieme database e cartella
Allegati. I CSV conservano testo e riferimenti alle immagini. Gli ZIP sono privi di
cifratura e compressione e devono essere inferiori a 4 GiB. Le immagini sostituite o
scollegate restano sul disco; i backup completi includono quelle associate alla loro
copia del database. Istruzioni e dettagli di compatibilità sono in README.md.
