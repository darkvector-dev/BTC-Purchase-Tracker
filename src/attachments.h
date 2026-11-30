#pragma once

#include "database.h"
#include <QString>

namespace Attachments {
bool validReference(const QString &relative);
QString path(const QString &databasePath, const QString &relative);
bool verify(const QString &databasePath, const QString &relative, QString *error);
bool prepare(const QString &databasePath, Purchase *purchase, QString *error);
bool copyReferenced(const QString &sourceDatabase, const QString &targetDatabase,
                    const QVector<Purchase> &rows, QString *error);
}
