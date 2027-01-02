#include "archiveanalysis.h"
#include "attachments.h"
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <limits>

namespace ArchiveAnalysis {
bool Filters::active() const {
    return files != Files::All || ids != Ids::All || from.isValid() || to.isValid();
}
bool Filters::matches(const Purchase &p) const {
    if ((from.isValid() && p.date < from) || (to.isValid() && p.date > to)) return false;
    const bool image = !p.screenshot.isEmpty(), json = !p.transactionJson.isEmpty();
    const bool tx = !p.txid.isEmpty(), hash = !p.paymentHash.isEmpty();
    switch (files) {
    case Files::Any: if (!image && !json) return false; break;
    case Files::None: if (image || json) return false; break;
    case Files::Image: if (!image) return false; break;
    case Files::Json: if (!json) return false; break;
    case Files::Both: if (!image || !json) return false; break;
    case Files::All: break;
    }
    switch (ids) {
    case Ids::Tx: return tx;
    case Ids::Hash: return hash;
    case Ids::Neither: return !tx && !hash;
    case Ids::Both: return tx && hash;
    case Ids::All: return true;
    }
    return false;
}

QStringList suggestions(const QVector<Purchase> &rows) {
    QMap<QString, QString> names;
    for (const auto &p : rows) {
        const auto site = p.site.trimmed();
        const auto key = site.toCaseFolded();
        if (!key.isEmpty() && !names.contains(key)) names.insert(key, site);
    }
    return names.values();
}

Breakdown breakdown(const QVector<Purchase> &rows) {
    Breakdown result;
    QMap<QString, Platform> groups;
    for (const auto &p : rows) {
        constexpr auto max = std::numeric_limits<qint64>::max();
        if (p.euroCents <= 0 || p.sats <= 0 || result.cents > max - p.euroCents || result.sats > max - p.sats) {
            result.overflow = true;
            return result;
        }
        const auto name = p.site.trimmed();
        auto &site = groups[name.toCaseFolded()];
        if (!site.count) site.name = name;
        ++site.count;
        site.cents += p.euroCents;
        site.sats += p.sats;
        result.cents += p.euroCents;
        result.sats += p.sats;
    }
    result.sites = groups.values();
    std::stable_sort(result.sites.begin(), result.sites.end(),
        [](const Platform &a, const Platform &b) { return a.cents > b.cents; });
    return result;
}

Audit check(const Database &db, const Progress &progress) {
    Audit result;
    result.sqliteOk = db.checkIntegrity();
    if (!result.sqliteOk) return result;
    QString error;
    const auto rows = db.purchases(&error);
    if (!error.isEmpty()) return result;
    result.purchases = rows.size();
    QSet<QString> linked;
    QMap<QString, qint64> tx, hashes;
    const auto duplicate = [&](auto &seen, const QString &key, qint64 id, const QString &label) {
        if (key.isEmpty()) return;
        if (!seen.contains(key)) { seen.insert(key, id); return; }
        ++result.repeatedIds;
        result.details << QString("%1 · #%2 / #%3").arg(label).arg(seen.value(key)).arg(id);
    };
    const auto folder = QFileInfo(db.filePath()).absoluteDir().filePath("Allegati");
    if (QFileInfo(folder).isSymLink() || (QFileInfo::exists(folder)
        && (!QFileInfo(folder).isDir() || !QDir(folder).isReadable()))) {
        result.details << AppLanguage::text("Cartella Allegati non accessibile in sicurezza.",
                                           "Cannot safely access the Allegati folder.");
        return result;
    }
    int index = 0;
    for (const auto &p : rows) {
        if (progress && !progress(index++, result.purchases)) { result.cancelled = true; return result; }
        duplicate(tx, p.txid, p.id, "TX / ID");
        duplicate(hashes, p.paymentHash.toLower(), p.id, "Payment Hash");
        const auto inspect = [&](const QString &ref, Attachments::Kind kind) {
            if (ref.isEmpty()) return;
            const auto path = Attachments::path(db.filePath(), ref);
            const auto label = QString("#%1 · ").arg(p.id)
                + (kind == Attachments::Kind::Json ? "JSON" : "Screenshot");
            if (path.isEmpty() || !Attachments::validReference(ref, kind)) {
                ++result.damaged;
                result.details << label + AppLanguage::text(" · riferimento non valido", " · invalid reference");
                return;
            }
            linked.insert(ref);
            if (!QFileInfo::exists(path)) {
                ++result.missing;
                result.details << label + AppLanguage::text(" · mancante", " · missing");
            } else if (!Attachments::verify(db.filePath(), ref, nullptr)) {
                ++result.damaged;
                result.details << label + AppLanguage::text(" · modificato o illeggibile", " · changed or unreadable");
            }
        };
        result.images += !p.screenshot.isEmpty();
        result.documents += !p.transactionJson.isEmpty();
        inspect(p.screenshot, Attachments::Kind::Image);
        inspect(p.transactionJson, Attachments::Kind::Json);
    }
    // Only list regular, tracker-named files. Another database may share the folder.
    for (const auto &file : QDir(folder).entryList(QDir::Files | QDir::NoSymLinks)) {
        const auto ref = "Allegati/" + file;
        if (Attachments::validReference(ref) && !linked.contains(ref)) {
            ++result.unlinked;
            result.details << AppLanguage::text("Non collegato · ", "Unlinked · ") + file;
        }
    }
    result.complete = true;
    return result;
}
}
