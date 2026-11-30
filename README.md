# BTC Purchase Tracker

**BTC Purchase Tracker** is a local desktop application for recording Bitcoin purchases, comparing
purchase prices, and keeping order notes and screenshots alongside your history.

It is designed to work without accounts, cloud services or wallet connections: your purchase history is stored in a local SQLite database under your control.

**Version:** 1.4.0<br>
**Platforms:** Windows x64 · Linux x86_64 · macOS Apple Silicon (M1 and later)<br>
**Interface languages:** Italian · English  
**Currencies:** EUR · USD

## Changes in 1.4.0 / Novità della 1.4.0

**English**

- Optional multiline **Notes**, searchable globally or through the dedicated Notes filter.
- One optional screenshot per purchase, copied into the managed **Allegati** folder and opened from the table.
- **Full backup** ZIPs containing a consistent SQLite snapshot and all referenced screenshots, with a dedicated **Database → Restore backup…** command.
- Automatic upgrade of existing databases, with a pre-upgrade SQLite copy for databases that contain purchases.
- CSV import/export and the automatic CSV copy include notes and screenshot references. Old CSVs remain importable.
- Restore a full ZIP backup directly during first setup or after resetting the app.
- Developer contact in **Info → BTC Purchase Tracker**, with a clickable email address and a copy button.
- The **BTC** label covers purchases received on-chain or through Lightning. Currency remains EUR or USD for each database.

**Italiano**

- Campo facoltativo **Note** su più righe, incluso nella ricerca globale e nel filtro dedicato.
- Uno screenshot facoltativo per acquisto, copiato nella cartella gestita **Allegati** e apribile dalla tabella.
- **Backup completo** in ZIP con una copia coerente del database SQLite e tutti gli screenshot associati, con il comando **Database → Ripristina backup…**.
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

- Added Settings → Theme → Light / Dark (Settings → Theme → Light / Dark).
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
- Choose where the database is stored on first launch
- Copy the active database and referenced screenshots to another folder while retaining the previous folder as a safety copy
- Switch the interface between Italian and English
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

On first launch, choose **Open or create database** to select the database folder,
or **Restore ZIP backup** to recover a complete backup directly. An existing
database in the selected folder is opened with its stored currency. A newly created
database prompts for EUR or USD. A restored ZIP loads its stored currency automatically.

## EUR and USD databases

When creating a new database, BTC Purchase Tracker asks you to choose either **EUR** or **USD**.

The selected currency is permanently associated with that database and cannot be changed later. The application does **not** perform currency conversion.

If you want to track purchases made in a different currency, use a separate database.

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

Dates can be searched using a complete date, month/year or year. Amount searches
use the permanent EUR or USD currency of the active database. BTC values accept
either decimal notation or whole satoshi values.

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

The file is refreshed after relevant database operations, providing an additional human-readable copy of the purchase history.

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

During **First setup**, including the first launch after an application reset,
choose **Restore ZIP backup** to recover your database and screenshots without
creating an empty database first. Select the ZIP, then choose the parent folder
for the newly restored directory. The currency comes from the restored database.
Cancelling the file/folder selection or encountering a restore error returns you
to the first-setup choices.

**Open or create database** follows the folder-selection flow. Existing databases
load automatically; a new database prompts for its permanent currency.


**Full backup** creates an ordinary, unencrypted ZIP containing:

- **btc-purchase-tracker.sqlite**, produced using SQLite's consistent snapshot operation
- every screenshot referenced by that snapshot, under **Allegati/**

The backup is written to a temporary file and replaces the destination only after
it has been completed successfully. Missing or modified referenced screenshots
cause the backup to fail, preserving any previous ZIP at that destination.

Choose **Database → Restore backup…**, select the ZIP and choose a destination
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

## Note, screenshot e backup — guida italiana

Alla **Prima configurazione**, anche dopo il reset dell’app, puoi scegliere
**Apri o crea database** oppure **Ripristina backup ZIP**. La prima opzione
permette di selezionare una cartella e apre automaticamente un database esistente,
oppure chiede EUR/USD per crearne uno nuovo.

Con **Ripristina backup ZIP** scegli direttamente lo ZIP e la cartella principale
di destinazione. Il programma recupera database e screenshot in una nuova cartella
e carica la valuta salvata. Se annulli la selezione del file o della destinazione,
oppure il ripristino fallisce, torni alle scelte della prima configurazione.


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

**Backup completo** crea uno ZIP con una copia coerente del database e tutti
gli screenshot associati agli acquisti. Se un’immagine associata manca o è
stata modificata, il backup fallisce e l’eventuale ZIP precedente viene conservato.
Per recuperarlo usa **Database → Ripristina backup…**. Scegli il file e la cartella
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

Prebuilt packages are available from the GitHub **Releases** section.

### Windows x64

Download the Windows ZIP archive, extract it and run:

`BTC-Purchase-Tracker.exe`

The Windows release is portable and does not require a traditional installer.

### Windows SmartScreen warning

On Windows 10/11, Microsoft Defender SmartScreen may display a blue warning because the application is unsigned and has not yet built a recognized reputation. If you downloaded it from the official GitHub Releases page, click **More info** and then **Run anyway**. The application is not code-signed because trusted code-signing requires a verified publisher identity, which conflicts with the project's anonymous, privacy-focused nature. The source code is publicly available for review, and the published SHA-256 checksums can be used to verify that downloaded files match the official release.

The archive does not bundle the Microsoft Visual C++ runtime. If the application does not start or Windows reports a missing runtime DLL, install the latest official **Microsoft Visual C++ Redistributable x64** from [Microsoft's download page](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170), then start the application again.

### Linux x86_64

Download the Linux AppImage from the release assets. If it is supplied inside a ZIP, extract it first.

If necessary, make it executable:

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

Download the `.dmg`, open it, and drag **BTC Purchase Tracker** into
**Applications**. Eject the disk image and launch the app from Applications.
Qt and SQLite are included; no Homebrew, Qt installation or Rosetta is needed.
Choose a writable folder for your database, such as a dedicated folder in Documents.

This build is ad-hoc signed, without an Apple Developer ID or notarization.
If macOS blocks it because the developer cannot be verified, after attempting to
open it go to **System Settings → Privacy & Security → Open Anyway** and confirm,
provided you trust the source of the download. See
[Apple’s instructions](https://support.apple.com/en-us/102445).

## SHA-256 verification

Download `checksums.txt` alongside the release archives. Its entries must refer to the exact files published on the GitHub Releases page: the complete Windows/Linux ZIP files and, when available, the macOS DMG. The Mac workflow also provides a separate `.dmg.sha256` file.

On Linux, place `checksums.txt` and the downloaded ZIP file or files in the same folder and run:

```bash
sha256sum -c checksums.txt --ignore-missing
```

On Windows, calculate the hash of the downloaded ZIP in PowerShell using the corresponding command, then compare it with the value in `checksums.txt`:

```powershell
Get-FileHash .\BTC-Purchase-Tracker-1.4.0-Windows-x64.zip -Algorithm SHA256
Get-FileHash .\BTC-Purchase-Tracker-1.4.0-x86_64.zip -Algorithm SHA256
```

On macOS, put the DMG and its matching `.dmg.sha256` file in the same folder:

```bash
shasum -a 256 -c BTC-Purchase-Tracker-1.4.0-macOS-arm64.dmg.sha256
```

A matching checksum checks file integrity against that checksum; it is not a publisher signature.

## Building from source

BTC Purchase Tracker is written in **C++20** using **Qt 6 Widgets** and **Qt SQL / SQLite**.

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
before packaging. Download the `BTC-Purchase-Tracker-1.4.0-macOS-arm64`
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
