#include "purchasedialog.h"
#include "csvutils.h"
#include "attachments.h"
#include <QDesktopServices>
#include <QFontDatabase>
#include <QUrl>
#include "language.h"
#include "formatting.h"
#include "inputnumbers.h"

#include <QDateEdit>
#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QCompleter>
#include <QCryptographicHash>
#include <QKeyEvent>
#include <QMimeData>
#include <QPixmap>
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
    const Purchase *initial,
    const QString &databasePath,
    const QStringList &sites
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
    if (!sites.isEmpty()) {
        auto *suggestions = new QCompleter(sites, this);
        suggestions->setCaseSensitivity(Qt::CaseInsensitive);
        m_site->setCompleter(suggestions);
    }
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
    m_txid->setObjectName("purchaseTxid");
    m_txid->setPlaceholderText(L("Facoltativo", "Optional"));
    m_paymentHash = new QLineEdit(this);
    m_paymentHash->setObjectName("purchasePaymentHash");
    m_paymentHash->setPlaceholderText(L("Lightning · 64 caratteri esadecimali (facoltativo)",
                                        "Lightning · 64 hexadecimal characters (optional)"));
    m_notes = new QPlainTextEdit(this);
    m_notes->setObjectName("purchaseNotes");
    m_notes->setPlaceholderText(L(
        "ID ordine, coordinatore, metodo di pagamento, altri dettagli…",
        "Order ID, coordinator, payment method, other details…"));
    m_notes->setMaximumHeight(110);

    if (initial) {
        m_purchase = *initial;
        m_date->setDate(initial->date);
        m_site->setText(initial->site);
        m_amount->setText(AppFormatting::amount(initial->euroCents));
        m_btc->setText(AppFormatting::btc(initial->sats, false));
        m_sats->setText(QString::number(initial->sats));
        m_txid->setText(initial->txid);
        m_paymentHash->setText(initial->paymentHash);
        m_notes->setPlainText(initial->notes);
    }

    m_dateEdited = initial != nullptr;
    connect(m_date, &QDateEdit::dateChanged, this, [this] { m_dateEdited = true; });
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
    form->addRow("Payment Hash", m_paymentHash);
    form->addRow(L("Note", "Notes"), m_notes);

    auto *entry = new QHBoxLayout;
    auto *manual = new QLabel(L("Inserisci i dati a mano oppure", "Enter details manually or"), this);
    entry->addWidget(manual);
    entry->addStretch();
    const auto addAttachmentRow = [&](bool json, QString &reference, QString &source) {
        auto *row = new QHBoxLayout;
        auto *select = new QPushButton(this);
        auto *view = new QPushButton(L("Apri", "Open"), this);
        auto *remove = new QPushButton(L("Rimuovi", "Remove"), this);
        const QString type = json ? "JSON" : "Screenshot";
        select->setObjectName("select" + type);
        view->setObjectName("view" + type);
        remove->setObjectName("remove" + type);
        remove->setToolTip(L("Rimuove il collegamento. La copia in Allegati viene conservata.",
                             "Unlinks the file. The copy in Allegati is kept."));
        row->addWidget(select, 1);
        auto *extra = new QPushButton(json ? L("Compila da JSON…", "Fill from JSON…") : L("Incolla", "Paste"), this);
        extra->setObjectName(json ? "fillJSON" : "pasteScreenshot");
        extra->setToolTip(json ? L("Compila da un riepilogo RoboSats", "Fill from a RoboSats summary")
                                : QKeySequence(QKeySequence::Paste).toString(QKeySequence::NativeText));
        extra->setAutoDefault(false);
        if (json) entry->addWidget(extra);
        else row->addWidget(extra);
        row->addWidget(view);
        row->addWidget(remove);
        form->addRow(json ? QString() : L("Allegati", "Attachments"), row);
        const auto refresh = [this, json, select, type, view, remove, &reference, &source] {
            const bool pasted = !json && !m_purchase.pastedPng.isEmpty();
            const bool attached = pasted || !reference.isEmpty() || !source.isEmpty();

            select->setText(type + (attached ? L(" · Sostituisci…", " · Replace…")
                                              : L(" · Aggiungi…", " · Add…")));
            select->setToolTip(pasted ? L("Immagine dagli appunti", "Image from clipboard")
                                      : source.isEmpty() ? reference : QFileInfo(source).fileName().toHtmlEscaped());
            view->setEnabled(attached);
            remove->setEnabled(attached);
        };
        refresh();
        const auto chooseFile = [this, json, refresh, &reference, &source](bool fill) {
            const QString file = QFileDialog::getOpenFileName(this,
                json ? L("Scegli file JSON", "Choose JSON file") : L("Scegli screenshot", "Choose screenshot"),
                QString(), json ? "JSON (*.json *.JSON)"
                                : L("Immagini (*.png *.jpg *.jpeg *.bmp)", "Images (*.png *.jpg *.jpeg *.bmp)"));
            if (file.isEmpty()) return;
            QString error;
            QByteArray bytes;
            if (json) {
                if (QFileInfo(file).suffix().compare("json", Qt::CaseInsensitive) != 0
                    || !Attachments::readJson(file, &bytes, &error)) {
                    QMessageBox::warning(this, L("JSON non valido", "Invalid JSON"),
                        error.isEmpty() ? L("Scegli un file .json.", "Choose a .json file.") : error);
                    return;
                }
            } else {
                const QStringList extensions{"png", "jpg", "jpeg", "bmp"};
                if (!extensions.contains(QFileInfo(file).suffix().toLower()) || !QImageReader(file).canRead()) {
                    QMessageBox::warning(this, L("Screenshot non valido", "Invalid screenshot"),
                        L("Scegli un’immagine PNG, JPEG o BMP leggibile.", "Choose a readable PNG, JPEG or BMP image."));
                    return;
                }
            }
            if (json) {
                if (fill && !reviewJson(bytes, true)) return;
                // Pin the exact bytes reviewed. prepareFile rejects a changed source on save.
                reference = "Allegati/" + QString::fromLatin1(
                    QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()) + ".json";
            } else {
                m_purchase.pastedPng.clear();
                reference.clear();
            }
            source = file;
            refresh();
        };
        connect(select, &QPushButton::clicked, this, [chooseFile] { chooseFile(false); });
        connect(extra, &QPushButton::clicked, this, [this, json, refresh, databasePath, chooseFile, &reference, &source] {
            if (json) {
                if (source.isEmpty() && reference.isEmpty()) {
                    chooseFile(true);
                    return;
                }
                QString error;
                QByteArray bytes;
                const auto file = source.isEmpty() ? Attachments::path(databasePath, reference) : source;
                if (!Attachments::readJson(file, &bytes, &error)
                    || QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()
                       != QFileInfo(reference).completeBaseName().toLatin1()) {
                    QMessageBox::warning(this, "JSON", L("File mancante o modificato.", "Missing or changed file."));
                    return;
                }
                reviewJson(bytes, false);
                return;
            }
            const auto image = QApplication::clipboard()->image();
            if (image.isNull()) {
                QMessageBox::information(this, "Screenshot", L("Nessuna immagine negli appunti.", "No image on the clipboard."));
                return;
            }
            if ((!reference.isEmpty() || !source.isEmpty() || !m_purchase.pastedPng.isEmpty())
                && QMessageBox::question(this, "Screenshot",
                       L("Sostituire lo screenshot?", "Replace the screenshot?"),
                       QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
            QByteArray png;
            QBuffer buffer(&png);
            if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
                QMessageBox::warning(this, "Screenshot", L("Immagine non valida.", "Invalid image."));
                return;
            }
            m_purchase.pastedPng = png;
            source.clear();
            reference.clear();
            refresh();
        });
        connect(view, &QPushButton::clicked, this, [this, databasePath, json, &reference, &source] {
            if (!json && !m_purchase.pastedPng.isEmpty()) {
                QDialog preview(this);
                preview.setWindowTitle("Screenshot");
                auto *image = new QLabel(&preview);
                QPixmap pixmap;
                pixmap.loadFromData(m_purchase.pastedPng, "PNG");
                if (pixmap.width() > 720 || pixmap.height() > 450)
                    pixmap = pixmap.scaled(720, 450, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                image->setPixmap(pixmap);
                (new QVBoxLayout(&preview))->addWidget(image);
                preview.exec();
                return;
            }
            viewAttachment(this, databasePath, reference, source);
        });
        connect(remove, &QPushButton::clicked, this, [this, json, refresh, &reference, &source] {
            if (!json) m_purchase.pastedPng.clear();
            reference.clear();
            source.clear();
            refresh();
        });
    };
    addAttachmentRow(false, m_purchase.screenshot, m_purchase.screenshotSource);
    addAttachmentRow(true, m_purchase.transactionJson, m_purchase.jsonSource);

    qApp->installEventFilter(this);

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
    layout->addLayout(entry);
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

bool PurchaseDialog::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress && isActiveWindow()
        && static_cast<QKeyEvent *>(event)->matches(QKeySequence::Paste)) {
        const auto *mime = QApplication::clipboard()->mimeData();
        if (mime && mime->hasImage() && !mime->hasText()) {
            findChild<QPushButton *>("pasteScreenshot")->click();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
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
    p.paymentHash = m_paymentHash->text().trimmed().toLower();
    if (!validPaymentHash(p.paymentHash)) {
        QMessageBox::warning(this, "Payment Hash",
            L("Inserisci 64 caratteri esadecimali (0–9, a–f) oppure lascia il campo vuoto.",
              "Enter 64 hexadecimal characters (0–9, a–f) or leave this field empty."));
        m_paymentHash->setFocus();
        return;
    }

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

void PurchaseDialog::viewAttachment(QWidget *parent, const QString &databasePath,
                                    const QString &reference, const QString &source) {
    QString error;
    if (source.isEmpty() && !Attachments::verify(databasePath, reference, &error)) {
        QMessageBox::warning(parent, L("Allegato non disponibile", "Attachment unavailable"), error);
        return;
    }
    const QString file = source.isEmpty() ? Attachments::path(databasePath, reference) : source;
    if (!file.endsWith(".json", Qt::CaseInsensitive)) {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(file)))
            QMessageBox::warning(parent, L("Errore apertura", "Open error"),
                L("Impossibile aprire il visualizzatore di immagini.", "Unable to open the image viewer."));
        return;
    }
    QByteArray bytes;
    if (!Attachments::readJson(file, &bytes, &error)) {
        QMessageBox::warning(parent, L("JSON non disponibile", "JSON unavailable"), error);
        return;
    }
    QDialog viewer(parent);
    viewer.setWindowTitle(L("JSON · Sola lettura", "JSON · Read only"));
    viewer.resize(720, 480);
    auto *layout = new QVBoxLayout(&viewer);
    auto *text = new QPlainTextEdit(&viewer);
    text->setObjectName("jsonViewer");
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    text->setPlainText(QString::fromUtf8(bytes));
    layout->addWidget(text);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &viewer);
    buttons->button(QDialogButtonBox::Close)->setText(L("Chiudi", "Close"));
    connect(buttons, &QDialogButtonBox::rejected, &viewer, &QDialog::reject);
    layout->addWidget(buttons);
    viewer.exec();
}
