#include "purchasedialog.h"
#include "csvutils.h"
#include "language.h"
#include "formatting.h"
#include "inputnumbers.h"

#include <QDateEdit>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QString L(const char *italian, const char *english) {
    return AppLanguage::text(italian, english);
}
}

PurchaseDialog::PurchaseDialog(
    QWidget *parent,
    AppCurrency::Currency currency,
    const Purchase *initial
) : QDialog(parent), m_currency(currency) {
    setWindowTitle(initial
        ? L("Modifica acquisto", "Edit purchase")
        : L("Nuovo acquisto", "New purchase"));
    setMinimumWidth(520);

    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat(AppFormatting::datePattern());
    m_date->setToolTip(L(
        "Date ammesse: dal 3 gennaio 2009 (blocco genesi di Bitcoin) a oggi, inclusi.",
        "Allowed dates: from 3 January 2009 (Bitcoin's genesis block) through today, inclusive."
    ));
    m_site = new QLineEdit(this); m_site->setObjectName("purchaseSite");
    m_amount = new QLineEdit(this); m_amount->setObjectName("purchaseAmount");
    m_amount->setPlaceholderText(
        L("es. ", "e.g. ") + AppFormatting::amount(25000)
    );
    m_amount->setToolTip(L("Usa la virgola per i decimali (es. 25,50) e il punto per le migliaia (es. 1.234,56).",
        "Use a decimal point (e.g. 25.50) and commas for thousands (e.g. 1,234.56)."));
    m_btc = new QLineEdit(this); m_btc->setObjectName("purchaseBtc");
    m_btc->setPlaceholderText(L("es. 0,00234567", "e.g. 0.00234567"));
    m_sats = new QLineEdit(this); m_sats->setObjectName("purchaseSats");
    m_sats->setPlaceholderText(L("es. 78489,696901", "e.g. 78489.696901"));
    m_txid = new QLineEdit(this);
    m_notes = new QPlainTextEdit(this);
    m_notes->setObjectName("purchaseNotes");
    m_notes->setPlaceholderText(L(
        "ID ordine, coordinatore, metodo di pagamento, altri dettagli…",
        "Order ID, coordinator, payment method, other details…"));
    m_notes->setMaximumHeight(110);
    m_screenshotLabel = new QLabel(this);
    m_screenshotLabel->setWordWrap(true);

    if (initial) {
        m_purchase = *initial;
        m_date->setDate(initial->date);
        m_site->setText(initial->site);
        m_amount->setText(AppFormatting::amount(initial->euroCents));
        m_btc->setText(AppFormatting::btc(initial->sats, false));
        m_sats->setText(QString::number(initial->sats));
        m_txid->setText(initial->txid);
        m_notes->setPlainText(initial->notes);
    }

    auto *form = new QFormLayout;
    form->addRow(L("Data", "Date"), m_date);
    form->addRow(L("Sito / exchange", "Site / exchange"), m_site);
    form->addRow(
        m_currency == AppCurrency::Currency::UsDollar
            ? L("Dollari spesi (USD)", "US dollars spent")
            : L("Euro spesi", "Euro spent"),
        m_amount
    );
    form->addRow("BTC", m_btc);
    form->addRow("Satoshi", m_sats);
    form->addRow(L("TX / ID transazione", "TX / Transaction ID"), m_txid);
    form->addRow(L("Note", "Notes"), m_notes);
    auto *screenshotButtons = new QHBoxLayout;
    auto *attach = new QPushButton(L("Aggiungi screenshot…", "Add screenshot…"), this);
    auto *remove = new QPushButton(L("Rimuovi associazione", "Remove association"), this);
    remove->setToolTip(L(
        "La copia già salvata nella cartella Allegati viene conservata.",
        "The copy already saved in the Allegati folder is kept."));
    screenshotButtons->addWidget(attach);
    screenshotButtons->addWidget(remove);
    form->addRow(L("Screenshot", "Screenshot"), m_screenshotLabel);
    form->addRow(screenshotButtons);
    const auto updateScreenshot = [this, remove] {
        const QString selected = m_purchase.screenshotSource.isEmpty()
            ? m_purchase.screenshot : m_purchase.screenshotSource;
        QString label = L("Nessuno screenshot", "No screenshot");
        if (!selected.isEmpty()) {
            label = m_purchase.screenshotSource.isEmpty()
                ? L("Screenshot salvato", "Saved screenshot")
                : m_screenshotLabel->fontMetrics().elidedText(QFileInfo(selected).fileName(),
                    Qt::ElideMiddle, 300);
        }
        m_screenshotLabel->setText(label);
        m_screenshotLabel->setToolTip(selected);
        remove->setEnabled(!selected.isEmpty());
    };
    updateScreenshot();
    connect(attach, &QPushButton::clicked, this, [this, updateScreenshot] {
        const QString source = QFileDialog::getOpenFileName(this,
            L("Scegli screenshot", "Choose screenshot"), QString(),
            L("Immagini (*.png *.jpg *.jpeg *.bmp)", "Images (*.png *.jpg *.jpeg *.bmp)"));
        if (source.isEmpty()) return;
        QImageReader reader(source);
        if (!reader.canRead()) {
            QMessageBox::warning(this, L("Screenshot non valido", "Invalid screenshot"),
                L("Il file non è un'immagine leggibile.", "The file is not a readable image."));
            return;
        }
        m_purchase.screenshotSource = source;
        updateScreenshot();
    });
    connect(remove, &QPushButton::clicked, this, [this, updateScreenshot] {
        m_purchase.screenshot.clear();
        m_purchase.screenshotSource.clear();
        updateScreenshot();
    });

    auto *note = new QLabel(
        L(
            "BTC e satoshi sono sincronizzati. Puoi incollare anche sats frazionari: vengono arrotondati al satoshi intero più vicino.",
            "BTC and satoshi are synchronized. You can also paste fractional sats: they are rounded to the nearest whole satoshi."
        ),
        this
    );
    note->setWordWrap(true);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(L("Salva", "Save"));
    buttons->button(QDialogButtonBox::Cancel)->setText(L("Annulla", "Cancel"));

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(buttons);

    // Aggiornamento immediato del campo opposto mentre l'utente digita.
    // textEdited viene emesso solo per modifiche fatte dall'utente:
    // i setText() qui sotto non provocano quindi ricorsione.
    connect(m_btc, &QLineEdit::textEdited, this, [this](const QString &text) {
        qint64 sats;
        if (UserInput::btcToSats(text, &sats)) {
            m_sats->setText(QString::number(sats));
        }
    });

    connect(m_sats, &QLineEdit::textEdited, this, [this](const QString &text) {
        qint64 sats;
        if (UserInput::sats(text, &sats)) {
            m_btc->setText(AppFormatting::btc(sats, false));
        }
    });

    // Quando si esce dal campo, normalizza anche il valore appena inserito.
    connect(m_btc, &QLineEdit::editingFinished, this, &PurchaseDialog::syncFromBtc);
    connect(m_sats, &QLineEdit::editingFinished, this, &PurchaseDialog::syncFromSats);
    connect(m_amount, &QLineEdit::editingFinished, this, [this] {
        qint64 cents;
        if (UserInput::moneyCents(m_amount->text(), m_currency, &cents))
            m_amount->setText(AppFormatting::amount(cents));
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &PurchaseDialog::validateAndAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void PurchaseDialog::syncFromBtc() {
    qint64 sats;
    if (UserInput::btcToSats(m_btc->text(), &sats)) {
        m_sats->setText(QString::number(sats));
        m_btc->setText(AppFormatting::btc(sats, false));
    }
}

void PurchaseDialog::syncFromSats() {
    qint64 sats;
    if (UserInput::sats(m_sats->text(), &sats)) {
        m_sats->setText(QString::number(sats));
        m_btc->setText(AppFormatting::btc(sats, false));
    }
}

void PurchaseDialog::validateAndAccept() {
    Purchase p = m_purchase;
    p.date = m_date->date();
    p.site = m_site->text().trimmed();
    p.txid = m_txid->text().trimmed();
    p.notes = m_notes->toPlainText();

    // Validate on save (also if the dialog stays open across midnight).
    // Do not clamp the editor: an old out-of-range record must remain visible
    // until the user explicitly chooses a replacement date.
    if (!p.date.isValid() || p.date < QDate(2009, 1, 3) || p.date > QDate::currentDate()) {
        QMessageBox::warning(
            this,
            L("Data non valida", "Invalid date"),
            L("La data deve essere compresa tra il 3 gennaio 2009 (blocco genesi di Bitcoin) e oggi, inclusi.",
              "The date must be between 3 January 2009 (Bitcoin's genesis block) and today, inclusive.")
        );
        return;
    }

    if (p.site.isEmpty()) {
        QMessageBox::warning(
            this,
            L("Dato mancante", "Missing data"),
            L("Inserisci il sito o exchange.", "Enter the site or exchange.")
        );
        return;
    }

    if (!UserInput::moneyCents(m_amount->text(), m_currency, &p.euroCents)
        || p.euroCents <= 0) {
        QMessageBox::warning(
            this,
            L("Dato non valido", "Invalid data"),
            m_currency == AppCurrency::Currency::UsDollar
                ? L("L'importo in dollari non è valido.", "The US dollar amount is not valid.")
                : L("L'importo in euro non è valido.", "The euro amount is not valid.")
        );
        return;
    }

    qint64 b=-1, s=-1;
    const bool bOk = UserInput::btcToSats(m_btc->text(), &b);
    const bool sOk = UserInput::sats(m_sats->text(), &s);

    if (!m_btc->text().trimmed().isEmpty() && !bOk) {
        QMessageBox::warning(this, L("BTC non validi", "Invalid BTC"),
            L("Inserisci un valore BTC valido con al massimo 8 decimali.",
              "Enter a valid BTC amount with at most 8 decimal places."));
        return;
    }

    if (!m_sats->text().trimmed().isEmpty() && !sOk) {
        QMessageBox::warning(
            this,
            L("Satoshi non validi", "Invalid satoshi"),
            L(
                "Formato satoshi non riconosciuto. Usa la virgola per i decimali e il punto per le migliaia, per esempio 78.489,696901.",
                "Satoshi format not recognized. Use a decimal point and commas for thousands, for example 78,489.696901."
            )
        );
        return;
    }

    if (!bOk && !sOk) {
        QMessageBox::warning(
            this,
            L("Dato non valido", "Invalid data"),
            L("Inserisci un valore BTC o satoshi valido.", "Enter a valid BTC or satoshi value.")
        );
        return;
    }

    if (bOk && sOk && b != s) {
        QMessageBox::warning(
            this,
            L("Valori incoerenti", "Values do not match"),
            L("BTC e satoshi non corrispondono tra loro.", "BTC and satoshi do not match.")
        );
        return;
    }

    p.sats = sOk ? s : b;
    if (p.sats <= 0) {
        QMessageBox::warning(
            this,
            L("Dato non valido", "Invalid data"),
            L("I satoshi devono essere maggiori di zero.", "Satoshi must be greater than zero.")
        );
        return;
    }
    m_purchase = p;
    accept();
}
