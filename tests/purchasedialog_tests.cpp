#include <QKeyEvent>
#include "attachments.h"
#include <QCheckBox>
#include <QClipboard>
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
    const auto example = QFileInfo(QString::fromUtf8(__FILE__)).absoluteDir().filePath("fixtures/order1001-summary.json");
    for (int mode = 0; mode < 5; ++mode) {
        PurchaseDialog dialog(nullptr, AppCurrency::Currency::Euro, nullptr, db.filePath(), {"Example", "RoboSats"});
        dialog.show();
        auto *site = dialog.findChild<QLineEdit *>("purchaseSite");
        auto *sats = dialog.findChild<QLineEdit *>("purchaseSats");
        auto *view = dialog.findChild<QPushButton *>("viewJSON");
        auto *amount = dialog.findChild<QLineEdit *>("purchaseAmount");
        if (!site->completer()) ++failures;
        if (mode == 3) {
            select(dialog, "selectJSON", example);
            if (!site->text().isEmpty() || !sats->text().isEmpty() || !view->isEnabled()) ++failures;
            amount->setText("17");
        }
        bool preview = false;
        QTimer watcher;
        QObject::connect(&watcher, &QTimer::timeout, &dialog, [&] {
            auto *box = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!box || box->objectName() != "importPreview") return;
            preview = true;
            auto *apply = box->findChild<QPushButton *>("applyProposal");
            if (!apply || apply->isEnabled()) { ++failures; box->reject(); return; }
            if (mode == 0) { box->reject(); return; }
            if (mode == 1) { box->findChild<QPushButton *>("attachOnly")->click(); return; }
            if (mode == 2) box->findChild<QCheckBox *>("keepJSON")->setChecked(false);
            if (box->findChild<QCheckBox *>("useAmount")->isChecked() == (mode == 3)) ++failures;
            box->findChild<QCheckBox *>("receiptConfirmed")->click();
            if (!apply->isEnabled()) { ++failures; box->reject(); return; }
            apply->click();
        });
        watcher.start(5);
        if (mode == 3) dialog.findChild<QPushButton *>("fillJSON")->click();
        else select(dialog, "fillJSON", example);
        watcher.stop();
        if (!preview || view->isEnabled() != (mode != 0 && mode != 2)) ++failures;
        if (mode < 2) {
            if (!site->text().isEmpty() || !sats->text().isEmpty()) ++failures;
            dialog.reject();
            continue;
        }
        if (site->text() != "RoboSats" || sats->text() != "159320") return 1;
        QApplication::clipboard()->setImage(image);
        if (mode == 2) {
            dialog.activateWindow();
            QApplication::processEvents();
            QKeyEvent paste(QEvent::KeyPress, Qt::Key_V, Qt::ControlModifier);
            QApplication::sendEvent(site, &paste);
        } else dialog.findChild<QPushButton *>("pasteScreenshot")->click();
        if (!dialog.findChild<QPushButton *>("viewScreenshot")->isEnabled()) ++failures;
        QMetaObject::invokeMethod(&dialog, "validateAndAccept", Qt::DirectConnection);
        auto purchase = dialog.purchase();
        if (dialog.result() != QDialog::Accepted || purchase.euroCents != (mode == 3 ? 1700 : 5000)
            || purchase.sats != 159320 || purchase.pastedPng.isEmpty() || !purchase.txid.isEmpty()
            || purchase.paymentHash != QString(64, 'a') || purchase.notes.contains(QString(64, 'b'))
            || purchase.jsonSource.isEmpty() != (mode == 2)) ++failures;
        if (mode == 4) {
            if (!db.addPurchase(purchase)) return 1;
            const auto rows = db.purchases();
            bool found = false;
            for (const auto &row : rows)
                if (row.sats == 159320 && Attachments::verify(db.filePath(),row.transactionJson,nullptr)
                    && Attachments::verify(db.filePath(),row.screenshot,nullptr)) found = true;
            if (!found) ++failures;
        }
    }
    if (!failures) QTextStream(stdout) << "Purchase dialog tests passed.\n";
    return failures ? 1 : 0;
}
