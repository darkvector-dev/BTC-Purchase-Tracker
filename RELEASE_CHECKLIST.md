# Release 1.7.0

## Upgrade and feature checks

- Update both README.md and RELEASE_NOTES.md in English and Italian for each release change. Check the version, menu labels, package names and documented behavior against the build.
- Test the CSV and PDF warning with and without linked files. Try export, Cancel, Esc and Full backup. Cancel the ZIP picker once, then save and restore a ZIP and verify both attachment types. Check that the warning never appears during automatic CSV updates.

- In a test profile, restore a 1.6.0 ZIP into an empty folder. Close 1.6.0 and verify that 1.7.0 reopens the same test archive with the saved language, date format and theme.
- Follow [TEST_IT.md](TEST_IT.md). Exercise manual entry, plain attachment, RoboSats preview, cancel, existing values, attaching or discarding the original and reopening a 1.6.0 attachment. Confirm sales and mismatched currencies are blocked.
- Check clipboard text and images, replacement confirmation, shortcuts on each OS, site suggestions, combined filters, platform totals and read-only integrity reporting. On macOS exercise both file and folder selection.
- Use only synthetic summaries for public reports. Confirm no JSON payload appears in the log, CSV or PDF.
- Verify the original macOS name `BTC Purchase Tracker.app`, bundle ID `org.darkvectordev.btc-purchase-tracker` and version 1.7.0. Check the executable and DMG filenames.

## Final build checks

- In the source ZIP, keep `LICENSE`, `licenses/` and `THIRD_PARTY.md`. Exclude the root-level `LICENSE.txt` duplicate. Binary packaging scripts generate their own copies from `LICENSE`.

- Build the same 1.7.0 revision on Linux x86_64, Windows x64 and macOS arm64.
  Check all five CTest suites and launch the extracted packages on each platform.
- Verify version labels in Welcome, About, the macOS bundle, BUILD-INFO and packages.
- On a copy of a 1.5.1 archive, check currency, amounts, notes, TX/IDs, screenshots
  and a single pre-upgrade SQLite snapshot. Restore a 1.5.1 ZIP separately.
- Exercise all four combinations of screenshot and JSON. Sort and filter, then
  click each link. Verify the system image viewer and the read-only JSON viewer.
  Replace and remove each attachment independently and cancel an edit.
- Exercise no identifier, TX/ID only, Payment Hash only and both. Check invalid
  hashes, mixed case, copying, partial search, duplicate prompts and CSV skips.
- Test missing and altered files, UTF-8 JSON, the 16 MiB limit and malformed input.
  Verify that CSV, PDF and diagnostic logs do not include the JSON payload.
- Restore a 1.6.0 ZIP and move an archive. Compare original and restored files
  byte for byte and check both links with the original folder unavailable.

## Full regression reference

The checklist below remains a reference for broader changes and for outstanding
platform checks; it does not mean every item must be repeated after editing only
version labels and documentation.

- Run the IT/EN × EUR/USD × three-date-format UI regression matrix. Verify
  satoshi in both the total card and table, fiat/BTC/price values, edit/save,
  live language/date changes, search and PDF output.
- Verify exact integer-cent/satoshi round trips and rejection of numeric overflow,
  excess fiat/BTC decimals and invalid grouping. Check localized entry examples.
- Compare manual and automatic CSV output: same columns, plain numeric values and
  ISO dates in both. Import an old DD/MM/YYYY CSV while the UI is MM/DD/YYYY and
  verify the date retains day-first meaning when reexported to ISO.
- Confirm automatic CSV regeneration at archive open and after successful data
  operations, with old rows also using ISO. Verify notes/screenshots and TOTALS.

- On macOS, run btc-folder-picker-tests without the global
  AA_DontUseNativeDialogs override (the test intentionally leaves it unset).
  Verify the production folder picker has DontUseNativeDialog enabled.
- Manually check the macOS folder picker in welcome/new archive, backup restore
  during first launch and the Archive → Change folder command, including cancel
  and paths on an external drive. The Qt picker is intentional for these flows.
- Test first launch with no settings on Italian and non-Italian systems; then
  verify that a saved manual preference overrides system language.
- Verify welcome in IT/EN and light/dark, including the original icon, GitHub
  link, email, keyboard navigation and a small display/high display scaling.
- Verify that Date format is absent from welcome and appears directly below currency
  in New archive, with a visible localized ISO CSV note and example. Check Back,
  language changes and saved-date preference retention.
- Check that the full-backup save dialog proposes a ZIP filename with the local
  date and time (YYYY-MM-DD_HH-mm-ss), and that a renamed ZIP still restores.
- Create both EUR and USD archives; no currency is preselected. Check the
  proposed application-data folder, custom folder, Back, cancel and refusal to
  overwrite an existing archive.
- Open a renamed tracker SQLite file and relaunch. Check legacy folder-only
  settings and missing remembered files. Unrelated or invalid SQLite files must
  be rejected without being changed.
- Restore EUR/USD ZIPs from welcome, cancel each chooser, and retry after a
  corrupt ZIP. Existing/restored archives must not ask for currency.
- Check the Archive menu's new/open/full-backup commands and cancel each without
  losing the active archive. A new archive displays the first-purchase hint.
- Click points after sorting the table and combining search/year filters;
  confirm the correct row is selected and scrolled into view. Test a single
  point, an empty chart, right clicks and overlapping points with the choice menu.
- Run all three workflows from the same reviewed commit or tag. Their test steps must pass.
- Confirm that old databases receive a pre-upgrade SQLite copy and retain all purchases after the purchase details migration.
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
- Create a full ZIP backup, restore it into a new folder, and open both attachment types.
  Check both EUR and USD, and restore a pre-1.4.0 SQLite backup.
- Move the database folder and verify all referenced attachments at the destination.
- Import an exported CSV with Allegati beside it, and again without the files.
  Check the missing-attachment notice and confirm note text survives the round trip.
- Confirm a failed full backup preserves the previous ZIP.
- Confirm all SHA-256 files against their corresponding download.
- For the public release, keep each Actions download as an outer ZIP with
  the package and its matching SHA-256 file inside. Check the exact filenames.
  - BTC-Purchase-Tracker-1.7.0-Windows-x64.zip (portable ZIP inside)
  - BTC-Purchase-Tracker-1.7.0-x86_64.zip (AppImage inside)
  - BTC-Purchase-Tracker-1.7.0-macOS-arm64.zip (DMG inside)
- Generate checksums.txt from those three final outer ZIPs. Verify both levels
  independently and attach checksums.txt alongside the three ZIPs.
- Preserve the Windows and macOS Qt Base and Qt SVG source archives emitted by Actions;
  publish them separately with the release or provide their exact source links.
- Confirm that the Windows `BUILD-INFO.txt` lists Qt Base and Qt SVG and that the
  AppImage contains `usr/share/doc/btc-purchase-tracker/BUILD-INFO.txt`.
- Add screenshots made with demonstration data and concise release notes.
- Publish the release. GitHub Actions artifacts expire after their retention period.
