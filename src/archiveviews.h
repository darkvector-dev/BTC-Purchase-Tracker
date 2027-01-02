#pragma once
#include "archiveanalysis.h"

class QWidget;
namespace ArchiveViews {
bool editFilters(QWidget *parent, ArchiveAnalysis::Filters &filters);
QString describe(const ArchiveAnalysis::Filters &filters);
void showPlatforms(QWidget *parent, const QVector<Purchase> &rows, AppCurrency::Currency currency,
                   const QString &context);
void showIntegrity(QWidget *parent, const Database &database);
}
