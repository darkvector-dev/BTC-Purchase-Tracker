#include "jsonimporter.h"
#include "robosats.h"
#include <QJsonDocument>

JsonImporter::Proposal JsonImporter::inspect(const QByteArray &bytes, AppCurrency::Currency currency) {
    const auto doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject()) return {};
    const auto summary = doc.object();
    const auto code = AppCurrency::code(currency);
    // Keep platform detection independent of the file name.
    static constexpr decltype(&RoboSats::read) readers[] = {&RoboSats::read};
    for (auto reader : readers) {
        auto proposal = reader(summary, code);
        if (proposal.status != Status::Unknown) return proposal;
    }
    return {};
}
