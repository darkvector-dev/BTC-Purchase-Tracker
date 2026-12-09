# UI extraction candidate — based on 1.5.0

Prepared on 9 December 2026. Application and packaging versions remain 1.5.0; this is a source candidate to build and validate, not a published release.

## Changes

- `PurchasePriceChart` and `PurchaseChartPoint` now live in `src/purchasepricechart.h/.cpp`. The existing data setters, click callback, hit testing, overlapping-purchase menu and rendering instructions are retained. Table selection remains in `MainWindow`.
- `MonthlySummaryDialog` now lives in `src/monthlysummarydialog.h/.cpp`. `MonthlySpendChart` is private to its implementation. The dialog receives the calculated summary, selected year, currency and trimmed search context. Database access, search/year filtering and `MonthlyStats::calculate()` remain in `MainWindow::showMonthlySummary()`.
- The new components are registered in the application's CMake source list. The existing UI test target inherits this list, so it builds the same implementations as the application.
- The existing UI suite is extended to exercise monthly summaries for IT/EN, EUR/USD and light/dark themes. It checks all years, one year, a literal search containing HTML-like text, a combined year/search filter, empty results and closing the dialog. Rendered monthly amounts are compared against explicitly specified expected data through the extracted display component.

`mainwindow.cpp` decreases from 2,564 to 1,955 lines.

## Checks completed

- Original ZIP integrity check passed. Its SHA-256 remains `cdb60a5ae53c69042081196877c64fc451636e3d42d67635faf294ca69f5450b`.
- All eight extracted price-chart method bodies retain identical C++ tokens, including strings and comments; only their enclosing declarations and indentation change. Its point structure, private state and callback type are retained.
- The monthly-chart class body is byte-identical to the original.
- All 37 other `MainWindow` method bodies are byte-identical. The monthly-summary method retains the same database query, error path, filtering and calculation, then delegates presentation to the new dialog.
- The monthly-dialog UI instructions match the original after replacing the local dialog receiver with `this` and the window members with explicit input parameters.
- Of the 66 original files, only `CMakeLists.txt`, `src/mainwindow.cpp` and `tests/ui_tests.cpp` change. The remaining 63 files are byte-identical, including database, CSV, backup, attachment, formatting, language/theme and platform workflow files.
- CMake references and delimiter/whitespace checks passed. These are source checks, not a C++ compilation.

## Validation still required

CMake, a C++ compiler and Qt development packages are unavailable in the preparation environment. A baseline configure attempt stopped with `cmake: command not found`. Neither the original nor the extracted application could be built here; the existing and extended C++ test suites have not been executed.

Use the existing GitHub Actions workflows to compile and run CTest on Linux, Windows and macOS before treating this candidate as validated. No workflow changes are required for the new files.

For a local environment with the required development tools:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

After the automated checks, manually confirm price-chart hover/click behavior, overlapping purchases, search/year filters, monthly summaries and IT/EN/light/dark display using temporary or copied archives. Keep the currently published version until these checks pass.
