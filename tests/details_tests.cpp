#include "archiveanalysis.h"
#include "monthlystats.h"
#include "importers/jsonimporter.h"
#include <QJsonDocument>
#include <QDateTime>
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

void lightning() {
    QTemporaryDir root;
    Database db;
    QString error;
    const auto file = root.filePath("btc-purchase-tracker.sqlite");
    expect(db.open(file, &error) && db.setCurrency(AppCurrency::Currency::Euro), "open lightning fixture");
    const auto json = root.filePath("order.JSON");
    const auto image = root.filePath("order.png");
    const QByteArray original = "{ \"order\": \"internal-only\", \"id\": 9007199254740993 }\r\n";
    expect(write(image, "synthetic image bytes") && write(json, original), "write attachment sources");
    Purchase p;
    p.date = QDate(2025, 1, 1);
    p.site = "Example";
    p.euroCents = 123;
    p.sats = 456;
    p.paymentHash = QString(64, 'A');
    p.jsonSource = json;
    p.screenshotSource = image;
    expect(db.addPurchase(p, &error), "add both attachments without TXID");
    if (db.purchases().isEmpty()) return;
    p = db.purchases().first();
    const QString managed = Attachments::path(file, p.transactionJson);
    expect(!p.screenshot.isEmpty() && p.transactionJson.endsWith(".json") && p.jsonSource.isEmpty()
        && read(managed) == original, "preserve exact JSON bytes and store only the reference");
    expect(p.paymentHash == QString(64, 'a') && db.paymentHashExists(QString(64, 'A'))
        && !db.paymentHashExists(p.paymentHash, p.id) && !db.txidExists(p.paymentHash),
        "hash normalization, edit exclusion and independent identifiers");
    expect(PurchaseSearch::matches(p, "AAAAA", PurchaseSearch::Field::All, db.currency())
        && PurchaseSearch::matches(p, "aaa", PurchaseSearch::Field::PaymentHash, db.currency())
        && !PurchaseSearch::matches(p, "aaa", PurchaseSearch::Field::Transaction, db.currency()),
        "global and dedicated hash search");
    QFile::remove(json);
    QFile::remove(image);
    const auto csv = root.filePath("orders.csv");
    expect(CsvUtils::writeFile(csv, {p}, db.currency(), &error)
        && !read(csv).contains("internal-only"), "CSV omits JSON payload");
    expect(CsvUtils::importFile(csv, db).duplicateRows == 1, "payment-only reimport");
    QTemporaryDir dest;
    Database other;
    expect(other.open(dest.filePath("other.sqlite"), &error), "open CSV target");
    const auto imported = CsvUtils::importFile(csv, other);
    expect(imported.errors.isEmpty() && imported.validRows.size() == 1
        && other.addPurchasesTransaction(imported.validRows, &error)
        && read(Attachments::path(other.filePath(), p.transactionJson)) == original
        && Attachments::verify(other.filePath(), p.screenshot, &error)
        && other.paymentHashExists(p.paymentHash), "CSV copies both files and saves hash");
    Purchase upper = p;
    upper.paymentHash = upper.paymentHash.toUpper();
    upper.txid = "independent";
    Purchase invalid = upper;
    invalid.paymentHash = QString(64, 'g');
    expect(!db.updatePurchase(invalid, &error) && !db.addPurchasesTransaction({p, invalid}, &error)
        && db.purchases().size() == 1, "reject malformed hash and entire invalid batch");
    expect(CsvUtils::writeFile(csv, {invalid, upper, p}, db.currency(), &error), "write duplicates");
    Database fresh;
    expect(fresh.open(root.filePath("fresh.sqlite")), "open duplicate import");
    const auto duplicate = CsvUtils::importFile(csv, fresh);
    expect(duplicate.errors.size() == 1 && duplicate.duplicateRows == 1 && duplicate.validRows.size() == 1,
        "invalid rows do not reserve IDs and case variants are duplicates");
    invalid = p;
    invalid.transactionJson = p.screenshot;
    expect(!db.updatePurchase(invalid), "reject image in JSON field");
    invalid = p;
    invalid.screenshot = p.transactionJson;
    expect(!db.updatePurchase(invalid), "reject JSON in image field");
    invalid = p;
    invalid.transactionJson = "../order.json";
    expect(!db.updatePurchase(invalid), "reject unsafe JSON path");
    invalid.transactionJson.clear();
    invalid.jsonSource = json;
    {
        QFile tooLarge(json);
        expect(tooLarge.open(QIODevice::WriteOnly) && tooLarge.resize(16 * 1024 * 1024 + 1), "large JSON fixture");
        tooLarge.close();
        expect(!Attachments::readJson(json, nullptr, &error), "reject oversized input");
    }
    expect(write(json, "{broken") && !db.updatePurchase(invalid)
        && db.purchases().first().transactionJson == p.transactionJson, "invalid replacement keeps saved JSON");
    const auto zip = root.filePath("both.zip");
    expect(FullBackup::create(db, zip, &error), "backup both");
    const QByteArray previous = read(zip);
    QString folder;
    expect(FullBackup::restore(zip, root.path(), &folder, &error), "restore both");
    Database restored;
    expect(restored.open(QDir(folder).filePath("btc-purchase-tracker.sqlite"))
        && restored.paymentHashExists(p.paymentHash) && read(Attachments::path(restored.filePath(), p.transactionJson)) == original
        && Attachments::verify(restored.filePath(), p.screenshot, &error), "both restored files and hash");
    expect(write(managed, "{}") && !FullBackup::create(db, zip, &error)
        && read(zip) == previous, "modified JSON preserves existing backup");
    expect(QFile::remove(managed) && !FullBackup::create(db, zip, &error)
        && read(zip) == previous, "missing JSON preserves existing backup");
    expect(write(managed, original), "restore fixture bytes");
    Purchase edit = p;
    edit.txid = "on-chain";
    edit.screenshot.clear();
    expect(db.updatePurchase(edit) && db.purchases().first().screenshot.isEmpty()
        && db.purchases().first().transactionJson == p.transactionJson
        && db.purchases().first().txid == edit.txid && db.paymentHashExists(p.paymentHash),
        "JSON only, both identifiers");
    edit.transactionJson.clear();
    edit.jsonSource = json;
    expect(write(json, "[1,2]") && db.updatePurchase(edit)
        && db.purchases().first().transactionJson != p.transactionJson, "replace JSON with array");
    edit = db.purchases().first();
    edit.transactionJson.clear();
    expect(db.updatePurchase(edit) && db.purchases().first().transactionJson.isEmpty()
        && read(managed) == original, "remove association only");
    expect(FullBackup::create(db, zip, &error) && !read(zip).contains("internal-only"),
        "backup omits unlinked JSON");
}

void roboSatsAndArchiveChecks() {
    using namespace JsonImporter;
    using namespace ArchiveAnalysis;
    using Currency = AppCurrency::Currency;
    const auto fixtures = QFileInfo(QString::fromUtf8(__FILE__)).absoluteDir().filePath("fixtures/");
    const auto source = fixtures + "order1001-summary.json";
    const auto ln = read(source);
    const auto chain = read(fixtures + "order1002-summary.json");
    const auto eur = [](const QByteArray &b) { return inspect(b, Currency::Euro); };
    const auto p = eur(ln);
    expect(p.status == Status::Purchase && p.sats == 159320 && p.cents == 5000 && p.txid.isEmpty()
        && p.paymentHash == QString(64, 'a') && p.order == "1001" && p.site == "RoboSats"
        && p.contractDate == QDateTime::fromString("2026-01-01T12:00:00Z", Qt::ISODate).toLocalTime().date(),
        "buyer side, net sats, Lightning and contract timestamp");
    const auto onchain = eur(chain);
    expect(onchain.status == Status::Purchase && onchain.cents == 12540 && onchain.sats == 350000
        && onchain.txid == QString("cd").repeated(32) && onchain.paymentHash.isEmpty(), "maker on-chain");
    expect(inspect(ln, Currency::UsDollar).status == Status::CurrencyMismatch, "currency mismatch");
    expect(inspect(QByteArray(ln).replace("EUR","USD"), Currency::UsDollar).status == Status::Purchase, "USD");
    expect(eur("{}").status == Status::Unknown && eur("[").status == Status::Unknown, "unknown or malformed");
    auto root = QJsonDocument::fromJson(ln).object();
    const auto edit = [&](const QString &field, QJsonValue value) {
        auto copy = root;
        auto buyer = copy["taker"].toObject();
        buyer[field] = value;
        copy["taker"] = buyer;
        return eur(QJsonDocument(copy).toJson());
    };
    expect(edit("preimage", "processing").status == Status::Pending, "pending");
    expect(edit("is_buyer", false).status == Status::Invalid, "ambiguous role");
    expect(edit("sent_fiat", "0.001").status == Status::Invalid, "fractional cent");
    expect(edit("received_sats", 1.1).status == Status::Invalid, "fractional sats");
    expect(edit("received_sats", 1000000).sats == 1000000, "whole million sats");
    expect(edit("payment_hash", "bad").status == Status::Invalid, "invalid hash");
    expect(edit("received_onchain_sats", 10).status == Status::Invalid, "conflicting network");
    expect(edit("sent_fiat", QJsonValue::Undefined).cents == 0, "no inferred fiat");
    root["role"] = "maker";
    expect(eur(QJsonDocument(root).toJson()).status == Status::Sale, "ignore sales");

    QTemporaryDir tmp;
    Database db;
    expect(tmp.isValid() && db.open(tmp.filePath("test.sqlite")), "audit database");
    Purchase a;
    a.site = "RoboSats"; a.date = QDate(2025,3,1); a.paymentHash = p.paymentHash;
    a.euroCents = p.cents; a.sats = p.sats; a.jsonSource = source;
    expect(db.addPurchase(a), "audit linked JSON");
    Purchase b = a;
    b.site = "robosats"; b.date = QDate(2025,4,1); b.jsonSource.clear(); b.sats = 100000;
    expect(db.addPurchase(b), "audit duplicate hash");
    auto rows = db.purchases();
    expect(rows.size() == 2, "audit rows");
    if (rows.size() != 2) return;
    const auto group = breakdown(rows);
    expect(!group.overflow && group.sites.size() == 1 && group.sites.first().count == 2
        && group.cents == 10000 && group.sats == 259320 && suggestions(rows).size() == 1, "platform stats");
    auto f = Filters{};
    f.from = f.to = a.date;
    f.ids = Filters::Ids::Hash; f.files = Filters::Files::Json;
    for (const auto &row : rows)
        expect(f.matches(row) == (row.date == a.date), "inclusive date, JSON and hash filters");
    const auto monthly = MonthlyStats::calculate(rows,2025,QDate(2026,1,1),f.from,f.to);
    expect(monthly.months.size()==1 && monthly.averageCents==5000, "monthly date bounds");
    const auto report = check(db);
    expect(report.complete && report.sqliteOk && !report.damaged && !report.missing
        && report.repeatedIds == 1 && report.documents == 1, "integrity report");
    expect(check(db, [](int,int){return false;}).cancelled, "cancel integrity check");
    const auto ref = rows[0].transactionJson + rows[1].transactionJson;
    const auto path = Attachments::path(db.filePath(), ref);
    const auto stray = tmp.filePath("Allegati/" + QString(64,'f') + ".json");
    expect(write(stray,"{}") && write(path,"[]"), "simulate damaged file");
    auto bad = check(db);
    expect(bad.damaged == 1 && bad.unlinked == 1 && read(stray) == "{}" && read(path) == "[]",
        "read-only check of damaged and unlinked attachments");
    expect(QFile::remove(path) && check(db).missing == 1 && db.purchases().size()==2, "missing attachment");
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
    const auto backups = QDir(root.path()).entryList({"*.pre-1.6.0-*.sqlite"}, QDir::Files);
    expect(backups.size() == 1, "exactly one premigration backup");
    upgraded.close();
    expect(upgraded.open(file, &error), "reopen migrated database");
    expect(QDir(root.path()).entryList({"*.pre-1.6.0-*.sqlite"}, QDir::Files).size() == 1,
           "migration idempotent");
}
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir settingsDirectory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    roboSatsAndArchiveChecks();
    migration();
    lightning();
    exercise(AppCurrency::Currency::Euro);
    exercise(AppCurrency::Currency::UsDollar);
    return failures ? 1 : 0;
}
