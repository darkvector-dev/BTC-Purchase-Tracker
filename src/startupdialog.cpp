#include "startupdialog.h"
#include "language.h"
#include "theme.h"
#include "folderpicker.h"
#include "formatting.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPainterPath>
#include <QRegion>
#include <QScreen>
#include <QGuiApplication>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

namespace {
QString L(const char *it, const char *en) { return AppLanguage::text(it, en); }
QString defaultFolder() {
    const QDir base(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QString path = base.filePath("Archive");
    for (int i = 2; QFileInfo::exists(path); ++i)
        path = base.filePath(QStringLiteral("Archive-%1").arg(i));
    return path;
}
}

StartupDialog::StartupDialog(QWidget *parent, bool missingArchive) : QDialog(parent) {
    setObjectName("startupDialog");
    setWindowTitle("BTC Purchase Tracker · 1.7.0");
    QFont baseFont = font(); baseFont.setPointSize(qMax(10, baseFont.pointSize())); setFont(baseFont);
    const QSize available = QGuiApplication::primaryScreen()
        ? QGuiApplication::primaryScreen()->availableGeometry().size() : QSize(800, 900);
    resize(qMin(620, available.width() - 40), qMin(740, available.height() - 60));
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *header = new QHBoxLayout;
    header->setContentsMargins(22, 14, 22, 8);
    auto *appName = new QLabel("BTC Purchase Tracker  ·  1.7.0", this);
    header->addWidget(appName);
    header->addStretch();
    m_languageLabel = new QLabel(this);
    header->addWidget(m_languageLabel);
    m_language = new QComboBox(this);
    m_language->setObjectName("startupLanguage");
    m_language->addItem("Italiano", false);
    m_language->addItem("English", true);
    m_language->setCurrentIndex(AppLanguage::isEnglish() ? 1 : 0);
    m_languageLabel->setBuddy(m_language);
    header->addWidget(m_language);
    outer->addLayout(header);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(30, 12, 30, 12);
    layout->setSpacing(14);
    m_missing = new QLabel(content);
    m_missing->setObjectName("missingArchiveNotice");
    m_missing->setWordWrap(true);
    m_missing->setVisible(missingArchive);
    layout->addWidget(m_missing);
    m_pages = new QStackedWidget(content);
    layout->addWidget(m_pages);

    auto *home = new QWidget(m_pages);
    auto *homeLayout = new QVBoxLayout(home);
    homeLayout->setContentsMargins(0, 0, 0, 0);
    homeLayout->setSpacing(10);
    m_welcome = new QLabel(home);
    QFont heading = font(); heading.setPointSize(24); heading.setBold(true);
    m_welcome->setFont(heading);
    m_welcome->setAlignment(Qt::AlignCenter);
    homeLayout->addWidget(m_welcome);
    m_subtitle = new QLabel(home);
    m_subtitle->setAlignment(Qt::AlignCenter);
    m_subtitle->setWordWrap(true);
    homeLayout->addWidget(m_subtitle);
    auto *icon = new QLabel(home);
    icon->setObjectName("startupIcon");
    icon->setFixedSize(144, 144);
    icon->setPixmap(QPixmap(":/icons/btc_purchase_tracker_icon.png").scaled(
        144, 144, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    icon->setAlignment(Qt::AlignCenter);
    QPainterPath iconOutline;
    iconOutline.addRoundedRect(QRectF(0, 0, 144, 144), 34, 34);
    icon->setMask(QRegion(iconOutline.toFillPolygon().toPolygon()));
    homeLayout->addSpacing(4);
    homeLayout->addWidget(icon, 0, Qt::AlignHCenter);
    m_github = new QLabel(home);
    m_github->setAlignment(Qt::AlignCenter);
    m_github->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    m_github->setOpenExternalLinks(true);
    QFont small = font(); small.setPointSize(qMax(9, small.pointSize() - 1));
    m_github->setFont(small);
    homeLayout->addWidget(m_github);
    homeLayout->addSpacing(10);
    m_question = new QLabel(home);
    QFont bold = font(); bold.setBold(true); m_question->setFont(bold);
    homeLayout->addWidget(m_question);
    m_new = new QPushButton(home); m_new->setObjectName("startupNew");
    m_open = new QPushButton(home); m_open->setObjectName("startupOpen");
    m_restore = new QPushButton(home); m_restore->setObjectName("startupRestore");
    const auto textColor = palette().color(QPalette::Text).name();
    const auto panelColor = palette().color(QPalette::Base).name();
    const auto borderColor = palette().color(QPalette::Mid).name();
    const QString style = QStringLiteral(
        "QPushButton {text-align:left; padding:12px 16px; border:1px solid %1;"
        "border-radius:8px; background:%2; color:%3;}"
        "QPushButton:hover {border-color:#f7931a;}"
        "QPushButton:focus {border:2px solid #f7931a; padding:11px 15px;}")
        .arg(borderColor, panelColor, textColor);
    for (auto *button : {m_new, m_open, m_restore}) {
        button->setMinimumHeight(68);
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(style);
        homeLayout->addWidget(button);
    }
    m_new->setStyleSheet(style + QStringLiteral("QPushButton {border-color:#b97b29; background:%1;}")
        .arg(AppTheme::isDark() ? "#362e24" : "#fff6e9"));
    m_local = new QLabel(home);
    m_local->setFont(small);
    m_local->setAlignment(Qt::AlignCenter);
    m_local->setWordWrap(true);
    homeLayout->addWidget(m_local);
    homeLayout->addStretch();
    m_pages->addWidget(home);

    auto *createPage = new QWidget(m_pages);
    auto *createLayout = new QVBoxLayout(createPage);
    createLayout->setContentsMargins(0, 0, 0, 0);
    createLayout->setSpacing(12);
    m_back = new QPushButton(createPage); m_back->setObjectName("startupBack");
    m_back->setAutoDefault(false);
    createLayout->addWidget(m_back, 0, Qt::AlignLeft);
    m_createTitle = new QLabel(createPage); m_createTitle->setFont(heading);
    createLayout->addWidget(m_createTitle);
    m_createHelp = new QLabel(createPage); m_createHelp->setWordWrap(true);
    createLayout->addWidget(m_createHelp);
    createLayout->addSpacing(12);
    m_currencyLabel = new QLabel(createPage); createLayout->addWidget(m_currencyLabel);
    m_currency = new QComboBox(createPage); m_currency->setObjectName("startupCurrency");
    m_currency->addItem(QString(), -1);
    m_currency->addItem("Euro (EUR)", static_cast<int>(AppCurrency::Currency::Euro));
    m_currency->addItem(QString(), static_cast<int>(AppCurrency::Currency::UsDollar));
    m_currencyLabel->setBuddy(m_currency);
    createLayout->addWidget(m_currency);
    m_currencyHelp = new QLabel(createPage); m_currencyHelp->setWordWrap(true);
    m_currencyHelp->setFont(small); createLayout->addWidget(m_currencyHelp);
    createLayout->addSpacing(12);
    m_dateFormatLabel = new QLabel(createPage);
    createLayout->addWidget(m_dateFormatLabel);
    m_dateFormat = new QComboBox(createPage);
    m_dateFormat->setObjectName("startupDateFormat");
    for (int i = 0; i < 3; ++i) m_dateFormat->addItem(QString(), i);
    m_dateFormat->setCurrentIndex(static_cast<int>(AppFormatting::dateFormat()));
    m_dateFormatLabel->setBuddy(m_dateFormat);
    createLayout->addWidget(m_dateFormat);
    m_dateFormatHelp = new QLabel(createPage);
    m_dateFormatHelp->setObjectName("startupDateFormatHelp");
    m_dateFormatHelp->setWordWrap(true);
    m_dateFormatHelp->setFont(small);
    createLayout->addWidget(m_dateFormatHelp);
    createLayout->addSpacing(12);
    m_folderLabel = new QLabel(createPage); createLayout->addWidget(m_folderLabel);
    m_folder = new QLineEdit(defaultFolder(), createPage);
    m_folder->setObjectName("startupFolder"); m_folder->setReadOnly(true);
    createLayout->addWidget(m_folder);
    m_changeFolder = new QPushButton(createPage); m_changeFolder->setObjectName("startupChangeFolder");
    m_changeFolder->setAutoDefault(false);
    createLayout->addWidget(m_changeFolder, 0, Qt::AlignLeft);
    createLayout->addStretch();
    m_create = new QPushButton(createPage); m_create->setObjectName("startupCreate");
    m_create->setEnabled(false); m_create->setAutoDefault(false);
    createLayout->addWidget(m_create, 0, Qt::AlignRight);
    m_pages->addWidget(createPage);

    auto *line = new QFrame(content); line->setFrameShape(QFrame::HLine); layout->addWidget(line);
    m_creator = new QLabel(content); m_creator->setAlignment(Qt::AlignCenter); m_creator->setFont(small);
    layout->addWidget(m_creator);
    m_contact = new QLabel(content); m_contact->setFont(small); m_contact->setWordWrap(true);
    m_contact->setObjectName("startupContact");
    m_contact->setAlignment(Qt::AlignCenter);
    m_contact->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    m_contact->setOpenExternalLinks(true); layout->addWidget(m_contact);
    scroll->setWidget(content); outer->addWidget(scroll);

    connect(m_new, &QPushButton::clicked, this, &StartupDialog::showCreatePage);
    connect(m_back, &QPushButton::clicked, this, [this] { m_pages->setCurrentIndex(0); m_new->setFocus(); });
    connect(m_open, &QPushButton::clicked, this, [this] { m_choice = Choice::Open; accept(); });
    connect(m_restore, &QPushButton::clicked, this, [this] { m_choice = Choice::Restore; accept(); });
    connect(m_create, &QPushButton::clicked, this, &StartupDialog::createArchive);
    connect(m_currency, &QComboBox::currentIndexChanged, this, [this](int index) { m_create->setEnabled(index > 0); });
    connect(m_changeFolder, &QPushButton::clicked, this, [this] {
        const QString path = FolderPicker::chooseDirectory(this,
            L("Scegli la cartella dell’archivio", "Choose the archive folder"),
            folder());
        if (!path.isEmpty()) { m_folder->setText(path); m_folder->setToolTip(path); }
    });
    connect(m_language, &QComboBox::currentIndexChanged, this, [this](int index) {
        AppLanguage::setCurrent(index == 1 ? AppLanguage::Language::English : AppLanguage::Language::Italian);
        applyLanguage(); emit languageChanged();
    });
    connect(m_dateFormat, &QComboBox::currentIndexChanged, this, [this](int index) {
        AppFormatting::setDateFormat(static_cast<AppFormatting::DateFormat>(index));
        emit dateFormatChanged();
    });
    applyLanguage();
}

QString StartupDialog::folder() const { return m_folder->text(); }
AppCurrency::Currency StartupDialog::currency() const {
    return static_cast<AppCurrency::Currency>(m_currency->currentData().toInt());
}
void StartupDialog::showCreatePage() { m_pages->setCurrentIndex(1); m_currency->setFocus(); }
void StartupDialog::createArchive() {
    if (m_currency->currentIndex() <= 0) return;
    if (QFileInfo::exists(QDir(folder()).filePath("btc-purchase-tracker.sqlite"))) {
        QMessageBox::warning(this, L("Archivio già presente", "Archive already exists"),
            L("Questa cartella contiene già un archivio. Torna indietro e scegli Apri un archivio esistente, oppure seleziona un’altra cartella.",
              "This folder already contains an archive. Go back and choose Open an existing archive, or select a different folder."));
        return;
    }
    m_choice = Choice::Create; accept();
}

void StartupDialog::applyLanguage() {
    setLocale(AppLanguage::locale());
    m_languageLabel->setText(L("Lingua", "Language"));
    m_dateFormatLabel->setText(L("Formato data", "Date format"));
    for (int i = 0; i < 3; ++i)
        m_dateFormat->setItemText(i, AppFormatting::dateFormatLabel(static_cast<AppFormatting::DateFormat>(i)));
    m_dateFormatHelp->setText(L("Puoi cambiare il formato dalle Impostazioni.\nI CSV, anche automatici, usano sempre date ISO: AAAA-MM-GG (es. 2026-11-13).",
        "You can change the format in Settings.\nCSV files, including automatic copies, always use ISO dates: YYYY-MM-DD (e.g. 2026-11-13)."));
    m_dateFormat->setToolTip(m_dateFormatHelp->text());
    m_welcome->setText(L("Benvenuto", "Welcome"));
    m_subtitle->setText(L("Il tuo registro personale degli acquisti Bitcoin.", "Your personal record of Bitcoin purchases."));
    const QString linkColor = palette().color(QPalette::Link).name();
    m_github->setText(QStringLiteral("<a style='color:%1' href='https://github.com/darkvector-dev/BTC-Purchase-Tracker'>%2</a>")
        .arg(linkColor, L("Il progetto su GitHub", "View the project on GitHub")));
    m_question->setText(L("Come vuoi iniziare?", "How would you like to start?"));
    m_new->setText(L("Inizia un nuovo archivio\nÈ la prima volta? Parti da qui.", "Start a new archive\nFirst time here? Start with a new archive."));
    m_open->setText(L("Apri un archivio esistente\nRitrova gli acquisti che hai già registrato.", "Open an existing archive\nContinue with purchases you have already recorded."));
    m_restore->setText(L("Ripristina un backup\nRecupera acquisti e allegati da un file ZIP.", "Restore a backup\nRecover purchases and attachments from a ZIP file."));
    m_local->setText(L("I tuoi dati restano sul tuo computer.", "Your data stays on your computer."));
    m_missing->setText(L("L’ultimo archivio non è disponibile. Se era su un disco esterno, collegalo e scegli Apri un archivio esistente, oppure ripristina un backup.",
        "Your last archive is unavailable. If it was on an external drive, reconnect it and choose Open an existing archive, or restore a backup."));
    m_back->setText(L("← Indietro", "← Back"));
    m_createTitle->setText(L("Nuovo archivio", "New archive"));
    m_createHelp->setText(L("Scegli la valuta, il formato delle date nell’app e dove salvare i tuoi acquisti. Puoi usare la cartella proposta oppure sceglierne un’altra.",
        "Choose a currency, the date format in the app and where to save your purchases. Use the suggested folder or choose a different location."));
    m_currencyLabel->setText(L("Valuta dell’archivio", "Archive currency"));
    m_currency->setItemText(0, L("Seleziona una valuta…", "Choose a currency…"));
    m_currency->setItemText(2, L("Dollaro statunitense (USD)", "US dollar (USD)"));
    m_currencyHelp->setText(L("La valuta scelta vale per tutto l’archivio e non potrà essere modificata.",
        "The selected currency applies to the entire archive and cannot be changed later."));
    m_folderLabel->setText(L("Dove salvare l’archivio", "Where to save your archive"));
    m_folder->setToolTip(folder());
    m_changeFolder->setText(L("Cambia cartella…", "Change folder…"));
    m_create->setText(L("Crea archivio", "Create archive"));
    m_creator->setText(L("Creato da DarkVector", "Created by DarkVector"));
    m_contact->setText(QStringLiteral("%1 <a style='color:%2' href='mailto:darkvector.shimmy735@passfwd.com'>darkvector.shimmy735@passfwd.com</a>")
        .arg(L("Contatto:", "Contact:"), linkColor));
}
