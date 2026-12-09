# UI component extraction — 1.5.1

Prepared on 9 December 2026 from the refactored 1.5.0 source candidate. The
maintainer reported successful manual checks on Linux and Windows before this
candidate's version labels were changed to 1.5.1. Manual macOS checks are pending.

## Implementation

- `PurchasePriceChart` and `PurchaseChartPoint` live in
  `src/purchasepricechart.h/.cpp`. The data setters, click callback, hit testing,
  overlapping-purchase menu and rendering instructions are retained. Table
  selection remains in `MainWindow`.
- `MonthlySummaryDialog` lives in `src/monthlysummarydialog.h/.cpp`.
  `MonthlySpendChart` is private to its implementation. The dialog receives the
  calculated summary, selected year, currency and trimmed search context.
  Database access, search/year filtering and `MonthlyStats::calculate()` remain
  in `MainWindow::showMonthlySummary()`.
- CMake registers the new components for the application. The existing UI test
  target inherits the same source list.
- The UI suite includes monthly-summary scenarios for IT/EN, EUR/USD and
  light/dark: all years, one year, literal HTML-like search text, combined
  year/search filters, empty results and closing the dialog. Rendered monthly
  amounts are compared against explicitly specified expected data using the
  extracted display component.

`mainwindow.cpp` decreased from 2,564 to 1,955 lines.

## Version and documentation update

Relative to the manually checked refactor candidate, the 1.5.1 preparation changes
only version literals, build/package metadata and documentation. No further
application logic, test logic, data format or calculation changes were made.
README distinguishes 1.5.1 maintenance from 1.5.0 features and retains the previous
release history. Release notes and download examples describe the current version.

Application version, welcome/About labels, CMake, AppImage/Windows/macOS package
names, build information and macOS instructions all identify version 1.5.1.

## Source comparisons

The original extraction preserved all eight price-chart method bodies, its point
structure, private state and callback API. The monthly-chart class body is
byte-identical to the original. Other `MainWindow` method bodies were retained;
the 1.5.1 update subsequently changes only the About dialog's version text.
The monthly-dialog UI instructions match the original after replacing the local
dialog receiver with `this` and the window members with explicit input parameters.

The exact manually checked source baseline was
`BTC-Purchase-Tracker-1.5.0-ui-refactor-source.zip`, SHA-256
`7ef57f40b82ebcb8f204af7aa8985c71b293554176091e870e4ae9d2abf14385`.
The original published-source input was preserved separately.

## Validation status and final build

- Linux: the maintainer reported successful launch, theme/language/date changes,
  application reset and backup restore on the refactored candidate.
- Windows: the maintainer reported successful manual tests on the same refactor.
- macOS: manual verification remains pending; Linux/Windows results do not replace it.
- The preparation environment has no CMake/C++/Qt development toolchain, so the
  assistant has not compiled the final 1.5.1 sources or run their C++ tests here.

Build the final 1.5.1 sources and run the existing GitHub Actions test steps on all
three platforms. The documentation/version update does not require repeating the
entire manual regression exercise on Linux/Windows, but perform a quick launch
check of the resulting packages: welcome/About show 1.5.1, the intended archive
opens, both charts display, and package filenames carry 1.5.1. Complete manual
macOS checks when a Mac is available.

For a local environment with the required development tools:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```
