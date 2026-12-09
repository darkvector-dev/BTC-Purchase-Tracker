# BTC Purchase Tracker

**BTC Purchase Tracker** is a local desktop application for recording Bitcoin purchases, comparing
purchase prices, and keeping order notes and screenshots alongside your history.

It is designed to work without accounts, cloud services or wallet connections: your purchase history is stored in a local SQLite database under your control.

**Version:** 1.5.1<br>
**Platforms:** Windows x64 · Linux x86_64 · macOS Apple Silicon (M1 and later)<br>
**Interface languages:** Italian · English  
**Currencies:** EUR · USD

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

## Features

- Record purchase date, site / exchange, amount spent, BTC, satoshi and TX / transaction ID
- Add, edit and delete purchases
- Keep multiline order notes and one screenshot with each purchase
- Open saved screenshots directly from the purchase table
- View total fiat spent, total BTC purchased and total satoshi
- Calculate the average purchase price per BTC
- Calculate the average monthly DCA spending for the selected period
- Filter purchases and totals by year
- View the purchase-price trend on a chronological chart
- Compare the effective price per BTC for each purchase in the sortable **Price/BTC** column
- Hover over the chart to see purchase dates, amounts spent and prices per BTC
- Click a chart point to select and reveal its purchase in the table, with a choice for overlapping points
- Inspect all purchases on the same date and their daily spending total
- View monthly spending on a vertical bar chart
- Sort purchase data directly from the table
- Search purchases by date, exchange, amount, BTC / satoshi, TX / transaction ID or notes
- Combine live search with the year filter and recalculate visible totals, averages and charts
- Click summary values to copy them to the clipboard
- Import purchases from CSV with validation and duplicate detection
- Export the complete purchase history to CSV
- Export a purchase report, including notes and screenshot references, to PDF
- Create full ZIP backups containing the SQLite database and referenced screenshots
- Restore full ZIP backups or previous SQLite backups into a new folder
- Automatically maintain a CSV safety copy next to the database
- Use the guided welcome screen to create, open or restore an archive
- Accept the proposed local app-data folder or choose where a new archive is stored
- Copy the active database and referenced screenshots to another folder while retaining the previous folder as a safety copy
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
   including a renamed file. The app reads its currency and finds managed images
   in **Allegati** beside that file. Keep the file and Allegati together. Opening
   a file validates its SQLite signature and expected purchase columns first;
   unrelated or invalid files are rejected. Older tracker archives still receive
   the existing notes/screenshot migration when required.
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
before importing. Existing databases and old backup files do not need conversion.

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
- TX / transaction ID
- optional multiline notes
- one optional screenshot

BTC and satoshi remain mathematically consistent when entering or importing data.

## Search and filters

The year filter can be combined with a live search across all purchase fields or
limited to date, exchange, amount, BTC / satoshi, TX / transaction ID or notes.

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
- duplicate TX / IDs
- rows containing errors

Valid rows are then inserted in a single SQLite transaction.

The `TOTALI` / `TOTALS` summary from the application’s CSV export is ignored
on import, independently of the interface language and database currency.
It is neither an extra purchase nor an invalid row. Actual malformed purchases
are still reported. Duplicate detection uses nonempty TX / IDs; purchases without
a TX / ID are not automatically deduplicated when importing the same file again.

## Automatic CSV safety copy

BTC Purchase Tracker automatically maintains:

`btc_purchase_tracker_autobackup.csv`

in the same folder as the active SQLite database.

The file is refreshed when the archive opens and after successful purchase
add/edit/delete/import operations. It uses ISO dates (YYYY-MM-DD), even when the
interface uses a different date format. Existing rows are regenerated too; the
first open of this version can therefore update this automatic file to ISO.

This CSV includes purchase notes and relative screenshot references. It contains
text only. Use **Full backup** to preserve both the database and its associated images.

## Notes, screenshots and backups

### Purchase notes and screenshots

Open **New purchase** or **Edit purchase** to enter optional multiline notes.
The table shows a short preview; hovering shows the full note. Notes are included
in global search and the **Notes** search filter. They are also included in CSV
exports, the automatic CSV copy and PDF reports.

Use **Add screenshot…** to select one readable PNG, JPEG or BMP image per purchase.
The selected image is copied when you save the purchase. Cancelling the dialog
does not copy it. The saved copy is independent of the original file.

The database stores the relative reference to the managed copy. Images live in
**Allegati**, next to **btc-purchase-tracker.sqlite**, under unique names derived
from their contents. This avoids collisions between screenshots with the same
original filename and allows the application to detect modified files.

Click **Open screenshot** in the table to use the system's default image viewer.
To replace a missing or modified image, edit the purchase and select the image again.
The application does not embed screenshots into PDF reports; it prints their references.

Replacing a screenshot, removing its association or deleting a purchase keeps
the previous managed image on disk. Failed saves may also leave an unreferenced
copy. Full ZIP backups include only screenshots referenced by the database
snapshot. These retained files can be kept for recovery; they are not automatically
deleted. **Reset application** removes the database, automatic CSV and settings,
while retaining the Allegati folder, manual backups and exported documents.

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

**Full backup** creates an ordinary, unencrypted ZIP containing:

- **btc-purchase-tracker.sqlite**, produced using SQLite's consistent snapshot operation
- every screenshot referenced by that snapshot, under **Allegati/**

The backup is written to a temporary file and replaces the destination only after
it has been completed successfully. Missing or modified referenced screenshots
cause the backup to fail, preserving any previous ZIP at that destination.

Choose **Archive → Restore backup…**, select the ZIP and choose a destination
parent folder. The app validates the archive, extracts it into a new uniquely named
**BTC-restored-…** folder, verifies the screenshot contents, then opens that restored
database. The previously active database folder is retained.

The restore command also accepts older **.sqlite** and **.db** backups. If screenshot
copies are available in an Allegati folder next to that SQLite file, they are copied.
Otherwise their references are retained and the app reports the missing images so
you can attach them again. A standalone SQLite file cannot contain the external images.

Full backups use the ZIP32 stored-file format. Each complete archive must be
smaller than **4 GiB** and contain fewer than **65,535 files**, including the database.
The restore command supports the ZIP profile written by this application.
ZIP64, encrypted archives, compressed/repacked ZIPs and arbitrary ZIP contents
are not accepted. The ZIP can also be extracted using a standard archive manager.
For manual transfer, copy the database and the Allegati folder together.

### CSV transfer and compatibility

The existing CSV columns keep their order. **Notes** (or **Note**) and **Screenshot**
are appended. CSV exports contain text and relative image references, without image
bytes. Multiline notes, quotes and separators are escaped and read back correctly.

To import both text and screenshots via CSV, place the **Allegati** folder next
to the CSV before importing. Available images are verified and copied into the
active database's Allegati folder when valid purchases are saved. If an image
is missing, its reference is retained and the app reports its absence.
Use full ZIP backups for a complete transfer with the fewest manual steps.

CSVs from previous versions can be imported with empty notes and screenshots.
Existing TX/ID duplicate detection is retained: a matching nonempty TX/ID skips
that purchase, including its notes and attachment. Reimporting purchases with
an empty TX/ID can add duplicates.

When opening a database that lacks the new fields, the app adds them in a
transaction. Existing records receive empty values. Before upgrading a database
containing purchases, a uniquely named **.pre-1.4.0-….sqlite** snapshot is written
next to it. If the upgrade fails, the app reports the error.
Use version **1.4.0 or later** to manage notes, screenshots and full ZIP backups.
Earlier application versions do not manage those additions.

Database files, CSVs, ZIP backups, notes and screenshots are stored without
application-level encryption. Keep private order information in a location you
control. Do not put wallet secrets or RoboSats recovery credentials into notes
or screenshots. The diagnostic log excludes note text and screenshot contents.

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
nuove righe di impostazioni nel CSV, conversioni dei database o nuovi backup ZIP.

Restano importabili i precedenti formati data giorno/mese e ISO. Non si tenta di
indovinare mese/giorno nei CSV esterni: le vecchie date con slash restano giorno/mese;
per file esterni americani usa date ISO prima di importarli. Per trasferire anche le
immagini rimangono valide le istruzioni su **Allegati** e backup completo qui sotto.

## Note, screenshot e backup — guida italiana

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
  cartella **Allegati** accanto al file per mantenere disponibili gli screenshot.
- **Ripristina un backup** permette di scegliere direttamente lo ZIP e la
  cartella principale di destinazione. Database e screenshot vengono recuperati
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

Con **Aggiungi screenshot…** scegli un’immagine PNG, JPEG o BMP leggibile.
È previsto **uno screenshot per acquisto**. Al salvataggio il programma crea
una copia nella cartella **Allegati**, accanto al database. Puoi quindi spostare
o eliminare il file originale. Se annulli la finestra, la selezione viene scartata.
Il database conserva un riferimento relativo alla copia gestita, che ha un nome
derivato dal contenuto dell’immagine.

Clicca **Apri screenshot** nella tabella per aprirla con il visualizzatore del
sistema. Per sostituire un’immagine mancante o modificata, apri **Modifica** e
selezionala nuovamente. I PDF riportano note e riferimenti ai file; le immagini
restano nella cartella Allegati.

Il salvataggio propone un nome con data e ora locali del computer, ad esempio
**btc-purchase-tracker-backup-2026-12-06_14-30-45.zip**. Il suffisso fisso
**AAAA-MM-GG_OO-mm-ss** facilita l’ordinamento cronologico e distingue i backup
fatti nello stesso giorno. Puoi modificare il nome proposto. Gli ZIP vengono
creati quando scegli **Backup completo**; non viene introdotto un backup ZIP
programmato.

**Backup completo** crea uno ZIP con una copia coerente del database e tutti
gli screenshot associati agli acquisti. Se un’immagine associata manca o è
stata modificata, il backup fallisce e l’eventuale ZIP precedente viene conservato.
Per recuperarlo usa **Archivio → Ripristina backup…**. Scegli il file e la cartella
principale di destinazione. Il programma controlla il contenuto, crea una nuova
cartella **BTC-restored-…** e apre il database recuperato. La cartella del database
precedente viene conservata.

Sono accettati anche i vecchi backup **.sqlite/.db**. Gli screenshot vengono copiati
se la relativa cartella Allegati si trova accanto al file SQLite selezionato.
Per gli eventuali riferimenti senza immagine compare un avviso. Per un trasferimento
manuale completo, copia insieme database e cartella Allegati.

Lo ZIP completo deve essere inferiore a **4 GiB**, con meno di **65.535 file**.
Il comando di ripristino accetta gli ZIP prodotti dal tracker. Gli archivi
ricompressi, cifrati o ZIP64 richiedono un’estrazione manuale con un gestore archivi.
Il formato ZIP del tracker è privo di compressione e cifratura.

I CSV includono le colonne aggiuntive **Note** e **Screenshot**, con testo e
riferimenti relativi. Per trasferire anche le immagini tramite CSV, colloca
Allegati accanto al CSV prima dell’importazione. Le immagini disponibili vengono
verificate e copiate al salvataggio degli acquisti importati; quelle mancanti sono
segnalate. Il CSV automatico conserva gli stessi dati testuali. Per una copia
completa usa lo ZIP. Le righe con TX/ID non vuoto già presente vengono saltate,
comprese note e immagine; le righe senza TX/ID possono essere duplicate reimportandole.

I vecchi database vengono aggiornati automaticamente con i campi facoltativi.
Se contengono acquisti, prima dell’aggiornamento viene creata una copia SQLite
**.pre-1.4.0-….sqlite** nella stessa cartella. I vecchi CSV restano importabili.
Per gestire le nuove informazioni utilizza la versione 1.4.0 o successiva.

Rimuovere l’associazione, sostituire lo screenshot o eliminare un acquisto
conserva sul disco le immagini già copiate. Anche un salvataggio fallito può
lasciare una copia non associata. Lo ZIP include soltanto quelle associate
agli acquisti della copia del database. **Ripristina applicazione…** conserva
la cartella Allegati, i backup manuali e i documenti esportati.

Database, CSV, note, immagini e ZIP sono privi di cifratura applicativa.
Conservali in una posizione sotto il tuo controllo ed evita di inserire segreti
del wallet o credenziali di recupero RoboSats nelle note o negli screenshot.
Il log diagnostico esclude il testo delle note e il contenuto delle immagini.

## Diagnostic log

A diagnostic log can be exported from the **Info** menu when troubleshooting is required.

The exported log is limited to approximately **200 KB** and contains technical application events only. It does not include purchase amounts, BTC / satoshi values, transaction notes, TX / IDs or the Lightning BOLT12 Offer.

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

Prebuilt packages are available from the official GitHub [Releases page](https://github.com/darkvector-dev/BTC-Purchase-Tracker/releases).

Each release provides three ZIP archives and a separate `checksums.txt` file:

| Platform | Download | Application package inside the ZIP |
| --- | --- | --- |
| Windows x64 | `BTC-Purchase-Tracker-1.5.1-Windows-x64.zip` | A portable ZIP containing the application |
| Linux x86_64 | `BTC-Purchase-Tracker-1.5.1-x86_64.zip` | An AppImage |
| macOS Apple Silicon | `BTC-Purchase-Tracker-1.5.1-macOS-arm64.zip` | A DMG disk image |

Download the ZIP for your operating system and `checksums.txt` from the same
release. Verify the downloaded ZIP before extracting it, as described under
**SHA-256 verification** below. Each ZIP also contains a `.sha256` file for its
included application package.

Extract the downloaded ZIP into its own folder and keep the original download
outside that folder. This also keeps the two Windows ZIP archives separate.

### Windows x64

Download `BTC-Purchase-Tracker-1.5.1-Windows-x64.zip` and extract it into its own
folder. Then extract the portable ZIP contained inside it and run:

`BTC-Purchase-Tracker.exe`

The executable is inside the inner ZIP, so Windows requires **two extraction
steps**. The Windows release is portable and does not require a traditional installer.

### Windows SmartScreen warning

On Windows 10/11, Microsoft Defender SmartScreen may display a blue warning because the application is unsigned and has not yet built a recognized reputation. If you downloaded it from the official GitHub Releases page, click **More info** and then **Run anyway**. The application is not code-signed because trusted code-signing requires a verified publisher identity, which conflicts with the project's anonymous, privacy-focused nature. The source code is publicly available for review, and the published SHA-256 checksums can be used to verify that downloaded files match the official release.

The archive does not bundle the Microsoft Visual C++ runtime. If the application does not start or Windows reports a missing runtime DLL, install the latest official **Microsoft Visual C++ Redistributable x64** from [Microsoft's download page](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170), then start the application again.

### Linux x86_64

Download `BTC-Purchase-Tracker-1.5.1-x86_64.zip` and extract it to obtain the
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

Download `BTC-Purchase-Tracker-1.5.1-macOS-arm64.zip` and extract it to obtain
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
Get-FileHash .\BTC-Purchase-Tracker-1.5.1-*.zip -Algorithm SHA256
```

Compare each calculated hash with the entry for the **same filename** in
`checksums.txt`. Uppercase and lowercase hash letters are equivalent.

**macOS:**

```bash
cat checksums.txt
shasum -a 256 BTC-Purchase-Tracker-1.5.1-macOS-arm64.zip
```

Compare the calculated hash with the entry for
`BTC-Purchase-Tracker-1.5.1-macOS-arm64.zip` in `checksums.txt`.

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
The two chart-related components receive the data they display; moving them into
dedicated files does not move database operations into the widgets.

La finestra principale coordina operazioni sugli archivi, filtri e aggiornamenti
della schermata. I due componenti grafici ricevono i dati da visualizzare:
la separazione dei file non trasferisce operazioni sul database nei widget.

| Source / Sorgente | Responsibility / Responsabilità |
| --- | --- |
| `src/mainwindow.h/.cpp` | Main-window coordination, archive commands and filters / Coordinamento della finestra principale, comandi degli archivi e filtri |
| `src/purchasepricechart.h/.cpp` | Purchase-price chart, hover and point interactions / Grafico dei prezzi, indicatore al mouse e interazione con i punti |
| `src/monthlysummarydialog.h/.cpp` | Monthly-summary dialog and its private spending-chart widget / Finestra del riepilogo mensile e relativo widget grafico privato |
| `src/monthlystats.h/.cpp` | Monthly spending and DCA calculations / Calcoli della spesa mensile e della media DCA |
| `src/database.h/.cpp`, `src/csvutils.h/.cpp`, `src/backup.h/.cpp`, `src/attachments.h/.cpp` | Existing data, CSV, full-backup and attachment modules / Moduli esistenti per dati, CSV, backup completi e allegati |

### Arch Linux / EndeavourOS

Install the typical build dependencies:

```bash
sudo pacman -S --needed base-devel cmake ninja qt6-base
```

Build and run:

```bash
./build.sh
./build/btc-purchase-tracker
```

### AppImage

The repository includes an AppImage build script:

```bash
./build_appimage.sh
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
before packaging. Download the `BTC-Purchase-Tracker-1.5.1-macOS-arm64`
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
