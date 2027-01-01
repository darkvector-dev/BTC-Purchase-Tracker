#include "backup.h"
#include "attachments.h"
#include "language.h"

#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QSqlQuery>
#include <QSqlError>
#include <QTemporaryDir>
#include <QUuid>
#include <array>
#include <limits>

namespace {
constexpr auto databaseName = "btc-purchase-tracker.sqlite";
constexpr quint32 zipLimit = std::numeric_limits<quint32>::max();
struct Entry {
    QByteArray name;
    quint32 crc{};
    quint32 size{};
    quint32 offset{};
};

quint32 updateCrc(quint32 crc, const QByteArray &data) {
    static const auto table = [] {
        std::array<quint32, 256> result{};
        for (quint32 i = 0; i < result.size(); ++i) {
            quint32 value = i;
            for (int bit = 0; bit < 8; ++bit)
                value = (value >> 1) ^ ((value & 1) ? 0xedb88320U : 0U);
            result[i] = value;
        }
        return result;
    }();
    for (unsigned char byte : data) crc = table[(crc ^ byte) & 255] ^ (crc >> 8);
    return crc;
}

bool streamFile(QIODevice &input, QIODevice *output, qint64 size, quint32 *crc) {
    quint32 value = 0xffffffffU;
    while (size > 0) {
        const QByteArray block = input.read(qMin<qint64>(size, 1024 * 1024));
        if (block.isEmpty() || (output && output->write(block) != block.size())) return false;
        value = updateCrc(value, block);
        size -= block.size();
    }
    *crc = value ^ 0xffffffffU;
    return true;
}

// ZIP32 "stored" files. No external ZIP executable or private Qt API is needed.
// The restore reader accepts this application's unencrypted, uncompressed profile.
bool writeZip(const QString &root, const QStringList &names, const QString &destination) {
    if (names.size() >= 65535) return false;
    QSaveFile output(destination);
    if (!output.open(QIODevice::WriteOnly)) return false;
    QDataStream out(&output);
    out.setByteOrder(QDataStream::LittleEndian);
    QVector<Entry> entries;
    for (const auto &name : names) {
        QFile input(QDir(root).filePath(name));
        if (!input.open(QIODevice::ReadOnly) || input.size() >= zipLimit) return false;
        Entry e;
        e.name = name.toUtf8();
        e.size = static_cast<quint32>(input.size());
        if (!streamFile(input, nullptr, input.size(), &e.crc) || !input.seek(0)) return false;
        if (output.pos() + 30 + e.name.size() + e.size >= zipLimit) return false;
        e.offset = static_cast<quint32>(output.pos());
        out << quint32(0x04034b50) << quint16(20) << quint16(0x0800)
            << quint16(0) << quint16(0) << quint16(0x21)
            << e.crc << e.size << e.size << quint16(e.name.size()) << quint16(0);
        if (out.writeRawData(e.name.constData(), e.name.size()) != e.name.size()) return false;
        quint32 copiedCrc{};
        if (!streamFile(input, &output, e.size, &copiedCrc) || copiedCrc != e.crc) return false;
        entries.append(e);
    }
    const qint64 centralOffset = output.pos();
    for (const auto &e : entries) {
        out << quint32(0x02014b50) << quint16(20) << quint16(20)
            << quint16(0x0800) << quint16(0) << quint16(0) << quint16(0x21)
            << e.crc << e.size << e.size << quint16(e.name.size())
            << quint16(0) << quint16(0) << quint16(0) << quint16(0)
            << quint32(0) << e.offset;
        if (out.writeRawData(e.name.constData(), e.name.size()) != e.name.size()) return false;
    }
    const qint64 centralSize = output.pos() - centralOffset;
    if (output.pos() + 22 >= zipLimit) return false;
    out << quint32(0x06054b50) << quint16(0) << quint16(0)
        << quint16(entries.size()) << quint16(entries.size())
        << quint32(centralSize) << quint32(centralOffset) << quint16(0);
    return out.status() == QDataStream::Ok && output.commit();
}

bool readZip(const QString &source, const QString &target) {
    QFile input(source);
    if (!input.open(QIODevice::ReadOnly) || input.size() >= zipLimit) return false;
    QDataStream in(&input);
    in.setByteOrder(QDataStream::LittleEndian);
    QVector<Entry> entries;
    QSet<QByteArray> names;
    quint32 signature{};
    in >> signature;
    while (signature == 0x04034b50) {
        Entry e;
        e.offset = static_cast<quint32>(input.pos() - 4);
        quint16 version{}, flags{}, method{}, time{}, date{}, nameSize{}, extraSize{};
        quint32 compressedSize{};
        in >> version >> flags >> method >> time >> date
           >> e.crc >> compressedSize >> e.size >> nameSize >> extraSize;
        if (in.status() != QDataStream::Ok || flags != 0x0800 || method != 0
            || compressedSize != e.size || extraSize != 0 || nameSize > 200
            || entries.size() >= 65534) return false;
        e.name = input.read(nameSize);
        const QString name = QString::fromUtf8(e.name);
        if (e.name.size() != nameSize || e.name != name.toUtf8()
            || (name != databaseName && !Attachments::validReference(name))
            || names.contains(e.name) || input.pos() + e.size > input.size()) return false;
        names.insert(e.name);
        const QString outputPath = QDir(target).filePath(name);
        if (!QDir().mkpath(QFileInfo(outputPath).absolutePath())) return false;
        QSaveFile output(outputPath);
        quint32 crc{};
        if (!output.open(QIODevice::WriteOnly)
            || !streamFile(input, &output, e.size, &crc)
            || crc != e.crc || !output.commit()) return false;
        entries.append(e);
        in >> signature;
    }
    const qint64 centralOffset = input.pos() - 4;
    for (const auto &e : entries) {
        if (signature != 0x02014b50) return false;
        quint16 made{}, version{}, flags{}, method{}, time{}, date{}, nameSize{},
            extraSize{}, commentSize{}, disk{}, internal{};
        quint32 crc{}, compressedSize{}, size{}, external{}, offset{};
        in >> made >> version >> flags >> method >> time >> date >> crc
           >> compressedSize >> size >> nameSize >> extraSize >> commentSize
           >> disk >> internal >> external >> offset;
        if (in.status() != QDataStream::Ok || flags != 0x0800 || method != 0
            || crc != e.crc || compressedSize != e.size || size != e.size
            || offset != e.offset || disk != 0 || extraSize != 0 || commentSize != 0
            || nameSize != e.name.size() || external != 0
            || input.read(nameSize) != e.name) return false;
        in >> signature;
    }
    const qint64 centralSize = input.pos() - 4 - centralOffset;
    quint16 disk{}, centralDisk{}, diskCount{}, count{}, commentSize{};
    quint32 storedSize{}, storedOffset{};
    in >> disk >> centralDisk >> diskCount >> count >> storedSize >> storedOffset >> commentSize;
    return signature == 0x06054b50 && in.status() == QDataStream::Ok
        && disk == 0 && centralDisk == 0 && diskCount == entries.size()
        && count == entries.size() && storedSize == centralSize
        && storedOffset == centralOffset && commentSize == 0 && input.atEnd()
        && names.contains(QByteArray(databaseName));
}

bool validDatabase(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)
        || file.read(16) != QByteArray("SQLite format 3\0", 16)) return false;
    file.close();
    const QString connection = "backup-inspection-" + QUuid::createUuid().toString();
    bool valid = false;
    {
        auto database = QSqlDatabase::addDatabase("QSQLITE", connection);
        database.setConnectOptions("QSQLITE_OPEN_READONLY");
        database.setDatabaseName(path);
        if (database.open()) {
            QSqlQuery query(database);
            valid = query.exec("PRAGMA quick_check") && query.next()
                && query.value(0).toString() == "ok";
            query.finish();
            valid = valid && query.exec(
                "SELECT id, purchase_date, site, euro_cents, sats, txid FROM purchases LIMIT 0");
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return valid;
}

bool backupError(QString *error) {
    if (error) *error = AppLanguage::text(
        "Backup non riuscito. Controlla spazio, permessi e presenza degli allegati. Gli ZIP devono essere creati dal tracker e inferiori a 4 GiB.",
        "Backup operation failed. Check space, permissions and attachment availability. ZIPs must be created by the tracker and smaller than 4 GiB.");
    return false;
}
}

bool FullBackup::create(const Database &database, const QString &destination, QString *error) {
    if (error) error->clear();
    if (QFileInfo(destination).absoluteFilePath() == QFileInfo(database.filePath()).absoluteFilePath()
        || QFileInfo(destination).canonicalFilePath() == QFileInfo(database.filePath()).canonicalFilePath())
        return backupError(error);
    QTemporaryDir staging;
    if (!staging.isValid()) return backupError(error);
    const QString snapshotPath = staging.filePath(databaseName);
    if (!database.backupTo(snapshotPath, error)) return false;
    Database snapshot;
    if (!snapshot.open(snapshotPath, error)) return false;
    const auto rows = snapshot.purchases(error);
    if (error && !error->isEmpty()) return false;
    if (!Attachments::copyReferenced(database.filePath(), snapshotPath, rows, error)) return false;
    snapshot.close();
    QStringList names{QString::fromLatin1(databaseName)};
    for (const auto &p : rows)
        for (const auto &ref : {p.screenshot, p.transactionJson})
            if (!ref.isEmpty() && !names.contains(ref)) names.append(ref);
    if (!writeZip(staging.path(), names, destination)) return backupError(error);
    return true;
}

bool FullBackup::restore(const QString &source, const QString &parentFolder,
                         QString *restoredFolder, QString *error) {
    if (error) error->clear();
    QTemporaryDir staging(QDir(parentFolder).filePath(".btc-restore-XXXXXX"));
    if (!staging.isValid()) return backupError(error);
    const QString databasePath = staging.filePath(databaseName);
    if (source.endsWith(".zip", Qt::CaseInsensitive)) {
        if (!readZip(source, staging.path())) return backupError(error);
    } else {
        // Un vecchio backup SQLite viene copiato prima di aggiornare lo schema.
        if (!QFile::copy(source, databasePath)) return backupError(error);
    }
    if (!validDatabase(databasePath)) return backupError(error);
    Database restored;
    if (!restored.open(databasePath, error)) return false;
    const auto rows = restored.purchases(error);
    if (error && !error->isEmpty()) return false;
    const bool zip = source.endsWith(".zip", Qt::CaseInsensitive);
    for (const auto &p : rows) {
        if ((!p.screenshot.isEmpty() && !Attachments::validReference(p.screenshot, Attachments::Kind::Image))
            || (!p.transactionJson.isEmpty() && !Attachments::validReference(p.transactionJson, Attachments::Kind::Json)))
            return backupError(error);
        for (const auto &ref : {p.screenshot, p.transactionJson}) {
            if (ref.isEmpty()) continue;
            if (zip) {
                if (!Attachments::verify(databasePath, ref, error)) return false;
            } else if (Attachments::verify(source, ref, nullptr)
                       && !Attachments::copyReference(source, databasePath, ref, error)) {
                return false;
            }
        }
    }
    restored.close();
    const QString folder = QDir(parentFolder).filePath("BTC-restored-"
        + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") + "-"
        + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8));
    if (!QDir().rename(staging.path(), folder)) return backupError(error);
    staging.setAutoRemove(false);
    *restoredFolder = folder;
    return true;
}
