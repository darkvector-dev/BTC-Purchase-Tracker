#include "purchasedialog.h"

#include <QApplication>
#include <QDateEdit>
#include <QFileDialog>
#include <QTemporaryDir>
#include <QPushButton>
#include <QImage>
#include <QLineEdit>
#include <QMessageBox>
#include <QTextStream>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    int failures = 0;
    const QDate today = QDate::currentDate();
    for (const QDate &date : {QDate(2009, 1, 2), QDate(2009, 1, 3), today, today.addDays(1)}) {
        Purchase initial;
        initial.date = date;
        initial.site = QStringLiteral("Test Exchange");
        initial.euroCents = 12345;
        initial.sats = 100000;
        initial.txid = QStringLiteral("test-date");
        PurchaseDialog dialog(nullptr, AppCurrency::Currency::Euro, &initial);
        const bool allowed = date >= QDate(2009, 1, 3) && date <= today;
        bool warned = false;
        // Close the real modal warning so the validation slot can return.
        QTimer closer;
        QObject::connect(&closer, &QTimer::timeout, &dialog, [&] {
            for (QWidget *widget : QApplication::topLevelWidgets()) {
                if (auto *message = qobject_cast<QMessageBox *>(widget)) {
                    warned = true;
                    message->accept();
                }
            }
        });
        closer.start(10);
        auto *editor = dialog.findChild<QDateEdit *>();
        if (!editor || editor->date() != date) {
            QTextStream(stderr) << "FAIL: existing date was silently changed\n";
            ++failures;
        }
        const bool invoked = QMetaObject::invokeMethod(&dialog, "validateAndAccept", Qt::DirectConnection);
        closer.stop();
        if (!invoked || (dialog.result() == QDialog::Accepted) != allowed || warned == allowed) {
            QTextStream(stderr) << "FAIL: manual date validation for " << date.toString(Qt::ISODate) << '\n';
            ++failures;
        }
        if (dialog.purchase().date != date) {
            QTextStream(stderr) << "FAIL: validation changed the stored date\n";
            ++failures;
        }
    }
    QTemporaryDir root;
    const auto json = root.filePath("order.json");
    const auto png = root.filePath("order.png");
    QFile file(json);
    if (!file.open(QIODevice::WriteOnly) || file.write("{}") != 2) return 1;
    file.close();
    QImage image(20, 20, QImage::Format_RGB32);
    image.fill(Qt::green);
    if (!image.save(png)) return 1;
    Purchase initial;
    initial.date = today;
    initial.euroCents = 100;
    initial.sats = 10;
    initial.site = "Example";
    const auto select = [](PurchaseDialog &dialog, const char *name, const QString &path) {
        QTimer::singleShot(10, &dialog, [path] {
            auto *picker = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
            if (!picker) return;
            picker->selectFile(path);
            if (auto *edit = picker->findChild<QLineEdit *>("fileNameEdit")) edit->setText(path);
            QMetaObject::invokeMethod(picker, "accept", Qt::DirectConnection);
        });
        dialog.findChild<QPushButton *>(name)->click();
    };
    Database db;
    if (!db.open(root.filePath("btc-purchase-tracker.sqlite"))) return 1;
    for (bool cancel : {true, false}) {
        PurchaseDialog dialog(nullptr, AppCurrency::Currency::Euro, &initial, db.filePath());
        dialog.show();
        select(dialog, "selectScreenshot", png);
        select(dialog, "selectJSON", json);
        if (!dialog.findChild<QPushButton *>("viewJSON")->isEnabled()
            || !dialog.findChild<QPushButton *>("viewScreenshot")->isEnabled()) ++failures;
        if (cancel) {
            dialog.reject();
            if (QDir(root.filePath("Allegati")).exists() || !db.purchases().isEmpty()) ++failures;
            continue;
        }
        auto *hash = dialog.findChild<QLineEdit *>("purchasePaymentHash");
        hash->setText("bad-hash");
        QTimer::singleShot(10, [] {
            if (auto *warning = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) warning->accept();
        });
        QMetaObject::invokeMethod(&dialog, "validateAndAccept", Qt::DirectConnection);
        if (dialog.result() == QDialog::Accepted) ++failures;
        hash->setText(" " + QString(64, 'D') + " ");
        QMetaObject::invokeMethod(&dialog, "validateAndAccept", Qt::DirectConnection);
        if (dialog.result() != QDialog::Accepted || !db.addPurchase(dialog.purchase())) return 1;
        const auto saved = db.purchases().first();
        if (saved.paymentHash != QString(64, 'd') || saved.transactionJson.isEmpty() || saved.screenshot.isEmpty()) ++failures;
        PurchaseDialog edit(nullptr, AppCurrency::Currency::Euro, &saved, db.filePath());
        edit.findChild<QPushButton *>("removeJSON")->click();
        QMetaObject::invokeMethod(&edit, "validateAndAccept", Qt::DirectConnection);
        if (edit.result() != QDialog::Accepted || !db.updatePurchase(edit.purchase())) return 1;
        const auto updated = db.purchases().first();
        if (!updated.transactionJson.isEmpty() || updated.screenshot != saved.screenshot
            || updated.paymentHash != saved.paymentHash) ++failures;
    }
    if (!failures) QTextStream(stdout) << "Purchase dialog tests passed.\n";
    return failures ? 1 : 0;
}
