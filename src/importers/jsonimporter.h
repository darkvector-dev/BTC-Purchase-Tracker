#pragma once

#include "../currency.h"
#include <QDate>
#include <QJsonObject>

// Offline, untrusted input. Only allow-listed fields reach the editor.
// This layer has no database, widget or network access.
namespace JsonImporter {
enum class Status { Unknown, Purchase, Sale, CurrencyMismatch, Pending, Invalid };
struct Proposal {
    Status status = Status::Unknown;
    QString site;
    QString order;
    QString coordinator;
    QDate contractDate;
    qint64 cents = 0;
    qint64 sats = 0;
    QString paymentHash;
    QString txid;
};
Proposal inspect(const QByteArray &bytes, AppCurrency::Currency currency);
}
