#pragma once

#include <QLocale>
#include <QString>
#include "formatting.h"

namespace AppCurrency {

enum class Currency {
    Euro,
    UsDollar
};

inline QString code(Currency currency) {
    return currency == Currency::UsDollar
        ? QStringLiteral("USD")
        : QStringLiteral("EUR");
}

inline QString symbol(Currency currency) {
    return currency == Currency::UsDollar
        ? QStringLiteral("$")
        : QString::fromUtf8("€");
}

inline QLocale locale(Currency currency) {
    return currency == Currency::UsDollar
        ? QLocale(QLocale::English, QLocale::UnitedStates)
        : QLocale(QLocale::Italian, QLocale::Italy);
}

inline QString formatMajor(double amount, Currency currency, int decimals = 2) {
    return AppLanguage::locale().toCurrencyString(amount, symbol(currency), decimals);
}

inline QString formatMoney(qint64 cents, Currency currency) {
    const auto numberLocale = AppLanguage::locale();
    QString value = AppFormatting::amount(cents, true);
    const bool negative = cents < 0;
    if (negative) value.remove(0, 1);
    QString pattern = numberLocale.toCurrencyString(negative ? -1.0 : 1.0, symbol(currency), 2);
    pattern.replace(numberLocale.toString(1.0, 'f', 2), value);
    return pattern;
}

inline QString plainAmount(qint64 cents, Currency currency) {
    QLocale fileLocale = locale(currency);
    fileLocale.setNumberOptions(fileLocale.numberOptions() | QLocale::OmitGroupSeparator);
    return AppFormatting::scaled(cents, 2, fileLocale);
}

inline QString pricePerBtcUnit(Currency currency) {
    return symbol(currency) + QStringLiteral("/BTC");
}

} // namespace AppCurrency
