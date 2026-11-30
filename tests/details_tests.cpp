#include "attachments.h"
#include "backup.h"
#include "csvutils.h"
#include "database.h"
#include "language.h"
#include "searchfilter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTextStream>

namespace {
int failures = 0;
void expect(bool condition, const char *description) {
    if (!condition) {
        ++failures;
        QTextStream(stderr) << "FAIL: " << description << '\n';
    }
}
bool write(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}
QByteArray read(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return file.readAll();
}

void exercise(AppCurrency::Currency currency) {
    QTemporaryDir root;
    expect(root.isValid(), "temporary directory");
    const QString dbPath = root.filePath("btc-purchase-tracker.sqlite");
    Database db;
    QString error;
    expect(db.open(dbPath, &error), "open database");
    expect(db.setCurrency(currency, &error), "set currency");
    const QString source = root.filePath("original.png");
    // A real 1x1 PNG, also usable by the purchase dialog.
    const QByteArray png = QByteArray::fromBase64(
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+aX1sAAAAASUVORK5CYII=");
    expect(write(source, png), "create screenshot");
    Purchase p;
    p.date = QDate(2026, 1, 1);
    p.site = "RoboSats";
    p.euroCents = 12345;
    p.sats = 100000;
    p.notes = QString::fromUtf8("  Ordine 123; coordinatore \"test\"\nSeconda riga, €\n");
    p.screenshotSource = source;
    expect(db.addPurchase(p, &error), "save purchase with screenshot");
    auto rows = db.purchases(&error);
    expect(rows.size() == 1, "one saved purchase");
    if (rows.isEmpty()) return;
    p = rows.first();
    expect(p.notes.contains('\n') && p.screenshotSource.isEmpty(), "notes and transient path");
    expect(Attachments::verify(dbPath, p.screenshot, &error), "managed screenshot integrity");
    QFile::remove(source);
    expect(Attachments::verify(dbPath, p.screenshot, &error), "original screenshot independent");
    expect(PurchaseSearch::matches(p, "123", PurchaseSearch::Field::Notes, currency), "search notes");
    expect(PurchaseSearch::matches(p, "seconda", PurchaseSearch::Field::All, currency), "global search notes");

    for (const auto language : {AppLanguage::Language::Italian, AppLanguage::Language::English}) {
        AppLanguage::setCurrent(language);
        const QChar delimiter = ';';
        const QString csv = root.filePath("purchases.csv");
        const QString header = currency == AppCurrency::Currency::Euro ? "Euro spesi" : "USD spent";
        QString contents = "Date;Exchange;" + header + ";BTC;Satoshi;TXID;"
            + AppLanguage::text("Note", "Notes") + ";Screenshot\n";
        contents += "01/01/2026;RoboSats;" + AppCurrency::plainAmount(p.euroCents, currency)
            + ";0.00100000;100000;;" + CsvUtils::csvEscape(p.notes, delimiter)
            + ";" + p.screenshot + "\n";
        expect(write(csv, contents.toUtf8()), "write multiline CSV");
        QTemporaryDir importedRoot;
        Database imported;
        expect(imported.open(importedRoot.filePath("btc-purchase-tracker.sqlite"), &error), "open import database");
        expect(imported.setCurrency(currency, &error), "set import currency");
        const auto result = CsvUtils::importFile(csv, imported);
        expect(result.errors.isEmpty() && result.validRows.size() == 1, "parse IT/EN multiline CSV");
        if (!result.validRows.isEmpty()) {
            expect(result.validRows.first().notes == p.notes, "CSV preserves whitespace quotes and newlines");
            expect(imported.addPurchasesTransaction(result.validRows, &error), "save CSV batch with screenshot");
            const auto importedRows = imported.purchases();
            expect(Attachments::verify(imported.filePath(), importedRows.first().screenshot, &error),
                   "CSV copies sibling attachment");
        }
    }

    const QString backup = root.filePath("complete.zip");
    expect(FullBackup::create(db, backup, &error), "create complete backup");
    expect(read(backup).startsWith("PK"), "standard ZIP signature");
    const QByteArray originalBackup = read(backup);
    QString restoredFolder;
    expect(FullBackup::restore(backup, root.path(), &restoredFolder, &error), "restore complete backup");
    Database restored;
    expect(restored.open(QDir(restoredFolder).filePath("btc-purchase-tracker.sqlite"), &error), "open restored database");
    const auto restoredRows = restored.purchases();
    expect(restoredRows.size() == 1 && restoredRows.first().notes == p.notes, "restore notes");
    expect(restored.currency() == currency, "restore currency");
    expect(Attachments::verify(restored.filePath(), p.screenshot, &error), "restore screenshot");

    QByteArray damaged = originalBackup;
    damaged[50] = damaged[50] ^ 1;
    const QString damagedPath = root.filePath("damaged.zip");
    expect(write(damagedPath, damaged), "create corrupted backup fixture");
    QString ignored;
    expect(!FullBackup::restore(damagedPath, root.path(), &ignored, &error), "reject corrupt ZIP");
    expect(read(backup) == originalBackup, "original backup intact");
    QByteArray unsafeArchive = originalBackup;
    const QByteArray dbName("btc-purchase-tracker.sqlite");
    unsafeArchive.replace(dbName, QByteArray("../") + QByteArray(dbName.size() - 3, 'x'));
    const QString unsafeZip = root.filePath("unsafe.zip");
    expect(write(unsafeZip, unsafeArchive), "create unsafe ZIP fixture");
    expect(!FullBackup::restore(unsafeZip, root.path(), &ignored, &error),
           "reject path traversal in ZIP");
    const QString emptySqlite = root.filePath("empty.sqlite");
    expect(write(emptySqlite, QByteArray()), "create empty SQLite fixture");
    expect(!FullBackup::restore(emptySqlite, root.path(), &ignored, &error),
           "reject empty database as backup");
    expect(QDir(root.path()).entryList({".btc-restore-*"}, QDir::Dirs | QDir::Hidden).isEmpty(),
           "failed restore removes staging directory");
    expect(!Attachments::validReference("../outside.png"), "reject unsafe attachment reference");
    Purchase unsafe = p;
    unsafe.screenshot = "../../outside.png";
    expect(!db.updatePurchase(unsafe, &error), "reject unsafe persisted reference");

    expect(write(Attachments::path(dbPath, p.screenshot), "modified"), "modify managed image fixture");
    expect(!FullBackup::create(db, backup, &error), "reject altered screenshot during backup");
    expect(read(backup) == originalBackup, "failed backup preserves previous ZIP");

    const QString sqlite = root.filePath("legacy.sqlite");
    expect(db.backupTo(sqlite, &error), "raw SQLite backup still works");
    expect(FullBackup::restore(sqlite, root.path(), &ignored, &error), "accept raw SQLite restore");
    Purchase invalid = p;
    invalid.euroCents = 0;
    expect(!db.updatePurchase(invalid, &error), "failed save rejects invalid amount");
    expect(db.purchases().first().euroCents == p.euroCents, "failed update preserves purchase");
}

void migration() {
    QTemporaryDir root;
    const QString file = root.filePath("old.sqlite");
    const QString connection = "legacy-details-fixture";
    {
        auto sql = QSqlDatabase::addDatabase("QSQLITE", connection);
        sql.setDatabaseName(file);
        expect(sql.open(), "open old schema fixture");
        QSqlQuery q(sql);
        expect(q.exec("CREATE TABLE purchases (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "purchase_date TEXT NOT NULL, site TEXT NOT NULL, euro_cents INTEGER NOT NULL, "
                      "sats INTEGER NOT NULL, txid TEXT NOT NULL DEFAULT '', "
                      "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)"), "old purchase schema");
        expect(q.exec("INSERT INTO purchases(purchase_date,site,euro_cents,sats) "
                      "VALUES('2026-01-01','Legacy',10000,125000)"), "old purchase record");
    }
    QSqlDatabase::removeDatabase(connection);
    Database upgraded;
    QString error;
    expect(upgraded.open(file, &error), "migrate old database");
    auto rows = upgraded.purchases();
    expect(rows.size() == 1 && rows.first().notes.isEmpty() && rows.first().screenshot.isEmpty(),
           "old rows retain values and receive empty details");
    const auto backups = QDir(root.path()).entryList({"*.pre-1.4.0-*.sqlite"}, QDir::Files);
    expect(backups.size() == 1, "exactly one premigration backup");
    upgraded.close();
    expect(upgraded.open(file, &error), "reopen migrated database");
    expect(QDir(root.path()).entryList({"*.pre-1.4.0-*.sqlite"}, QDir::Files).size() == 1,
           "migration idempotent");
}
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir settingsDirectory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    migration();
    exercise(AppCurrency::Currency::Euro);
    exercise(AppCurrency::Currency::UsDollar);
    return failures ? 1 : 0;
}
