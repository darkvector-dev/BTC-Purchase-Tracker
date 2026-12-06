#pragma once

#include "currency.h"
#include <QString>

// UI parsing follows the chosen language. CSV parsing deliberately keeps its
// historical, language-independent rules for old archives and exported files.
namespace UserInput {
bool moneyCents(QString text, AppCurrency::Currency currency, qint64 *out);
bool btcToSats(QString text, qint64 *out);
bool sats(QString text, qint64 *out);
bool groupedInteger(const QString &text);
}
