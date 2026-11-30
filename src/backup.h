#pragma once
#include "database.h"

namespace FullBackup {
bool create(const Database &database, const QString &destination, QString *error);
bool restore(const QString &source, const QString &parentFolder, QString *restoredFolder, QString *error);
}
