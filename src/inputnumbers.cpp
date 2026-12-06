#include "inputnumbers.h"
#include "language.h"
#include <QRegularExpression>
#include <limits>

namespace {
bool digits(const QString &text) {
    static const QRegularExpression pattern("^[0-9]+$");
    return pattern.match(text).hasMatch();
}
bool grouped(const QString &text, const QString &separator) {
    if (!text.contains(separator)) return false;
    const auto parts = text.split(separator);
    if (parts.first().isEmpty() || parts.first().size() > 3 || parts.first().startsWith('0')) return false;
    for (int i = 0; i < parts.size(); ++i)
        if (!digits(parts[i]) || (i > 0 && parts[i].size() != 3)) return false;
    return true;
}
bool parts(QString text, QString *whole, QString *fraction) {
    text = text.trimmed();
    if (text.contains(QRegularExpression("\\s"))) {
        static const QRegularExpression spacedGroups("^\\+?[0-9]{1,3}(?:\\s+[0-9]{3})+(?:[.,][0-9]*)?$");
        if (!spacedGroups.match(text).hasMatch()) return false;
    }
    text.remove(QRegularExpression("\\s"));
    if (text.startsWith('+')) text.remove(0, 1);
    if (text.isEmpty() || text.startsWith('-')) return false;
    const QLocale locale = AppLanguage::locale();
    const QString decimal = locale.decimalPoint(), group = locale.groupSeparator();
    QString chosenDecimal, chosenGroup;
    if (text.contains(decimal) && text.contains(group)) {
        // With both separators, validate the grouping and use the final one as
        // decimal. This permits unambiguous pasted values in either convention.
        chosenDecimal = text.lastIndexOf(decimal) > text.lastIndexOf(group) ? decimal : group;
        chosenGroup = chosenDecimal == decimal ? group : decimal;
    } else if (text.contains(decimal)) {
        chosenDecimal = decimal; // Never reinterpret the UI decimal as grouping.
    } else if (text.contains(group)) {
        if (grouped(text, group)) chosenGroup = group;
        else if (text.count(group) == 1) {
            const auto pieces = text.split(group);
            if (pieces.last().size() == 3 && pieces.first().size() <= 3
                && pieces.first() != "0" && pieces.first().startsWith('0')) return false;
            chosenDecimal = group;
        }
        else return false;
    }
    QString integral = text, frac;
    if (!chosenDecimal.isEmpty()) {
        if (text.count(chosenDecimal) != 1) return false;
        const int position = text.indexOf(chosenDecimal);
        integral = text.left(position); frac = text.mid(position + chosenDecimal.size());
    }
    if (!chosenGroup.isEmpty()) {
        if (!grouped(integral, chosenGroup)) return false;
        integral.remove(chosenGroup);
    }
    if (integral.isEmpty()) integral = "0";
    if (!digits(integral) || (!frac.isEmpty() && !digits(frac))) return false;
    *whole = integral; *fraction = frac; return true;
}
bool scaled(QString text, int decimals, bool round, qint64 *out) {
    QString integral, fraction;
    if (!out || !parts(text, &integral, &fraction)) return false;
    if (!round && fraction.size() > decimals) return false;
    bool ok = false;
    const quint64 whole = integral.toULongLong(&ok);
    if (!ok) return false;
    quint64 scale = 1;
    for (int i = 0; i < decimals; ++i) scale *= 10;
    quint64 fractional = 0;
    if (decimals > 0) fractional = fraction.leftJustified(decimals, '0').toULongLong(&ok);
    if (decimals > 0 && !ok) return false;
    const quint64 max = quint64(std::numeric_limits<qint64>::max());
    if (whole > (max - fractional) / scale) return false;
    quint64 value = whole * scale + fractional;
    if (round && !fraction.isEmpty() && fraction.front() >= QChar('5')) {
        if (value == max) return false;
        ++value;
    }
    *out = qint64(value); return true;
}
}

namespace UserInput {
bool groupedInteger(const QString &text) { return grouped(text.trimmed(), AppLanguage::locale().groupSeparator()); }
bool moneyCents(QString text, AppCurrency::Currency currency, qint64 *out) {
    const QString lower = text.toLower();
    if (currency == AppCurrency::Currency::Euro) {
        if (text.contains('$') || lower.contains("usd") || lower.contains("dollar")) return false;
        text.remove(QChar(u'€')); text.remove(QRegularExpression("(?i)\\b(eur|euros?)\\b"));
    } else {
        if (text.contains(QChar(u'€')) || lower.contains("eur") || lower.contains("euro")) return false;
        text.remove('$'); text.remove(QRegularExpression("(?i)\\b(usd|us\\s*dollars?|dollars?)\\b"));
    }
    return scaled(text, 2, false, out);
}
bool btcToSats(QString text, qint64 *out) {
    text.remove(QRegularExpression("(?i)\\s*btc\\s*$"));
    return scaled(text, 8, false, out);
}
bool sats(QString text, qint64 *out) {
    text.remove(QRegularExpression("(?i)\\s*(sats?|satoshi)\\s*$"));
    return scaled(text, 0, true, out);
}
}
