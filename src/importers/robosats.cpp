#include "robosats.h"
#include <QDateTime>
#include <QRegularExpression>

namespace {
// RoboSats uses ungrouped decimal amounts, independent of OS locale. Work
// with decimal digits, never round extra precision to cents or whole sats.
qint64 units(const QJsonValue &value, int scale = 0) {
    QString text;
    if (value.isDouble()) text = QString::number(value.toDouble(), 'f', QLocale::FloatingPointShortest);
    else if (value.isString()) text = value.toString();
    static const QRegularExpression decimal(QStringLiteral("\\A[0-9]+(?:\\.[0-9]+)?\\z"));
    if (text.size() > 32 || !decimal.match(text).hasMatch()) return 0;
    const auto parts = text.split('.');
    QString fraction = parts.value(1);
    while (fraction.endsWith('0')) fraction.chop(1);
    if (fraction.size() > scale) return 0;
    bool ok = false;
    const auto result = (parts.first() + fraction.leftJustified(scale, '0')).toLongLong(&ok);
    return ok && result > 0 && result <= 9007199254740991LL ? result : 0;
}

QString identifier(const QJsonValue &value) {
    static const QRegularExpression hex(QStringLiteral("\\A[0-9a-fA-F]{64}\\z"));
    const QString text = value.toString();
    return hex.match(text).hasMatch() ? text.toLower() : QString();
}
}

JsonImporter::Proposal RoboSats::read(const QJsonObject &root, const QString &currency) {
    using namespace JsonImporter;
    if (!root.contains("order_id") || !root.contains("coordinator") || !root.contains("role")
        || !root["maker"].isObject() || !root["taker"].isObject() || !root["platform"].isObject())
        return {};
    Proposal result;
    result.status = Status::Invalid;
    const auto role = root["role"].toString();
    const auto order = units(root["order_id"]);
    if (!order || (role != "maker" && role != "taker")) return result;
    const auto self = root[role].toObject();
    const auto peer = root[role == "maker" ? "taker" : "maker"].toObject();
    if (!self["is_buyer"].isBool() || !peer["is_buyer"].isBool()
        || self["is_buyer"].toBool() == peer["is_buyer"].toBool()) return result;
    if (!self["is_buyer"].toBool()) {
        result.status = Status::Sale;
        return result;
    }
    if (root["currency"].toString().toUpper() != currency) {
        result.status = Status::CurrencyMismatch;
        return result;
    }
    // A summary may be generated before settlement. Never copy a preimage.
    if (self["preimage"].toString().compare("processing", Qt::CaseInsensitive) == 0
        || (root.contains("status") && root["status"].toString() != "completed")) {
        result.status = Status::Pending;
        return result;
    }
    if (self.contains("is_swap") && !self["is_swap"].isBool()) return result;
    const bool chain = self["is_swap"].toBool();
    const qint64 sats = units(self["received_sats"]);
    const qint64 onChain = units(self["received_onchain_sats"]);
    if (self.contains("received_onchain_sats") && (!chain || !onChain || (sats && sats != onChain)))
        return result;
    if ((chain && self.contains("payment_hash")) || (!chain && self.contains("txid"))) return result;
    result.sats = chain && onChain ? onChain : sats;
    result.cents = units(self["sent_fiat"], 2);
    if ((self.contains("sent_fiat") && !result.cents)
        || (self.contains("received_sats") && !sats) || (!result.sats && !result.cents))
        return result;
    // received_sats is already net. Never subtract fees or use bond/escrow amounts.
    if (chain) result.txid = identifier(self["txid"]);
    else result.paymentHash = identifier(self["payment_hash"]);
    if ((self.contains("txid") && result.txid.isEmpty())
        || (self.contains("payment_hash") && result.paymentHash.isEmpty())) return result;

    const auto platform = root["platform"].toObject();
    const QString stamp = platform["contract_timestamp"].toString();
    const QDateTime dt = QDateTime::fromString(stamp, Qt::ISODateWithMs);
    if (dt.isValid() && dt.timeSpec() != Qt::LocalTime) {
        const auto day = dt.toLocalTime().date();
        if (day >= QDate(2009, 1, 3) && day <= QDate::currentDate()) result.contractDate = day;
    }
    result.site = QStringLiteral("RoboSats");
    result.order = QString::number(order);
    const auto coordinator = root["coordinator"].toString();
    static const QRegularExpression safeName(QStringLiteral("\\A[\\p{L}\\p{N} ._-]{1,80}\\z"));
    if (safeName.match(coordinator).hasMatch()) result.coordinator = coordinator.trimmed();
    result.status = Status::Purchase;
    return result;
}
