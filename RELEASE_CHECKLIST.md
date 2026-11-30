# Release 1.4.0

- Run all three workflows from the same reviewed commit or tag. Their test steps must pass.
- Confirm that old databases receive a pre-upgrade SQLite copy and retain all purchases after the notes/screenshot migration.
- Test every search mode in Italian and English, both alone and combined with the year filter.
- Confirm that search results recalculate totals, averages, the price chart and the monthly chart.
- Confirm that clearing the search restores every purchase for the selected year.
- Test the resulting Windows portable ZIP and Linux AppImage.
- Build the Apple Silicon DMG and test it on the iMac M3 before publishing.
  Check first launch/Gatekeeper, icon, Retina layout, Cmd+F, and IT/EN labels.
  Add/edit/delete demo purchases, export CSV/PDF, import CSV, create and restore
  a SQLite backup, close and reopen the installed app. No local Qt should be required.
- Reimport an exported CSV in IT/EN and EUR/USD: TOTALI/TOTALS must not produce
  an error or become a purchase. Nonempty TXIDs must still be deduplicated.
- Add/edit notes containing line breaks, quotes, semicolons and Unicode text; search them in IT/EN.
- Attach a PNG/JPEG/BMP, cancel an edit, replace it and remove its association.
  Confirm single-click opening, missing-image handling and retained detached copies.
- Create a full ZIP backup, restore it into a new folder, and open its screenshots.
  Check both EUR and USD, and restore a pre-1.4.0 SQLite backup.
- Move the database folder and verify all referenced screenshots at the destination.
- Import an exported CSV with Allegati beside it, and again without the images.
  Check the missing-image notice and confirm note text survives the round trip.
- Confirm a failed full backup preserves the previous ZIP.
- Confirm all SHA-256 files against their corresponding download.
- Create a draft GitHub Release and attach only these normal user downloads:
  - `BTC-Purchase-Tracker-1.4.0-Windows-x64.zip`
  - `BTC-Purchase-Tracker-1.4.0-Windows-x64.zip.sha256`
  - `BTC-Purchase-Tracker-1.4.0-x86_64.AppImage`
  - `BTC-Purchase-Tracker-1.4.0-x86_64.AppImage.sha256`
  - `BTC-Purchase-Tracker-1.4.0-macOS-arm64.dmg`
  - `BTC-Purchase-Tracker-1.4.0-macOS-arm64.dmg.sha256`
- Preserve the Windows and macOS Qt Base and Qt SVG source archives emitted by Actions;
  publish them separately with the release or provide their exact source links.
- Confirm that the Windows `BUILD-INFO.txt` lists Qt Base and Qt SVG and that the
  AppImage contains `usr/share/doc/btc-purchase-tracker/BUILD-INFO.txt`.
- Add screenshots made with demonstration data and concise release notes.
- Publish the release. GitHub Actions artifacts expire after their retention period.
