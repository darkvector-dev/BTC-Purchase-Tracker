# BTC Purchase Tracker v1.5.0

## English

BTC Purchase Tracker 1.5.0 introduces a guided welcome screen and connects the
purchase-price chart directly to your purchase history.

- **A new welcome screen** with the original app icon, a discreet GitHub link and developer contact.
- **Three clear starting points:** start a new archive, open an existing archive, or restore a full ZIP backup.
- **Simpler archive creation:** choose EUR or USD explicitly, then accept the suggested local app-data folder or select another location. Existing archives and restored backups automatically retain their saved currency.
- **One interface language at a time:** Italian on Italian-language systems, English otherwise, with a saved manual choice taking priority. Change language immediately from the welcome screen or later in Settings.
- **Localized numbers:** dashboard, table, charts, monthly summaries and PDF follow the selected interface language, independently of EUR/USD. BTC and money entry/editing follow the same convention.
- **Choose your date format:** day first, month first or ISO, directly below currency in New archive and later in Settings. A visible note explains the ISO CSV format. Stored dates remain unchanged.
- **ISO CSV dates:** manual exports and the automatic CSV copy now write YYYY-MM-DD. Old day-first CSVs remain importable; numeric CSV conventions and columns stay compatible. The automatic copy can switch to ISO as soon as the updated app opens the archive.
- **Dated ZIP backup names:** the save dialog proposes the local date and time in the filename (YYYY-MM-DD_HH-mm-ss), making backup history easier to recognize and sort.
- **Click the chart to find a purchase:** its row is selected and scrolled into view. Sorting, search and year filters are respected. Overlapping points offer a menu to choose the purchase.
- **An Archive menu** for creating, opening, locating, copying and backing up your data, plus a helpful message before your first purchase.
- **macOS folder selection:** creation, restore and archive relocation use the Qt picker, including before the main window is visible.
- **Direct reopening:** normal launches go straight to the last archive. Missing files lead back to welcome with guidance; cancelled or failed setup choices can be retried.

Version 1.5.0 keeps the database fields, full-backup format and
purchase-price calculation introduced in earlier releases. Existing EUR/USD
archives, old CSVs, notes and screenshot associations remain supported. Older
archives missing the notes/screenshot fields still receive the existing migration
and pre-upgrade snapshot when populated. Keep **Allegati** beside the SQLite file
when copying an archive manually, or use **Create full backup…** for a complete ZIP.

Native open/save file dialogs can use the operating system's own language and
appearance; macOS folder choices use the Qt picker. The welcome screen is for setup and archive recovery; normal launches
open your data directly.

## Italiano

BTC Purchase Tracker 1.5.0 introduce un avvio guidato e collega direttamente il
grafico dei prezzi allo storico degli acquisti.

- **Nuovo benvenuto** con l’icona originale, un link GitHub discreto e il contatto dello sviluppatore.
- **Tre scelte chiare:** iniziare un nuovo archivio, aprire un archivio esistente oppure ripristinare un backup ZIP completo.
- **Creazione semplificata:** selezioni esplicitamente EUR o USD e accetti la cartella dati locale proposta oppure ne scegli un’altra. Archivi esistenti e backup ripristinati mantengono automaticamente la valuta salvata.
- **Una sola lingua alla volta:** italiano sui sistemi in italiano, inglese negli altri casi, con precedenza alla scelta manuale salvata. Puoi cambiare subito lingua nel benvenuto o successivamente nelle Impostazioni.
- **Numeri localizzati:** schede, tabella, grafici, riepilogo mensile e PDF seguono la lingua dell’interfaccia, indipendentemente da EUR/USD. Inserimento e modifica degli importi seguono la stessa convenzione.
- **Formato data a scelta:** giorno/mese, mese/giorno oppure ISO, subito sotto la valuta in Nuovo archivio e successivamente nelle Impostazioni. Una nota visibile spiega il formato ISO dei CSV. Le date salvate rimangono identiche.
- **Date ISO nei CSV:** esportazione manuale e copia automatica usano ora AAAA-MM-GG. I vecchi CSV giorno/mese restano importabili; numeri e colonne mantengono le convenzioni precedenti. Il CSV automatico può passare a ISO già all’apertura dell’archivio con la versione aggiornata.
- **Nomi datati per i backup ZIP:** il salvataggio propone data e ora locali nel nome del file (AAAA-MM-GG_OO-mm-ss), per riconoscere e ordinare più facilmente lo storico.
- **Clic dal grafico all’acquisto:** la riga corrispondente viene selezionata e l’elenco scorre per mostrarla. Ordinamento, ricerca e filtro anno sono rispettati. Per punti sovrapposti compare un menu di scelta.
- **Menu Archivio** per creare, aprire, individuare, copiare e salvare i dati, con un messaggio utile prima del primo acquisto.
- **Selezione cartelle su macOS:** creazione, ripristino e spostamento usano il selettore Qt, anche prima che la finestra principale sia visibile.
- **Riapertura diretta:** negli avvii normali si entra nell’ultimo archivio. Se manca compare il benvenuto con una spiegazione; annullamenti ed errori nella configurazione permettono di riprovare.

La 1.5.0 mantiene campi del database, formato dei backup completi e
calcolo del prezzo/BTC delle versioni precedenti. Restano supportati archivi
EUR/USD, vecchi CSV, note e collegamenti agli screenshot. Gli archivi precedenti
ai campi note/screenshot ricevono ancora la migrazione già prevista, con copia
preventiva se contengono acquisti. Per un trasferimento manuale conserva
**Allegati** accanto al file SQLite, oppure usa **Crea backup completo…** per lo ZIP.

I selettori nativi per aprire o salvare file possono usare lingua e aspetto del
sistema operativo; le cartelle su macOS si scelgono con il selettore Qt. Il benvenuto serve alla configurazione e al recupero dell’archivio;
gli avvii normali aprono direttamente i dati.
