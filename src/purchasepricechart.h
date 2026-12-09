#pragma once

#include "currency.h"

#include <QDate>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

class QEvent;
class QMouseEvent;
class QPaintEvent;

struct PurchaseChartPoint {
    QDate date;
    double price{};
    qint64 amountCents{};
    qint64 purchaseId{-1};
    QString site;
    qint64 sats{};
};

class PurchasePriceChart : public QWidget {
public:
    explicit PurchasePriceChart(QWidget *parent = nullptr);

    void setData(QVector<PurchaseChartPoint> points, double averagePrice);
    void setCurrency(AppCurrency::Currency currency);

    std::function<void(qint64)> purchaseClicked;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int nearestPoint(const QPointF &position) const;

    QVector<QPointF> m_hitPoints;
    QVector<PurchaseChartPoint> m_points;
    double m_averagePrice{};
    AppCurrency::Currency m_currency{AppCurrency::Currency::Euro};
    double m_hoverX{};
    bool m_hoverActive{false};
};
