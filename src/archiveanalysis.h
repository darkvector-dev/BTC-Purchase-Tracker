#pragma once
#include "database.h"
#include <functional>
#include <QStringList>

namespace ArchiveAnalysis {
struct Filters {
    enum class Files { All, Any, None, Image, Json, Both };
    enum class Ids { All, Tx, Hash, Neither, Both };
    Files files = Files::All;
    Ids ids = Ids::All;
    QDate from, to;
    bool active() const;
    bool matches(const Purchase &purchase) const;
};

struct Platform {
    QString name;
    qint64 count = 0, cents = 0, sats = 0;
};
struct Breakdown {
    QVector<Platform> sites;
    qint64 cents = 0, sats = 0;
    bool overflow = false;
};
Breakdown breakdown(const QVector<Purchase> &rows);
QStringList suggestions(const QVector<Purchase> &rows);

struct Audit {
    bool sqliteOk = false, cancelled = false;
    int purchases = 0, images = 0, documents = 0;
    int missing = 0, damaged = 0, unlinked = 0, repeatedIds = 0;
    QStringList details;
    bool complete = false;
};
using Progress = std::function<bool(int, int)>;
Audit check(const Database &db, const Progress &progress = {});
}
