#include "attachments.h"
#include "language.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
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
        setError("Impossibile leggere o copiare lo screenshot.", "Unable to read or copy the screenshot.", error);
        return false;
    }
    while (!input.atEnd()) {
        const QByteArray block = input.read(1024 * 1024);
        if (block.isEmpty() || output.write(block) != block.size()) {
            setError("Errore durante la copia dello screenshot.", "Error while copying the screenshot.", error);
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
        QStringLiteral("^Allegati/[a-f0-9]{64}\\.(png|jpg|jpeg|bmp)$"));
    return pattern.match(relative).hasMatch();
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
    if (source.isEmpty() || fileHash(source) != expected) {
        setError("Screenshot mancante o modificato. Apri Modifica acquisto per associarlo nuovamente.",
                "Screenshot missing or modified. Open Edit purchase to attach it again.", error);
        return false;
    }
    return true;
}

bool Attachments::prepare(const QString &databasePath, Purchase *purchase, QString *error) {
    if (purchase->screenshotSource.isEmpty()) {
        if (purchase->screenshot.isEmpty() || validReference(purchase->screenshot)) return true;
        setError("Riferimento screenshot non valido.", "Invalid screenshot reference.", error);
        return false;
    }
    const QString extension = QFileInfo(purchase->screenshotSource).suffix().toLower();
    const QByteArray hash = fileHash(purchase->screenshotSource);
    const QString relative = "Allegati/" + QString::fromLatin1(hash) + "." + extension;
    if (hash.isEmpty() || !validReference(relative)) {
        setError("Screenshot non leggibile o formato non supportato.", "Unreadable screenshot or unsupported format.", error);
        return false;
    }
    const QString target = path(databasePath, relative);
    if (target.isEmpty() || !QDir().mkpath(QFileInfo(target).absolutePath())) {
        setError("Impossibile creare la cartella Allegati.", "Unable to create the Allegati folder.", error);
        return false;
    }
    const bool existed = QFile::exists(target);
    if (!existed && !copyFile(purchase->screenshotSource, target, error)) return false;
    if (!verify(databasePath, relative, error)) {
        if (!existed) QFile::remove(target);
        return false;
    }
    purchase->screenshot = relative;
    purchase->screenshotSource.clear();
    return true;
}

bool Attachments::copyReferenced(const QString &sourceDatabase, const QString &targetDatabase,
                                 const QVector<Purchase> &rows, QString *error) {
    QSet<QString> copied;
    for (const auto &p : rows) {
        if (p.screenshot.isEmpty() || copied.contains(p.screenshot)) continue;
        if (!verify(sourceDatabase, p.screenshot, error)) return false;
        Purchase copy = p;
        copy.screenshotSource = path(sourceDatabase, p.screenshot);
        if (!prepare(targetDatabase, &copy, error)) return false;
        copied.insert(p.screenshot);
    }
    return true;
}
