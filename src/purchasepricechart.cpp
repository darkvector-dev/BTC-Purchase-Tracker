#include "purchasepricechart.h"

#include "formatting.h"
#include "language.h"
#include "theme.h"

#include <QAction>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QLineF>
#include <QMenu>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QStringList>

#include <algorithm>
#include <limits>
#include <utility>

namespace {
QString L(const char *italian, const char *english) {
    return AppLanguage::text(italian, english);
}

QString formatPurchasePrice(double price, AppCurrency::Currency currency) {
    return AppCurrency::formatMajor(price, currency, 2);
}
}

PurchasePriceChart::PurchasePriceChart(QWidget *parent)
    : QWidget(parent) {
    setMinimumHeight(190);
    setMaximumHeight(230);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMouseTracking(true);
}

void PurchasePriceChart::setData(QVector<PurchaseChartPoint> points, double averagePrice) {
    m_hitPoints.clear();
    unsetCursor();
    std::stable_sort(points.begin(), points.end(),
                     [](const auto &a, const auto &b) {
                         return a.date < b.date;
                     });
    m_points = std::move(points);
    m_averagePrice = averagePrice;
    update();
}

void PurchasePriceChart::setCurrency(AppCurrency::Currency currency) {
    m_currency = currency;
    update();
}

void PurchasePriceChart::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    m_hitPoints.clear();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QColor textColor = palette().color(QPalette::Text);
    const QColor mutedColor = palette().color(QPalette::PlaceholderText);
    const QColor gridColor = palette().color(QPalette::Mid);
    const QColor lineColor = palette().color(QPalette::Highlight);
    const QColor backgroundColor = palette().color(QPalette::Base);

    QRectF card = rect().adjusted(1, 1, -1, -1);
    painter.setPen(QPen(gridColor, 1));
    painter.setBrush(backgroundColor);
    painter.drawRoundedRect(card, 8, 8);

    if (m_points.isEmpty()) {
        painter.setPen(mutedColor);
        painter.drawText(
            card.adjusted(20, 20, -20, -20),
            Qt::AlignCenter,
            L("Nessun acquisto da visualizzare", "No purchases to display")
        );
        return;
    }

    const QRectF plot = card.adjusted(72, 18, -20, -38);
    if (plot.width() <= 1 || plot.height() <= 1)
        return;

    double minPrice = m_points.first().price;
    double maxPrice = m_points.first().price;

    for (const auto &point : m_points) {
        minPrice = qMin(minPrice, point.price);
        maxPrice = qMax(maxPrice, point.price);
    }

    if (m_averagePrice > 0.0) {
        minPrice = qMin(minPrice, m_averagePrice);
        maxPrice = qMax(maxPrice, m_averagePrice);
    }

    if (qFuzzyCompare(minPrice + 1.0, maxPrice + 1.0)) {
        const double pad = qMax(100.0, minPrice * 0.05);
        minPrice -= pad;
        maxPrice += pad;
    } else {
        const double pad = (maxPrice - minPrice) * 0.10;
        minPrice = qMax(0.0, minPrice - pad);
        maxPrice += pad;
    }

    // Griglia e scala prezzi.
    painter.setFont(QFont(painter.font().family(), qMax(8, painter.font().pointSize() - 1)));
    for (int i = 0; i <= 4; ++i) {
        const double ratio = static_cast<double>(i) / 4.0;
        const double y = plot.bottom() - ratio * plot.height();
        const double price = minPrice + ratio * (maxPrice - minPrice);

        QColor grid = gridColor;
        grid.setAlpha(AppTheme::isDark() ? 125 : 90);
        painter.setPen(QPen(grid, 1));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        painter.setPen(mutedColor);
        const QString label = AppCurrency::formatMajor(price, m_currency, 0);
        painter.drawText(
            QRectF(card.left() + 6, y - 9, 60, 18),
            Qt::AlignRight | Qt::AlignVCenter,
            label
        );
    }

    const qint64 firstDay = m_points.first().date.toJulianDay();
    const qint64 lastDay = m_points.last().date.toJulianDay();
    const bool sameDay = firstDay == lastDay;

    auto xForIndex = [&](int index) -> double {
        if (m_points.size() == 1)
            return plot.center().x();

        if (sameDay) {
            return plot.left()
                + (static_cast<double>(index) / (m_points.size() - 1))
                * plot.width();
        }

        const qint64 day = m_points[index].date.toJulianDay();
        return plot.left()
            + (static_cast<double>(day - firstDay)
               / static_cast<double>(lastDay - firstDay))
            * plot.width();
    };

    auto yForPrice = [&](double price) -> double {
        return plot.bottom()
            - ((price - minPrice) / (maxPrice - minPrice))
            * plot.height();
    };

    // Linea del prezzo medio.
    if (m_averagePrice > 0.0) {
        const double avgY = yForPrice(m_averagePrice);
        QColor avgColor = lineColor;
        avgColor.setAlpha(150);

        QPen avgPen(avgColor, 1.5, Qt::DashLine);
        painter.setPen(avgPen);
        painter.drawLine(QPointF(plot.left(), avgY), QPointF(plot.right(), avgY));
    }

    // Curva cronologica degli acquisti.
    QPainterPath path;
    for (int i = 0; i < m_points.size(); ++i) {
        const QPointF point(xForIndex(i), yForPrice(m_points[i].price));
        if (i == 0)
            path.moveTo(point);
        else
            path.lineTo(point);
    }

    painter.setPen(QPen(lineColor, 2.2));
    // Traccia solo la curva: il riempimento coprirebbe la griglia.
    painter.setBrush(Qt::NoBrush);
    if (m_points.size() > 1)
        painter.drawPath(path);

    painter.setBrush(lineColor);
    painter.setPen(QPen(backgroundColor, 1.5));
    for (int i = 0; i < m_points.size(); ++i) {
        const QPointF point(xForIndex(i), yForPrice(m_points[i].price));
        painter.drawEllipse(point, 4.0, 4.0);
        m_hitPoints.append(point);
    }

    // La curva può attraversare la linea media: il testo viene quindi
    // disegnato per ultimo su un fondo opaco, così rimane sempre leggibile.
    if (m_averagePrice > 0.0) {
        const double avgY = yForPrice(m_averagePrice);
        const QString averageLabel =
            L("Media ", "Average ")
            + AppCurrency::formatMajor(m_averagePrice, m_currency, 0)
            + "/BTC";

        const QFontMetrics averageFm(painter.font());
        const double labelWidth = averageFm.horizontalAdvance(averageLabel) + 12.0;
        const double labelHeight = averageFm.height() + 6.0;
        const double labelX = plot.right() - labelWidth - 4.0;
        const double labelY = qBound(
            plot.top() + 2.0,
            avgY - labelHeight - 2.0,
            plot.bottom() - labelHeight - 2.0
        );
        const QRectF labelBox(labelX, labelY, labelWidth, labelHeight);

        painter.setPen(Qt::NoPen);
        painter.setBrush(backgroundColor);
        painter.drawRoundedRect(labelBox, 3.0, 3.0);

        painter.setPen(textColor);
        painter.drawText(
            labelBox.adjusted(6.0, 3.0, -6.0, -3.0),
            Qt::AlignCenter,
            averageLabel
        );
    }

    // Indicatore interattivo: linea verticale rossa che segue il mouse.
    // Data e prezzo mostrati sono quelli dell'acquisto reale più vicino
    // alla posizione orizzontale del cursore.
    if (m_hoverActive && m_hoverX >= plot.left() && m_hoverX <= plot.right()) {
        const double hoverX = qBound(plot.left(), m_hoverX, plot.right());

        int nearestIndex = 0;
        double nearestDistance = std::numeric_limits<double>::max();

        for (int i = 0; i < m_points.size(); ++i) {
            const double distance = qAbs(xForIndex(i) - hoverX);
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearestIndex = i;
            }
        }

        const QDate hoveredDate = m_points[nearestIndex].date;
        QVector<int> sameDayIndexes;
        qint64 dailyTotalCents = 0;

        for (int i = 0; i < m_points.size(); ++i) {
            if (m_points[i].date == hoveredDate) {
                sameDayIndexes.append(i);
                dailyTotalCents += m_points[i].amountCents;
            }
        }

        QColor hoverColor = AppTheme::isDark() ? QColor("#ff7272") : QColor("#bf2525");
        hoverColor.setAlpha(210);

        painter.setPen(QPen(hoverColor, 1.2));
        painter.drawLine(
            QPointF(hoverX, plot.top()),
            QPointF(hoverX, plot.bottom())
        );

        painter.setBrush(hoverColor);
        painter.setPen(QPen(backgroundColor, 2.0));
        for (const int index : sameDayIndexes) {
            const QPointF point(
                xForIndex(index),
                yForPrice(m_points[index].price)
            );
            painter.drawEllipse(point, 6.0, 6.0);
        }

        QStringList infoLines;
        if (sameDayIndexes.size() == 1) {
            const int index = sameDayIndexes.first();
            infoLines.append(
                AppFormatting::date(hoveredDate)
                + "   "
                + AppCurrency::formatMoney(m_points[index].amountCents, m_currency)
                + "   "
                + formatPurchasePrice(m_points[index].price, m_currency)
                + "/BTC"
            );
        } else {
            infoLines.append(AppFormatting::date(hoveredDate));

            for (const int index : sameDayIndexes) {
                infoLines.append(
                    AppCurrency::formatMoney(m_points[index].amountCents, m_currency)
                    + "  —  "
                    + formatPurchasePrice(m_points[index].price, m_currency)
                    + "/BTC"
                );
            }

            infoLines.append(
                L("Totale giorno: ", "Daily total: ")
                + AppCurrency::formatMoney(dailyTotalCents, m_currency)
            );
        }

        const QFontMetrics fm(painter.font());
        int textWidth = 0;
        for (const QString &line : infoLines)
            textWidth = qMax(textWidth, fm.horizontalAdvance(line));

        const int boxWidth = textWidth + 18;
        const int lineHeight = fm.lineSpacing();
        const int boxHeight = infoLines.size() * lineHeight + 12;

        double boxX = hoverX + 10;
        if (boxX + boxWidth > plot.right())
            boxX = hoverX - boxWidth - 10;

        boxX = qBound(plot.left(), boxX, plot.right() - boxWidth);
        const double boxY = plot.top() + 8;

        QRectF infoBox(boxX, boxY, boxWidth, boxHeight);

        painter.setPen(QPen(gridColor, 1));
        painter.setBrush(palette().color(QPalette::ToolTipBase));
        painter.drawRoundedRect(infoBox, 5, 5);

        painter.setPen(palette().color(QPalette::ToolTipText));
        const QRectF textBox = infoBox.adjusted(9, 6, -9, -6);
        for (int i = 0; i < infoLines.size(); ++i) {
            painter.drawText(
                QRectF(
                    textBox.left(),
                    textBox.top() + i * lineHeight,
                    textBox.width(),
                    lineHeight
                ),
                i == 0 ? Qt::AlignCenter : Qt::AlignLeft,
                infoLines[i]
            );
        }
    }

    // Date: prima, centrale (se utile), ultima.
    painter.setPen(mutedColor);
    const QString firstLabel = AppFormatting::date(m_points.first().date, true);
    const QString lastLabel = AppFormatting::date(m_points.last().date, true);

    painter.drawText(
        QRectF(plot.left(), plot.bottom() + 8, 90, 20),
        Qt::AlignLeft | Qt::AlignVCenter,
        firstLabel
    );

    if (m_points.size() >= 3) {
        const int middle = m_points.size() / 2;
        painter.drawText(
            QRectF(plot.center().x() - 50, plot.bottom() + 8, 100, 20),
            Qt::AlignCenter,
            AppFormatting::date(m_points[middle].date, true)
        );
    }

    if (m_points.size() > 1) {
        painter.drawText(
            QRectF(plot.right() - 90, plot.bottom() + 8, 90, 20),
            Qt::AlignRight | Qt::AlignVCenter,
            lastLabel
        );
    }
}

void PurchasePriceChart::mouseMoveEvent(QMouseEvent *event) {
    const QRectF card = rect().adjusted(1, 1, -1, -1);
    const QRectF plot = card.adjusted(72, 18, -20, -38);

    m_hoverX = event->position().x();
    m_hoverActive =
        !m_points.isEmpty()
        && event->position().y() >= plot.top()
        && event->position().y() <= plot.bottom()
        && m_hoverX >= plot.left()
        && m_hoverX <= plot.right();

    setCursor(nearestPoint(event->position()) >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
    QWidget::mouseMoveEvent(event);
}

void PurchasePriceChart::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || !purchaseClicked) {
        QWidget::mousePressEvent(event);
        return;
    }
    const int nearest = nearestPoint(event->position());
    if (nearest < 0) return;
    QVector<int> candidates;
    for (int i = 0; i < m_hitPoints.size(); ++i) {
        if (QLineF(m_hitPoints[i], m_hitPoints[nearest]).length() <= 2.0)
            candidates.append(i);
    }
    if (candidates.size() == 1) {
        purchaseClicked(m_points[nearest].purchaseId);
    } else {
        QMenu menu(this);
        menu.setObjectName("overlappingPurchases");
        for (int index : candidates) {
            const auto &p = m_points[index];
            auto *action = menu.addAction(QStringLiteral("%1 · %2 · %3 · %4 sats · #%5")
                .arg(AppFormatting::date(p.date), p.site,
                     AppCurrency::formatMoney(p.amountCents, m_currency),
                     AppFormatting::integer(p.sats), AppFormatting::integer(p.purchaseId, false)));
            action->setData(p.purchaseId);
        }
        if (auto *action = menu.exec(event->globalPosition().toPoint()))
            purchaseClicked(action->data().toLongLong());
    }
    event->accept();
}

void PurchasePriceChart::leaveEvent(QEvent *event) {
    unsetCursor();
    m_hoverActive = false;
    update();
    QWidget::leaveEvent(event);
}

int PurchasePriceChart::nearestPoint(const QPointF &position) const {
    int index = -1;
    double distance = 12.0;
    for (int i = 0; i < m_hitPoints.size(); ++i) {
        const double current = QLineF(m_hitPoints[i], position).length();
        if (current <= distance) { distance = current; index = i; }
    }
    return index;
}
