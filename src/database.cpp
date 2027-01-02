#include "database.h"
#include "attachments.h"
#include "language.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryFile>
#include <QUuid>

bool validPaymentHash(const QString &value) {
    static const QRegularExpression hex(QStringLiteral("^[a-fA-F0-9]{64}$"));
    return value.isEmpty() || (value.size() == 64 && hex.match(value).hasMatch());
}

namespace {
bool validatePurchase(Purchase &purchase, QString *error) {
    purchase.paymentHash = purchase.paymentHash.trimmed().toLower();
    if (!validPaymentHash(purchase.paymentHash)) {
        if (error) *error = AppLanguage::text("Payment Hash non valido. Usa 64 caratteri esadecimali.",
                                              "Invalid Payment Hash. Use 64 hexadecimal characters.");
        return false;
    }
    if (purchase.euroCents <= 0) {
        if (error)
            *error = AppLanguage::text("L’importo dell’acquisto deve essere maggiore di zero.", "The purchase amount must be greater than zero.");
        return false;
    }
    if (purchase.sats <= 0) {
        if (error)
            *error = AppLanguage::text("La quantità di satoshi deve essere maggiore di zero.", "The satoshi amount must be greater than zero.");
        return false;
    }
    return true;
}

void bindPurchase(QSqlQuery &q, const Purchase &p) {
    q.bindValue(0, p.date.toString(Qt::ISODate));
    q.bindValue(1, p.site);
    q.bindValue(2, p.euroCents);
    q.bindValue(3, p.sats);
    q.bindValue(4, p.txid.isNull() ? QStringLiteral("") : p.txid);
    q.bindValue(5, p.notes.isNull() ? QStringLiteral("") : p.notes);
    q.bindValue(6, p.screenshot.isNull() ? QStringLiteral("") : p.screenshot);
    q.bindValue(7, p.paymentHash.isNull() ? QStringLiteral("") : p.paymentHash);
    q.bindValue(8, p.transactionJson.isNull() ? QStringLiteral("") : p.transactionJson);
}
}

Database::Database() : m_connectionName(uniqueConnectionName()) {}
Database::~Database() { close(); }

QString Database::uniqueConnectionName() const {
    return QStringLiteral("btc_tracker_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
}

bool Database::open(const QString &filePath, QString *error) {
    close();
    m_connectionName = uniqueConnectionName();
    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(filePath);
    if (!m_db.open()) {
        if (error) *error = m_db.lastError().text();
        return false;
    }
    m_filePath = QFileInfo(filePath).absoluteFilePath();
    if (!ensureSchema(error))
        return false;
    return loadCurrency(error);
}

void Database::close() {
    if (m_db.isValid()) {
        const QString name = m_connectionName;
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
    m_filePath.clear();
    m_currency = AppCurrency::Currency::Euro;
    m_hasStoredCurrency = false;
}

bool Database::checkIntegrity() const {
    if (!m_db.isOpen() || !QFileInfo(m_filePath).isFile()) return false;
    QSqlQuery check(m_db);
    return check.exec("PRAGMA integrity_check") && check.next() && check.value(0).toString() == "ok";
}

bool Database::backupTo(const QString &destinationPath, QString *error) const {
    if (error) error->clear();
    if (!m_db.isOpen() || m_filePath.isEmpty()) {
        if (error) *error = AppLanguage::text("L’archivio non è aperto.", "The database is not open.");
        return false;
    }

    const QFileInfo sourceInfo(m_filePath);
    const QFileInfo destinationInfo(destinationPath);
    const QString sourceCanonical = sourceInfo.canonicalFilePath();
    const QString destinationCanonical = destinationInfo.canonicalFilePath();
#ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity pathCaseSensitivity = Qt::CaseInsensitive;
#else
    constexpr Qt::CaseSensitivity pathCaseSensitivity = Qt::CaseSensitive;
#endif
    const bool sameCanonicalFile = !sourceCanonical.isEmpty()
        && !destinationCanonical.isEmpty()
        && sourceCanonical.compare(destinationCanonical, pathCaseSensitivity) == 0;
    const bool sameAbsolutePath = sourceInfo.absoluteFilePath().compare(
        destinationInfo.absoluteFilePath(), pathCaseSensitivity) == 0;
    if (sameCanonicalFile || sameAbsolutePath) {
        if (error) *error = AppLanguage::text("La destinazione del backup coincide con l’archivio attivo.", "The backup destination is the active database.");
        return false;
    }

    QDir destinationDir = destinationInfo.absoluteDir();
    if (!destinationDir.exists()) {
        if (error) *error = AppLanguage::text("La cartella di destinazione del backup non esiste.", "The backup destination folder does not exist.");
        return false;
    }

    QTemporaryFile temporaryBackup(destinationDir.filePath(
        QStringLiteral(".%1.backup-XXXXXX").arg(destinationInfo.fileName())));
    if (!temporaryBackup.open()) {
        if (error) *error = temporaryBackup.errorString();
        return false;
    }
    const QString temporaryPath = temporaryBackup.fileName();
    // close() keeps QTemporaryFile's native handle open. Remove through the
    // owning object so Qt releases that handle before deleting on Windows.
    if (!temporaryBackup.remove()) {
        if (error) *error = AppLanguage::text("Impossibile preparare il file temporaneo del backup.", "Unable to prepare the temporary backup file.");
        return false;
    }
    temporaryBackup.setAutoRemove(false);

    QString escapedPath = temporaryPath;
    escapedPath.replace(QChar('\''), QStringLiteral("''"));
    QSqlQuery backupQuery(m_db);
    if (!backupQuery.exec(QStringLiteral("VACUUM INTO '%1'").arg(escapedPath))) {
        QFile::remove(temporaryPath);
        if (error) *error = backupQuery.lastError().text();
        return false;
    }

    const QString destinationAbsolute = destinationInfo.absoluteFilePath();
    QString previousPath;
    if (QFile::exists(destinationAbsolute)) {
        QTemporaryFile previousHolder(destinationDir.filePath(
            QStringLiteral(".%1.previous-XXXXXX").arg(destinationInfo.fileName())));
        if (!previousHolder.open()) {
            QFile::remove(temporaryPath);
            if (error) *error = previousHolder.errorString();
            return false;
        }
        previousPath = previousHolder.fileName();
        // As above, release the holder's native handle before reusing its path.
        if (!previousHolder.remove()) {
            QFile::remove(temporaryPath);
            if (error) *error = AppLanguage::text("Impossibile conservare il backup esistente.", "Unable to preserve the existing backup.");
            return false;
        }
        previousHolder.setAutoRemove(false);
        if (!QFile::rename(destinationAbsolute, previousPath)) {
            QFile::remove(temporaryPath);
            if (error) *error = AppLanguage::text("Impossibile conservare il backup esistente.", "Unable to preserve the existing backup.");
            return false;
        }
    }

    if (!QFile::rename(temporaryPath, destinationAbsolute)) {
        const bool restored = previousPath.isEmpty()
            || QFile::rename(previousPath, destinationAbsolute);
        QFile::remove(temporaryPath);
        if (error) {
            *error = restored
                ? AppLanguage::text("Impossibile sostituire il file di backup.", "Unable to replace the backup destination.")
                : AppLanguage::text("Impossibile sostituire il file di backup o recuperare quello precedente.", "Unable to replace the backup destination or restore the previous backup.");
        }
        return false;
    }

    if (!previousPath.isEmpty())
        QFile::remove(previousPath);
    return true;
}

bool Database::ensureSchema(QString *error) {
    QSqlQuery q(m_db);
    const char *sql = R"SQL(
        CREATE TABLE IF NOT EXISTS purchases (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            purchase_date TEXT NOT NULL,
            site TEXT NOT NULL,
            euro_cents INTEGER NOT NULL CHECK(euro_cents > 0),
            sats INTEGER NOT NULL CHECK(sats > 0),
            txid TEXT NOT NULL DEFAULT '',
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        )
    )SQL";
    if (!q.exec(sql)) {
        if (error) *error = q.lastError().text();
        return false;
    }
    if (!q.exec("CREATE INDEX IF NOT EXISTS idx_purchases_date ON purchases(purchase_date)")) {
        if (error) *error = q.lastError().text();
        return false;
    }
    if (!q.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS app_metadata (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        )
    )SQL")) {
        if (error) *error = q.lastError().text();
        return false;
    }
    return migratePurchaseDetails(error);
}

bool Database::loadCurrency(QString *error) {
    m_currency = AppCurrency::Currency::Euro;
    m_hasStoredCurrency = false;

    QSqlQuery q(m_db);
    q.prepare("SELECT value FROM app_metadata WHERE key='currency' LIMIT 1");
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }

    if (!q.next())
        return true;

    const QString value = q.value(0).toString().trimmed().toUpper();
    if (value == QStringLiteral("EUR")) {
        m_currency = AppCurrency::Currency::Euro;
    } else if (value == QStringLiteral("USD")) {
        m_currency = AppCurrency::Currency::UsDollar;
    } else {
        if (error) {
            *error = AppLanguage::text("Valuta dell’archivio non supportata: %1", "Unsupported database currency: %1").arg(value);
        }
        return false;
    }

    m_hasStoredCurrency = true;
    return true;
}

bool Database::setCurrency(AppCurrency::Currency currency, QString *error) {
    // La valuta è una proprietà immutabile del database: una volta salvata
    // può soltanto essere riletta, mai sostituita con un'altra valuta.
    if (m_hasStoredCurrency) {
        if (m_currency == currency)
            return true;
        if (error)
            *error = AppLanguage::text("La valuta dell’archivio è già impostata su %1.", "Database currency is already configured as %1.")
                         .arg(AppCurrency::code(m_currency));
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare("INSERT INTO app_metadata(key, value) VALUES('currency', ?)");
    q.addBindValue(AppCurrency::code(currency));
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }

    m_currency = currency;
    m_hasStoredCurrency = true;
    return true;
}

QVector<Purchase> Database::purchases(QString *error) const {
    QVector<Purchase> out;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, purchase_date, site, euro_cents, sats, txid, notes, screenshot, payment_hash, transaction_json FROM purchases ORDER BY purchase_date DESC, id DESC")) {
        if (error) *error = q.lastError().text();
        return out;
    }
    while (q.next()) {
        Purchase p;
        p.id = q.value(0).toLongLong();
        p.date = QDate::fromString(q.value(1).toString(), Qt::ISODate);
        p.site = q.value(2).toString();
        p.euroCents = q.value(3).toLongLong();
        p.sats = q.value(4).toLongLong();
        p.txid = q.value(5).toString();
        p.notes = q.value(6).toString();
        p.screenshot = q.value(7).toString();
        p.paymentHash = q.value(8).toString();
        p.transactionJson = q.value(9).toString();
        out.push_back(p);
    }
    return out;
}

bool Database::addPurchase(const Purchase &input, QString *error) {
    Purchase p = input;
    if (!validatePurchase(p, error)) return false;
    if (!Attachments::prepare(m_filePath, &p, error)) return false;
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO purchases (purchase_date, site, euro_cents, sats, txid, notes, screenshot, payment_hash, transaction_json) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
    bindPurchase(q, p);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    return true;
}

bool Database::updatePurchase(const Purchase &input, QString *error) {
    Purchase p = input;
    if (!validatePurchase(p, error)) return false;
    if (!Attachments::prepare(m_filePath, &p, error)) return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE purchases SET purchase_date=?, site=?, euro_cents=?, sats=?, txid=?, notes=?, screenshot=?, payment_hash=?, transaction_json=? WHERE id=?");
    bindPurchase(q, p);
    q.bindValue(9, p.id);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    return true;
}

bool Database::deletePurchase(qint64 id, QString *error) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM purchases WHERE id=?");
    q.addBindValue(id);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    return true;
}

bool Database::txidExists(const QString &txid, qint64 excludeId) const {
    if (txid.trimmed().isEmpty()) return false;
    QSqlQuery q(m_db);
    if (excludeId >= 0) {
        q.prepare("SELECT 1 FROM purchases WHERE txid COLLATE BINARY = ? AND id<>? LIMIT 1");
        q.addBindValue(txid.trimmed());
        q.addBindValue(excludeId);
    } else {
        q.prepare("SELECT 1 FROM purchases WHERE txid COLLATE BINARY = ? LIMIT 1");
        q.addBindValue(txid.trimmed());
    }
    return q.exec() && q.next();
}

bool Database::paymentHashExists(const QString &hash, qint64 excludeId) const {
    if (hash.trimmed().isEmpty()) return false;
    QSqlQuery q(m_db);
    q.prepare("SELECT 1 FROM purchases WHERE payment_hash = ? COLLATE NOCASE AND id<>? LIMIT 1");
    q.addBindValue(hash.trimmed());
    q.addBindValue(excludeId);
    return q.exec() && q.next();
}

bool Database::addPurchasesTransaction(const QVector<Purchase> &input, QString *error) {
    QVector<Purchase> rows = input;
    for (auto &p : rows) {
        if (!validatePurchase(p, error))
            return false;
    }
    for (auto &p : rows) {
        if (!Attachments::prepare(m_filePath, &p, error)) return false;
    }
    if (!m_db.transaction()) {
        if (error) *error = m_db.lastError().text();
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO purchases (purchase_date, site, euro_cents, sats, txid, notes, screenshot, payment_hash, transaction_json) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
    for (const auto &p : rows) {
        bindPurchase(q, p);
        if (!q.exec()) {
            m_db.rollback();
            if (error) *error = q.lastError().text();
            return false;
        }
        q.finish();
    }
    if (!m_db.commit()) {
        if (error) *error = m_db.lastError().text();
        return false;
    }
    return true;
}

QPair<qint64, qint64> Database::totals(QString *error) const {
    QSqlQuery q(m_db);
    if (!q.exec("SELECT COALESCE(SUM(euro_cents),0), COALESCE(SUM(sats),0) FROM purchases")) {
        if (error) *error = q.lastError().text();
        return {0, 0};
    }
    if (q.next()) return {q.value(0).toLongLong(), q.value(1).toLongLong()};
    return {0, 0};
}

bool Database::migratePurchaseDetails(QString *error) {
    QSqlQuery columns(m_db);
    if (!columns.exec("PRAGMA table_info(purchases)")) {
        if (error) *error = columns.lastError().text();
        return false;
    }
    QStringList missing{QStringLiteral("notes"), QStringLiteral("screenshot"),
                        QStringLiteral("payment_hash"), QStringLiteral("transaction_json")};
    while (columns.next()) missing.removeAll(columns.value(1).toString());
    columns.finish();
    if (missing.isEmpty()) return true;

    QSqlQuery count(m_db);
    if (!count.exec("SELECT COUNT(*) FROM purchases") || !count.next()) {
        if (error) *error = count.lastError().text();
        return false;
    }
    const bool containsPurchases = count.value(0).toLongLong() > 0;
    count.finish();
    if (containsPurchases) {
        const QString backupPath = m_filePath + ".pre-1.6.0-"
            + QUuid::createUuid().toString(QUuid::WithoutBraces) + ".sqlite";
        if (!backupTo(backupPath, error)) return false;
    }

    if (!m_db.transaction()) {
        if (error) *error = m_db.lastError().text();
        return false;
    }
    QSqlQuery migration(m_db);
    // Rileggi dentro la transazione per gestire anche un aggiornamento concorrente.
    for (const auto &name : missing) {
        if (!migration.exec("PRAGMA table_info(purchases)")) {
            if (error) *error = migration.lastError().text();
            m_db.rollback();
            return false;
        }
        bool exists = false;
        while (migration.next()) exists |= migration.value(1).toString() == name;
        migration.finish();
        if (!exists && !migration.exec(
                "ALTER TABLE purchases ADD COLUMN " + name + " TEXT NOT NULL DEFAULT ''")) {
            if (error) *error = migration.lastError().text();
            m_db.rollback();
            return false;
        }
    }
    if (!m_db.commit()) {
        if (error) *error = m_db.lastError().text();
        m_db.rollback();
        return false;
    }
    return true;
}
