#pragma once

#include "language.h"
#include <QDate>
#include <QSettings>

namespace AppFormatting {

inline QLocale numberLocale(bool grouping = true) {
    QLocale locale = AppLanguage::locale();
    if (!grouping) locale.setNumberOptions(locale.numberOptions() | QLocale::OmitGroupSeparator);
    return locale;
}

inline QString integer(qint64 value, bool grouping = true) {
    return numberLocale(grouping).toString(value);
}

// Keep cents and satoshi exact, including values above double's integer range.
inline QString scaled(qint64 units, int decimals, const QLocale &locale) {
    const bool negative = units < 0;
    const quint64 magnitude = negative ? quint64(-(units + 1)) + 1 : quint64(units);
    quint64 scale = 1;
    for (int i = 0; i < decimals; ++i) scale *= 10;
    QString value = locale.toString(magnitude / scale);
    if (decimals > 0)
        value += locale.decimalPoint() + QString::number(magnitude % scale).rightJustified(decimals, '0');
    return (negative ? QStringLiteral("-") : QString()) + value;
}

inline QString amount(qint64 cents, bool grouping = false) {
    return scaled(cents, 2, numberLocale(grouping));
}
inline QString btc(qint64 sats, bool grouping = true) { return scaled(sats, 8, numberLocale(grouping)); }
inline QString decimal(double value, int precision, bool grouping = true) {
    return numberLocale(grouping).toString(value, 'f', precision);
}

enum class DateFormat { DayFirst, MonthFirst, Iso };
inline DateFormat g_dateFormat = DateFormat::DayFirst;

inline void loadDateFormat() {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    const QString code = settings.value("ui/dateFormat", "dmy").toString();
    g_dateFormat = code == "mdy" ? DateFormat::MonthFirst
        : code == "iso" ? DateFormat::Iso : DateFormat::DayFirst;
}
inline DateFormat dateFormat() { return g_dateFormat; }
inline void setDateFormat(DateFormat format) {
    g_dateFormat = format;
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    settings.setValue("ui/dateFormat", format == DateFormat::MonthFirst ? "mdy"
        : format == DateFormat::Iso ? "iso" : "dmy");
    settings.sync();
}
inline QString datePattern(bool abbreviated = false) {
    if (dateFormat() == DateFormat::Iso) return QStringLiteral("yyyy-MM-dd");
    if (dateFormat() == DateFormat::MonthFirst)
        return abbreviated ? QStringLiteral("MM/dd/yy") : QStringLiteral("MM/dd/yyyy");
    return abbreviated ? QStringLiteral("dd/MM/yy") : QStringLiteral("dd/MM/yyyy");
}
inline QString date(const QDate &value, bool abbreviated = false) {
    return value.toString(datePattern(abbreviated));
}
inline QString dateFormatLabel(DateFormat format) {
    if (format == DateFormat::Iso) return QStringLiteral("ISO — 2026-11-13");
    if (format == DateFormat::MonthFirst)
        return AppLanguage::text("MM/GG/AAAA — 11/13/2026", "MM/DD/YYYY — 11/13/2026");
    return AppLanguage::text("GG/MM/AAAA — 13/11/2026", "DD/MM/YYYY — 13/11/2026");
}

} // namespace AppFormatting
