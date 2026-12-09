# BTC Purchase Tracker v1.5.1

## English

BTC Purchase Tracker 1.5.1 is a maintenance release that reorganizes the chart
components to make future development easier to maintain.

- **A dedicated purchase-price chart component**, retaining hover information,
  the average-price line, click-to-select behavior and the overlapping-purchase menu.
- **A dedicated monthly-summary dialog**, retaining the selected year, active
  search, archive currency and monthly spending chart.
- **Additional UI regression scenarios** for monthly summaries in Italian/English,
  EUR/USD and light/dark, including combined filters and empty search results.

All features introduced in 1.5.0 remain available. Existing archives and backups
stay compatible: updating from 1.5.0 introduces no new database migration and
requires no manual conversion. Purchase calculations, CSV conventions, full-backup
format, notes and screenshot associations are retained.

## Italiano

BTC Purchase Tracker 1.5.1 è una versione di manutenzione che riorganizza i
componenti grafici per facilitare lo sviluppo e la manutenzione futuri.

- **Componente dedicato al grafico dei prezzi degli acquisti**, mantenendo
  informazioni al passaggio del mouse, linea del prezzo medio, selezione della
  riga al clic e menu per gli acquisti sovrapposti.
- **Finestra dedicata al riepilogo mensile**, mantenendo anno selezionato,
  ricerca attiva, valuta dell’archivio e grafico della spesa mensile.
- **Ulteriori scenari di test automatico** del riepilogo mensile in
  italiano/inglese, EUR/USD e tema chiaro/scuro, compresi filtri combinati e
  ricerche senza risultati.

Restano disponibili tutte le funzionalità introdotte nella 1.5.0. Archivi e backup
esistenti restano compatibili: passare dalla 1.5.0 non introduce nuove migrazioni
del database e non richiede conversioni manuali. Restano invariati calcoli degli
acquisti, convenzioni CSV, formato dei backup completi, note e associazioni agli
screenshot.
