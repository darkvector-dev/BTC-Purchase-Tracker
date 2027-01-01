#pragma once

#include "database.h"
#include <QString>

namespace Attachments {
enum class Kind { Image, Json };
bool validReference(const QString &relative);
bool validReference(const QString &relative, Kind kind);
bool readJson(const QString &source, QByteArray *bytes, QString *error);
bool copyReference(const QString &sourceDatabase, const QString &targetDatabase,
                   const QString &relative, QString *error);
QString path(const QString &databasePath, const QString &relative);
bool verify(const QString &databasePath, const QString &relative, QString *error);
bool prepare(const QString &databasePath, Purchase *purchase, QString *error);
bool copyReferenced(const QString &sourceDatabase, const QString &targetDatabase,
                    const QVector<Purchase> &rows, QString *error);
}
