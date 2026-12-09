# Release 1.5.1

## Final 1.5.1 build checks

The maintainer reported successful manual Linux and Windows checks on the
refactored candidate while it was labelled 1.5.0. Manual macOS verification is
still pending. This is a report of manual checks, not a substitute for the final
1.5.1 workflow results.

- Build the final 1.5.1 commit and let all three workflows run their existing tests.
- Confirm application version, welcome and About labels, macOS bundle version,
  package filenames and BUILD-INFO agree on 1.5.1.
- On the new Linux/Windows packages, perform a quick launch/version/archive/chart
  check. Repeating the entire manual regression exercise is unnecessary for the
  version/documentation-only delta when automatic tests pass and this check is clean.
- Complete manual macOS launch, chart/filter and packaging checks on a real Mac.
- Check the new monthly-summary regression scenarios in the UI test result:
  IT/EN, EUR/USD, light/dark, year/search filters and empty results.
- Confirm README separates the 1.5.1 maintenance changes from 1.5.0 features, and
  release notes describe the 1.5.1 scope.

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
  - `BTC-Purchase-Tracker-1.5.1-Windows-x64.zip`
  - `BTC-Purchase-Tracker-1.5.1-Windows-x64.zip.sha256`
  - `BTC-Purchase-Tracker-1.5.1-x86_64.AppImage`
  - `BTC-Purchase-Tracker-1.5.1-x86_64.AppImage.sha256`
  - `BTC-Purchase-Tracker-1.5.1-macOS-arm64.dmg`
  - `BTC-Purchase-Tracker-1.5.1-macOS-arm64.dmg.sha256`
- Preserve the Windows and macOS Qt Base and Qt SVG source archives emitted by Actions;
  publish them separately with the release or provide their exact source links.
- Confirm that the Windows `BUILD-INFO.txt` lists Qt Base and Qt SVG and that the
  AppImage contains `usr/share/doc/btc-purchase-tracker/BUILD-INFO.txt`.
- Add screenshots made with demonstration data and concise release notes.
- Publish the release. GitHub Actions artifacts expire after their retention period.
