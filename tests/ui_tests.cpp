#include <QCheckBox>
#include "mainwindow.h"
#include "monthlysummarydialog.h"
#include "monthlystats.h"
#include "startupdialog.h"
#include "language.h"
#include "theme.h"
#include "backup.h"
#include "attachments.h"
#include "formatting.h"
#include "inputnumbers.h"
#include "purchasedialog.h"
#include "csvutils.h"

#include <QApplication>
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QClipboard>
#include <QDesktopServices>
#include <QUrl>
#include <QCryptographicHash>
#include <QDir>
#include <QDateEdit>
#include <QDateTime>
#include <QDialogButtonBox>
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
#include <QPlainTextEdit>
#include <QSettings>
#include <QScrollArea>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
#include <limits>
#include <stdexcept>

// Intercept local-file launches so CI never starts the system image viewer.
class ImageOpener : public QObject {
    Q_OBJECT
public:
    QUrl opened;
public slots:
    void open(const QUrl &url) { opened = url; }
};

namespace {
void require(bool condition, const char *description) {
    if (!condition) throw std::runtime_error(description);
}
void requireContains(const QString &actual, const QString &expected, const char *description) {
    if (!actual.contains(expected))
        throw std::runtime_error(QStringLiteral("%1 [Qt %2]: expected number '%3', actual '%4'")
            .arg(QString::fromUtf8(description), QString::fromLatin1(qVersion()), expected, actual).toStdString());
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
        purchase.paymentHash = QString::number(i + 1, 16).rightJustified(64, '0');
        QFile json(QDir(folder).filePath("order.json"));
        require(json.open(QIODevice::WriteOnly), "create JSON");
        json.write("{\"order\":" + QByteArray::number(i) + "}");
        json.close();
        purchase.jsonSource = json.fileName();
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
    const auto previousDateFormat = AppFormatting::dateFormat();
    auto *dateFormat = dialog.findChild<QComboBox *>("startupDateFormat");
    auto *dateHelp = dialog.findChild<QLabel *>("startupDateFormatHelp");
    require(dateFormat && dateHelp && !dateFormat->isVisible() && !dateHelp->isVisible(), "welcome keeps date choice on the new archive page");
    const QString folder = dialog.folder();
    require(!QFile::exists(QDir(folder).filePath("btc-purchase-tracker.sqlite")), "welcome creates no database");
    require(!dialog.findChild<QLabel *>("startupIcon")->pixmap().isNull(), "embedded icon");
    require(!button(&dialog, "startupNew")->text().contains("Start"), "Italian only");
    dialog.findChild<QComboBox *>("startupLanguage")->setCurrentIndex(1);
    require(button(&dialog, "startupNew")->text().startsWith("Start"), "live English welcome");
    button(&dialog, "startupNew")->click();
    QApplication::processEvents();
    auto *currency = dialog.findChild<QComboBox *>("startupCurrency");
    require(dateFormat->isVisible() && dateHelp->isVisible(), "new archive shows date choice and explanation");
    require(dateFormat->parentWidget() == currency->parentWidget()
        && dateFormat->geometry().top() > currency->geometry().bottom(), "date choice follows currency on the create page");
    require(dateHelp->text().contains("CSV files, including automatic copies")
        && dateHelp->text().contains("YYYY-MM-DD") && dateHelp->text().contains("2026-11-13"), "English visible ISO CSV explanation");
    dateFormat->setCurrentIndex(1);
    require(!button(&dialog, "startupCreate")->isEnabled(), "explicit currency required");
    dialog.findChild<QComboBox *>("startupCurrency")->setCurrentIndex(2);
    require(dialog.currency() == AppCurrency::Currency::UsDollar, "USD selected");
    dialog.findChild<QComboBox *>("startupLanguage")->setCurrentIndex(0);
    require(dialog.currency() == AppCurrency::Currency::UsDollar, "language switch preserves currency");
    require(dateFormat->currentIndex() == 1, "language switch preserves date preference");
    require(dateHelp->text().contains("I CSV, anche automatici")
        && dateHelp->text().contains("AAAA-MM-GG") && !dateHelp->text().contains("CSV files"), "Italian visible ISO CSV explanation");
    require(button(&dialog, "startupCreate")->text() == "Crea archivio", "live Italian create page");
    button(&dialog, "startupBack")->click();
    require(button(&dialog, "startupNew")->isVisible(), "back to welcome");
    require(!dateFormat->isVisible() && !dateHelp->isVisible(), "back hides new archive date controls");
    button(&dialog, "startupNew")->click();
    require(dateFormat->currentIndex() == 1, "return to new archive preserves date preference");
    dialog.reject();
    require(!QFile::exists(QDir(folder).filePath("btc-purchase-tracker.sqlite")), "cancel leaves files untouched");
    AppFormatting::setDateFormat(previousDateFormat);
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
    for (const auto &purchase : checked.purchases()) {
        if (!purchase.screenshot.isEmpty()) require(Attachments::verify(file, purchase.screenshot, nullptr), "restored screenshot");
        if (kind.startsWith("zip-")) require(Attachments::verify(file, purchase.transactionJson, nullptr), "restored JSON");
    }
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
    require(Attachments::verify(target, purchase.transactionJson, nullptr), "move includes JSON");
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

void checkAttachmentLinks(QTableWidget *table, int row, int order, const QString &file) {
    auto *item = table->item(row, 9);
    require(item && item->text() == "Screenshot · JSON", "two attachment links");
    table->scrollToItem(item);
    QApplication::processEvents();
    const QRect cell = table->visualItemRect(item);
    auto *viewport = table->viewport();
    const auto activate = [viewport](const QPoint &pos) {
        click(viewport, pos);
        QMouseEvent release(QEvent::MouseButtonRelease, pos, viewport->mapToGlobal(pos),
                            Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(viewport, &release);
    };
    ImageOpener opener;
    QDesktopServices::setUrlHandler("file", &opener, "open");
    activate(QPoint(cell.left() + cell.width() / 3, cell.center().y()));
    QDesktopServices::unsetUrlHandler("file");
    require(opener.opened.isLocalFile() && opener.opened.toLocalFile().endsWith(".png")
        && QFileInfo(opener.opened.toLocalFile()).absolutePath() == QFileInfo(file).absoluteDir().filePath("Allegati"),
        "screenshot link opens managed image");
    bool correct = false;
    QTimer driver;
    QObject::connect(&driver, &QTimer::timeout, [&] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog) return;
        auto *viewer = dialog->findChild<QPlainTextEdit *>("jsonViewer");
        correct = viewer && viewer->isReadOnly()
            && viewer->toPlainText() == QString("{\"order\":%1}").arg(order);
        dialog->reject();
    });
    driver.start(10);
    activate(QPoint(cell.right() - cell.width() / 6, cell.center().y()));
    driver.stop();
    require(correct, "JSON link opens the correct read-only document");
}

void chartSelection(const QString &file, const QString &invalidFile) {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker"); settings.clear();
    settings.setValue("databaseFile", file); settings.sync();
    MainWindow window; window.resize(1220, 620); window.show(); QApplication::processEvents();
    auto *table = window.findChild<QTableWidget *>();
    auto *chart = window.findChild<QWidget *>("purchasePriceChart");
    require(chart && table->rowCount() == 35, "chart fixture ready");
    QTimer cancel;
    bool datedBackupName = false;
    const QDate backupDate = QDate::currentDate();
    QObject::connect(&cancel, &QTimer::timeout, [&] {
        if (auto *setup = qobject_cast<StartupDialog *>(QApplication::activeModalWidget())) setup->reject();
        if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
            if (dialog->acceptMode() == QFileDialog::AcceptSave && !dialog->selectedFiles().isEmpty()) {
                const QString name = QFileInfo(dialog->selectedFiles().first()).fileName();
                const QString prefix = QStringLiteral("btc-purchase-tracker-backup-");
                const QDateTime stamp = QDateTime::fromString(name.mid(prefix.size(), 19), "yyyy-MM-dd_HH-mm-ss");
                datedBackupName = name.startsWith(prefix) && name.endsWith(".zip")
                    && name.size() == prefix.size() + 19 + 4 && stamp.isValid()
                    && (stamp.date() == backupDate || stamp.date() == QDate::currentDate());
            }
            dialog->reject();
        }
    });
    cancel.start(5);
    window.findChild<QAction *>("newArchiveAction")->trigger();
    window.findChild<QAction *>("openArchiveAction")->trigger();
    require(QMetaObject::invokeMethod(&window, "backupDatabase", Qt::DirectConnection), "open full backup save dialog");
    cancel.stop();
    require(datedBackupName, "backup save dialog suggests a filename with a valid date and time");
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
    require(table->horizontalHeaderItem(7)->text() == "Payment Hash"
        && table->horizontalHeaderItem(9)->text() == AppLanguage::text("Allegati", "Attachments"), "1.6 headers");
    require(table->item(0, 7)->text().endsWith("23"), "hash follows sorted record");
    table->setCurrentCell(0, 7);
    QAction *copy = nullptr;
    for (auto *action : table->actions())
        if (action->shortcut() == QKeySequence(QKeySequence::Copy)) copy = action;
    require(copy, "copy identifier shortcut");
    copy->trigger();
    require(QApplication::clipboard()->text() == QString(62, '0') + "23", "copy full sorted hash");
    checkAttachmentLinks(table, 0, 34, file);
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
    checkAttachmentLinks(table, 0, 0, file);
    click(chart, pointAtX(chart, qRound((73.0 + chart->width() - 21.0) / 2.0)));
    require(table->currentItem()->data(Qt::UserRole).toLongLong() == 1, "filtered single point selects correct record");
    search->setText("no such order"); QApplication::processEvents();
    click(chart, first);
    require(table->rowCount() == 0 && !table->currentItem(), "empty chart click is harmless");
    std::cout << "chart selection passed\n";
}

QByteArray readBytes(const QString &path) {
    QFile file(path); require(file.open(QIODevice::ReadOnly), "read exported file");
    return file.readAll();
}

QAbstractButton *messageButton(QMessageBox *message, QMessageBox::ButtonRole role) {
    for (auto *button : message->buttons())
        if (message->buttonRole(button) == role) return button;
    return nullptr;
}

void exportChoices(const QString &root) {
    enum class Choice { Cancel, CancelZip, SaveZip };
    for (bool english : {false, true}) {
        const auto folder = QDir(root).filePath(english ? "exports-en" : "exports-it");
        const auto file = fixture(folder, AppCurrency::Currency::Euro);
        QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
        settings.clear();
        settings.setValue("databaseFile", file);
        settings.sync();
        AppLanguage::setCurrent(english ? AppLanguage::Language::English : AppLanguage::Language::Italian);
        AppTheme::setDark(english);
        MainWindow window;
        window.show();
        QApplication::processEvents();
        const auto automatic = QDir(folder).filePath("btc_purchase_tracker_autobackup.csv");
        const auto initialCsv = readBytes(automatic);
        for (const QString &format : {QString("CSV"), QString("PDF")}) {
            const auto zip = QDir(folder).filePath(format + ".zip");
            for (auto choice : {Choice::Cancel, Choice::CancelZip, Choice::SaveZip}) {
                int warnings = 0, pickers = 0, completed = 0;
                bool valid = true;
                QTimer driver;
                QObject::connect(&driver, &QTimer::timeout, [&] {
                    auto *active = QApplication::activeModalWidget();
                    if (auto *message = qobject_cast<QMessageBox *>(active)) {
                        if (message->objectName() != "exportWarning") {
                            ++completed;
                            valid &= message->icon() == QMessageBox::Information;
                            message->accept();
                            return;
                        }
                        ++warnings;
                        auto *cancel = messageButton(message, QMessageBox::RejectRole);
                        auto *backup = messageButton(message, QMessageBox::ActionRole);
                        auto *proceed = messageButton(message, QMessageBox::AcceptRole);
                        valid &= warnings == 1 && !pickers && message->buttons().size() == 3
                            && message->icon() == QMessageBox::Warning && message->text().contains(format)
                            && message->informativeText().contains("JSON") && message->informativeText().contains("ZIP")
                            && cancel && cancel == message->defaultButton() && cancel == message->escapeButton()
                            && cancel->text() == (english ? "Cancel" : "Annulla")
                            && backup && backup->text() == (english ? "Full backup" : "Backup completo")
                            && proceed && proceed->text() == (english ? "Export " : "Esporta ") + format;
                        const auto preview = qEnvironmentVariable("BTC_UI_PREVIEW_DIR");
                        if (!preview.isEmpty() && choice == Choice::Cancel)
                            message->grab().save(QDir(preview).filePath(format + (english ? "-en.png" : "-it.png")));
                        if (!valid) message->reject();
                        else if (choice == Choice::Cancel) cancel->click();
                        else backup->click();
                    } else if (auto *dialog = qobject_cast<QFileDialog *>(active)) {
                        ++pickers;
                        valid &= warnings == 1 && pickers == 1 && choice != Choice::Cancel
                            && dialog->acceptMode() == QFileDialog::AcceptSave
                            && dialog->selectedFiles().value(0).endsWith(".zip");
                        if (!valid || choice == Choice::CancelZip) { dialog->reject(); return; }
                        dialog->selectFile(zip);
                        if (auto *edit = dialog->findChild<QLineEdit *>("fileNameEdit")) edit->setText(zip);
                        QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
                    }
                });
                driver.start(10);
                require(QMetaObject::invokeMethod(&window, format == "CSV" ? "exportCsv" : "exportPdf",
                                                  Qt::DirectConnection), "open manual export");
                driver.stop();
                require(valid && warnings == 1 && pickers == (choice == Choice::Cancel ? 0 : 1)
                    && completed == (choice == Choice::SaveZip ? 1 : 0), "export warning and ZIP routing");
                require(readBytes(automatic) == initialCsv && QFile::exists(zip) == (choice == Choice::SaveZip),
                        "cancel and ZIP leave automatic CSV unchanged");
            }
            QString restored, error;
            require(FullBackup::restore(zip, folder, &restored, &error), "restore full backup from export warning");
            Database db;
            require(db.open(QDir(restored).filePath("btc-purchase-tracker.sqlite")) && db.checkIntegrity(),
                    "restored database integrity");
            const auto rows = db.purchases();
            require(rows.size() == 1 && rows.first().sats == 100000, "restored purchase");
            for (const auto &ref : {rows.first().screenshot, rows.first().transactionJson})
                require(Attachments::verify(db.filePath(), ref, nullptr)
                    && readBytes(Attachments::path(db.filePath(), ref)) == readBytes(Attachments::path(file, ref)),
                    "restored screenshot and JSON match originals");
        }
    }
    AppTheme::setDark(false);

    // The reminder also applies to a purchase entered without any attachments.
    const auto file = QDir(root).filePath("manual-only.sqlite");
    {
        Database db;
        Purchase p;
        p.site = "Manual"; p.date = QDate(2025,1,1); p.euroCents = 100; p.sats = 1500;
        require(db.open(file) && db.setCurrency(AppCurrency::Currency::Euro) && db.addPurchase(p),
                "create manual-only archive");
    }
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    settings.setValue("databaseFile", file);
    settings.sync();
    MainWindow window;
    for (const char *method : {"exportCsv", "exportPdf"}) {
        int warnings = 0, unexpected = 0;
        QTimer driver;
        QObject::connect(&driver, &QTimer::timeout, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog) return;
            if (dialog->objectName() == "exportWarning") {
                // Some platforms animate the button before closing the message.
                if (warnings) return;
                ++warnings;
                QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
                QApplication::sendEvent(dialog, &esc);
            } else {
                ++unexpected;
                dialog->reject();
            }
        });
        driver.start(10);
        require(QMetaObject::invokeMethod(&window, method, Qt::DirectConnection), "export manual-only archive");
        driver.stop();
        require(warnings == 1 && !unexpected, "Esc cancels export without opening a picker");
    }
}

void archiveViews(const QString &root) {
    const auto file = fixture(QDir(root).filePath("archive-views"), AppCurrency::Currency::Euro);
    {
        Database db;
        require(db.open(file),"open archive views fixture");
        Purchase manual;
        manual.site = "Manual"; manual.date = QDate(2025,1,2);
        manual.euroCents = 5000; manual.sats = 150000;
        require(db.addPurchase(manual),"manual purchase without identifiers or attachments");
    }
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    settings.clear(); settings.setValue("databaseFile", file); settings.sync();
    AppLanguage::setCurrent(AppLanguage::Language::Italian);
    MainWindow window;
    window.show(); QApplication::processEvents();
    auto *table = window.findChild<QTableWidget *>();
    auto *search = window.findChild<QLineEdit *>();
    require(search && table && table->rowCount()==2, "archive views window");
    QTimer::singleShot(10, &window, [&] {
        auto *d = QApplication::activeModalWidget();
        d->findChild<QComboBox *>("attachmentFilter")->setCurrentIndex(5);
        d->findChild<QComboBox *>("identifierFilter")->setCurrentIndex(2);
        for (auto id : {QString("filterFrom"),QString("filterTo")}) {
            d->findChild<QCheckBox *>(id+"Enabled")->setChecked(true);
            d->findChild<QDateEdit *>(id)->setDate(QDate(2025,1,1));
        }
        d->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
    });
    button(&window,"advancedButton")->click();
    require(table->rowCount()==1 && button(&window,"clearAdvanced")->isVisible(), "active advanced filters");
    search->setText("Manual");
    require(table->rowCount()==0, "combined live search");
    search->clear();
    bool platforms = false, integrity = false;
    QTimer::singleShot(10, &window, [&] {
        auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        auto *sites = d->findChild<QTableWidget *>("platformTable");
        platforms = sites && sites->rowCount()==1 && sites->item(0,0)->text()=="Exchange 00";
        d->reject();
    });
    button(&window,"platformButton")->click();
    require(platforms, "platform totals respect advanced filters");
    QTimer::singleShot(10, &window, [&] {
        auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        for (auto *l : d->findChildren<QLabel *>())
            if (l->text()=="SQLite · OK") integrity = true;
        d->reject();
    });
    window.findChild<QAction *>("integrityAction")->trigger();
    require(integrity, "integrity report");
    button(&window,"clearAdvanced")->click();
    require(table->rowCount()==2, "clear advanced filters");
}

void monthlySummaryFilters(const QString &root) {
    for (auto currency : {AppCurrency::Currency::Euro, AppCurrency::Currency::UsDollar}) {
        const QString file = fixture(QDir(root).filePath("monthly-" + AppCurrency::code(currency)), currency);
        {
            Database db;
            require(db.open(file), "open monthly fixture");
            auto first = db.purchases().first();
            first.notes = "unique <b>needle</b>";
            require(db.updatePurchase(first), "monthly search fixture");
            Purchase earlier;
            earlier.date = QDate(2024, 11, 5); earlier.site = "Earlier";
            earlier.euroCents = 40000; earlier.sats = 400000; earlier.txid = "monthly-earlier";
            require(db.addPurchase(earlier), "monthly earlier year fixture");
            Purchase later;
            later.date = QDate(2025, 2, 1); later.site = "Later";
            later.euroCents = 30000; later.sats = 300000; later.txid = "monthly-later";
            require(db.addPurchase(later), "monthly later month fixture");
        }
        for (auto language : {AppLanguage::Language::Italian, AppLanguage::Language::English}) {
            const bool english = language == AppLanguage::Language::English;
            QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker"); settings.clear();
            settings.setValue("databaseFile", file); settings.sync();
            AppLanguage::setCurrent(language);
            MainWindow window; window.show(); QApplication::processEvents();
            auto *search = window.findChild<QLineEdit *>();
            QComboBox *yearFilter = nullptr;
            for (auto *combo : window.findChildren<QComboBox *>())
                if (combo->findData(2025) >= 0) yearFilter = combo;
            require(search && yearFilter, "monthly filter controls");

            const auto check = [&](int year, const QString &query, const QVector<MonthlySpend> &months) {
                yearFilter->setCurrentIndex(yearFilter->findData(year));
                search->setText(query); QApplication::processEvents();
                bool seen = false, titleMatches = false, contextMatches = false;
                bool chartMatches = false, closeWorks = false;
                QTimer probe; probe.setSingleShot(true);
                QObject::connect(&probe, &QTimer::timeout, [&] {
                    auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                    if (!dialog) return;
                    seen = true;
                    const QString expectedTitle = year == 0
                        ? (english ? QStringLiteral("MONTHLY SPENDING — ALL YEARS") : QStringLiteral("SPESA MENSILE — TUTTI GLI ANNI"))
                        : (english ? QStringLiteral("MONTHLY SPENDING — %1") : QStringLiteral("SPESA MENSILE — %1")).arg(year);
                    const QString prefix = english ? QStringLiteral("Active search: ") : QStringLiteral("Ricerca attiva: ");
                    contextMatches = query.trimmed().isEmpty();
                    for (auto *label : dialog->findChildren<QLabel *>()) {
                        if (label->text() == expectedTitle) titleMatches = true;
                        if (label->text().startsWith(prefix))
                            contextMatches = label->text() == prefix + query.trimmed()
                                && label->textFormat() == Qt::PlainText;
                    }
                    auto *scroll = dialog->findChild<QScrollArea *>();
                    if (scroll && scroll->widget()) {
                        // Compare the actual filtered UI with independently specified
                        // expected month amounts, using the same display component.
                        MonthlySummary expected; expected.months = months;
                        MonthlySummaryDialog reference(expected, year, currency, query.trimmed());
                        auto *referenceScroll = reference.findChild<QScrollArea *>();
                        if (referenceScroll && referenceScroll->widget()) {
                            auto *actualChart = scroll->widget();
                            auto *referenceChart = referenceScroll->widget();
                            referenceChart->resize(actualChart->size());
                            chartMatches = actualChart->grab().toImage() == referenceChart->grab().toImage();
                        }
                    }
                    auto *buttons = dialog->findChild<QDialogButtonBox *>();
                    if (buttons && buttons->button(QDialogButtonBox::Close)) {
                        buttons->button(QDialogButtonBox::Close)->click();
                        closeWorks = !dialog->isVisible();
                    } else dialog->reject();
                });
                probe.start(0);
                require(QMetaObject::invokeMethod(&window, "showMonthlySummary", Qt::DirectConnection), "open monthly summary");
                require(seen && titleMatches && contextMatches, "monthly title and literal search context");
                require(chartMatches, "monthly chart keeps filtered amounts, currency and theme");
                require(closeWorks, "monthly Close button dismisses the dialog");
            };

            for (bool dark : {false, true}) {
                AppTheme::setDark(dark);
                check(0, {}, {{QDate(2024, 11, 1), 40000}, {QDate(2024, 12, 1), 0},
                              {QDate(2025, 1, 1), 10000}, {QDate(2025, 2, 1), 30000}});
                QVector<MonthlySpend> yearMonths;
                for (int month = 1; month <= 12; ++month)
                    yearMonths.append({QDate(2025, month, 1), month == 1 ? 10000 : (month == 2 ? 30000 : 0)});
                check(2025, {}, yearMonths);
                check(0, "  <b>needle</b>  ", {{QDate(2025, 1, 1), 10000}});
                yearMonths[1].amountCents = 0;
                check(2025, "  <b>needle</b>  ", yearMonths);
                check(0, "no such monthly order", {});
            }
        }
    }
    AppTheme::setDark(false);
    AppLanguage::setCurrent(AppLanguage::Language::English);
    std::cout << "monthly summary filters (IT/EN x EUR/USD x light/dark) passed\n";
}

void numberAndDateLocalization(const QString &root) {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    const QDate date(2025, 12, 6);
    for (auto language : {AppLanguage::Language::Italian, AppLanguage::Language::English}) {
        AppLanguage::setCurrent(language);
        const bool en = AppLanguage::isEnglish();
        const QString satText = en ? "643,000" : "643.000";
        const QString btcText = en ? "0.00643000" : "0,00643000";
        // Qt's locale data changed four-digit Italian grouping between the
        // Ubuntu 22.04 Qt 6.2 build and Qt 6.8. Both 1.234,56 and 1234,56 are
        // valid when selected by the installed QLocale; compare to that public
        // reference, independently of the application's formatting helpers.
        const QLocale referenceLocale = en
            ? QLocale(QLocale::English, QLocale::UnitedStates)
            : QLocale(QLocale::Italian, QLocale::Italy);
        const QString amountText = referenceLocale.toString(1234.56, 'f', 2);
        const QString priceText = en ? "192,000.00" : "192.000,00";
        require(AppFormatting::integer(643000) == satText, "language controls satoshi grouping");
        require(AppFormatting::btc(643000) == btcText, "BTC decimal separator and precision");
        require(AppFormatting::btc(1234500000000LL) == (en ? "12,345.00000000" : "12.345,00000000"), "group large displayed BTC exactly");
        qint64 parsed = 0;
        require(UserInput::sats(satText, &parsed) && parsed == 643000, "parse displayed satoshi");
        require(UserInput::sats(en ? "1,234.500" : "1.234,500", &parsed) && parsed == 1235, "fractional sats round half up");
        require(UserInput::sats(en ? "1.234" : "1,234", &parsed) && parsed == 1, "UI decimal is not guessed as thousands");
        require(UserInput::btcToSats(btcText, &parsed) && parsed == 643000, "parse displayed BTC");
        require(UserInput::btcToSats(en ? "0,001" : "0.001", &parsed) && parsed == 100000, "zero-prefixed alternate BTC decimal is not thousands");
        require(!UserInput::btcToSats(en ? "001,234" : "001.234", &parsed), "reject malformed ambiguous zero-prefixed grouping");
        require(!UserInput::btcToSats(en ? "0.000000001" : "0,000000001", &parsed), "reject sub-satoshi BTC");
        const qint64 maximum = std::numeric_limits<qint64>::max();
        require(UserInput::btcToSats(AppFormatting::btc(maximum, false), &parsed) && parsed == maximum, "BTC exact at integer limit");
        for (auto currency : {AppCurrency::Currency::Euro, AppCurrency::Currency::UsDollar}) {
            const QString pair = QStringLiteral("%1-%2").arg(en ? "en" : "it", AppCurrency::code(currency));
            const QString folder = QDir(root).filePath("localization-" + pair); require(QDir().mkpath(folder), "create localization fixture");
            const QString file = QDir(folder).filePath("btc-purchase-tracker.sqlite");
            Purchase record; record.date = date; record.site = "Locale Exchange";
            record.euroCents = 123456; record.sats = 643000; record.txid = "locale-purchase";
            record.paymentHash = QString(64, 'b');
            record.jsonSource = QDir(folder).filePath("transaction.json");
            {
                QFile json(record.jsonSource);
                require(json.open(QIODevice::WriteOnly), "open report JSON");
                json.write("{\"internal-only\":123}");
            }
            record.notes = "Order with; quotes \"and\"\nmultiple lines";
            {
                Database db; require(db.open(file) && db.setCurrency(currency) && db.addPurchase(record), "create localization database");
            }
            require(UserInput::moneyCents(amountText, currency, &parsed) && parsed == 123456, "parse displayed amount regardless of currency");
            require(UserInput::moneyCents(en ? "25,50" : "25.50", currency, &parsed) && parsed == 2550, "accept unambiguous alternative decimal");
            require(!UserInput::moneyCents(en ? "1.234" : "1,234", currency, &parsed), "reject excessive money decimals instead of guessing thousands");
            require(!UserInput::moneyCents("12,34,567", currency, &parsed), "reject malformed grouping");
            require(!UserInput::moneyCents("1 2", currency, &parsed), "reject arbitrary spaces in money");
            require(UserInput::moneyCents("1 234,56", currency, &parsed) && parsed == 123456, "accept properly grouped space-separated paste");
            require(!UserInput::moneyCents(currency == AppCurrency::Currency::Euro ? "$25.50" : "25,50 EUR", currency, &parsed), "reject conflicting currency");
            require(UserInput::moneyCents(AppFormatting::amount(maximum), currency, &parsed) && parsed == maximum, "money input preserves exact integer limit");
            require(CsvUtils::parseMoneyCents(AppCurrency::plainAmount(maximum, currency), currency, &parsed) && parsed == maximum, "CSV money preserves exact integer limit");
            require(!CsvUtils::parseMoneyCents(currency == AppCurrency::Currency::Euro ? "92233720368547758,08" : "92233720368547758.08", currency, &parsed), "CSV money overflow rejected");

            for (int format = 0; format < 3; ++format) {
                AppFormatting::setDateFormat(static_cast<AppFormatting::DateFormat>(format));
                settings.setValue("databaseFile", file); settings.sync();
                MainWindow window; require(window.isReady(), "open localization fixture");
                auto *table = window.findChild<QTableWidget *>();
                require(table && table->rowCount() == 1, "localized table populated");
                require(table->item(0, 4)->text() == satText, "table satoshi follows interface language");
                require(window.findChild<QLabel *>("totalSatoshi")->text() == satText + " sats", "dashboard satoshi follows interface language");
                require(table->item(0, 3)->text() == btcText && window.findChild<QLabel *>("totalBtc")->text() == btcText + " BTC", "BTC table and summary agree");
                requireContains(table->item(0, 2)->text(), amountText, "table fiat locale");
                requireContains(window.findChild<QLabel *>("totalFiat")->text(), amountText, "summary fiat locale");
                require(table->item(0, 5)->text().contains(priceText), "per-purchase BTC price locale");
                require(window.findChild<QLabel *>("averageBtcPrice")->text().contains(priceText), "average BTC price locale");
                const QString expectedDate = format == 0 ? "06/12/2025" : format == 1 ? "12/06/2025" : "2025-12-06";
                require(table->item(0, 0)->text() == expectedDate, "date preference applied to table");
                if (format == 0) {
                    window.findChild<QAction *>("dateFormat1")->trigger();
                    require(table->item(0, 0)->text() == "12/06/2025", "Settings changes date format immediately");
                    window.findChild<QAction *>("dateFormat0")->trigger();
                    require(table->item(0, 0)->text() == expectedDate, "Settings restores day-first format");
                    QAction *otherLanguage = nullptr, *originalLanguage = nullptr;
                    for (auto *action : window.findChildren<QAction *>()) {
                        if (action->text() == (en ? "Italiano" : "English")) otherLanguage = action;
                        if (action->text() == (en ? "English" : "Italiano")) originalLanguage = action;
                    }
                    require(otherLanguage && originalLanguage, "language menu actions");
                    otherLanguage->trigger();
                    require(window.findChild<QLabel *>("totalSatoshi")->text() == (en ? "643.000 sats" : "643,000 sats"), "language switch reformats existing summary immediately");
                    require(table->horizontalHeaderItem(2)->text() == AppCurrency::code(currency), "language switch retains archive currency");
                    originalLanguage->trigger();
                    require(table->item(0, 4)->text() == satText && table->item(0, 0)->text() == expectedDate, "language switch preserves date preference and data");
                }
                require(PurchaseSearch::matches(record, expectedDate, PurchaseSearch::Field::Date, currency), "search matches chosen date format");
                require(PurchaseSearch::matches(record, "2025-12-06", PurchaseSearch::Field::Date, currency), "ISO date search always accepted");
                if (format != 2)
                    require(!PurchaseSearch::matches(record, format == 0 ? "12/06/2025" : "06/12/2025", PurchaseSearch::Field::Date, currency), "search does not swap ambiguous dates");
                require(PurchaseSearch::matches(record, satText + " sats", PurchaseSearch::Field::Bitcoin, currency), "search matches grouped satoshi");
                require(PurchaseSearch::matches(record, amountText, PurchaseSearch::Field::Amount, currency), "search amount follows locale");

                PurchaseDialog editor(&window, currency, &record);
                require(editor.findChild<QDateEdit *>()->displayFormat() == AppFormatting::datePattern(), "date editor follows chosen format");
                require(editor.findChild<QLineEdit *>("purchaseAmount")->text() == (en ? "1234.56" : "1234,56"), "edit amount follows language");
                require(editor.findChild<QLineEdit *>("purchaseBtc")->text() == btcText, "edit BTC follows language");
                require(QMetaObject::invokeMethod(&editor, "validateAndAccept", Qt::DirectConnection), "save unchanged localized purchase");
                require(editor.result() == QDialog::Accepted && editor.purchase().date == date
                    && editor.purchase().euroCents == 123456 && editor.purchase().sats == 643000, "edit round trip leaves exact values unchanged");

                const QString automatic = QDir(folder).filePath("btc_purchase_tracker_autobackup.csv");
                const QByteArray autoBytes = readBytes(automatic);
                require(autoBytes.contains("2025-12-06;") && autoBytes.contains(";643000;"), "automatic CSV uses ISO dates and plain sats");
                const QString legacyPath = QDir(folder).filePath("legacy.csv");
                {
                    QFile legacy(legacyPath); require(legacy.open(QIODevice::WriteOnly), "legacy CSV file");
                    const QByteArray text = currency == AppCurrency::Currency::Euro
                        ? "Data;Sito;Euro;BTC;Satoshi;TX\n06/12/2025;Legacy;25,50;0,00643000;643.000;legacy-tx\n"
                        : "Date;Site;USD;BTC;Satoshi;TX\n06/12/2025;Legacy;25.50;0.00643000;643,000;legacy-tx\n";
                    legacy.write(text);
                }
                Database source; require(source.open(file), "open CSV validation source");
                const auto oldRows = CsvUtils::importFile(legacyPath, source);
                require(oldRows.errors.isEmpty() && oldRows.validRows.size() == 1, "old CSV imports under all display preferences");
                require(oldRows.validRows.first().date == date && oldRows.validRows.first().euroCents == 2550
                    && oldRows.validRows.first().sats == 643000, "legacy CSV date and amounts retain meaning");
                const QByteArray legacyBytes = readBytes(legacyPath);
                const QString rewritten = QDir(folder).filePath("legacy-reexport.csv");
                require(CsvUtils::writeFile(rewritten, oldRows.validRows, currency), "reexport legacy data");
                const auto reread = CsvUtils::importFile(rewritten, source);
                require(reread.errors.isEmpty() && reread.validRows.size() == 1
                    && reread.validRows.first().date == date && reread.validRows.first().sats == 643000
                    && reread.validRows.first().euroCents == 2550, "legacy to ISO CSV round trip");
                require(readBytes(legacyPath) == legacyBytes, "import does not rewrite legacy source");

                QString chosen;
                int exportErrors = 0, warnings = 0;
                QTimer exportDriver;
                QObject::connect(&exportDriver, &QTimer::timeout, [&] {
                    if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
                        if (warnings != (chosen.endsWith(".csv") ? 1 : 2)) ++exportErrors;
                        dialog->selectFile(chosen);
                        if (auto *edit = dialog->findChild<QLineEdit *>("fileNameEdit")) edit->setText(chosen);
                        QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
                    } else if (auto *message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                        if (message->objectName() == "exportWarning") {
                            ++warnings;
                            if (auto *proceed = messageButton(message, QMessageBox::AcceptRole)) {
                                proceed->click();
                                return;
                            }
                            ++exportErrors;
                        }
                        if (message->icon() == QMessageBox::Critical) ++exportErrors;
                        message->accept();
                    }
                });
                exportDriver.start(5);
                chosen = QDir(folder).filePath(QStringLiteral("manual-%1.csv").arg(format));
                require(QMetaObject::invokeMethod(&window, "exportCsv", Qt::DirectConnection), "manual CSV export");
                require(readBytes(chosen) == autoBytes, "manual and automatic CSV output agree exactly");
                Database empty;
                const QString emptyFile = QDir(folder).filePath(QStringLiteral("empty-%1.sqlite").arg(format));
                require(empty.open(emptyFile) && empty.setCurrency(currency), "empty reimport archive");
                const auto exported = CsvUtils::importFile(chosen, empty);
                require(exported.errors.isEmpty() && exported.validRows.size() == 1 && exported.duplicateRows == 0
                    && exported.validRows.first().paymentHash == record.paymentHash
                    && !exported.validRows.first().jsonSource.isEmpty() && !autoBytes.contains("internal-only")
                    && exported.validRows.first().date == date && exported.validRows.first().notes == record.notes
                    && exported.validRows.first().euroCents == record.euroCents && exported.validRows.first().sats == record.sats,
                    "new CSV round trip retains exact values, multiline notes and skips TOTALS");
                chosen = QDir(folder).filePath(QStringLiteral("report-%1.pdf").arg(format));
                require(QMetaObject::invokeMethod(&window, "exportPdf", Qt::DirectConnection), "localized PDF export");
                exportDriver.stop();
                require(exportErrors == 0 && warnings == 2 && readBytes(chosen).startsWith("%PDF"), "localized PDF generated");
                const QString output = qEnvironmentVariable("BTC_LOCALE_OUTPUT_DIR");
                if (!output.isEmpty()) {
                    QDir().mkpath(output);
                    QFile::copy(chosen, QDir(output).filePath(QStringLiteral("report-%1-%2.pdf").arg(pair).arg(format)));
                    if (format == 2) { window.show(); QApplication::processEvents(); window.grab().save(QDir(output).filePath("main-" + pair + ".png")); }
                }
            }
        }
    }
    AppFormatting::setDateFormat(AppFormatting::DateFormat::MonthFirst);
    AppFormatting::loadDateFormat(); require(AppFormatting::dateFormat() == AppFormatting::DateFormat::MonthFirst, "saved date preference reloads");
    {
        StartupDialog setup;
        setup.showCreatePage();
        auto *choice = setup.findChild<QComboBox *>("startupDateFormat");
        require(choice && choice->currentIndex() == 1, "new archive shows saved date preference");
        choice->setCurrentIndex(2);
        require(AppFormatting::dateFormat() == AppFormatting::DateFormat::Iso, "new archive changes date preference");
    }
    AppFormatting::setDateFormat(AppFormatting::DateFormat::DayFirst);
    AppLanguage::setCurrent(AppLanguage::Language::English);
    std::cout << "number/date localization matrix (IT/EN x EUR/USD x 3 date formats) passed\n";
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
            PurchaseDialog purchase(nullptr, AppCurrency::Currency::Euro);
            purchase.show(); QApplication::processEvents();
            purchase.grab().save(QDir(folder).filePath("purchase-" + suffix + ".png"));
        }
    }
    AppTheme::setDark(false);
}
}

int main(int argc, char **argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    std::cout << "Qt version: " << qVersion() << '\n';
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
        numberAndDateLocalization(root.path());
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
        require(!QDir(legacyFolder).entryList({"*.pre-1.6.0-*.sqlite"}, QDir::Files).isEmpty(), "legacy pre-upgrade snapshot");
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
        exportChoices(root.path());
        archiveViews(root.path());
        monthlySummaryFilters(root.path());
        std::cout << "UI tests passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n'; return 1;
    }
    return 0;
}

#include "ui_tests.moc"
