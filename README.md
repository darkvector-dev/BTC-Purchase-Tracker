# BTC Purchase Tracker

**BTC Purchase Tracker** is a local desktop application for recording Bitcoin purchases, comparing
purchase prices, and keeping notes, screenshots and transaction JSON files with each purchase.

It is designed to work without accounts, cloud services or wallet connections: your purchase history is stored in a local SQLite database under your control.

**Version:** 1.7.0<br>
**Platforms:** Windows x64 · Linux x86_64 · macOS Apple Silicon (M1 and later)<br>
**Interface languages:** Italian · English  
**Currencies:** EUR · USD

[Downloads](#downloads) · [SHA-256 verification](#sha-256-verification) · [English guide](#attachments-and-lightning) · [Guida italiana](#allegati-e-lightning) · [Building from source](#building-from-source)

## Changes in 1.7.0 / Novità della 1.7.0

**English**

**Upgrading from 1.6.0** — Create a full ZIP backup and close the previous version. Version 1.7.0 uses the same settings and reopens the last archive if it is available. The SQLite schema and ZIP format are unchanged. Opening an archive refreshes its automatic CSV.

- **New purchase** still opens for manual entry. **Fill from JSON…** previews a RoboSats purchase and lets you select individual fields. **JSON · Add…** only attaches a file.
- Paste a screenshot with **Paste**, Ctrl+V or Cmd+V. The PNG stays in memory until you save.
- The site field suggests names from the current archive. You can always type a new one.
- Combine **Filters…** with year and search to narrow results by attachments, identifiers and inclusive dates. Totals, the chart and summaries follow the selection. CSV and PDF exports still list all purchases.
- **Platforms** groups names regardless of case, showing purchase count, amount spent, satoshi, weighted price per BTC and share of spending.
- **Archive → Check integrity…** checks SQLite, linked files and repeated identifiers across the entire archive. It reports missing or altered files and unlinked tracker files without deleting or repairing anything. A file may belong to another database in the same folder.
- Before each manual CSV or PDF export, a reminder explains that the file lists attachment paths without including the files themselves. Continue the export, switch to **Full backup** to create a ZIP, or **Cancel**. Automatic CSV updates remain silent.

**Italiano**

**Aggiornamento dalla 1.6.0** — Crea un backup ZIP completo e chiudi la versione precedente. La 1.7.0 riutilizza le preferenze e riapre l’ultimo archivio se disponibile. Lo schema SQLite e il formato ZIP restano invariati. All’apertura dell’archivio il programma aggiorna il CSV automatico.

- **Nuovo acquisto** si apre pronto per la compilazione manuale. **Compila da JSON…** mostra l’anteprima di un acquisto RoboSats e permette di scegliere i singoli campi. **JSON · Aggiungi…** allega il file senza compilare nulla.
- Incolla uno screenshot con **Incolla**, Ctrl+V o Cmd+V. Il PNG rimane in memoria fino al salvataggio.
- Il campo sito suggerisce i nomi già usati nell’archivio corrente. Puoi sempre scrivere un nome nuovo.
- Combina **Filtri…**, anno e ricerca per selezionare allegati, identificativi e intervallo di date con estremi inclusi. Totali, grafico e riepiloghi seguono la selezione. CSV e PDF continuano a riportare tutti gli acquisti.
- **Piattaforme** raggruppa i nomi ignorando maiuscole e minuscole. Mostra numero di acquisti, spesa, satoshi, prezzo medio ponderato per BTC e percentuale della spesa.
- **Archivio → Verifica integrità…** controlla SQLite, allegati e identificativi ripetuti in tutto l’archivio. Segnala file mancanti, modificati o senza collegamento, senza correggere né eliminare dati. Un file può appartenere a un altro database nella stessa cartella.
- Prima di ogni esportazione manuale in CSV o PDF, un avviso ricorda che il documento riporta i percorsi degli allegati senza includere i file. Puoi proseguire, scegliere **Backup completo** per creare uno ZIP oppure premere **Annulla**. Il CSV automatico continua ad aggiornarsi senza avvisi.

<details>
<summary>Previous releases / Versioni precedenti</summary>

## Changes in 1.6.0 / Novità della 1.6.0

**English**

- Keep a screenshot and a transaction JSON file together, either one on its own, or neither. Click **Screenshot** or **JSON** in the purchase’s **Attachments** cell to open that specific file.
- Record a Lightning **Payment Hash** beside **TX / Transaction ID**. Both fields are optional. Search or copy either value independently.
- Full backups and archive moves include both attachment types. CSV files and PDF reports include the Payment Hash and relative file references.

**Before upgrading**, create a full ZIP backup with your current version. Version 1.6.0 opens previous archives and upgrades the database automatically. Keep the original ZIP if you need to go back. Version 1.5.1 cannot restore ZIPs containing JSON files.

**Italiano**

- Per ogni acquisto puoi allegare uno screenshot, un file JSON della transazione, entrambi o nessuno dei due. Nella colonna **Allegati**, clicca **Screenshot** o **JSON** sulla riga dell’acquisto per aprire il file corrispondente.
- Accanto a **TX / ID transazione** trovi **Payment Hash** per i pagamenti Lightning. Puoi compilare, cercare e copiare i due identificativi in modo indipendente.
- I backup completi e il cambio cartella includono entrambi gli allegati. CSV e PDF riportano il Payment Hash e i percorsi relativi dei file.

**Prima di aggiornare**, crea un backup ZIP completo con la versione che usi adesso. La 1.6.0 apre i vecchi archivi e aggiorna automaticamente il database. Conserva lo ZIP originale per un eventuale ritorno alla versione precedente. La 1.5.1 non può ripristinare ZIP che contengono file JSON.

## Changes in 1.5.1 / Novità della 1.5.1

**English**

Version **1.5.1** is a maintenance update to the internal organization of the
interface. It retains the features and user-facing behavior introduced in
**1.5.0**, whose changes are listed separately below.

- The purchase-price chart now has a dedicated component, keeping its hover
  information, average-price line, click-to-select behavior and overlapping-point menu.
- The monthly-summary window and its spending chart now have their own component.
  The selected year, active search and archive currency continue to determine the summary.
- Added UI regression scenarios for monthly summaries in Italian/English,
  EUR/USD and light/dark, including combined filters and empty search results.
- Updating from **1.5.0** requires no manual data conversion and introduces no new
  database migration. Archive fields, CSV conventions, full-backup format, price
  calculations, notes and screenshot associations are retained.

This work makes future maintenance more manageable. It does not introduce new
user-facing features or change how purchases are recorded.

**Italiano**

La **1.5.1** è un aggiornamento di manutenzione dell’organizzazione interna
dell’interfaccia. Mantiene le funzionalità e il comportamento introdotti con la
**1.5.0**, le cui novità sono elencate separatamente qui sotto.

- Il grafico dei prezzi degli acquisti ha ora un componente dedicato, mantenendo
  informazioni al passaggio del mouse, linea del prezzo medio, selezione della
  riga al clic e menu per i punti sovrapposti.
- La finestra del riepilogo mensile e il suo grafico della spesa hanno un
  componente dedicato. Anno selezionato, ricerca attiva e valuta dell’archivio
  continuano a determinare il riepilogo.
- Aggiunti scenari di test automatico del riepilogo mensile in italiano/inglese,
  EUR/USD e tema chiaro/scuro, compresi filtri combinati e ricerche senza risultati.
- Passare dalla **1.5.0** non richiede conversioni manuali dei dati e non introduce
  nuove migrazioni del database. Restano invariati campi dell’archivio,
  convenzioni CSV, formato dei backup completi, calcoli dei prezzi, note e
  associazioni agli screenshot.

Il lavoro facilita la manutenzione futura. Non introduce nuove funzioni visibili
e non cambia il modo di registrare gli acquisti.

## Changes in 1.5.0 / Novità della 1.5.0

**English**

- A redesigned welcome screen with the original app icon, GitHub link and developer contact.
- Three clear choices: **Start a new archive**, **Open an existing archive**, and **Restore a backup**.
- New archives have an explicit EUR/USD choice and a proposed local app-data folder, with **Change folder…** available. Existing archives and restored backups supply their own currency.
- First launch uses Italian on Italian-language systems and English otherwise. A saved manual choice takes priority. The welcome screen's language selector updates its text immediately; app-controlled prompts use one language at a time.
- Click a purchase point in the price chart to select and reveal its row in the table. Sorting and filters are respected; overlapping points offer a choice of purchases.
- The **Archive** menu includes new/open/archive-location and full-backup commands. Empty archives explain how to add the first purchase.
- Remembered archives open directly. Missing archives return to welcome with guidance; cancelled or failed setup choices can be retried.
- On macOS, all folder choices use the Qt directory picker, including archive creation, restore destinations and archive relocation.
- Opening an existing file validates that it is a tracker archive before opening it. Unrelated or invalid files are rejected.
- Numbers throughout the interface and PDF follow the selected IT/EN language through QLocale, independently of archive currency.
- Choose day-first, month-first or ISO dates directly below currency in **New archive**, or later in **Settings → Date format**. The preference is reversible and does not change stored dates.
- Manual CSV exports and the automatic CSV copy now write ISO dates (**YYYY-MM-DD**). Legacy day-first CSVs remain importable; numeric CSV conventions and column order are retained.
- Full ZIP backups propose a filename with the local date and time (**YYYY-MM-DD_HH-mm-ss**) to help organize backup history.
- Database fields, integer precision, purchase-price calculation and full-backup format are unchanged from 1.4.0.

**Italiano**

- Schermata di benvenuto rinnovata con l’icona originale, il link GitHub e il contatto dello sviluppatore.
- Tre scelte distinte: **Inizia un nuovo archivio**, **Apri un archivio esistente** e **Ripristina un backup**.
- Per un nuovo archivio scegli esplicitamente EUR/USD e accetti la cartella dati locale proposta oppure usi **Cambia cartella…**. Archivi esistenti e backup ripristinati mantengono la propria valuta.
- Al primo avvio viene usato l’italiano sui sistemi in italiano e l’inglese negli altri casi. La scelta manuale salvata ha la precedenza. Il selettore nel benvenuto aggiorna subito i testi; le finestre controllate dall’app usano una sola lingua alla volta.
- Cliccando un punto nel grafico viene selezionata e mostrata la riga dell’acquisto, anche con ordinamento e filtri attivi. Per punti sovrapposti compare un menu di scelta.
- Il menu **Archivio** comprende creazione, apertura, percorso, spostamento e backup completo. Un archivio vuoto spiega come inserire il primo acquisto.
- L’ultimo archivio viene aperto direttamente. Se manca compare il benvenuto con una spiegazione; annullamenti ed errori nella configurazione permettono di riprovare.
- Su macOS tutte le scelte di cartella usano il selettore Qt, compresi creazione archivio, destinazione del ripristino e spostamento dell’archivio.
- L’apertura verifica che il file scelto sia un archivio del tracker prima di aprirlo. File non validi o di altri programmi vengono rifiutati.
- I numeri nell’interfaccia e nei PDF seguono la lingua IT/EN scelta tramite QLocale, indipendentemente dalla valuta dell’archivio.
- Scegli date giorno/mese, mese/giorno oppure ISO subito sotto la valuta in **Nuovo archivio**, o successivamente in **Impostazioni → Formato data**. La preferenza è modificabile e non cambia le date salvate.
- CSV manuali e copia automatica usano ora date ISO (**AAAA-MM-GG**). I vecchi CSV giorno/mese restano importabili; convenzioni numeriche e ordine delle colonne vengono mantenuti.
- I backup ZIP completi propongono un nome con data e ora locali (**AAAA-MM-GG_OO-mm-ss**) per organizzare lo storico.
- Campi del database, precisione intera, calcolo del prezzo/BTC e formato dei backup completi restano quelli della 1.4.0.

## Changes in 1.4.0 / Novità della 1.4.0

**English**

- Optional multiline **Notes**, searchable globally or through the dedicated Notes filter.
- One optional screenshot per purchase, copied into the managed **Allegati** folder and opened from the table.
- **Full backup** ZIPs containing a consistent SQLite snapshot and all referenced screenshots, with a dedicated **Archive → Restore backup…** command.
- Automatic upgrade of existing databases, with a pre-upgrade SQLite copy for databases that contain purchases.
- CSV import/export and the automatic CSV copy include notes and screenshot references. Old CSVs remain importable.
- Restore a full ZIP backup directly during first setup or after resetting the app.
- Developer contact in **Info → BTC Purchase Tracker**, with a clickable email address and a copy button.
- The **BTC** label covers purchases received on-chain or through Lightning. Currency remains EUR or USD for each database.

**Italiano**

- Campo facoltativo **Note** su più righe, incluso nella ricerca globale e nel filtro dedicato.
- Uno screenshot facoltativo per acquisto, copiato nella cartella gestita **Allegati** e apribile dalla tabella.
- **Backup completo** in ZIP con una copia coerente del database SQLite e tutti gli screenshot associati, con il comando **Archivio → Ripristina backup…**.
- Aggiornamento automatico dei vecchi database, preceduto da una copia SQLite per gli archivi che contengono acquisti.
- Importazione/esportazione CSV e copia CSV automatica comprendono note e riferimenti agli screenshot. I vecchi CSV restano importabili.
- Ripristino di un backup ZIP direttamente durante la prima configurazione o dopo il reset.
- Contatto dello sviluppatore in **Info → BTC Purchase Tracker**, con indirizzo email cliccabile e pulsante per copiarlo.
- L’etichetta **BTC** comprende gli acquisti ricevuti on-chain o tramite Lightning. Ogni database mantiene la propria valuta EUR o USD.

## Changes in 1.3.0 / Novità della 1.3.0

**English.** The purchase table now includes a sortable **Price/BTC** column
between **Satoshi** and **TX / Transaction ID**. It shows the effective price per
BTC for each purchase, calculated by dividing the recorded amount spent by the
recorded BTC. The table and chart tooltip show the same price to two decimal
places in the database currency. Existing SQLite databases and CSV files remain compatible.

**Italiano.** La tabella degli acquisti ora include la colonna ordinabile
**Prezzo/BTC** tra **Satoshi** e **TX / ID transazione**. Mostra il prezzo
effettivo per 1 BTC di ogni acquisto, calcolato dividendo l’importo speso
registrato per i BTC registrati. La tabella e il riquadro del grafico mostrano
lo stesso prezzo con due decimali nella valuta del database. I database SQLite
e i file CSV esistenti restano compatibili.

## Changes in 1.2.0

- Added Settings → Theme → Light / Dark.
- Theme changes immediately and is remembered across launches; Light is the default.
- Consistent Fusion controls and Bitcoin-orange accents, with adapted charts.
- Native file dialogs follow the operating system appearance. PDF exports remain print-friendly.

## Changes in 1.1.1

- Fixed reimport of exported CSVs: the `TOTALI` / `TOTALS` summary is skipped without an error or double-counting, in Italian/English and EUR/USD.
- Fixed database backup creation and replacement on Windows by releasing temporary file handles before removal.
- Added a GitHub Actions build and DMG packaging for macOS Apple Silicon (M1 and later).
- Made the search shortcut hint follow the platform (`Cmd+F` on macOS).
- Aligned manual purchase entry/editing with CSV validation: dates must fall between Bitcoin’s genesis block on **3 January 2009** and **today**, inclusive.
- Added CSV regression tests and enabled the existing test suite in Windows and macOS builds.

</details>

## Features

- Record purchase date, site / exchange, amount spent, BTC, satoshi, TX / transaction ID and Lightning Payment Hash
- Add, edit and delete purchases
- Keep multiline notes, a screenshot and a transaction JSON file with each purchase
- Open attachments directly from the purchase table
- View total fiat spent, total BTC purchased and total satoshi
- Calculate the average purchase price per BTC
- Calculate the average monthly DCA spending for the selected period
- Filter purchases and totals by year, date range, identifiers and attachments
- Review RoboSats order summaries offline, paste screenshots, reuse site names, compare platforms and check archive integrity
- View the purchase-price trend on a chronological chart
- Compare the effective price per BTC for each purchase in the sortable **Price/BTC** column
- Hover over the chart to see purchase dates, amounts spent and prices per BTC
- Click a chart point to select and reveal its purchase in the table, with a choice for overlapping points
- Inspect all purchases on the same date and their daily spending total
- View monthly spending on a vertical bar chart
- Sort purchase data directly from the table
- Search purchases by date, exchange, amount, BTC / satoshi, TX / transaction ID, Payment Hash or notes
- Combine live search with the year filter and recalculate visible totals, averages and charts
- Click summary values to copy them to the clipboard
- Import purchases from CSV with validation and duplicate detection
- Export the complete purchase history to CSV
- Export a purchase report, including notes, Payment Hash and attachment references, to PDF
- Create full ZIP backups containing the SQLite database and referenced attachments
- Restore full ZIP backups or previous SQLite backups into a new folder
- Automatically maintain a CSV safety copy next to the database
- Use the guided welcome screen to create, open or restore an archive
- Accept the proposed local app-data folder or choose where a new archive is stored
- Copy the active database and referenced attachments to another folder while retaining the previous folder as a safety copy
- Switch the interface between Italian and English, including numeric display conventions
- Choose day-first, month-first or ISO dates independently of interface language
- Export a diagnostic log for troubleshooting
- Optional project support through a Lightning BOLT12 Offer

## Local and offline by design

BTC Purchase Tracker does not require:

- an account
- a cloud service
- a wallet connection
- private keys or seed phrases

The application stores its data locally in:

`btc-purchase-tracker.sqlite`

## First launch and archive management

The welcome screen has a language selector, the original app icon, a link to
[GitHub](https://github.com/darkvector-dev/BTC-Purchase-Tracker), and the developer
contact **darkvector.shimmy735@passfwd.com**.

Choose one of three paths:

1. **Start a new archive** — choose **EUR** or **USD** explicitly, then the date
   format immediately below currency. A visible note explains that manual and
   automatic CSV files always use ISO dates, for example **2026-11-13**. Confirm the
   proposed folder or use **Change folder…**. **Create archive** stays disabled
   until a currency is selected. The proposed location is an **Archive** subfolder
   of the operating system's per-user application-data directory. If that path
   exists, a numbered alternative such as **Archive-2** is proposed. The full path
   is visible before creation. A folder already containing the standard database
   file is rejected for creation; open that archive instead. No existing archive
   is overwritten.
2. **Open an existing archive** — select the tracker's **.sqlite** or **.db** file,
   including a renamed file. The app reads its currency and finds managed attachments
   in **Allegati** beside that file. Keep the file and Allegati together. Opening
   a file validates its SQLite signature and expected purchase columns first;
   unrelated or invalid files are rejected. The app updates older tracker archives automatically when needed.
3. **Restore a backup** — select a full **.zip** backup and a destination parent
   folder. A new **BTC-restored-…** folder is created and opened with the backup's
   saved currency. This path does not require creating an empty database first.

Only new archives ask for currency. Cancelling an Open/Restore file or folder
chooser, or a failed restore, returns to welcome. Cancelling Change folder keeps
the new-archive form and its current folder. **Back** returns from the new-archive form
without creating files. Closing welcome cancels setup; when called from the running
app, cancelling leaves the active archive in use.

The first launch follows the operating-system language: Italian for Italian,
English for every other language. A saved manual Italian/English choice takes
priority. The welcome selector changes its text immediately and remembers the
choice. Settings → Language remains available in the main window. Standard
app-controlled confirmation buttons follow this choice; native operating-system
file dialogs can use the system's own labels and appearance. On macOS, folder selection uses the Qt widget-based picker for all three folder
flows: new-archive location, backup restore destination and archive relocation.
It opens as a modal folder dialog over the visible calling window; if the main
window is not yet visible during startup restore, it opens independently. Missing
initial paths start at their closest existing parent, without creating folders.
The picker intentionally differs from the native macOS panel to avoid depending
on that panel's integration in these modal flows. Native open/save **file** dialogs
remain system dialogs and can use operating-system labels and appearance.
Displayed numbers follow the interface language. The EUR/USD numeric conventions of CSV files are retained independently; see the number/date and CSV sections below.

Subsequent launches open the exact last archive directly, without displaying the
welcome screen. Older folder-only settings remain supported. If the remembered
file is missing, welcome explains how to locate it again or restore a backup;
an empty replacement is not created silently.

The **Archive** menu offers **New archive…**, **Open archive…**, **Create full
backup…**, **Restore backup…**, **Show archive path**, and **Change folder…**.
Creating or opening another archive leaves the previous archive's files in place.
Search and year filters reset when switching archives. An empty archive shows
how to add the first purchase; an empty search result has a separate message.

## EUR and USD databases

When creating a new database, BTC Purchase Tracker asks you to choose either **EUR** or **USD**.

The selected currency is permanently associated with that database and cannot be changed later. The application does **not** perform currency conversion.

If you want to track purchases made in a different currency, use a separate database.

## Number display, entry and date preferences

Interface language, archive currency and date format are three separate choices.
Changing language reformats existing values immediately; it never converts EUR to
USD or changes purchase amounts. The database continues storing integer cents,
integer satoshi and ISO dates. These display changes do not require a new schema.

### Displayed numbers

The selected interface language supplies the **QLocale** used by dashboard cards,
fiat/BTC/satoshi/Price-BTC table cells, purchase-price tooltips and axis labels,
monthly summaries, overlap menus and PDF reports. Numeric sorting still uses the
underlying values. BTC keeps eight decimal places, calculated from integer satoshi.

| Value | English interface | Italian interface |
| --- | --- | --- |
| 643000 satoshi | `643,000 sats` | `643.000 sats` |
| 643000 satoshi expressed as BTC | `0.00643000 BTC` | `0,00643000 BTC` |
| A price number, before its currency symbol | `69,206.84` | `69.206,84` |

EUR or USD remains the archive's currency in both languages; the explicit symbol
and its placement use that language's currency formatting. Grouping follows
QLocale's rules, including locales that omit grouping for four-digit numbers.
Copied dashboard values omit currency symbols and thousands separators; fiat and
BTC decimals follow the selected language. Purchase entry/edit fields also use
ungrouped, localized values to make the editable number clear.

### Entering and searching numbers

Use the selected language's decimal separator: a point in English and a comma in
Italian. Valid thousands grouping in that language is accepted. Fiat allows at
most two decimal places; BTC allows at most eight. Fractional satoshi are rounded
half up to a whole satoshi, as in previous versions. BTC and satoshi remain
synchronized, and invalid nonempty fields must be corrected before saving.

Unambiguous pasted values remain convenient: for example, `25,50` in English and
`25.50` in Italian both mean 25.50 units of the archive currency. Values containing
both separators can be read when their grouping and decimal structure are valid.
The selected language's decimal separator is never silently treated as grouping:
`1.234` in English money input, or `1,234` in Italian money input, is rejected for
having more than two decimals. For satoshi, that same decimal convention is used
before whole-satoshi rounding. Malformed grouping, negative values, overflow and
conflicting EUR/USD symbols are rejected.

Search uses these same numeric conventions. Whole values and correctly grouped
integers search satoshi; decimal values search BTC. Add `BTC` or `sats` to make the
unit explicit. CSV import deliberately uses its separate historical parsing rules.

### Choosing a date format

Choose **Date format** in **New archive**, immediately below currency, or
later under **Settings → Date format**. The welcome page keeps only the language
selector. Opening or restoring an archive uses the saved app date preference,
or the default if none was saved. The new-archive form visibly explains that
manual and automatic CSV files always use ISO dates, independently of this choice:

| Choice | Example, 13 November 2026 |
| --- | --- |
| Day first — DD/MM/YYYY | `13/11/2026` |
| Month first — MM/DD/YYYY | `11/13/2026` |
| ISO — YYYY-MM-DD | `2026-11-13` |

Day first remains the default for all interface languages, preserving the previous
presentation until you choose otherwise. The preference is saved locally, can be
changed at any time and applies to all opened archives independently of currency
or language. It is not stored in the database or included in full backups; an app
reset clears it. Tables, purchase date entry, chart dates, confirmations and PDF
purchase/generated dates use the preference. Chart labels may abbreviate the year
for day/month formats. Month-only summaries keep their month/year meaning.

Date searches accept the chosen presentation and ISO dates. Full day/month dates
are interpreted according to that preference, rather than trying both orders.
For example, `06/12/2025` means 6 December in day-first view and 12 June in month-first
view. The date itself is unchanged when you switch presentation. **This preference
does not change how CSV dates are imported or exported.**

### CSV dates and backward compatibility

Since version 1.5.0, **both manual CSV export and the automatic CSV
safety copy write dates as YYYY-MM-DD**, independent of display preferences.
An old CSV row dated `06/12/2025` is still imported as **6 December 2025**; exporting
that purchase again writes `2025-12-06`. There is no day/month swap or date conversion.
The original import source is read, not rewritten by the import operation. The
app's designated automatic CSV is intentionally regenerated in the new format.

The automatic file is refreshed when an archive is opened and after successful
add/edit/delete/import operations, including when opening a restored or relocated
archive. Therefore **its dates can become ISO on the first launch of the updated
version, even before adding a purchase**. All its purchase rows use ISO, including
existing/imported rows. Changing language/date preference alone does not rewrite
that file; its next regeneration uses the current header language and ISO dates.

Other CSV conventions are retained: UTF-8 with BOM, semicolon separators, existing
column order and IT/EN headers, raw integer sats, and no numeric thousands grouping.
To preserve existing EUR/USD file conventions, decimals for **both fiat and BTC**
remain comma for EUR files and point for USD files, regardless of UI language.
Notes, quoted multiline text, screenshot references, nonempty-TXID duplicate checks
and TOTALI/TOTALS summary handling are retained. The CSV has no new settings row or
mandatory metadata. Full ZIP backups and SQLite file contents are unaffected by
this CSV date-format change.

| CSV archive currency | Fiat example | BTC example | Sats example | Date example |
| --- | --- | --- | --- | --- |
| EUR | `25,50` | `0,00643000` | `643000` | `2025-12-06` |
| USD | `25.50` | `0.00643000` | `643000` | `2025-12-06` |

The importer continues to accept the previously supported day-first slash/hyphen
formats and ISO dates, independently of chosen language/date preference. It does
not guess American month-first dates in arbitrary external CSVs: ambiguous old
slash dates retain day-first meaning. For external month-first CSVs, use ISO dates
before importing. Existing databases and old backup files require no manual conversion.

## Data precision

Financial and Bitcoin values are stored using integer units:

- fiat amounts are stored as integer cents
- Bitcoin amounts are stored as integer satoshi

BTC values shown in the interface are calculated from satoshi. Bitcoin is not stored using floating-point values.

## Purchase overview

The main window provides:

- total fiat spent
- total BTC purchased
- total satoshi
- average purchase price per BTC
- year-based filtering
- chronological purchase-price chart
- sortable purchase table

Purchase dates must be **3 January 2009 or later** (Bitcoin’s genesis block)
and **no later than the current date on your computer**, with both endpoints
included. Earlier dates and future dates are rejected when saving a purchase
or importing a CSV. The upper limit follows the current day; it is not a fixed
release date. Existing database records are not automatically rewritten.

Each purchase can contain:

- date
- site / exchange
- fiat amount
- BTC
- satoshi
- optional TX / transaction ID and optional Lightning Payment Hash
- optional multiline notes
- one optional screenshot and one optional JSON document

BTC and satoshi remain mathematically consistent when entering or importing data.

## Search and filters

The year filter can be combined with a live search across purchase details or
limited to date, exchange, amount, BTC / satoshi, TX / transaction ID, Payment Hash or notes.

Search results immediately update the visible table, totals, average purchase
price, monthly DCA average and charts. Press `Ctrl+F` on Windows/Linux or `Cmd+F` on macOS to focus the search field; clear the field to return to the complete view for the selected year.

Dates can be searched using the chosen complete date format, ISO, month/year or
year. Amount searches use the permanent currency of the active database and the
interface language's numeric conventions. BTC/satoshi searches accept localized
numbers and explicit units; see the number/date preferences section.

## CSV import

BTC Purchase Tracker can import CSV files using common column names such as:

- `Data`, `Date`, `Data acquisto`
- `Sito`, `Site`, `Exchange`, `Piattaforma`
- `Euro`, `EUR`, `Euro spesi`
- `USD`, `Dollari`, `Dollars`, `USD spent`
- `BTC`, `Bitcoin`, `BTC on-chain`
- `Satoshi`, `Sats`
- `TX`, `TXID`, `ID transazione`
- `Payment Hash`, `payment_hash`
- `Note`, `Notes`, `Screenshot`, `JSON`

Supported separators include:

- semicolon (`;`)
- comma (`,`)
- tab

BTC **or** satoshi is sufficient. If both are present, they must represent the same amount.

Supported date formats include:

- `26/08/2026`
- `2026-08-26`
- `26-08-2026`

CSV dates use the same allowed range: **3 January 2009 through today, inclusive**.

Before importing, the application displays a summary of:

- valid rows
- duplicate rows skipped by TX / ID or Payment Hash
- rows containing errors

Valid rows are then inserted in a single SQLite transaction.

The `TOTALI` / `TOTALS` summary from the application’s CSV export is ignored
on import, independently of the interface language and database currency.
It is neither an extra purchase nor an invalid row. Actual malformed purchases
are still reported. Duplicate checks use nonempty TX / IDs and Payment Hashes. See [CSV transfer and compatibility](#csv-transfer-and-compatibility) for the exact rules.

## Automatic CSV safety copy

BTC Purchase Tracker automatically maintains:

`btc_purchase_tracker_autobackup.csv`

in the same folder as the active SQLite database.

The file is refreshed when the archive opens and after successful purchase
add/edit/delete/import operations. It uses ISO dates (YYYY-MM-DD), even when the
interface uses a different date format. Existing rows are regenerated too; the
first open of this version can therefore update this automatic file to ISO.

This CSV includes purchase notes and relative attachment references. It contains
text only. Use **Full backup** to preserve both the database and its associated files.

## Attachments and Lightning

### Purchase notes

Open **New purchase** or **Edit purchase** to enter optional multiline notes.
The table shows a short preview; hovering shows the full note. Notes are included
in global search and the **Notes** search filter. They are also included in CSV
exports, the automatic CSV copy and PDF reports.

### Record a purchase

1. Open **New purchase** or **Edit purchase**. Enter the amount, date and site as usual.
2. Enter a transaction reference in **TX / Transaction ID** when available. For a Lightning payment, paste the **Payment Hash** shown by your wallet (for example, Phoenix). You can fill in both fields or leave either one blank.
3. Under **Attachments**, choose **Screenshot · Add…** for a PNG, JPEG or BMP and **JSON · Add…** for a transaction export such as a RoboSats order. Use either or both. **Open** previews a selection, **Replace…** changes it and **Remove** unlinks just that file.
4. Save the purchase. In the table, click the underlined **Screenshot** or **JSON** in that row. The image opens in your system viewer. JSON opens inside the tracker as read-only text. Sorting and filtering keep the links with their purchase.

**Example** — For a RoboSats purchase received in Phoenix over Lightning, leave the on-chain TX / ID blank if there is none. Paste the wallet’s Payment Hash and attach the order screenshot and JSON export. Both links appear in the same row.

A Payment Hash is a Lightning payment reference. Enter exactly **64 hexadecimal characters** (`0–9`, `a–f`, upper or lower case). The app trims surrounding whitespace and saves lowercase. It leaves existing TX / IDs untouched. Search for part or all of a hash using **All** or **Payment Hash**. Right-click either identifier to copy its full value, or select its cell and press `Ctrl+C` (`Cmd+C` on macOS). If another purchase already uses the same identifier, the editor asks before saving.

Attach a UTF-8 `.json` file containing an object or array, up to **16 MiB**. The app checks it locally and copies the original bytes. Attaching a file leaves your entries unchanged. The separate **Fill from JSON…** command is optional. Search excludes file contents. The SHA-256 in the stored filename identifies the file contents independently of the Payment Hash.

### Optional RoboSats entry

1. Choose **Fill from JSON…** to select an order summary. If a JSON is already attached, the command reads that copy. To use another file, replace the attachment first.
2. Review individual fields. Existing entries are unchecked by default. If selected, the order and coordinator are appended to your notes. Verify the local contract date, which records the price lock and can differ from the payment date.
3. Confirm receipt yourself and click **Fill fields**. You can edit the result before **Save**. **Cancel** leaves the form unchanged. **Attach only** keeps the document without filling any fields.
4. To use a new file without keeping a copy, clear **Also attach the original JSON**. Attached files are kept in full and unencrypted, including any sensitive fields such as the payment preimage. This field is never copied into purchase details. An existing attachment can be unlinked with **Remove**.

The offline reader supports RoboSats order summaries only. It follows the role recorded in the summary (maker or taker) and checks which party bought BTC. The proposal uses the buyer's fiat payment and net satoshi without deducting fees again. Lightning uses Payment Hash, on-chain swaps use TX / ID. A missing value stays unavailable. Sales, mismatched currencies, recognized pending states and inconsistent amounts cannot fill the form. Other valid JSON files can still be attached. A summary does not prove settlement. There is no wallet query or automatic currency conversion.

Try the [Lightning example](tests/fixtures/order1001-summary.json) or [on-chain example](tests/fixtures/order1002-summary.json) in a test archive set to EUR. Both examples are synthetic. For a test plan see [TEST_IT.md](TEST_IT.md).

### Archive layout

| Relative path | Contents |
| --- | --- |
| `btc-purchase-tracker.sqlite` | Purchases, identifiers, notes and the two independent file references |
| `btc_purchase_tracker_autobackup.csv` | Automatically refreshed text copy |
| `Allegati/<sha256>.png` | Example screenshot, also supports `.jpg`, `.jpeg` and `.bmp` |
| `Allegati/<sha256>.json` | Original transaction document |

Files are copied on save. Cancelling leaves the archive unchanged. After a successful save, you can move the originals. Keep the **Allegati** folder beside the database. Leave managed filenames unchanged so the app can locate and verify each file. A missing or modified file triggers a warning. Use **Edit purchase** to replace or unlink it.

Replacing or unlinking a file, or deleting a purchase, leaves the old copy on disk. A failed save can also leave an unlinked file. **Reset application** keeps **Allegati**, manual backups and exports. A full ZIP includes only files linked to purchases in its database snapshot.

### Export or back up your archive

**Export CSV** and **Export PDF** show a reminder before the save dialog, even if no purchase has attachments. Both formats list the paths of linked screenshots and JSON files. To keep the files too, choose a full ZIP backup.

| Choice | Result |
| --- | --- |
| **Export CSV** or **Export PDF** | Choose where to save the requested document. |
| **Full backup** | Choose where to save a ZIP containing the database and all linked attachments. Cancelling the ZIP dialog also stops the original export. |
| **Cancel** or Esc | Close the reminder without creating a file. |

You can also create the ZIP directly from **Archive → Create full backup…**. The automatic CSV updates without this reminder.

### Full backup and restore

On the welcome screen, including after an application reset, choose **Restore a
backup** to recover a full ZIP directly. Select the ZIP, then a parent folder for
the restored directory. Cancelling either chooser or encountering a restore error
returns to welcome. The backup supplies its own currency.

The save dialog proposes a filename with the computer’s local date and time,
for example **btc-purchase-tracker-backup-2026-12-06_14-30-45.zip**. The fixed
**YYYY-MM-DD_HH-mm-ss** suffix sorts chronologically and helps distinguish backups
made on the same day. You can edit the proposed name. Backups are still created
when you choose **Full backup**; this change does not add scheduled ZIP backups.

**Full backup** creates an ordinary, unencrypted ZIP with these files.

- **btc-purchase-tracker.sqlite**, produced using SQLite's consistent snapshot operation
- every screenshot and JSON file referenced by that snapshot, under **Allegati/**

The backup is written to a temporary file and replaces the destination only after
it has been completed successfully. Missing or modified referenced attachments
cause the backup to fail, preserving any previous ZIP at that destination.

Choose **Archive → Restore backup…**, select the ZIP and choose a destination
parent folder. The app validates the archive, extracts it into a new uniquely named
**BTC-restored-…** folder, verifies the attached files, then opens that restored
database. The previously active database folder is retained.

The restore command also accepts older **.sqlite** and **.db** backups. If attachment
copies are available in an Allegati folder next to that SQLite file, they are copied.
Otherwise their references are retained and the app reports the missing files so
you can attach them again. A standalone SQLite file cannot contain the external attachments.

Full backups use the ZIP32 stored-file format. Each complete archive must be
smaller than **4 GiB** and contain fewer than **65,535 files**, including the database.
The restore command supports the ZIP profile written by this application.
ZIP64, encrypted archives, compressed/repacked ZIPs and arbitrary ZIP contents
are not accepted. The ZIP can also be extracted using a standard archive manager.
For manual transfer, copy the database and the Allegati folder together with the app closed.

### CSV transfer and compatibility

The original columns through **Screenshot** remain in order. **Payment Hash** and **JSON** are appended to manual and automatic CSVs. **Screenshot** and **JSON** store separate relative paths, such as `Allegati/<sha256>.json`. PDF reports also include the hash and references. Neither format embeds file contents.

To transfer attachments by CSV, put the original **Allegati** folder beside the CSV. The app verifies available files and copies them when you confirm the import. It warns about unavailable files and keeps their references for later repair. Older CSVs can omit the new columns.

During import, a nonempty TX / ID matching another TX / ID exactly, or a nonempty Payment Hash matching another hash regardless of case, skips the entire row. This applies to the destination and earlier valid rows in that CSV. Import does not merge notes or attachments into an existing purchase. Rows without either identifier may be imported again.

### Upgrading and privacy

Make a **Full backup** before opening an older archive in 1.7.0. Archives created with 1.6.0 need no migration. For older databases with purchases that require migration, the app first writes a separate `.pre-1.6.0-….sqlite` snapshot beside it, then adds missing fields in a transaction. The new fields start empty. The snapshot contains only SQLite data. The ZIP also protects the linked files.

Use 1.6.0 or later on every computer using the upgraded archive. Older versions can omit JSON from backups and the new fields from CSVs. To return to 1.5.1, restore your original pre-upgrade ZIP separately. Later purchases are only in the newer archive.

**Privacy** — The database, attachments, CSVs, reports and backup ZIPs are unencrypted. Review transaction exports before attaching or sharing them. Keep wallet secrets, recovery tokens and private keys out of the archive. The viewer does not redact the original JSON.

## Numeri, date e CSV — guida italiana

Lingua, valuta e formato data sono indipendenti. La lingua scelta determina tramite
QLocale la presentazione dei numeri in schede, tabella, grafici, riepilogo mensile
e PDF. In inglese vedi **643,000 sats** e **0.00643000 BTC**; in italiano
**643.000 sats** e **0,00643000 BTC**. I prezzi seguono lo stesso criterio, per
esempio **69,206.84** oppure **69.206,84**, con il simbolo della valuta dell’archivio.
QLocale applica anche le proprie regole sul raggruppamento dei numeri a quattro
cifre. Non viene eseguita alcuna conversione EUR/USD. Ordinamento e calcoli usano
i valori sottostanti; centesimi e satoshi restano interi e i BTC mantengono 8 decimali.
Le copie rapide dei totali omettono simboli e migliaia, con decimali nella lingua scelta.

Nei campi di inserimento/modifica usa virgola decimale in italiano e punto in
inglese. Sono accettati raggruppamenti delle migliaia validi e incolla inequivocabili:
**25,50** in inglese o **25.50** in italiano significano entrambi 25,50 unità di
valuta. Se il separatore è quello decimale della lingua selezionata, non viene
reinterpretato come migliaia: **1.234** in un importo inglese e **1,234** in un importo
italiano vengono rifiutati perché hanno più di due decimali. I BTC ne ammettono al
massimo otto. I sats frazionari sono arrotondati al satoshi intero più vicino, con
metà arrotondate verso l’alto. Campi non validi, valuta discordante e valori fuori
intervallo vengono segnalati; BTC e sats devono essere coerenti. La ricerca usa le
stesse convenzioni e permette i suffissi **BTC** e **sats**.

Il selettore **Formato data** è disponibile in **Nuovo archivio**, subito sotto
la valuta, e in **Impostazioni → Formato data**. La pagina iniziale mantiene solo
il selettore della lingua. Aprendo o ripristinando un archivio si usa la preferenza
data già salvata nell’app, oppure quella predefinita. Una nota visibile nel modulo
di creazione spiega che i CSV, anche automatici, usano sempre date ISO, a
prescindere da questa scelta:

- **GG/MM/AAAA**: `13/11/2026` (predefinito, come nelle versioni precedenti).
- **MM/GG/AAAA**: `11/13/2026`.
- **ISO**: `2026-11-13`.

La preferenza è modificabile, salvata sul computer e applicata agli archivi aperti.
Non è una proprietà immutabile del database e non viene inclusa nel backup ZIP;
il reset dell’app la cancella. Cambia date in tabella, inserimento, grafici, conferme
e PDF, senza modificare la data registrata. La ricerca accetta il formato scelto e
ISO; una data completa giorno/mese non viene provata anche nell’ordine opposto.

**CSV manuale e copia automatica ora esportano sempre date ISO, AAAA-MM-GG.**
Un vecchio CSV con **06/12/2025** continua a indicare **6 dicembre 2025**, anche se
nell’interfaccia scegli mese/giorno. Riesportando quella riga ottieni **2025-12-06**.
Il file sorgente non viene riscritto dall’importazione. Il file automatico del
programma viene invece rigenerato, con tutte le righe nel nuovo formato, già
all’apertura dell’archivio e dopo aggiunte, modifiche, eliminazioni e importazioni
riuscite. Può quindi passare a ISO al primo avvio aggiornato, senza attendere un
nuovo acquisto. Cambiare soltanto lingua o formato data non lo rigenera subito.

I CSV mantengono separatore **;**, UTF-8 con BOM, colonne e intestazioni IT/EN già
previste, sats interi senza migliaia e convenzioni decimali basate sulla valuta:
**EUR → 25,50 e 0,00643000 BTC; USD → 25.50 e 0.00643000 BTC**, indipendentemente
dalla lingua dell’interfaccia. Note su più righe, virgolette, riferimenti screenshot,
duplicati TX/ID e riga TOTALI/TOTALS conservano la gestione precedente. Non servono
nuove righe di impostazioni nel CSV. La migrazione del database è automatica.

Restano importabili i precedenti formati data giorno/mese e ISO. Non si tenta di
indovinare mese/giorno nei CSV esterni: le vecchie date con slash restano giorno/mese;
per file esterni americani usa date ISO prima di importarli. Per trasferire anche gli
allegati rimangono valide le istruzioni su **Allegati** e backup completo qui sotto.

## Guida italiana agli archivi

Al primo avvio compare il benvenuto con l’icona originale, il link GitHub, il
contatto e il selettore lingua. Viene usato l’italiano sui sistemi in italiano e
l’inglese negli altri casi; la scelta manuale salvata ha sempre la precedenza.
I testi dell’app compaiono nella sola lingua scelta. Su macOS le cartelle si scelgono con il selettore Qt, nella creazione dell’archivio,
nel ripristino e nel cambio cartella. La finestra è modale e usa come riferimento
la finestra chiamante visibile; durante il ripristino iniziale, se la finestra
principale è ancora nascosta, il selettore si apre indipendentemente. Se il percorso
iniziale non esiste, viene mostrata la cartella superiore esistente più vicina,
senza crearne di nuove. Questo evita la dipendenza dal pannello nativo macOS in
questi passaggi. I selettori nativi per aprire o salvare **file** restano quelli del
sistema e possono mantenerne lingua e aspetto.

- **Inizia un nuovo archivio** apre la scelta esplicita EUR/USD, seguita subito
  dal formato data. Una nota visibile chiarisce che i CSV, anche automatici, usano
  sempre date ISO, ad esempio **2026-11-13**. Propone inoltre una sottocartella
  **Archive** nella cartella dati utente dell’app. Il percorso è
  visibile e modificabile con **Cambia cartella…**. Se esiste già, viene proposto
  un nome numerato. La valuta sarà permanente; **Crea archivio** rimane disabilitato
  finché non la selezioni. Un archivio esistente non viene sovrascritto.
- **Apri un archivio esistente** permette di selezionare il file **.sqlite** o
  **.db**, anche rinominato. La valuta viene letta automaticamente. Conserva la
  cartella **Allegati** accanto al file per mantenere disponibili gli allegati.
- **Ripristina un backup** permette di scegliere direttamente lo ZIP e la
  cartella principale di destinazione. Database e allegati vengono recuperati
  in una nuova cartella **BTC-restored-…**, con la valuta salvata nel backup.

Se annulli un selettore durante apertura/ripristino o il ripristino fallisce,
torni al benvenuto. Annullando **Cambia cartella…** resti nel modulo di creazione
con il percorso già proposto. **Indietro**
lascia la creazione senza salvare. Agli avvii successivi viene aperto direttamente
l’ultimo archivio; se manca compare una spiegazione, senza creare un archivio vuoto
al suo posto. Le precedenti impostazioni basate sulla cartella restano supportate.

Il menu **Archivio** permette di creare o aprire altri archivi, creare un backup
completo, ripristinarlo, mostrare il percorso e cambiare cartella. Passando a un
altro archivio si azzerano ricerca e filtro anno; l’archivio precedente resta sul
disco. Un messaggio nell’archivio vuoto indica come aggiungere il primo acquisto.

Nel grafico puoi cliccare un punto per selezionare l’acquisto corrispondente nella
tabella, che scorre per mostrarlo. Il collegamento usa l’ID interno e rispetta
ordinamento, ricerca e filtro anno. Se più punti si sovrappongono compare un menu
con data, exchange, importo, sats e identificativo per scegliere l’acquisto.
Cliccare un’area vuota o con il pulsante destro non cambia la selezione. Passare
il mouse mantiene le informazioni su data, prezzo e totale giornaliero.

In **Nuovo acquisto** o **Modifica acquisto**, il campo facoltativo **Note**
accetta più righe. In tabella compare un’anteprima; passando il mouse si legge il
testo completo. Le note rientrano nella ricerca globale, nel filtro **Note**,
nei CSV e nel report PDF.

## Allegati e Lightning

### Registrare un acquisto

1. Apri **Nuovo acquisto** o **Modifica acquisto** e inserisci i dati dell’operazione.
2. Se hai un identificativo della transazione, inseriscilo in **TX / ID transazione**. Se hai ricevuto BTC tramite Lightning, puoi incollare in **Payment Hash** il valore indicato dal wallet, per esempio Phoenix. Entrambi i campi sono facoltativi e possono coesistere.
3. In **Allegati**, scegli **Screenshot · Aggiungi…** per un’immagine PNG, JPEG o BMP e **JSON · Aggiungi…** per il documento della transazione, per esempio un’esportazione di RoboSats. Puoi scegliere uno solo dei file o entrambi. Ogni riga ha i propri comandi **Apri**, **Sostituisci…** e **Rimuovi**.
4. Premi **Salva**. Nella colonna **Allegati** clicca sulla voce sottolineata **Screenshot** o **JSON** dell’acquisto che ti interessa. L’immagine si apre con il visualizzatore di sistema, il JSON in una finestra interna in sola lettura. I collegamenti seguono la riga anche dopo un ordinamento o una ricerca.

**Esempio** — Per un acquisto su RoboSats ricevuto in Lightning con Phoenix, lascia vuoto il TX/ID se non ne hai uno. Incolla il Payment Hash del pagamento e allega lo screenshot e il JSON dello scambio. Ritroverai i due collegamenti sulla stessa riga.

Il Payment Hash identifica il pagamento Lightning. Inserisci **64 caratteri esadecimali** (`0–9`, `a–f`, maiuscole o minuscole). Il programma elimina gli spazi iniziali e finali e salva il valore in minuscolo. I TX/ID già registrati restano invariati. Puoi cercare anche solo una parte del valore con **Tutto** o **Payment Hash**. Per copiare un identificativo completo usa il clic destro sulla cella oppure selezionala e premi `Ctrl+C` (`Cmd+C` su macOS). Se un altro acquisto usa già lo stesso identificativo, il programma chiede conferma prima di salvare.

Scegli un file `.json` in UTF-8 contenente un oggetto o un array, fino a **16 MiB**. Il programma lo controlla in locale e conserva il contenuto originale. Puoi scrivere i dati a mano o usare il comando separato **Compila da JSON…**. Il programma non interroga il wallet e la ricerca esclude il contenuto dei file. Il Payment Hash si riferisce al pagamento. Lo SHA-256 nel nome dell’allegato serve a verificare il file.

### Compilazione facoltativa da RoboSats

1. Scegli **Compila da JSON…** e seleziona il riepilogo dell’ordine. Se l’acquisto ha già un JSON, il comando legge quella copia. Per cambiare file, sostituisci prima l’allegato.
2. Controlla i campi proposti. Quelli già compilati sono deselezionati. Se scegli le note, ordine e coordinatore vengono aggiunti al testo esistente. La data locale del contratto indica quando è stato fissato il prezzo e può differire dalla data dell’accredito.
3. Verifica di aver ricevuto i bitcoin, spunta la conferma e premi **Compila**. Puoi ancora correggere il modulo prima di **Salva**. **Annulla** lascia il modulo invariato. **Allega soltanto** conserva il file senza compilare i campi.
4. Per usare i dati di un nuovo file senza conservarne una copia, togli la spunta a **Allega anche il JSON originale**. Gli allegati vengono conservati integralmente e senza cifratura. Possono contenere dati riservati come la preimage del pagamento, che non viene copiata nei campi dell’acquisto. Per scollegare un allegato esistente usa **Rimuovi**.

Il lettore locale riconosce solo i riepiloghi RoboSats. Determina chi ha comprato BTC tramite il ruolo dell’utente (maker o taker) e il campo `is_buyer`. Usa la spesa in valuta e i satoshi netti dell’acquirente senza sottrarre di nuovo le commissioni. Propone il Payment Hash per Lightning e il TX / ID per gli swap on-chain. I valori assenti rimangono indisponibili. Vendite, valute diverse, pagamenti riconosciuti come pendenti e importi incoerenti impediscono la compilazione. Altri JSON validi restano allegabili. Il riepilogo da solo non prova l’accredito. Il programma non interroga il wallet e non converte valute.

Puoi provare l’[esempio Lightning](tests/fixtures/order1001-summary.json) e l’[esempio on-chain](tests/fixtures/order1002-summary.json) in un archivio di prova EUR. Entrambi sono fittizi. Vedi anche [TEST_IT.md](TEST_IT.md).

### Dove si trovano i file

| Percorso relativo | Contenuto |
| --- | --- |
| `btc-purchase-tracker.sqlite` | Acquisti, identificativi, note e collegamenti ai singoli file |
| `btc_purchase_tracker_autobackup.csv` | Copia testuale aggiornata automaticamente |
| `Allegati/<sha256>.png` | Esempio di screenshot. Sono ammessi anche `.jpg`, `.jpeg` e `.bmp` |
| `Allegati/<sha256>.json` | Documento originale della transazione |

Il programma copia gli allegati al salvataggio. Se annulli, l’archivio rimane invariato. Dopo aver salvato puoi spostare i file di origine. Mantieni **Allegati** accanto al database e lascia invariati i nomi delle copie gestite. Se un file manca o è stato modificato, un avviso ti invita a ricollegarlo da **Modifica acquisto**.

### Esportazione o backup

**Esporta CSV** ed **Esporta PDF** mostrano un avviso prima della scelta del percorso, anche se nessun acquisto ha allegati. Entrambi i formati riportano i percorsi degli screenshot e dei JSON collegati. Per conservare anche i file, scegli il backup ZIP.

| Scelta | Risultato |
| --- | --- |
| **Esporta CSV** o **Esporta PDF** | Scegli dove salvare il documento richiesto. |
| **Backup completo** | Scegli dove salvare uno ZIP con il database e tutti gli allegati collegati. Se annulli il salvataggio dello ZIP, si interrompe anche l’esportazione iniziale. |
| **Annulla** o Esc | Chiudi l’avviso senza creare file. |

Puoi anche creare lo ZIP direttamente da **Archivio → Crea backup completo…**. L’aggiornamento del CSV automatico avviene senza questo avviso.

### Backup completo e ripristino

Il salvataggio propone un nome con data e ora locali del computer, ad esempio
**btc-purchase-tracker-backup-2026-12-06_14-30-45.zip**. Il suffisso fisso
**AAAA-MM-GG_OO-mm-ss** facilita l’ordinamento cronologico e distingue i backup
fatti nello stesso giorno. Puoi modificare il nome proposto. Gli ZIP vengono
creati quando scegli **Backup completo**; non viene introdotto un backup ZIP
programmato.

**Backup completo** crea uno ZIP con una copia coerente del database e tutti
gli allegati associati agli acquisti. Se un file associato manca o è
stato modificato, il backup fallisce e l’eventuale ZIP precedente viene conservato.
Per recuperarlo usa **Archivio → Ripristina backup…**. Scegli il file e la cartella
principale di destinazione. Il programma controlla il contenuto, crea una nuova
cartella **BTC-restored-…** e apre il database recuperato. La cartella del database
precedente viene conservata.

Sono accettati anche i vecchi backup **.sqlite/.db**. Gli allegati vengono copiati
se la relativa cartella Allegati si trova accanto al file SQLite selezionato.
Per gli eventuali riferimenti senza file compare un avviso. Per un trasferimento
manuale completo, copia insieme database e cartella Allegati a programma chiuso.

Lo ZIP completo deve essere inferiore a **4 GiB**, con meno di **65.535 file**.
Il comando di ripristino accetta gli ZIP prodotti dal tracker. Gli archivi
ricompressi, cifrati o ZIP64 richiedono un’estrazione manuale con un gestore archivi.
Il formato ZIP del tracker è privo di compressione e cifratura.

### CSV, PDF e duplicati

Il CSV manuale e quello automatico mantengono le colonne esistenti fino a **Screenshot** e aggiungono in fondo **Payment Hash** e **JSON**. I campi **Screenshot** e **JSON** contengono i percorsi relativi. Anche il PDF riporta il Payment Hash e i riferimenti agli allegati. Per conservare i file insieme ai dati usa **Backup completo**.

Per trasferire gli allegati tramite CSV, colloca la cartella **Allegati** originale accanto al CSV. Il programma verifica i file disponibili e li copia quando confermi l’importazione. Se un file manca, segnala il problema e conserva il riferimento. I CSV precedenti restano importabili senza le nuove colonne.

L’importazione salta una riga se trova lo stesso TX/ID non vuoto (maiuscole e minuscole distinte) oppure lo stesso Payment Hash non vuoto (maiuscole e minuscole equivalenti). Il controllo riguarda sia l’archivio di destinazione sia le righe valide precedenti del CSV. La riga saltata non aggiorna le note o gli allegati di un acquisto esistente. Reimportando righe con entrambi i campi vuoti puoi creare duplicati.

### Aggiornamento e riservatezza

Prima di aprire un vecchio archivio nella 1.7.0, crea un **Backup completo**. Gli archivi della 1.6.0 non richiedono migrazioni. Se un database precedente contiene acquisti e richiede un aggiornamento, il programma crea accanto al file una copia `.pre-1.6.0-….sqlite` e poi aggiunge i campi mancanti in un’unica transazione. I nuovi campi sono inizialmente vuoti. La copia SQLite contiene solo il database. Lo ZIP protegge anche gli allegati associati.

Usa la 1.6.0 o una versione successiva su tutti i computer che aprono l’archivio aggiornato. Le versioni precedenti possono omettere i JSON dai backup e i nuovi campi dai CSV. Per tornare alla 1.5.1 ripristina separatamente lo ZIP creato prima di aggiornare. Gli acquisti registrati in seguito rimangono nell’archivio più recente.

Quando rimuovi un collegamento, sostituisci un file o elimini un acquisto, la vecchia copia rimane sul disco. Anche un salvataggio fallito può lasciare file senza collegamenti. **Ripristina applicazione…** conserva la cartella **Allegati**, i backup manuali e i documenti esportati. Lo ZIP completo include solo gli allegati collegati agli acquisti al momento del backup.

**Riservatezza** — Database, allegati, CSV, PDF e ZIP non sono cifrati dal programma. Controlla le esportazioni prima di allegarle o condividerle. Evita documenti che contengono chiavi private, frasi di recupero o token di recupero RoboSats. Il visualizzatore mostra il documento integrale.

## Diagnostic log

A diagnostic log can be exported from the **Info** menu when troubleshooting is required.

The exported log is limited to approximately **200 KB** and contains technical application events only. It does not include purchase amounts, BTC / satoshi values, notes, TX / IDs, Payment Hashes, attachment contents or the Lightning BOLT12 Offer.

The user's home-directory path is masked when it appears in operating-system error messages.

## Developer contact / Contatti

For questions or bug reports, open **Info → BTC Purchase Tracker**.
Click **darkvector.shimmy735@passfwd.com** to open your configured email
application, or use **Copy email** and paste the address into your email service.
You can also write directly to this address. Include the application version,
operating system and steps needed to reproduce a problem.

Per domande o segnalazioni, apri **Info → BTC Purchase Tracker**.
Clicca **darkvector.shimmy735@passfwd.com** per aprire il programma di posta
configurato, oppure usa **Copia email** e incolla l’indirizzo nel tuo servizio
di posta. Puoi anche scrivere direttamente a questo indirizzo. Nelle segnalazioni
indica versione del programma, sistema operativo e passaggi per riprodurre il problema.

## Downloads

Check the exact version on the official GitHub [Releases page](https://github.com/darkvector-dev/BTC-Purchase-Tracker/releases).

Each release includes three platform ZIPs and a separate `checksums.txt`. The table lists the filenames for version 1.7.0.

| Platform | Download | Application package inside the ZIP |
| --- | --- | --- |
| Windows x64 | `BTC-Purchase-Tracker-1.7.0-Windows-x64.zip` | A portable ZIP containing the application |
| Linux x86_64 | `BTC-Purchase-Tracker-1.7.0-x86_64.zip` | An AppImage |
| macOS Apple Silicon | `BTC-Purchase-Tracker-1.7.0-macOS-arm64.zip` | A DMG disk image |

Download the ZIP for your operating system and `checksums.txt` from the same
release. Verify the downloaded ZIP before extracting it, as described under
**SHA-256 verification** below. Each ZIP also contains a `.sha256` file for its
included application package.

Extract the downloaded ZIP into its own folder and keep the original download
outside that folder. This also keeps the two Windows ZIP archives separate.

### Windows x64

Download `BTC-Purchase-Tracker-1.7.0-Windows-x64.zip` and extract it into its own
folder. Then extract the portable ZIP contained inside it and run:

`BTC-Purchase-Tracker.exe`

The executable is inside the inner ZIP, so Windows requires **two extraction
steps**. The Windows release is portable and does not require a traditional installer.

### Windows SmartScreen warning

On Windows 10/11, Microsoft Defender SmartScreen may display a blue warning because the application is unsigned and has not yet built a recognized reputation. If you downloaded it from the official GitHub Releases page, click **More info** and then **Run anyway**. The application is not code-signed because trusted code-signing requires a verified publisher identity, which conflicts with the project's anonymous, privacy-focused nature. The source code is publicly available for review, and the published SHA-256 checksums can be used to verify that downloaded files match the official release.

The archive does not bundle the Microsoft Visual C++ runtime. If the application does not start or Windows reports a missing runtime DLL, install the latest official **Microsoft Visual C++ Redistributable x64** from [Microsoft's download page](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170), then start the application again.

### Linux x86_64

Download `BTC-Purchase-Tracker-1.7.0-x86_64.zip` and extract it to obtain the
AppImage and its `.sha256` file. Open a terminal in the extracted folder.

If necessary, make the AppImage executable:

```bash
chmod +x BTC-Purchase-Tracker-*.AppImage
```

Then run it:

```bash
./BTC-Purchase-Tracker-*.AppImage
```

No system-wide installation is required.

### macOS Apple Silicon (M1 and later)

The macOS workflow builds a native **arm64** app for **macOS 12 Monterey or later**.
Intel Macs are not targeted.

Download `BTC-Purchase-Tracker-1.7.0-macOS-arm64.zip` and extract it to obtain
the `.dmg` and its `.sha256` file. Open the DMG and drag **BTC Purchase Tracker**
into **Applications**. Eject the disk image and launch the app from Applications.
Qt and SQLite are included; no Homebrew, Qt installation or Rosetta is needed.
Choose a writable folder for your database, such as a dedicated folder in Documents.

This build is ad-hoc signed, without an Apple Developer ID or notarization.
If macOS blocks it because the developer cannot be verified, after attempting to
open it go to **System Settings → Privacy & Security → Open Anyway** and confirm,
provided you trust the source of the download. See
[Apple’s instructions](https://support.apple.com/en-us/102445).

## SHA-256 verification

`checksums.txt` covers the **three complete ZIP archives published on the Releases
page**. Each ZIP also includes a **`.sha256` file for the application package
extracted from that ZIP**.

These are two separate verification steps:

1. **Before extraction:** use `checksums.txt` to verify the ZIP downloaded from
   GitHub.
2. **After extraction:** use the included `.sha256` file to verify the file named
   inside it: the portable Windows ZIP, Linux AppImage or macOS DMG.

The two checksum files refer to different files. In particular, the checksum
inside the Windows release ZIP is for the inner portable ZIP, rather than the
outer download or the extracted `.exe`.

### 1. Verify the downloaded release ZIP

Keep `checksums.txt` and the downloaded release ZIP in the same folder.
Use the instructions for the operating system where you are checking the download.

**Linux:**

```bash
sha256sum -c checksums.txt --ignore-missing
```

Each downloaded ZIP must report `OK`. Entries for platform ZIPs you did not
download are skipped.

**Windows / PowerShell:**

```powershell
Get-Content .\checksums.txt
Get-FileHash .\BTC-Purchase-Tracker-1.7.0-*.zip -Algorithm SHA256
```

Compare each calculated hash with the entry for the **same filename** in
`checksums.txt`. Uppercase and lowercase hash letters are equivalent.

**macOS:**

```bash
cat checksums.txt
shasum -a 256 BTC-Purchase-Tracker-1.7.0-macOS-arm64.zip
```

Compare the calculated hash with the entry for
`BTC-Purchase-Tracker-1.7.0-macOS-arm64.zip` in `checksums.txt`.

### 2. Verify the package inside the ZIP

After extracting the release ZIP, open a terminal or PowerShell **in the
extracted folder**, where the application package and its `.sha256` file are
stored together. Keep the filenames unchanged.

**Linux — verify the extracted AppImage:**

```bash
sha256sum -c ./*.sha256
```

**Windows / PowerShell — verify the inner portable ZIP before extracting it:**

```powershell
Get-Content .\*.sha256
Get-FileHash .\*.zip -Algorithm SHA256
```

Compare each calculated hash with the value for the same filename in the included
`.sha256` file. Run this check in the extracted folder, separate from the outer
ZIP and `checksums.txt`. After the hash matches, extract the inner ZIP and run
`BTC-Purchase-Tracker.exe`.

**macOS — verify the extracted DMG:**

```bash
shasum -a 256 -c ./*.sha256
```

A matching checksum checks file integrity against that checksum; it is not a
publisher signature.

**Italiano:** `checksums.txt`, scaricato separatamente dalla pagina Releases,
verifica i tre ZIP completi di Windows, Linux e macOS. Ogni ZIP contiene anche un
file `.sha256` per verificare il pacchetto estratto: ZIP portabile per Windows,
AppImage per Linux o DMG per macOS. Su Windows estrai prima lo ZIP scaricato,
poi lo ZIP contenuto al suo interno, quindi esegui `BTC-Purchase-Tracker.exe`.

## Building from source

BTC Purchase Tracker is written in **C++20** using **Qt 6 Widgets** and **Qt SQL / SQLite**.

### Source organization / Organizzazione dei sorgenti

The main window coordinates archive operations, filtering and screen updates.
The two chart components receive their data from the main window. Database access stays in the archive layer.

La finestra principale coordina le operazioni sugli archivi, i filtri e gli aggiornamenti della schermata. Passa ai due componenti grafici i dati da visualizzare.

| Source / Sorgente | Responsibility / Responsabilità |
| --- | --- |
| `src/mainwindow.h/.cpp` | Main-window coordination, archive commands and filters / Coordinamento della finestra principale, comandi degli archivi e filtri |
| `src/purchasedialog.h/.cpp` | Purchase editor, file selection and read-only JSON viewer / Acquisti, selezione allegati e visualizzatore JSON in sola lettura |
| `src/importers/jsonimporter.*`, `src/importers/robosats.*` | Format detection and RoboSats reader / Riconoscimento formato e lettore RoboSats |
| `src/importpreview.cpp` | Field selection and confirmation / Scelta dei campi e conferma |
| `src/archiveanalysis.*`, `src/archiveviews.*` | Filters, platforms and archive checks / Filtri, piattaforme e verifica archivio |
| `src/purchasepricechart.h/.cpp` | Purchase-price chart, hover and point interactions / Grafico dei prezzi, indicatore al mouse e interazione con i punti |
| `src/monthlysummarydialog.h/.cpp` | Monthly-summary dialog and its private spending-chart widget / Finestra del riepilogo mensile e relativo widget grafico privato |
| `src/monthlystats.h/.cpp` | Monthly spending and DCA calculations / Calcoli della spesa mensile e della media DCA |
| `src/database.h/.cpp`, `src/csvutils.h/.cpp`, `src/backup.h/.cpp`, `src/attachments.h/.cpp` | SQLite, CSV, backups and attachments / SQLite, CSV, backup e allegati |

### Arch Linux / EndeavourOS

Install the typical build dependencies:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base
```

Build and run:

```bash
bash build.sh
ctest --test-dir build --output-on-failure
./build/btc-purchase-tracker
```

### AppImage

The repository includes an AppImage build script:

```bash
bash build_appimage.sh
```

A GitHub Actions workflow is also included at:

`.github/workflows/appimage.yml`

### Windows

The repository includes a GitHub Actions workflow for generating a portable Windows x64 build:

`.github/workflows/windows.yml`

### macOS Apple Silicon

Run **Actions → Build macOS Apple Silicon → Run workflow** on GitHub.
The workflow is `.github/workflows/macos.yml`; it also runs on `v*` tags.
It uses the native Apple Silicon `macos-15` runner, Qt 6.8.3, and runs the tests
before packaging. Download the `BTC-Purchase-Tracker-1.7.0-macOS-arm64`
artifact and extract the DMG and its checksum from the artifact ZIP.
The dependency-source artifact is for maintainers.

To build locally, install Xcode command-line tools, CMake and the official Qt
6.8 desktop macOS kit, then put that kit’s `bin` directory on `PATH`:

```bash
cmake -S . -B build-macos -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(qmake -query QT_INSTALL_PREFIX)" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build-macos --parallel 3
ctest --test-dir build-macos --output-on-failure
bash scripts/package-macos.sh build-macos
```

Packaging needs internet access for the matching Qt source archives. Use a fresh
`dist/macos-package` staging directory for each package.
Implementation references: [Qt deployment](https://doc.qt.io/qt-6.8/macos-deployment.html),
[Qt macOS requirements](https://doc.qt.io/qt-6.8/macos.html),
[GitHub runners](https://docs.github.com/en/actions/reference/runners/github-hosted-runners).

## License

BTC Purchase Tracker is free and open-source software licensed under the **GNU General Public License v3.0 or later (GPL-3.0-or-later)**. See [`LICENSE`](LICENSE) for the complete license text.

You may use, study, modify and redistribute the software under the terms of the GPL. If you distribute modified versions or other covered derivative works, the GPL requires the corresponding source code to remain available under the applicable GPL terms.

Copyright (c) 2026 BTC Purchase Tracker contributors.

Third-party components and licensing information are listed in [`THIRD_PARTY.md`](THIRD_PARTY.md).

The **BTC Purchase Tracker** name and logo identify the official project. The software license does not grant permission to present modified or unofficial builds as official releases of BTC Purchase Tracker.

---

**BTC Purchase Tracker** — keep track of your Bitcoin purchases locally, simply and precisely.
