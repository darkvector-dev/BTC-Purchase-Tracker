#include "attachments.h"
#include "language.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

namespace {
void setError(const char *it, const char *en, QString *error) {
    const QString message = AppLanguage::text(it, en);
    if (error) *error = message;
}

QByteArray fileHash(const QString &source) {
    QFile file(source);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) return {};
    return hash.result().toHex();
}

bool copyFile(const QString &source, const QString &target, QString *error) {
    QFile input(source);
    QSaveFile output(target);
    if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly)) {
        setError("Impossibile leggere o copiare l’allegato.", "Unable to read or copy the attachment.", error);
        return false;
    }
    while (!input.atEnd()) {
        const QByteArray block = input.read(1024 * 1024);
        if (block.isEmpty() || output.write(block) != block.size()) {
            setError("Errore durante la copia dell’allegato.", "Error while copying the attachment.", error);
            return false;
        }
    }
    if (!output.commit()) {
        if (error) *error = output.errorString();
        return false;
    }
    return true;
}
}

bool Attachments::validReference(const QString &relative) {
    static const QRegularExpression pattern(
        QStringLiteral("^Allegati/[a-f0-9]{64}\\.(png|jpg|jpeg|bmp|json)\\z"));
    return pattern.match(relative).hasMatch();
}

bool Attachments::validReference(const QString &relative, Kind kind) {
    return validReference(relative) && relative.endsWith(".json") == (kind == Kind::Json);
}

bool Attachments::readJson(const QString &source, QByteArray *bytes, QString *error) {
    // Limit memory consumption for untrusted imports and the plain-text viewer.
    constexpr qint64 limit = 16 * 1024 * 1024;
    QFile file(source);
    if (!QFileInfo(source).isFile() || !file.open(QIODevice::ReadOnly)) {
        setError("File JSON non leggibile.", "Unable to read the JSON file.", error);
        return false;
    }
    const QByteArray data = file.read(limit + 1);
    if (data.size() > limit || file.error() != QFileDevice::NoError || !file.atEnd()
        || QJsonDocument::fromJson(data).isNull()) {
        setError("Scegli un oggetto o un array JSON valido (massimo 16 MiB).",
                 "Choose a valid JSON object or array (up to 16 MiB).", error);
        return false;
    }
    if (bytes) *bytes = data;
    return true;
}

QString Attachments::path(const QString &databasePath, const QString &relative) {
    if (!validReference(relative)) return {};
    const QDir root = QFileInfo(databasePath).absoluteDir();
    const QString result = root.filePath(relative);
    const QFileInfo directory(root.filePath("Allegati"));
    // Allegati deve appartenere alla cartella del database anche dopo uno spostamento.
    if (directory.isSymLink() || QFileInfo(result).isSymLink()) return {};
    return result;
}

bool Attachments::verify(const QString &databasePath, const QString &relative, QString *error) {
    const QString source = path(databasePath, relative);
    const QByteArray expected = QFileInfo(relative).completeBaseName().toLatin1();
    if (source.isEmpty() || !QFileInfo(source).isFile() || fileHash(source) != expected) {
        setError("Allegato mancante o modificato. Apri Modifica acquisto per associarlo nuovamente.",
                "Attachment missing or modified. Open Edit purchase to attach it again.", error);
        return false;
    }
    return !relative.endsWith(".json") || readJson(source, nullptr, error);
}

namespace {
bool prepareFile(const QString &databasePath, QString &reference, QString &source,
                 Attachments::Kind kind, QString *error) {
    if (source.isEmpty()) {
        if (reference.isEmpty() || Attachments::validReference(reference, kind)) return true;
        setError("Riferimento allegato non valido.", "Invalid attachment reference.", error);
        return false;
    }
    if (kind == Attachments::Kind::Json && !Attachments::readJson(source, nullptr, error)) return false;
    const QString extension = QFileInfo(source).suffix().toLower();
    const QByteArray hash = QFileInfo(source).isFile() ? fileHash(source) : QByteArray();
    const QString relative = "Allegati/" + QString::fromLatin1(hash) + "." + extension;
    if (!Attachments::validReference(relative, kind)
        || (!reference.isEmpty() && reference != relative)) {
        setError("Allegato modificato, illeggibile o di tipo errato.",
                 "Attachment changed, unreadable or of the wrong type.", error);
        return false;
    }
    const QString target = Attachments::path(databasePath, relative);
    if (target.isEmpty() || !QDir().mkpath(QFileInfo(target).absolutePath())) {
        setError("Impossibile creare la cartella Allegati.", "Unable to create the Allegati folder.", error);
        return false;
    }
    const bool existed = QFile::exists(target);
    if (!existed && !copyFile(source, target, error)) return false;
    if (!Attachments::verify(databasePath, relative, error)) {
        if (!existed) QFile::remove(target);
        else setError("La copia in Allegati è danneggiata. Spostala in una cartella sicura e riprova.",
                      "The copy in Allegati is damaged. Move it to a safe folder and try again.", error);
        return false;
    }
    reference = relative;
    source.clear();
    return true;
}
}

bool Attachments::prepare(const QString &databasePath, Purchase *p, QString *error) {
    if (!prepareFile(databasePath, p->transactionJson, p->jsonSource, Kind::Json, error)) return false;
    if (p->pastedPng.isEmpty())
        return prepareFile(databasePath, p->screenshot, p->screenshotSource, Kind::Image, error);
    const auto hash = QCryptographicHash::hash(p->pastedPng, QCryptographicHash::Sha256).toHex();
    const QString ref = "Allegati/" + QString::fromLatin1(hash) + ".png";
    const auto target = path(databasePath, ref);
    if (target.isEmpty() || !QDir().mkpath(QFileInfo(target).absolutePath())) {
        setError("Cartella Allegati non disponibile.", "Allegati folder unavailable.", error);
        return false;
    }
    if (!QFile::exists(target)) {
        QSaveFile out(target);
        if (!out.open(QIODevice::WriteOnly) || out.write(p->pastedPng) != p->pastedPng.size()
            || !out.commit()) {
            setError("Salvataggio PNG non riuscito.", "Could not save PNG.", error);
            return false;
        }
    }
    if (!verify(databasePath, ref, error)) return false;
    p->screenshot = ref;
    p->screenshotSource.clear();
    p->pastedPng.clear();
    return true;
}

bool Attachments::copyReference(const QString &sourceDatabase, const QString &targetDatabase,
                                const QString &relative, QString *error) {
    if (!verify(sourceDatabase, relative, error)) return false;
    QString source = path(sourceDatabase, relative);
    QString expected = relative;
    return prepareFile(targetDatabase, expected, source,
                       relative.endsWith(".json") ? Kind::Json : Kind::Image, error);
}

bool Attachments::copyReferenced(const QString &sourceDatabase, const QString &targetDatabase,
                                 const QVector<Purchase> &rows, QString *error) {
    QSet<QString> copied;
    for (const auto &p : rows) {
        for (const auto &ref : {p.screenshot, p.transactionJson}) {
            if (ref.isEmpty() || copied.contains(ref)) continue;
            if (!copyReference(sourceDatabase, targetDatabase, ref, error)) return false;
            copied.insert(ref);
        }
    }
    return true;
}
