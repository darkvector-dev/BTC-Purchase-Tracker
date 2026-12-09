#include "monthlysummarydialog.h"

#include "language.h"
#include "monthlystats.h"
#include "theme.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QLocale>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <utility>

namespace {
QString L(const char *italian, const char *english) {
    return AppLanguage::text(italian, english);
}

class MonthlySpendChart : public QWidget {
public:
    explicit MonthlySpendChart(QWidget *parent = nullptr)
        : QWidget(parent) {
        setMinimumHeight(410);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setData(QVector<MonthlySpend> months) {
        m_months = std::move(months);
        setMinimumWidth(qMax(760, 105 + m_months.size() * 68));
        updateGeometry();
        update();
    }

    void setCurrency(AppCurrency::Currency currency) {
        m_currency = currency;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QColor textColor = palette().color(QPalette::Text);
        const QColor mutedColor = palette().color(QPalette::PlaceholderText);
        const QColor gridColor = palette().color(QPalette::Mid);
        const QColor barColor = palette().color(QPalette::Highlight);
        const QColor backgroundColor = palette().color(QPalette::Base);

        const QRectF card = rect().adjusted(1, 1, -1, -1);
        painter.setPen(QPen(gridColor, 1));
        painter.setBrush(backgroundColor);
        painter.drawRoundedRect(card, 8, 8);

        if (m_months.isEmpty()) {
            painter.setPen(mutedColor);
            painter.drawText(
                card.adjusted(20, 20, -20, -20),
                Qt::AlignCenter,
                L("Nessun acquisto da visualizzare", "No purchases to display")
            );
            return;
        }

        const QRectF plot = card.adjusted(82, 42, -24, -64);
        if (plot.width() <= 1 || plot.height() <= 1)
            return;

        qint64 maximumCents = 0;
        for (const auto &month : m_months)
            maximumCents = qMax(maximumCents, month.amountCents);
        maximumCents = qMax<qint64>(maximumCents, 1);

        QFont axisFont = painter.font();
        axisFont.setPointSize(qMax(8, axisFont.pointSize() - 1));
        painter.setFont(axisFont);

        for (int i = 0; i <= 4; ++i) {
            const double ratio = static_cast<double>(i) / 4.0;
            const double y = plot.bottom() - ratio * plot.height();
            QColor grid = gridColor;
            grid.setAlpha(AppTheme::isDark() ? 125 : 90);
            painter.setPen(QPen(grid, 1));
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

            const qint64 valueCents = qRound64(maximumCents * ratio);
            painter.setPen(mutedColor);
            painter.drawText(
                QRectF(card.left() + 6, y - 10, 70, 20),
                Qt::AlignRight | Qt::AlignVCenter,
                AppCurrency::formatMajor(valueCents / 100.0, m_currency, 0)
            );
        }

        const double slotWidth = plot.width() / m_months.size();
        const double barWidth = qMin(44.0, slotWidth * 0.66);
        const bool multipleYears = m_months.first().month.year()
            != m_months.last().month.year();
        const QLocale monthLocale = AppLanguage::isEnglish()
            ? QLocale(QLocale::English, QLocale::UnitedStates)
            : QLocale(QLocale::Italian, QLocale::Italy);

        for (int i = 0; i < m_months.size(); ++i) {
            const auto &month = m_months[i];
            const double centerX = plot.left() + slotWidth * (i + 0.5);
            const double barHeight = month.amountCents > 0
                ? (static_cast<double>(month.amountCents) / maximumCents) * plot.height()
                : 0.0;
            const QRectF bar(
                centerX - barWidth / 2.0,
                plot.bottom() - barHeight,
                barWidth,
                barHeight
            );

            painter.setPen(Qt::NoPen);
            painter.setBrush(barColor);
            if (barHeight > 0.0)
                painter.drawRoundedRect(bar, 4, 4);

            const int decimals = month.amountCents % 100 == 0 ? 0 : 2;
            const QString valueLabel = AppCurrency::formatMajor(
                month.amountCents / 100.0,
                m_currency,
                decimals
            );
            painter.setPen(textColor);
            painter.drawText(
                QRectF(
                    centerX - slotWidth / 2.0,
                    qMax(plot.top() - 23, bar.top() - 23),
                    slotWidth,
                    20
                ),
                Qt::AlignCenter,
                valueLabel
            );

            const QString monthLabel = multipleYears
                ? month.month.toString(QStringLiteral("MM/yy"))
                : monthLocale.monthName(month.month.month(), QLocale::ShortFormat);
            painter.setPen(mutedColor);
            painter.drawText(
                QRectF(centerX - slotWidth / 2.0, plot.bottom() + 12, slotWidth, 22),
                Qt::AlignCenter,
                monthLabel
            );
        }
    }

private:
    QVector<MonthlySpend> m_months;
    AppCurrency::Currency m_currency{AppCurrency::Currency::Euro};
};
}

MonthlySummaryDialog::MonthlySummaryDialog(const MonthlySummary &summary,
                                           int selectedYear,
                                           AppCurrency::Currency currency,
                                           const QString &searchText,
                                           QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(L("Riepilogo mensile", "Monthly summary"));
    resize(1000, 560);

    auto *layout = new QVBoxLayout(this);
    auto *title = new QLabel(this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setText(selectedYear == 0
        ? L("SPESA MENSILE — TUTTI GLI ANNI", "MONTHLY SPENDING — ALL YEARS")
        : L("SPESA MENSILE — %1", "MONTHLY SPENDING — %1").arg(selectedYear));
    layout->addWidget(title);

    if (!searchText.isEmpty()) {
        auto *searchContext = new QLabel(
            L("Ricerca attiva: ", "Active search: ")
                + searchText,
            this
        );
        searchContext->setTextFormat(Qt::PlainText);
        searchContext->setWordWrap(true);
        layout->addWidget(searchContext);
    }

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *chart = new MonthlySpendChart(scrollArea);
    chart->setCurrency(currency);
    chart->setData(summary.months);
    scrollArea->setWidget(chart);
    layout->addWidget(scrollArea, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(L("Chiudi", "Close"));
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}
