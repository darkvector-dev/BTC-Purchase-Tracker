#include "purchasedialog.h"
#include "importers/jsonimporter.h"
#include "formatting.h"
#include <QCheckBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QString L(const char *it, const char *en) { return AppLanguage::text(it, en); }
}

// Review operates on the editor only. Declining a selection never changes it.
bool PurchaseDialog::reviewJson(const QByteArray &bytes, bool selecting) {
    using JsonImporter::Status;
    const auto p = JsonImporter::inspect(bytes, m_currency);

    QDialog box(this);
    box.setObjectName("importPreview");
    box.setWindowTitle(p.status == Status::Unknown ? "JSON" : L("RoboSats · Anteprima", "RoboSats · Preview"));
    box.setMinimumWidth(520);
    auto *layout = new QVBoxLayout(&box);
    auto hint = [&](const QString &text) {
        auto *label = new QLabel(&box);
        label->setTextFormat(Qt::PlainText);
        label->setText(text);
        label->setWordWrap(true);
        layout->addWidget(label);
    };
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &box);
    buttons->button(QDialogButtonBox::Cancel)->setText(L("Annulla", "Cancel"));
    connect(buttons, &QDialogButtonBox::rejected, &box, &QDialog::reject);
    if (selecting) {
        auto *attach = buttons->addButton(L("Allega soltanto", "Attach only"), QDialogButtonBox::ActionRole);
        attach->setObjectName("attachOnly");
        connect(attach, &QPushButton::clicked, &box, [&box] { box.done(2); });
    }
    if (p.status != Status::Purchase) {
        if (p.status == Status::Sale)
            hint(L("Questo riepilogo riguarda una vendita.", "This summary describes a sale."));
        else if (p.status == Status::CurrencyMismatch)
            hint(L("Valuta assente o diversa da %1. Nessuna conversione.",
                   "Currency is missing or differs from %1. No conversion.").arg(AppCurrency::code(m_currency)));
        else if (p.status == Status::Pending)
            hint(L("Il pagamento risulta in corso o lo stato è incerto.", "Payment is pending or status is unclear."));
        else
            hint(L("Formato sconosciuto o dati incoerenti.", "Unknown format or inconsistent values."));
        hint(L("I campi resteranno invariati.", "The purchase fields will stay unchanged."));
        layout->addWidget(buttons);
        return box.exec() == 2;
    }
    hint(L("Seleziona i dati da usare. I campi già compilati sono deselezionati.",
           "Choose which values to use. Existing entries are unchecked."));
    auto *grid = new QGridLayout;
    layout->addLayout(grid);
    int row = 0;
    QList<QCheckBox *> choices;
    const auto field = [&](const QString &name, const QString &value, bool empty, const char *id) {
        auto *check = new QCheckBox(name, &box);
        check->setObjectName(id);
        check->setChecked(empty && !value.isEmpty());
        check->setEnabled(!value.isEmpty());
        auto *label = new QLabel(&box);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        label->setText(value.isEmpty() ? L("Non disponibile", "Unavailable") : value);
        grid->addWidget(check, row, 0);
        grid->addWidget(label, row++, 1);
        choices << check;
        return check;
    };
    grid->setColumnStretch(1, 1);
    auto *site = field(L("Piattaforma", "Platform"), p.site, m_site->text().isEmpty(), "useSite");
    auto *date = field(L("Data contratto (locale)", "Contract date (local)"),
        AppFormatting::date(p.contractDate), !m_dateEdited, "useDate");
    auto *amount = field(L("Spesa", "Spent"), p.cents ? AppCurrency::formatMoney(p.cents, m_currency) : QString(),
                         m_amount->text().isEmpty(), "useAmount");
    auto *sats = field(L("Satoshi ricevuti", "Satoshi received"),
        p.sats ? AppFormatting::integer(p.sats) + " sats" : QString(),
        m_sats->text().isEmpty() && m_btc->text().isEmpty(), "useSats");
    auto *hash = field("Payment Hash", p.paymentHash, m_paymentHash->text().isEmpty(), "useHash");
    auto *tx = field("TX / ID", p.txid, m_txid->text().isEmpty(), "useTx");
    QString notes = L("Ordine RoboSats #", "RoboSats order #") + p.order;
    if (!p.coordinator.isEmpty()) notes += " · " + p.coordinator;
    auto *note = field(L("Aggiungi alle note", "Append to notes"), notes, m_notes->toPlainText().isEmpty(), "useNotes");
    hint(L("La data indica quando è stato fissato il prezzo. Verifica data e importi. "
           "Il JSON integrale può contenere dati riservati e, se allegato, sarà salvato senza cifratura.",
           "The date is when the price was locked. Check the date and amounts. "
           "The original JSON may contain sensitive data and is stored unencrypted if attached."));
    auto *keep = new QCheckBox(L("Allega anche il JSON originale", "Also attach the original JSON"), &box);
    keep->setChecked(true);
    keep->setObjectName("keepJSON");
    if (selecting) layout->addWidget(keep);
    else keep->hide();
    auto *paid = new QCheckBox(L("Confermo di aver ricevuto i bitcoin", "I confirm I received the bitcoin"), &box);
    paid->setObjectName("receiptConfirmed");
    layout->addWidget(paid);
    auto *apply = buttons->addButton(L("Compila", "Fill fields"), QDialogButtonBox::AcceptRole);
    apply->setObjectName("applyProposal");
    apply->setEnabled(false);
    const auto update = [=] {
        bool any = false;
        for (auto *check : choices) any |= check->isChecked();
        apply->setEnabled(paid->isChecked() && any);
    };
    for (auto *check : choices) connect(check, &QCheckBox::toggled, &box, update);
    connect(paid, &QCheckBox::toggled, &box, update);
    connect(apply, &QPushButton::clicked, &box, &QDialog::accept);
    layout->addWidget(buttons);
    const int result = box.exec();
    if (result != QDialog::Accepted || !apply->isEnabled()) return result == 2;
    if (site->isChecked()) m_site->setText(p.site);
    if (date->isChecked()) { m_date->setDate(p.contractDate); m_dateEdited = true; }
    if (amount->isChecked()) m_amount->setText(AppFormatting::amount(p.cents));
    if (sats->isChecked()) {
        m_sats->setText(QString::number(p.sats));
        m_btc->setText(AppFormatting::btc(p.sats, false));
    }
    if (hash->isChecked()) m_paymentHash->setText(p.paymentHash);
    if (tx->isChecked()) m_txid->setText(p.txid);
    if (note->isChecked() && !m_notes->toPlainText().split('\n').contains(notes)) m_notes->appendPlainText(notes);
    // The caller only needs to know whether to stage the file as an attachment.
    return selecting && keep->isChecked();
}
