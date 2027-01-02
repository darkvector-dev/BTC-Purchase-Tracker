#include "archiveviews.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QProgressDialog>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString L(const char *it, const char *en) { return AppLanguage::text(it, en); }
QStringList fileChoices() {
    return {L("Tutti", "All"), L("Con allegati", "With attachments"), L("Senza allegati", "No attachments"),
            L("Con screenshot", "With screenshot"), L("Con JSON", "With JSON"), "Screenshot + JSON"};
}
QStringList idChoices() {
    return {L("Tutti", "All"), L("Con TX / ID", "With TX / ID"), L("Con Payment Hash", "With Payment Hash"),
            L("Senza identificativi", "No identifiers"), "TX / ID + Payment Hash"};
}
void label(QVBoxLayout *layout, const QString &text) {
    auto *item = new QLabel;
    item->setTextFormat(Qt::PlainText);
    item->setText(text);
    item->setWordWrap(true);
    layout->addWidget(item);
}
void closeButton(QDialog &box, QVBoxLayout *layout) {
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &box);
    buttons->button(QDialogButtonBox::Close)->setText(L("Chiudi", "Close"));
    QObject::connect(buttons, &QDialogButtonBox::rejected, &box, &QDialog::reject);
    layout->addWidget(buttons);
}
}

namespace ArchiveViews {
using ArchiveAnalysis::Filters;
QString describe(const Filters &f) {
    QStringList parts;
    if (f.files != Filters::Files::All) parts << fileChoices().at(int(f.files));
    if (f.ids != Filters::Ids::All) parts << idChoices().at(int(f.ids));
    if (f.from.isValid()) parts << L("Dal ", "From ") + AppFormatting::date(f.from);
    if (f.to.isValid()) parts << L("Al ", "Through ") + AppFormatting::date(f.to);
    return parts.join(" · ");
}

bool editFilters(QWidget *parent, Filters &current) {
    QDialog box(parent);
    box.setWindowTitle(L("Filtri avanzati", "Advanced filters"));
    box.setObjectName("advancedFilters");
    box.setMinimumWidth(420);
    auto *layout = new QVBoxLayout(&box);
    label(layout, L("I filtri si combinano con l’anno e la ricerca. Le date sono incluse.",
                    "Filters apply together with year and search. Both dates are inclusive."));
    auto *form = new QFormLayout;
    layout->addLayout(form);
    auto *files = new QComboBox;
    files->setObjectName("attachmentFilter");
    files->addItems(fileChoices());
    files->setCurrentIndex(int(current.files));
    form->addRow(L("Allegati", "Attachments"), files);
    auto *ids = new QComboBox;
    ids->setObjectName("identifierFilter");
    ids->addItems(idChoices());
    ids->setCurrentIndex(int(current.ids));
    form->addRow(L("Identificativi", "Identifiers"), ids);
    const auto dateField = [&](const QString &title, const QDate &value, const QString &id) {
        auto *check = new QCheckBox(title);
        check->setObjectName(id + "Enabled");
        auto *date = new QDateEdit(value.isValid() ? value : QDate::currentDate());
        date->setCalendarPopup(true);
        date->setObjectName(id);
        date->setDisplayFormat(AppFormatting::datePattern());
        date->setDateRange(QDate(2009, 1, 3), QDate::currentDate());
        check->setChecked(value.isValid());
        date->setEnabled(check->isChecked());
        QObject::connect(check, &QCheckBox::toggled, date, &QWidget::setEnabled);
        form->addRow(check, date);
        return date;
    };
    auto *from = dateField(L("Dal", "From"), current.from, "filterFrom");
    auto *to = dateField(L("Al", "Through"), current.to, "filterTo");
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Reset);
    buttons->button(QDialogButtonBox::Ok)->setText(L("Applica", "Apply"));
    buttons->button(QDialogButtonBox::Cancel)->setText(L("Annulla", "Cancel"));
    buttons->button(QDialogButtonBox::Reset)->setText(L("Azzera", "Clear"));
    QObject::connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, &box, [&] {
        files->setCurrentIndex(0);
        ids->setCurrentIndex(0);
        for (auto *check : box.findChildren<QCheckBox *>()) check->setChecked(false);
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &box, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &box, [&] {
        Filters f;
        f.files = Filters::Files(files->currentIndex());
        f.ids = Filters::Ids(ids->currentIndex());
        if (from->isEnabled()) f.from = from->date();
        if (to->isEnabled()) f.to = to->date();
        if (f.from.isValid() && f.to.isValid() && f.from > f.to) {
            QMessageBox::warning(&box, box.windowTitle(),
                L("La data iniziale supera quella finale.", "Start date is after end date."));
            return;
        }
        current = f;
        box.accept();
    });
    layout->addWidget(buttons);
    return box.exec() == QDialog::Accepted;
}

void showPlatforms(QWidget *parent, const QVector<Purchase> &rows, AppCurrency::Currency currency,
                   const QString &context) {
    QDialog box(parent);
    box.setObjectName("platformSummary");
    box.setWindowTitle(L("Riepilogo per piattaforma", "Platform summary"));
    box.resize(900, 450);
    auto *layout = new QVBoxLayout(&box);
    label(layout, context);
    const auto totals = ArchiveAnalysis::breakdown(rows);
    if (totals.overflow) {
        label(layout, L("Valori non validi o fuori intervallo.", "Invalid values or totals out of range."));
    } else if (totals.sites.isEmpty()) {
        label(layout, L("Nessun acquisto per i filtri selezionati.", "No matching purchases."));
    } else {
        const auto caption = rows.size() == 1
            ? L("%1 acquisto   ·   %2   ·   %3 sats", "%1 purchase   ·   %2   ·   %3 sats")
            : L("%1 acquisti   ·   %2   ·   %3 sats", "%1 purchases   ·   %2   ·   %3 sats");
        label(layout, caption
              .arg(rows.size()).arg(AppCurrency::formatMoney(totals.cents, currency), AppFormatting::integer(totals.sats)));
        auto *table = new QTableWidget(totals.sites.size(), 6, &box);
        table->setObjectName("platformTable");
        table->setHorizontalHeaderLabels({L("Piattaforma", "Platform"), L("Acquisti", "Purchases"),
            AppCurrency::code(currency), "Satoshi", L("Media/BTC", "Avg/BTC"), L("Quota spesa", "Spend share")});
        table->verticalHeader()->hide();
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setAlternatingRowColors(true);
        table->horizontalHeader()->setStretchLastSection(true);
        for (int i = 0; i < totals.sites.size(); ++i) {
            const auto &p = totals.sites.at(i);
            const auto price = double(p.cents) * 1000000.0 / p.sats;
            const QStringList values{p.name, AppFormatting::integer(p.count), AppCurrency::formatMoney(p.cents, currency),
                AppFormatting::integer(p.sats), AppCurrency::formatMajor(price, currency)};
            for (int j = 0; j < values.size(); ++j) {
                auto *cell = new QTableWidgetItem(values.at(j));
                if (j) cell->setTextAlignment(Qt::AlignCenter);
                table->setItem(i, j, cell);
            }
            const auto percent = 100.0 * p.cents / totals.cents;
            auto *bar = new QProgressBar;
            bar->setRange(0, 10000);
            bar->setValue(qRound(100 * percent));
            bar->setFormat(AppFormatting::decimal(percent, 2) + "%");
            bar->setAlignment(Qt::AlignCenter);
            table->setCellWidget(i, 5, bar);
        }
        table->resizeColumnsToContents();
        table->setColumnWidth(0, qBound(135, table->columnWidth(0), 285));
        table->setColumnWidth(5, 145);
        layout->addWidget(table, 1);
    }
    closeButton(box, layout);
    box.exec();
}

void showIntegrity(QWidget *parent, const Database &db) {
    QProgressDialog progress(L("Controllo archivio e allegati…", "Checking archive and attachments…"),
                             L("Annulla", "Cancel"), 0, 0, parent);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(350);
    const auto report = ArchiveAnalysis::check(db, [&](int done, int total) {
        if (progress.maximum() != total) progress.setMaximum(total);
        progress.setValue(done);
        return !progress.wasCanceled();
    });
    progress.close();
    if (report.cancelled) return;
    QDialog box(parent);
    box.setObjectName("integrityReport");
    box.setWindowTitle(L("Verifica integrità", "Archive integrity"));
    box.setMinimumWidth(460);
    auto *layout = new QVBoxLayout(&box);
    label(layout, report.sqliteOk ? "SQLite · OK" : L("Verifica SQLite fallita.", "SQLite check failed."));
    if (!report.complete) label(layout, L("Controllo incompleto.", "Check incomplete."));
    else {
        auto *form = new QFormLayout;
        layout->addLayout(form);
        const auto count = [form](const QString &caption, int value) {
            form->addRow(caption, new QLabel(AppFormatting::integer(value)));
        };
        count(L("Acquisti", "Purchases"), report.purchases);
        count("Screenshot", report.images);
        count("JSON", report.documents);
        count(L("Allegati mancanti", "Missing attachments"), report.missing);
        count(L("Allegati modificati o non validi", "Changed or invalid attachments"), report.damaged);
        count(L("File non collegati a questo archivio", "Files unlinked from this archive"), report.unlinked);
        count(L("Identificativi ripetuti", "Repeated identifiers"), report.repeatedIds);
    }
    if (!report.details.isEmpty()) {
        auto *list = new QPlainTextEdit;
        list->setReadOnly(true);
        list->setPlainText(report.details.join('\n'));
        layout->addWidget(list);
    }
    label(layout, L("Verifica in sola lettura su tutto l’archivio. I file non collegati potrebbero appartenere ad altri archivi.",
                    "Read-only check of the entire archive. Unlinked files may belong to other archives."));
    closeButton(box, layout);
    box.exec();
}
}
