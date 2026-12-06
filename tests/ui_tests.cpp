#include "mainwindow.h"
#include "startupdialog.h"
#include "language.h"
#include "theme.h"
#include "backup.h"
#include "attachments.h"

#include <QApplication>
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSettings>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char *description) {
    if (!condition) throw std::runtime_error(description);
}
QPushButton *button(QWidget *widget, const char *name) {
    auto *found = widget->findChild<QPushButton *>(name);
    require(found, name); return found;
}
QString fixture(const QString &folder, AppCurrency::Currency currency, bool many = false) {
    QDir().mkpath(folder);
    const QString file = QDir(folder).filePath("btc-purchase-tracker.sqlite");
    Database db;
    require(db.open(file), "create fixture");
    require(db.setCurrency(currency), "fixture currency");
    QImage image(20, 20, QImage::Format_RGB32); image.fill(Qt::green);
    const QString png = QDir(folder).filePath("order.png"); image.save(png);
    for (int i = 0; i < (many ? 35 : 1); ++i) {
        Purchase purchase;
        purchase.date = QDate(2025, 1, 1).addDays(i == 2 ? 1 : i);
        purchase.site = QStringLiteral("Exchange %1").arg(i, 2, 10, QChar('0'));
        purchase.euroCents = 10000;
        purchase.sats = (i == 1 || i == 2) ? 200000 : 100000;
        purchase.notes = i == 0 ? "unique needle" : "order details";
        purchase.txid = QStringLiteral("tx-%1").arg(i);
        purchase.screenshotSource = png;
        require(db.addPurchase(purchase), "fixture purchase");
    }
    return file;
}

void languageAndWelcome() {
    require(AppLanguage::forLocale(QLocale("it_CH")) == AppLanguage::Language::Italian, "Italian OS");
    require(AppLanguage::forLocale(QLocale("de_DE")) == AppLanguage::Language::English, "English fallback");
    require(AppLanguage::forLocale(QLocale("en_US")) == AppLanguage::Language::English, "English OS");
    AppLanguage::setCurrent(AppLanguage::Language::English);
    AppLanguage::load(); require(AppLanguage::isEnglish(), "saved English preference");
    AppLanguage::setCurrent(AppLanguage::Language::Italian);
    AppLanguage::load(); require(!AppLanguage::isEnglish(), "saved Italian preference");
    StartupDialog dialog;
    dialog.show(); QApplication::processEvents();
    const QString folder = dialog.folder();
    require(!QFile::exists(QDir(folder).filePath("btc-purchase-tracker.sqlite")), "welcome creates no database");
    require(!dialog.findChild<QLabel *>("startupIcon")->pixmap().isNull(), "embedded icon");
    require(!button(&dialog, "startupNew")->text().contains("Start"), "Italian only");
    dialog.findChild<QComboBox *>("startupLanguage")->setCurrentIndex(1);
    require(button(&dialog, "startupNew")->text().startsWith("Start"), "live English welcome");
    button(&dialog, "startupNew")->click();
    require(!button(&dialog, "startupCreate")->isEnabled(), "explicit currency required");
    dialog.findChild<QComboBox *>("startupCurrency")->setCurrentIndex(2);
    require(dialog.currency() == AppCurrency::Currency::UsDollar, "USD selected");
    dialog.findChild<QComboBox *>("startupLanguage")->setCurrentIndex(0);
    require(dialog.currency() == AppCurrency::Currency::UsDollar, "language switch preserves currency");
    require(button(&dialog, "startupCreate")->text() == "Crea archivio", "live Italian create page");
    button(&dialog, "startupBack")->click();
    require(button(&dialog, "startupNew")->isVisible(), "back to welcome");
    dialog.reject();
    require(!QFile::exists(QDir(folder).filePath("btc-purchase-tracker.sqlite")), "cancel leaves files untouched");
}

// Drive real modal dialogs through their public UI. Timer callbacks only act on
// visible controls; cancelled/failed paths must return to the same welcome.
void startupCase(const QString &kind, const QString &source, const QString &destination,
                 const QString &existingFile, AppCurrency::Currency expected) {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker"); settings.clear();
    if (kind == "remembered-folder") settings.setValue("databaseFolder", QFileInfo(existingFile).absolutePath());
    if (kind == "remembered-file") settings.setValue("databaseFile", existingFile);
    if (kind == "missing") settings.setValue("databaseFile", destination + "/missing.sqlite");
    settings.sync();
    AppLanguage::setCurrent(AppLanguage::Language::English);
    int welcomeCount = 0, errors = 0, fileChoices = 0;
    bool cancelled = false;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *active = QApplication::activeModalWidget();
        if (auto *setup = qobject_cast<StartupDialog *>(active)) {
            ++welcomeCount;
            if (kind == "exit") { setup->reject(); return; }
            if (kind == "create") {
                button(setup, "startupNew")->click();
                setup->findChild<QLineEdit *>("startupFolder")->setText(destination);
                setup->findChild<QComboBox *>("startupCurrency")->setCurrentIndex(2);
                button(setup, "startupCreate")->click();
            } else if (kind == "open" || kind == "missing" || kind == "invalid" ||
                       ((kind == "cancel" || kind == "cancel-folder" || kind == "corrupt") && welcomeCount > 1))
                button(setup, "startupOpen")->click();
            else button(setup, "startupRestore")->click();
        } else if (auto *message = qobject_cast<QMessageBox *>(active)) {
            if (message->icon() == QMessageBox::Critical || message->icon() == QMessageBox::Warning) ++errors;
            message->accept();
        } else if (auto *file = qobject_cast<QFileDialog *>(active)) {
            if (kind == "cancel" && !cancelled) { cancelled = true; file->reject(); return; }
            if (kind == "cancel-folder" && !cancelled && file->fileMode() == QFileDialog::Directory) {
                cancelled = true; file->reject(); return;
            }
            QString chosen;
            if (file->fileMode() == QFileDialog::Directory) chosen = destination;
            else {
                ++fileChoices;
                if (kind == "open" || kind == "missing" || ((kind == "cancel" || kind == "cancel-folder" || kind == "corrupt") && welcomeCount > 1)) chosen = existingFile;
                else if (kind == "invalid" && fileChoices > 1) chosen = existingFile;
                else chosen = source;
            }
            file->selectFile(chosen);
            if (auto *edit = file->findChild<QLineEdit *>("fileNameEdit")) edit->setText(chosen);
            QMetaObject::invokeMethod(file, "accept", Qt::DirectConnection);
        }
    });
    driver.start(5);
    MainWindow window;
    driver.stop();
    if (kind == "exit") {
        require(!window.isReady() && settings.value("databaseFile").toString().isEmpty(), "closing welcome cancels startup cleanly");
        return;
    }
    auto *table = window.findChild<QTableWidget *>();
    require(table && table->rowCount() == (kind == "create" ? 0 : 1), "startup purchase count");
    require(table->horizontalHeaderItem(2)->text() == AppCurrency::code(expected), "startup currency");
    if (kind.startsWith("remembered")) require(welcomeCount == 0, "remembered archive skips welcome");
    else require(welcomeCount > 0, "first run displays welcome");
    if (kind == "corrupt" || kind == "invalid") require(errors == 1, "invalid source reported once");
    else require(errors == 0, "no unexpected startup errors");
    if (kind == "cancel" || kind == "cancel-folder" || kind == "corrupt" || kind == "invalid") require(welcomeCount == 2, "return to welcome");
    if (kind == "create") require(window.findChild<QLabel *>("emptyArchiveMessage")->isVisibleTo(&window), "new archive hint");
    const QString file = settings.value("databaseFile").toString();
    require(QFileInfo::exists(file), "remember exact archive file");
    if (kind == "open" || kind == "remembered-file") require(file == existingFile, "renamed archive remembered");
    Database checked; require(checked.open(file), "reopen resulting archive");
    require(checked.currency() == expected, "persisted currency");
    for (const auto &purchase : checked.purchases())
        if (!purchase.screenshot.isEmpty()) require(Attachments::verify(file, purchase.screenshot, nullptr), "restored screenshot");
    std::cout << "startup " << kind.toStdString() << " passed\n";
}

void archiveFolderFlows(const QString &source, const QString &destination) {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker"); settings.clear();
    settings.setValue("databaseFile", source); settings.sync();
    MainWindow window; window.show(); QApplication::processEvents();
    const QString targetFolder = QDir(destination).filePath("moved archive");
    require(QDir().mkpath(targetFolder), "create move destination");
    bool cancel = true;
    int pickers = 0, errors = 0;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            ++pickers;
            if (cancel) { dialog->reject(); return; }
            dialog->selectFile(targetFolder);
            if (auto *edit = dialog->findChild<QLineEdit *>("fileNameEdit")) edit->setText(targetFolder);
            QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
        } else if (auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            if (message->icon() == QMessageBox::Critical || message->icon() == QMessageBox::Warning) ++errors;
            message->accept();
        }
    });
    driver.start(5);
    require(QMetaObject::invokeMethod(&window, "changeDatabaseFolder", Qt::DirectConnection), "invoke folder change");
    require(settings.value("databaseFile").toString() == source, "cancel folder change preserves active archive");
    cancel = false;
    require(QMetaObject::invokeMethod(&window, "changeDatabaseFolder", Qt::DirectConnection), "invoke folder move");
    driver.stop();
    const QString target = QDir(targetFolder).filePath("btc-purchase-tracker.sqlite");
    require(pickers == 2 && errors == 0, "folder change opens chooser on both attempts");
    require(settings.value("databaseFile").toString() == target && QFileInfo::exists(source), "archive copied and original retained");
    Database checked; require(checked.open(target), "reopen moved archive");
    require(checked.currency() == AppCurrency::Currency::UsDollar && checked.purchases().size() == 1, "move preserves currency and records");
    const auto purchase = checked.purchases().first();
    require(Attachments::verify(target, purchase.screenshot, nullptr), "move includes screenshot");
    std::cout << "archive folder select/cancel/copy passed\n";
}

QPoint pointAtX(QWidget *chart, int x) {
    const QImage image = chart->grab().toImage().scaled(chart->size());
    int minY = image.height(), maxY = -1;
    for (int y = 12; y < image.height() - 34; ++y) {
        const QColor c = image.pixelColor(x, y);
        if (c.red() > 200 && c.green() > 85 && c.green() < 190 && c.blue() < 65) {
            minY = qMin(minY, y); maxY = qMax(maxY, y);
        }
    }
    require(maxY >= minY, "find rendered chart point");
    // At an extreme price, the point is above the average-price dashed line.
    return QPoint(x, minY + 3);
}
void click(QWidget *widget, const QPoint &point, Qt::MouseButton which = Qt::LeftButton) {
    QMouseEvent event(QEvent::MouseButtonPress, point, widget->mapToGlobal(point), which, which, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}

void chartSelection(const QString &file, const QString &invalidFile) {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker"); settings.clear();
    settings.setValue("databaseFile", file); settings.sync();
    MainWindow window; window.resize(1220, 620); window.show(); QApplication::processEvents();
    auto *table = window.findChild<QTableWidget *>();
    auto *chart = window.findChild<QWidget *>("purchasePriceChart");
    require(chart && table->rowCount() == 35, "chart fixture ready");
    QTimer cancel;
    QObject::connect(&cancel, &QTimer::timeout, [&] {
        if (auto *setup = qobject_cast<StartupDialog *>(QApplication::activeModalWidget())) setup->reject();
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) dialog->reject();
    });
    cancel.start(5);
    window.findChild<QAction *>("newArchiveAction")->trigger();
    window.findChild<QAction *>("openArchiveAction")->trigger();
    cancel.stop();
    require(table->rowCount() == 35 && settings.value("databaseFile").toString() == file, "cancel keeps active archive");
    QTimer invalid;
    QObject::connect(&invalid, &QTimer::timeout, [&] {
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            dialog->selectFile(invalidFile);
            if (auto *edit = dialog->findChild<QLineEdit *>("fileNameEdit")) edit->setText(invalidFile);
            QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
        } else if (auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) message->accept();
    });
    invalid.start(5);
    window.findChild<QAction *>("openArchiveAction")->trigger();
    invalid.stop();
    require(table->rowCount() == 35 && settings.value("databaseFile").toString() == file, "invalid switch keeps active archive");
    table->sortItems(1, Qt::DescendingOrder);
    const QPoint first = pointAtX(chart, 73);
    click(chart, first);
    require(table->currentItem() && table->currentItem()->data(Qt::UserRole).toLongLong() == 1, "select by ID after sorting");
    require(table->visualItemRect(table->currentItem()).intersects(table->viewport()->rect()), "selected row scrolled into view");
    const auto selected = table->currentItem()->data(Qt::UserRole);
    click(chart, QPoint(30, 20));
    click(chart, first, Qt::RightButton);
    require(table->currentItem()->data(Qt::UserRole) == selected, "empty area and right click leave selection");

    // Two purchases share both day and price while other dates exist. Select
    // the second record explicitly from the overlap menu.
    const int overlapX = qRound(73.0 + (chart->width() - 94.0) / 34.0);
    const QImage image = chart->grab().toImage().scaled(chart->size());
    int overlapY = -1;
    for (int y = image.height() - 39; y > 18; --y) {
        const QColor c = image.pixelColor(overlapX, y);
        if (c.red() > 200 && c.green() > 85 && c.green() < 190 && c.blue() < 65) { overlapY = y - 2; break; }
    }
    require(overlapY > 0, "overlap point rendered");
    bool menuSeen = false;
    QTimer choose;
    QObject::connect(&choose, &QTimer::timeout, [&] {
        if (auto *menu = chart->findChild<QMenu *>("overlappingPurchases")) {
            if (menu->objectName() == "overlappingPurchases") {
                menuSeen = menu->actions().size() == 2;
                QAction *action = nullptr;
                for (auto *candidate : menu->actions())
                    if (candidate->data().toLongLong() == 3) action = candidate;
                require(action, "expected overlap ID available");
                menu->setActiveAction(action);
                QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QApplication::sendEvent(menu, &enter);
            }
        }
    });
    choose.start(10);
    click(chart, QPoint(overlapX, overlapY));
    choose.stop();
    require(menuSeen, "overlapping purchases disambiguated");
    require(table->currentItem()->data(Qt::UserRole).toLongLong() == 3, "chosen overlap record selected");
    auto *search = window.findChild<QLineEdit *>();
    require(search, "search field");
    search->setText("unique needle"); QApplication::processEvents();
    require(table->rowCount() == 1, "search updates chart and table");
    click(chart, pointAtX(chart, qRound((73.0 + chart->width() - 21.0) / 2.0)));
    require(table->currentItem()->data(Qt::UserRole).toLongLong() == 1, "filtered single point selects correct record");
    search->setText("no such order"); QApplication::processEvents();
    click(chart, first);
    require(table->rowCount() == 0 && !table->currentItem(), "empty chart click is harmless");
    std::cout << "chart selection passed\n";
}

void previews() {
    const QString folder = qEnvironmentVariable("BTC_UI_PREVIEW_DIR");
    if (folder.isEmpty()) return;
    QDir().mkpath(folder);
    for (bool dark : {false, true}) {
        AppTheme::setDark(dark);
        for (auto language : {AppLanguage::Language::Italian, AppLanguage::Language::English}) {
            AppLanguage::setCurrent(language);
            StartupDialog dialog;
            dialog.show(); QApplication::processEvents();
            const QString suffix = QStringLiteral("%1-%2").arg(dark ? "dark" : "light", AppLanguage::isEnglish() ? "en" : "it");
            dialog.grab().save(QDir(folder).filePath("welcome-" + suffix + ".png"));
            dialog.showCreatePage(); QApplication::processEvents();
            dialog.grab().save(QDir(folder).filePath("create-" + suffix + ".png"));
        }
    }
    AppTheme::setDark(false);
}
}

int main(int argc, char **argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    QTemporaryDir root;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, root.filePath("settings"));
    QApplication::setOrganizationName("BTCPurchaseTracker");
    QApplication::setApplicationName("BTCPurchaseTracker");
    AppTheme::initialize(); AppLanguage::installQtTranslations();
    QTimer timeout;
    QObject::connect(&timeout, &QTimer::timeout, [] { std::cerr << "UI test timed out\n"; std::exit(2); });
    timeout.start(60000);
    try {
        previews();
        languageAndWelcome();
        const QString eur = fixture(root.filePath("eur"), AppCurrency::Currency::Euro);
        const QString usd = fixture(root.filePath("usd"), AppCurrency::Currency::UsDollar);
        const QString renamed = root.filePath("usd/custom-name.sqlite");
        require(QFile::copy(usd, renamed), "renamed fixture");
        {
            StartupDialog dialog;
            dialog.showCreatePage();
            dialog.findChild<QLineEdit *>("startupFolder")->setText(QFileInfo(usd).absolutePath());
            dialog.findChild<QComboBox *>("startupCurrency")->setCurrentIndex(1);
            QTimer::singleShot(5, [] {
                if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) box->accept();
            });
            button(&dialog, "startupCreate")->click();
            require(dialog.result() != QDialog::Accepted, "existing archive refuses creation");
            Database checked; require(checked.open(usd) && checked.currency() == AppCurrency::Currency::UsDollar
                && checked.purchases().size() == 1, "existing archive currency and purchases preserved");
        }
        const QString zipEur = root.filePath("eur.zip"), zipUsd = root.filePath("usd.zip");
        { Database db; require(db.open(eur) && FullBackup::create(db, zipEur, nullptr), "EUR ZIP fixture"); }
        { Database db; require(db.open(usd) && FullBackup::create(db, zipUsd, nullptr), "USD ZIP fixture"); }
        const QString broken = root.filePath("broken.zip");
        { QFile f(broken); require(f.open(QIODevice::WriteOnly), "bad ZIP fixture"); f.write("invalid"); }
        const QString unrelated = root.filePath("unrelated.sqlite");
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", "unrelated-fixture"); db.setDatabaseName(unrelated); require(db.open(), "unrelated DB");
            QSqlQuery query(db); require(query.exec("CREATE TABLE unrelated (value TEXT)"), "unrelated schema");
        }
        QSqlDatabase::removeDatabase("unrelated-fixture");
        const QString legacyFolder = root.filePath("legacy"); QDir().mkpath(legacyFolder);
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", "legacy-fixture");
            db.setDatabaseName(QDir(legacyFolder).filePath("btc-purchase-tracker.sqlite")); require(db.open(), "legacy DB");
            QSqlQuery query(db);
            require(query.exec("CREATE TABLE purchases (id INTEGER PRIMARY KEY AUTOINCREMENT, purchase_date TEXT NOT NULL, site TEXT NOT NULL, euro_cents INTEGER NOT NULL, sats INTEGER NOT NULL, txid TEXT NOT NULL DEFAULT '', created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)"), "legacy schema");
            require(query.exec("INSERT INTO purchases(purchase_date,site,euro_cents,sats,txid) VALUES('2025-01-01','Legacy',10000,100000,'legacy-tx')"), "legacy row");
        }
        QSqlDatabase::removeDatabase("legacy-fixture");
        QFile before(unrelated); require(before.open(QIODevice::ReadOnly), "read unrelated fixture");
        const auto digest = QCryptographicHash::hash(before.readAll(), QCryptographicHash::Sha256); before.close();
        startupCase("create", {}, root.filePath("new"), usd, AppCurrency::Currency::UsDollar);
        startupCase("exit", {}, root.path(), usd, AppCurrency::Currency::UsDollar);
        startupCase("open", {}, root.path(), renamed, AppCurrency::Currency::UsDollar);
        startupCase("remembered-folder", {}, root.path(), eur, AppCurrency::Currency::Euro);
        startupCase("remembered-folder", {}, root.path(), QDir(legacyFolder).filePath("btc-purchase-tracker.sqlite"), AppCurrency::Currency::Euro);
        require(!QDir(legacyFolder).entryList({"*.pre-1.4.0-*.sqlite"}, QDir::Files).isEmpty(), "legacy pre-upgrade snapshot");
        startupCase("remembered-file", {}, root.path(), renamed, AppCurrency::Currency::UsDollar);
        startupCase("missing", {}, root.path(), renamed, AppCurrency::Currency::UsDollar);
        startupCase("zip-eur", zipEur, root.path(), eur, AppCurrency::Currency::Euro);
        startupCase("zip-usd", zipUsd, root.path(), usd, AppCurrency::Currency::UsDollar);
        startupCase("cancel", zipEur, root.path(), eur, AppCurrency::Currency::Euro);
        startupCase("cancel-folder", zipEur, root.path(), eur, AppCurrency::Currency::Euro);
        startupCase("corrupt", broken, root.path(), eur, AppCurrency::Currency::Euro);
        startupCase("invalid", unrelated, root.path(), eur, AppCurrency::Currency::Euro);
        QFile after(unrelated); require(after.open(QIODevice::ReadOnly), "read unchanged unrelated DB");
        require(QCryptographicHash::hash(after.readAll(), QCryptographicHash::Sha256) == digest, "unrelated DB unchanged");
        archiveFolderFlows(usd, root.path());
        const QString many = fixture(root.filePath("many"), AppCurrency::Currency::Euro, true);
        chartSelection(many, unrelated);
        std::cout << "UI tests passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n'; return 1;
    }
    return 0;
}
