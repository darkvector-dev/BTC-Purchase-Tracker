#pragma once

#include "currency.h"
#include "database.h"
#include <QDialog>

class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QLabel;

class PurchaseDialog : public QDialog {
    Q_OBJECT
public:
    explicit PurchaseDialog(
        QWidget *parent,
        AppCurrency::Currency currency,
        const Purchase *initial = nullptr,
        const QString &databasePath = {}
    );
    static void viewAttachment(QWidget *parent, const QString &databasePath,
                               const QString &reference, const QString &source = {});
    Purchase purchase() const { return m_purchase; }

private slots:
    void syncFromBtc();
    void syncFromSats();
    void validateAndAccept();

private:
    QDateEdit *m_date{};
    QLineEdit *m_site{};
    QLineEdit *m_amount{};
    QLineEdit *m_btc{};
    QLineEdit *m_sats{};
    QLineEdit *m_txid{};
    QPlainTextEdit *m_notes{};
    QLineEdit *m_paymentHash{};
    AppCurrency::Currency m_currency{AppCurrency::Currency::Euro};
    Purchase m_purchase;
};
