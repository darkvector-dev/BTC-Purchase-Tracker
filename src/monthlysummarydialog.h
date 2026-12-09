#pragma once

#include "currency.h"

#include <QDialog>
#include <QString>

struct MonthlySummary;

// Displays a precomputed summary. Data access and filtering stay with the caller.
class MonthlySummaryDialog : public QDialog {
public:
    MonthlySummaryDialog(const MonthlySummary &summary,
                         int selectedYear,
                         AppCurrency::Currency currency,
                         const QString &searchText,
                         QWidget *parent = nullptr);
};
