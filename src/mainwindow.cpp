#include "archiveviews.h"
#include "mainwindow.h"
#include "attachments.h"
#include "backup.h"
#include <QTemporaryDir>
#include "csvutils.h"
#include "diagnosticlog.h"
#include "currency.h"
#include "language.h"
#include "theme.h"
#include "monthlystats.h"
#include "monthlysummarydialog.h"
#include "purchasedialog.h"
#include "purchasepricechart.h"
#include "searchfilter.h"
#include "startupdialog.h"
#include "folderpicker.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QKeySequence>
#include <QPdfWriter>
#include <QPageLayout>
#include <QPageSize>
#include <QPushButton>
#include <QPixmap>
#include <QSaveFile>
#include <QSet>
#include <QSignalBlocker>
#include <QSqlQuery>
#include <QUuid>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QTableWidget>
#include <QTextDocument>
#include <QTextStream>
#include <QToolTip>
#include <QStringConverter>
#include <QUrl>
#include <QVBoxLayout>
#include <QVector>

#include <algorithm>
#include <cmath>


namespace {
QString L(const char *italian, const char *english) {
    return AppLanguage::text(italian, english);
}

QString formatPurchasePrice(double price, AppCurrency::Currency currency) {
    return AppCurrency::formatMajor(price, currency, 2);
}
}

namespace {
constexpr auto kOrg = "BTCPurchaseTracker";
constexpr auto kApp = "BTCPurchaseTracker";
constexpr auto kDbKey = "databaseFolder";
constexpr auto kDbFileKey = "databaseFile";
constexpr auto kWindowGeometryKey = "ui/windowGeometry";
constexpr auto kTableHeaderStateKey = "ui/tableHeaderStateV4";
constexpr auto kDbName = "btc-purchase-tracker.sqlite";
constexpr auto kAutoCsvName = "btc_purchase_tracker_autobackup.csv";

QString htmlEscape(QString s) { return s.toHtmlEscaped(); }

bool writeAutomaticCsvBackup(const Database &db, QString *error = nullptr) {
    QString queryError;
    const auto rows = db.purchases(&queryError);
    if (!queryError.isEmpty()) { if (error) *error = queryError; return false; }
    return CsvUtils::writeFile(QFileInfo(db.filePath()).absoluteDir().filePath(kAutoCsvName),
                               rows, db.currency(), error);
}

constexpr int hashColumn = 7;
constexpr int notesColumn = 8;
constexpr int attachmentsColumn = 9;

// Keep one sortable cell per purchase. Draw separate click targets without
// creating two persistent widgets for every row of a large archive.
class AttachmentDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override {
        QStyleOptionViewItem style(option);
        initStyleOption(&style, index);
        style.text.clear();
        const auto *widget = style.widget;
        (widget ? widget->style() : QApplication::style())->drawControl(
            QStyle::CE_ItemViewItem, &style, painter, widget);
        painter->save();
        QFont font = style.font;
        font.setUnderline(true);
        painter->setFont(font);
        painter->setPen(style.palette.color(style.state & QStyle::State_Selected
            ? QPalette::HighlightedText : QPalette::Link));
        for (const auto &link : links(index, option.rect))
            painter->drawText(link.first, Qt::AlignCenter, link.second);
        painter->restore();
    }

    bool editorEvent(QEvent *event, QAbstractItemModel *, const QStyleOptionViewItem &option,
                     const QModelIndex &index) override {
        if (event->type() != QEvent::MouseButtonRelease) return false;
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) return false;
        for (const auto &link : links(index, option.rect)) {
            if (!link.first.contains(mouse->position().toPoint())) continue;
            const int role = link.second == "JSON" ? Qt::UserRole + 2 : Qt::UserRole + 1;
            const QString ref = index.data(role).toString();
            const QString dbPath = index.data(Qt::UserRole + 3).toString();
            auto *table = qobject_cast<QTableWidget *>(parent());
            table->setCurrentCell(index.row(), index.column());
            PurchaseDialog::viewAttachment(table, dbPath, ref);
            return true;
        }
        return false;
    }
private:
    static QList<QPair<QRect, QString>> links(const QModelIndex &index, QRect cell) {
        const bool image = !index.data(Qt::UserRole + 1).toString().isEmpty();
        const bool json = !index.data(Qt::UserRole + 2).toString().isEmpty();
        if (image && json) {
            QRect left = cell;
            left.setWidth(cell.width() * 2 / 3);
            cell.setLeft(left.right() + 1);
            return {{left, "Screenshot"}, {cell, "JSON"}};
        }
        if (image || json) return {{cell, image ? "Screenshot" : "JSON"}};
        return {};
    }
};

class ClickableValueLabel : public QLabel {
public:
    explicit ClickableValueLabel(QWidget *parent = nullptr)
        : QLabel(parent) {
        setCursor(Qt::PointingHandCursor);
        setToolTip(L("Clicca per copiare", "Click to copy"));
    }

protected:
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            const QString value = property("clipboardValue").toString();
            if (!value.isEmpty()) {
                QApplication::clipboard()->setText(value);

                if (auto *mainWindow = qobject_cast<QMainWindow *>(window())) {
                    mainWindow->statusBar()->showMessage(
                        L("✓ Copiato negli appunti", "✓ Copied to clipboard"),
                        1500
                    );
                }
            }
        }
        QLabel::mouseReleaseEvent(event);
    }
};

template <typename Number>
class SortableNumberItem : public QTableWidgetItem {
public:
    SortableNumberItem(const QString &text, Number sortValue)
        : QTableWidgetItem(text), m_sortValue(sortValue) {}

    bool operator<(const QTableWidgetItem &other) const override {
        const auto *otherItem = dynamic_cast<const SortableNumberItem *>(&other);
        if (otherItem) return m_sortValue < otherItem->m_sortValue;
        return QTableWidgetItem::operator<(other);
    }

private:
    Number m_sortValue;
};
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    AppFormatting::loadDateFormat();
    setWindowTitle("BTC Purchase Tracker · 1.7.0");
    resize(1220, 880);
    buildUi();
    restoreUiState();

    if (!initializeDatabase()) return;
    m_ready = true;
    refresh();
}

void MainWindow::restoreUiState() {
    QSettings settings(kOrg, kApp);

    const QByteArray geometry =
        settings.value(kWindowGeometryKey).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);

    if (m_table) {
        const QByteArray headerState =
            settings.value(kTableHeaderStateKey).toByteArray();

        if (!headerState.isEmpty())
            m_table->horizontalHeader()->restoreState(headerState);
    }
}

void MainWindow::saveUiState() const {
    QSettings settings(kOrg, kApp);
    settings.setValue(kWindowGeometryKey, saveGeometry());

    if (m_table) {
        settings.setValue(
            kTableHeaderStateKey,
            m_table->horizontalHeader()->saveState()
        );
    }

    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    saveUiState();
    QMainWindow::closeEvent(event);
}

QString MainWindow::chooseDatabaseFolder(const QString &title, const QString &initial) {
    QString start = initial;
    if (start.isEmpty()) start = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return FolderPicker::chooseDirectory(this, title, start);
}

bool MainWindow::initializeDatabase() {
    QSettings settings(kOrg, kApp);
    QString path = settings.value(kDbFileKey).toString();
    const QString folder = settings.value(kDbKey).toString();
    if (path.isEmpty() && !folder.isEmpty()) path = QDir(folder).filePath(kDbName);
    if (!path.isEmpty() && QFileInfo::exists(path) && openDatabaseFile(path)) return true;
    return runStartup(!path.isEmpty());
}

bool MainWindow::runStartup(bool missingArchive, bool createPage) {
    StartupDialog setup(this, missingArchive);
    connect(&setup, &StartupDialog::languageChanged, this, [this] {
        applyLanguage();
        if (!m_db.filePath().isEmpty()) refresh();
    });
    connect(&setup, &StartupDialog::dateFormatChanged, this, [this] {
        applyLanguage();
        if (!m_db.filePath().isEmpty()) refresh();
    });
    if (createPage) setup.showCreatePage();
    while (setup.exec() == QDialog::Accepted) {
        switch (setup.choice()) {
        case StartupDialog::Choice::Create:
            if (openDatabaseFile(QDir(setup.folder()).filePath(kDbName), true, setup.currency())) return true;
            break;
        case StartupDialog::Choice::Open:
            if (chooseExistingArchive()) return true;
            break;
        case StartupDialog::Choice::Restore:
            if (restoreBackupAndOpen(true)) return true;
            break;
        }
    }
    return false;
}

bool MainWindow::chooseExistingArchive() {
    const QString source = QFileDialog::getOpenFileName(this,
        L("Apri un archivio esistente", "Open an existing archive"), QString(),
        L("Archivi BTC Purchase Tracker (*.sqlite *.db)", "BTC Purchase Tracker archives (*.sqlite *.db)"));
    return !source.isEmpty() && openDatabaseFile(source);
}

void MainWindow::newArchive() {
    if (runStartup(false, true)) refresh();
}

void MainWindow::openArchive() {
    if (chooseExistingArchive()) refresh();
}

bool MainWindow::openDatabaseAt(const QString &folder, bool remember) {
    return openDatabaseFile(QDir(folder).filePath(kDbName), remember);
}

bool MainWindow::openDatabaseFile(const QString &filePath, bool remember,
                                   std::optional<AppCurrency::Currency> newCurrency) {
    const QString path = QFileInfo(filePath).absoluteFilePath();
    QDir dir = QFileInfo(path).absoluteDir();
    const bool databaseExisted = QFileInfo::exists(path);
    if (newCurrency && databaseExisted) {
        QMessageBox::warning(this, L("Archivio già presente", "Archive already exists"),
            L("Il file esiste già. Aprilo come archivio esistente oppure scegli un’altra cartella.",
              "The file already exists. Open it as an existing archive or choose another folder."));
        return false;
    }
    if (!newCurrency) {
        // Validate before touching SQLite or closing the active archive. A file
        // chooser must never create a database or initialize an unrelated one.
        QFile file(path);
        bool valid = databaseExisted && file.open(QIODevice::ReadOnly)
            && file.read(16) == QByteArray("SQLite format 3\0", 16);
        file.close();
        const QString connection = QStringLiteral("archive-probe-%1").arg(QUuid::createUuid().toString());
        if (valid) {
            {
                auto probe = QSqlDatabase::addDatabase("QSQLITE", connection);
                probe.setDatabaseName(path);
                probe.setConnectOptions("QSQLITE_OPEN_READONLY");
                valid = probe.open();
                if (valid) {
                    QSqlQuery query(probe);
                    valid = query.exec("SELECT id, purchase_date, site, euro_cents, sats, txid FROM purchases LIMIT 0");
                }
                probe.close();
            }
            QSqlDatabase::removeDatabase(connection);
        }
        if (!valid) {
            QMessageBox::warning(this, L("Archivio non valido", "Invalid archive"),
                L("Seleziona un archivio SQLite valido di BTC Purchase Tracker. Per recuperare uno ZIP usa Ripristina un backup.",
                  "Select a valid BTC Purchase Tracker SQLite archive. To recover a ZIP file, use Restore a backup."));
            return false;
        }
    }
    if (!dir.exists() && !dir.mkpath(".")) {
        QMessageBox::critical(this, L("Errore", "Error"),
            L("Impossibile creare o accedere alla cartella scelta.", "Unable to create or access the selected folder."));
        return false;
    }
    const QString previousPath = m_db.filePath();
    auto reopenPrevious = [&] {
        m_db.close();
        if (!previousPath.isEmpty()) { QString ignored; m_db.open(previousPath, &ignored); }
    };
    const auto newDatabaseCurrency = newCurrency.value_or(AppCurrency::Currency::Euro);

    DiagnosticLog::info(databaseExisted
        ? QStringLiteral("Opening existing database")
        : QStringLiteral("Creating new database"));

    QString error;
    if (!m_db.open(path, &error)) {
        DiagnosticLog::error(QStringLiteral("Database open failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore database", "Database error"), error);
        reopenPrevious();
        return false;
    }

    // I database creati dalle versioni precedenti erano esclusivamente EUR.
    // Alla prima apertura vengono marcati automaticamente senza chiedere nulla.
    if (!m_db.hasStoredCurrency()) {
        const AppCurrency::Currency currency = databaseExisted
            ? AppCurrency::Currency::Euro
            : newDatabaseCurrency;

        if (!m_db.setCurrency(currency, &error)) {
            DiagnosticLog::error(QStringLiteral("Database currency configuration failed: %1").arg(error));
            QMessageBox::critical(this, L("Errore database", "Database error"), error);
            m_db.close();

            // Se la configurazione di un database appena creato non riesce,
            // eliminiamo il file vuoto/parziale. Al prossimo avvio verrà quindi
            // chiesta di nuovo la valuta invece di scambiarlo per un DB legacy.
            if (!databaseExisted)
                QFile::remove(path);
            reopenPrevious();
            return false;
        }

        DiagnosticLog::info(databaseExisted
            ? QStringLiteral("Legacy database marked as EUR")
            : QStringLiteral("New database currency configured: %1").arg(AppCurrency::code(currency)));
    }

    DiagnosticLog::info(QStringLiteral("Database opened successfully | currency=%1")
        .arg(AppCurrency::code(m_db.currency())));

    if (remember) {
        QSettings settings(kOrg, kApp);
        settings.setValue(kDbKey, dir.absolutePath());
        settings.setValue(kDbFileKey, path);
        settings.sync();
    }

    // buildUi() viene eseguito prima dell'apertura del database: ora che la
    // valuta è nota aggiorniamo immediatamente tutte le etichette.
    {
        QSignalBlocker searchBlocker(m_searchField), yearBlocker(m_yearFilter);
        m_advanced = {};
        m_siteNames.clear();
        m_searchField->clear();
        m_yearFilter->setCurrentIndex(0);
    }
    applyLanguage();

    QString csvError;
    if (!writeAutomaticCsvBackup(m_db, &csvError)) {
        DiagnosticLog::warning(QStringLiteral("Automatic CSV backup failed after database open: %1").arg(csvError));
        QMessageBox::warning(
            this,
            L("Backup CSV automatico", "Automatic CSV backup"),
            L(
                "Il database è stato aperto correttamente, ma non è stato possibile aggiornare il CSV automatico:\n\n",
                "The database was opened successfully, but the automatic CSV backup could not be updated:\n\n"
            ) + csvError
        );
    }

    if (m_dbPath) m_dbPath->setText(path);
    return true;
}

void MainWindow::buildUi() {
    auto *central = new QWidget(this);
    auto *outer = new QVBoxLayout(central);
    outer->setContentsMargins(18,18,18,18);
    outer->setSpacing(12);

    auto *titleRow = new QHBoxLayout;
    auto *title = new QLabel("₿  BTC Purchase Tracker", this);
    QFont tf = title->font(); tf.setPointSize(tf.pointSize()+6); tf.setBold(true); title->setFont(tf);
    m_addButton = new QPushButton(this);
    titleRow->addWidget(title);
    titleRow->addStretch();
    titleRow->addWidget(m_addButton);
    outer->addLayout(titleRow);

    auto *cards = new QHBoxLayout;
    auto makeCard = [&](QLabel **caption, QLabel **value) {
        auto *box = new QFrame(this);
        box->setFrameShape(QFrame::StyledPanel);
        auto *l = new QVBoxLayout(box);
        *caption = new QLabel(box);
        QFont cf=(*caption)->font(); cf.setBold(true); (*caption)->setFont(cf);
        *value = new ClickableValueLabel(box);
        (*value)->setText("—");
        QFont vf=(*value)->font(); vf.setPointSize(vf.pointSize()+4); vf.setBold(true); (*value)->setFont(vf);
        l->addWidget(*caption); l->addWidget(*value);
        cards->addWidget(box, 1);
    };
    makeCard(&m_cardEuroCaption, &m_totalEuro);
    makeCard(&m_cardBtcCaption, &m_totalBtc);
    makeCard(&m_cardSatsCaption, &m_totalSats);
    makeCard(&m_cardAverageCaption, &m_averagePrice);
    makeCard(&m_cardMonthlyAverageCaption, &m_monthlyAverage);
    m_totalEuro->setObjectName("totalFiat");
    m_totalBtc->setObjectName("totalBtc");
    m_averagePrice->setObjectName("averageBtcPrice");
    m_monthlyAverage->setObjectName("monthlyDcaAverage");
    outer->addLayout(cards);

    auto *filterRow = new QHBoxLayout;
    m_filterLabel = new QLabel(this);
    QFont ff = m_filterLabel->font();
    ff.setBold(true);
    m_filterLabel->setFont(ff);

    m_yearFilter = new QComboBox(this);
    m_yearFilter->setMinimumWidth(150);
    m_monthlySummaryButton = new QPushButton(this);

    m_searchLabel = new QLabel(this);
    QFont searchFont = m_searchLabel->font();
    searchFont.setBold(true);
    m_searchLabel->setFont(searchFont);

    m_searchMode = new QComboBox(this);
    m_searchMode->setMinimumWidth(125);

    m_searchField = new QLineEdit(this);
    m_searchField->setMinimumWidth(165);
    m_searchField->setClearButtonEnabled(true);

    m_resultsLabel = new QLabel(this);
    m_resultsLabel->setMinimumWidth(125);
    m_resultsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    filterRow->addWidget(m_filterLabel);
    filterRow->addWidget(m_yearFilter);
    filterRow->addWidget(m_monthlySummaryButton);
    m_platformButton = new QPushButton(this);
    m_platformButton->setObjectName("platformButton");
    filterRow->addWidget(m_platformButton);
    m_advancedButton = new QPushButton(this);
    m_advancedButton->setObjectName("advancedButton");
    filterRow->addWidget(m_advancedButton);
    filterRow->addStretch();
    filterRow->addWidget(m_searchLabel);
    filterRow->addWidget(m_searchMode);
    filterRow->addWidget(m_searchField);
    filterRow->addWidget(m_resultsLabel);
    outer->addLayout(filterRow);
    auto *activeRow = new QHBoxLayout;
    m_filterSummary = new QLabel(this);
    m_filterSummary->setWordWrap(true);
    m_clearFilters = new QPushButton(this);
    m_clearFilters->setObjectName("clearAdvanced");
    activeRow->addWidget(m_filterSummary, 1);
    activeRow->addWidget(m_clearFilters);
    outer->addLayout(activeRow);
    connect(m_advancedButton, &QPushButton::clicked, this, [this] {
        if (ArchiveViews::editFilters(this, m_advanced)) refresh();
    });
    connect(m_clearFilters, &QPushButton::clicked, this, [this] {
        m_advanced = {};
        refresh();
    });
    connect(m_platformButton, &QPushButton::clicked, this, [this] {
        QString error;
        const auto all = m_db.purchases(&error);
        if (!error.isEmpty()) {
            QMessageBox::critical(this, L("Errore database", "Database error"), error);
            return;
        }
        QStringList context{m_yearFilter->currentText()};
        if (!m_searchField->text().trimmed().isEmpty())
            context << m_searchMode->currentText() + " · " + m_searchField->text().trimmed();
        if (m_advanced.active()) context << ArchiveViews::describe(m_advanced);
        ArchiveViews::showPlatforms(this, filteredPurchases(all, m_yearFilter->currentData().toInt()),
                                    m_db.currency(), context.join(" · "));
    });

    auto *chartBox = new QFrame(this);
    chartBox->setFrameShape(QFrame::NoFrame);
    auto *chartLayout = new QVBoxLayout(chartBox);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->setSpacing(5);

    m_chartTitle = new QLabel(chartBox);
    QFont chartTitleFont = m_chartTitle->font();
    chartTitleFont.setBold(true);
    m_chartTitle->setFont(chartTitleFont);

    m_priceChart = new PurchasePriceChart(chartBox);
    m_priceChart->setObjectName("purchasePriceChart");
    m_priceChart->purchaseClicked = [this](qint64 id) {
        for (int row = 0; row < m_table->rowCount(); ++row) {
            auto *item = m_table->item(row, 0);
            if (item && item->data(Qt::UserRole).toLongLong() == id) {
                m_table->setCurrentCell(row, 0);
                m_table->selectRow(row);
                m_table->scrollToItem(item, QAbstractItemView::PositionAtCenter);
                m_table->setFocus(Qt::MouseFocusReason);
                break;
            }
        }
    };
    chartLayout->addWidget(m_chartTitle);
    chartLayout->addWidget(m_priceChart);
    outer->addWidget(chartBox);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(attachmentsColumn + 1);
    m_table->setItemDelegateForColumn(attachmentsColumn, new AttachmentDelegate(m_table));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);

    // Larghezze iniziali usate solo finché l'utente non le personalizza.
    // Dal secondo avvio vengono ripristinate esattamente quelle salvate.
    m_table->setColumnWidth(0, 94);
    m_table->setColumnWidth(1, 120);
    m_table->setColumnWidth(2, 90);
    m_table->setColumnWidth(3, 110);
    m_table->setColumnWidth(4, 87);
    m_table->setColumnWidth(5, 109);
    m_table->setColumnWidth(6, 148);
    m_table->setColumnWidth(hashColumn, 118);
    m_table->setColumnWidth(notesColumn, 118);
    m_table->setColumnWidth(attachmentsColumn, qMax(150,
        m_table->fontMetrics().horizontalAdvance("Screenshot") * 3 / 2 + 20));

    m_emptyState = new QLabel(this);
    m_emptyState->setObjectName("emptyArchiveMessage");
    m_emptyState->setAlignment(Qt::AlignCenter);
    m_emptyState->setWordWrap(true);
    m_emptyState->hide();
    outer->addWidget(m_emptyState);
    outer->addWidget(m_table, 1);

    auto *actions = new QHBoxLayout;
    m_editButton = new QPushButton(this);
    m_deleteButton = new QPushButton(this);
    m_importButton = new QPushButton(this);
    m_exportCsvButton = new QPushButton(this);
    m_exportPdfButton = new QPushButton(this);
    m_backupButton = new QPushButton(this);
    actions->addWidget(m_editButton); actions->addWidget(m_deleteButton); actions->addSpacing(20);
    actions->addWidget(m_importButton); actions->addWidget(m_exportCsvButton); actions->addWidget(m_exportPdfButton); actions->addStretch(); actions->addWidget(m_backupButton);
    outer->addLayout(actions);

    m_dbPath = new QLabel(this);
    m_dbPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont pf=m_dbPath->font(); pf.setPointSize(qMax(8, pf.pointSize()-1)); m_dbPath->setFont(pf);
    outer->addWidget(m_dbPath);

    setCentralWidget(central);

    m_databaseMenu = menuBar()->addMenu(QString());
    m_newArchiveAction = m_databaseMenu->addAction(QString(), this, &MainWindow::newArchive);
    m_newArchiveAction->setObjectName("newArchiveAction");
    m_openArchiveAction = m_databaseMenu->addAction(QString(), this, &MainWindow::openArchive);
    m_openArchiveAction->setObjectName("openArchiveAction");
    m_databaseMenu->addSeparator();
    m_fullBackupAction = m_databaseMenu->addAction(QString(), this, &MainWindow::backupDatabase);
    m_showPathAction = m_databaseMenu->addAction(QString(), this, &MainWindow::showDatabasePath);
    m_changeFolderAction = m_databaseMenu->addAction(QString(), this, &MainWindow::changeDatabaseFolder);
    m_integrityAction = m_databaseMenu->addAction(QString(), this, [this] {
        ArchiveViews::showIntegrity(this, m_db);
    });
    m_integrityAction->setObjectName("integrityAction");
    m_restoreBackupAction = m_databaseMenu->addAction(QString(), this, &MainWindow::restoreBackup);

    m_settingsMenu = menuBar()->addMenu(QString());
    m_languageMenu = m_settingsMenu->addMenu(QString());
    m_italianAction = m_languageMenu->addAction("Italiano");
    m_englishAction = m_languageMenu->addAction("English");
    m_italianAction->setCheckable(true);
    m_englishAction->setCheckable(true);

    m_dateFormatMenu = m_settingsMenu->addMenu(QString());
    auto *dateGroup = new QActionGroup(this);
    dateGroup->setExclusive(true);
    m_dateDmyAction = m_dateFormatMenu->addAction(QString());
    m_dateMdyAction = m_dateFormatMenu->addAction(QString());
    m_dateIsoAction = m_dateFormatMenu->addAction(QString());
    int dateIndex = 0;
    for (auto *action : {m_dateDmyAction, m_dateMdyAction, m_dateIsoAction}) {
        const int index = dateIndex++;
        action->setObjectName(QStringLiteral("dateFormat%1").arg(index));
        action->setCheckable(true); dateGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, index] { changeDateFormat(index); });
    }

    m_themeMenu = m_settingsMenu->addMenu(QString());
    m_lightThemeAction = m_themeMenu->addAction(QString());
    m_darkThemeAction = m_themeMenu->addAction(QString());
    auto *themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);
    for (auto *action : {m_lightThemeAction, m_darkThemeAction}) {
        action->setCheckable(true);
        themeGroup->addAction(action);
    }
    connect(m_lightThemeAction, &QAction::triggered, this, [] { AppTheme::setDark(false); });
    connect(m_darkThemeAction, &QAction::triggered, this, [] { AppTheme::setDark(true); });

    m_settingsMenu->addSeparator();
    m_resetAction = m_settingsMenu->addAction(QString(), this, &MainWindow::resetApplication);

    auto *languageGroup = new QActionGroup(this);
    languageGroup->setExclusive(true);
    languageGroup->addAction(m_italianAction);
    languageGroup->addAction(m_englishAction);

    m_infoMenu = menuBar()->addMenu(QString());
    m_exportLogAction = m_infoMenu->addAction(QString(), this, &MainWindow::exportDiagnosticLog);
    m_infoMenu->addSeparator();
    m_supportAction = m_infoMenu->addAction(QString(), this, &MainWindow::showSupport);
    m_infoMenu->addSeparator();
    m_aboutAction = m_infoMenu->addAction("BTC Purchase Tracker", this, &MainWindow::showAbout);

    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::addPurchase);
    connect(m_editButton, &QPushButton::clicked, this, &MainWindow::editPurchase);
    connect(m_deleteButton, &QPushButton::clicked, this, &MainWindow::deletePurchase);
    connect(m_importButton, &QPushButton::clicked, this, &MainWindow::importCsv);
    connect(m_exportCsvButton, &QPushButton::clicked, this, &MainWindow::exportCsv);
    connect(m_exportPdfButton, &QPushButton::clicked, this, &MainWindow::exportPdf);
    connect(m_monthlySummaryButton, &QPushButton::clicked, this, &MainWindow::showMonthlySummary);
    connect(m_backupButton, &QPushButton::clicked, this, &MainWindow::backupDatabase);

    connect(m_italianAction, &QAction::triggered, this, [this] {
        changeLanguage(false);
    });
    connect(m_englishAction, &QAction::triggered, this, [this] {
        changeLanguage(true);
    });

    connect(m_yearFilter, &QComboBox::currentIndexChanged, this, [this](int) {
        refresh();
    });

    connect(m_searchMode, &QComboBox::currentIndexChanged, this, [this](int) {
        updateSearchPlaceholder();
        refresh();
    });

    connect(m_searchField, &QLineEdit::textChanged, this, [this](const QString &) {
        refresh();
    });

    auto *focusSearchAction = new QAction(this);
    focusSearchAction->setShortcut(QKeySequence::Find);
    addAction(focusSearchAction);
    connect(focusSearchAction, &QAction::triggered, this, [this] {
        m_searchField->setFocus();
        m_searchField->selectAll();
    });

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int column) {
        if (column != attachmentsColumn) editPurchase();
    });
    const auto copyIdentifier = [this](QTableWidgetItem *item) {
        if (!item || (item->column() != 6 && item->column() != hashColumn) || item->text().isEmpty()) return;
        QApplication::clipboard()->setText(item->text());
        statusBar()->showMessage(L("Copiato negli appunti", "Copied to clipboard"), 1500);
    };
    auto *copy = new QAction(m_table);
    copy->setShortcut(QKeySequence::Copy);
    copy->setShortcutContext(Qt::WidgetShortcut);
    m_table->addAction(copy);
    connect(copy, &QAction::triggered, this, [this, copyIdentifier] { copyIdentifier(m_table->currentItem()); });
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_table, &QTableWidget::customContextMenuRequested, this, [this, copyIdentifier](QPoint pos) {
        auto *item = m_table->itemAt(pos);
        if (!item || (item->column() != 6 && item->column() != hashColumn) || item->text().isEmpty()) return;
        QMenu menu(this);
        menu.addAction(L("Copia ", "Copy ") + (item->column() == hashColumn ? "Payment Hash" : "TX / ID"));
        if (menu.exec(m_table->viewport()->mapToGlobal(pos))) copyIdentifier(item);
    });

    applyLanguage();
}

void MainWindow::applyLanguage() {
    m_addButton->setText(L("+ Nuovo acquisto", "+ New purchase"));

    const bool usd = m_db.currency() == AppCurrency::Currency::UsDollar;
    m_cardEuroCaption->setText(usd
        ? L("DOLLARI SPESI", "USD SPENT")
        : L("EURO SPESI", "EURO SPENT"));
    m_cardBtcCaption->setText(L("BTC ACQUISTATI", "BTC PURCHASED"));
    m_cardSatsCaption->setText("SATOSHI");
    m_cardAverageCaption->setText(
        L("PREZZO MEDIO ", "AVERAGE PRICE ")
        + AppCurrency::pricePerBtcUnit(m_db.currency())
    );
    m_cardMonthlyAverageCaption->setText(
        L("MEDIA MENSILE DCA", "MONTHLY DCA AVERAGE")
    );

    const QString copyTip = L("Clicca per copiare", "Click to copy");
    m_totalEuro->setToolTip(copyTip);
    m_totalBtc->setToolTip(copyTip);
    m_totalSats->setToolTip(copyTip);
    m_averagePrice->setToolTip(copyTip);
    m_monthlyAverage->setToolTip(copyTip);

    m_filterLabel->setText(L("Anno:", "Year:"));
    m_yearFilter->setToolTip(L("Filtra la tabella e i totali per anno", "Filter the table and totals by year"));
    m_platformButton->setText(L("Piattaforme", "Platforms"));
    m_advancedButton->setText(L("Filtri…", "Filters…"));
    m_clearFilters->setText(L("Azzera filtri avanzati", "Clear advanced filters"));
    m_integrityAction->setText(L("Verifica integrità…", "Check integrity…"));
    m_monthlySummaryButton->setText(L("Riepilogo mensile", "Monthly summary"));
    m_monthlySummaryButton->setToolTip(L(
        "Mostra la spesa totale per ogni mese",
        "Show total spending for each month"
    ));
    const int allYearsIndex = m_yearFilter->findData(0);
    if (allYearsIndex >= 0)
        m_yearFilter->setItemText(allYearsIndex, L("Tutti gli anni", "All years"));

    m_searchLabel->setText(L("Cerca:", "Search:"));
    const int selectedSearchMode = m_searchMode->currentData().isValid()
        ? m_searchMode->currentData().toInt()
        : static_cast<int>(PurchaseSearch::Field::All);
    {
        QSignalBlocker blocker(m_searchMode);
        m_searchMode->clear();
        m_searchMode->addItem(
            L("Tutto", "All"),
            static_cast<int>(PurchaseSearch::Field::All)
        );
        m_searchMode->addItem(
            L("Data", "Date"),
            static_cast<int>(PurchaseSearch::Field::Date)
        );
        m_searchMode->addItem(
            "Exchange",
            static_cast<int>(PurchaseSearch::Field::Site)
        );
        m_searchMode->addItem(
            L("Importo", "Amount"),
            static_cast<int>(PurchaseSearch::Field::Amount)
        );
        m_searchMode->addItem(
            "BTC / sats",
            static_cast<int>(PurchaseSearch::Field::Bitcoin)
        );
        m_searchMode->addItem(
            "TX / ID",
            static_cast<int>(PurchaseSearch::Field::Transaction)
        );
        m_searchMode->addItem("Payment Hash", static_cast<int>(PurchaseSearch::Field::PaymentHash));
        m_searchMode->addItem(L("Note", "Notes"),
            static_cast<int>(PurchaseSearch::Field::Notes));
        const int wantedIndex = m_searchMode->findData(selectedSearchMode);
        m_searchMode->setCurrentIndex(wantedIndex >= 0 ? wantedIndex : 0);
    }
    m_searchMode->setToolTip(L(
        "Scegli il campo in cui cercare",
        "Choose the field to search"
    ));
    m_searchField->setToolTip(L(
        "La ricerca si combina con il filtro dell'anno (%1)",
        "Search is combined with the year filter (%1)"
    ).arg(QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
    updateSearchPlaceholder();

    m_chartTitle->setText(L("ANDAMENTO PREZZO DI ACQUISTO", "PURCHASE PRICE TREND"));
    m_priceChart->setToolTip(L("Clicca un punto per selezionare l’acquisto nell’elenco.",
                              "Click a point to select the purchase in the table."));
    if (m_priceChart)
        m_priceChart->setCurrency(m_db.currency());

    m_table->setHorizontalHeaderLabels({
        L("Data", "Date"),
        L("Sito / exchange", "Site / exchange"),
        AppCurrency::code(m_db.currency()),
        "BTC",
        "Satoshi",
        L("Prezzo/BTC", "Price/BTC"),
        L("TX / ID transazione", "TX / Transaction ID"),
        "Payment Hash",
        L("Note", "Notes"),
        L("Allegati", "Attachments")
    });
    m_table->horizontalHeaderItem(5)->setToolTip(L(
        "Prezzo effettivo per 1 BTC: importo registrato diviso per i BTC registrati.",
        "Effective price per 1 BTC: recorded amount divided by recorded BTC."
    ));

    m_editButton->setText(L("Modifica", "Edit"));
    m_deleteButton->setText(L("Elimina", "Delete"));
    m_importButton->setText(L("Importa CSV", "Import CSV"));
    m_exportCsvButton->setText(L("Esporta CSV", "Export CSV"));
    m_exportPdfButton->setText(L("Esporta PDF", "Export PDF"));
    m_backupButton->setText(L("Backup completo", "Full backup"));
    m_restoreBackupAction->setText(L("Ripristina backup…", "Restore backup…"));

    setLocale(AppLanguage::locale());
    m_databaseMenu->setTitle(L("Archivio", "Archive"));
    m_newArchiveAction->setText(L("Nuovo archivio…", "New archive…"));
    m_openArchiveAction->setText(L("Apri archivio…", "Open archive…"));
    m_fullBackupAction->setText(L("Crea backup completo…", "Create full backup…"));
    m_showPathAction->setText(L("Mostra percorso archivio", "Show archive path"));
    m_changeFolderAction->setText(L("Cambia cartella…", "Change folder…"));

    m_settingsMenu->setTitle(L("Impostazioni", "Settings"));
    m_dateFormatMenu->setTitle(L("Formato data", "Date format"));
    int dateIndex = 0;
    for (auto *action : {m_dateDmyAction, m_dateMdyAction, m_dateIsoAction}) {
        const auto format = static_cast<AppFormatting::DateFormat>(dateIndex++);
        action->setText(AppFormatting::dateFormatLabel(format));
        action->setChecked(AppFormatting::dateFormat() == format);
    }
    m_themeMenu->setTitle(L("Tema", "Theme"));
    m_lightThemeAction->setText(L("Chiaro", "Light"));
    m_darkThemeAction->setText(L("Scuro", "Dark"));
    m_lightThemeAction->setChecked(!AppTheme::isDark());
    m_darkThemeAction->setChecked(AppTheme::isDark());
    m_languageMenu->setTitle(L("Lingua", "Language"));
    m_italianAction->setText("Italiano");
    m_englishAction->setText("English");
    m_italianAction->setChecked(!AppLanguage::isEnglish());
    m_englishAction->setChecked(AppLanguage::isEnglish());
    m_resetAction->setText(L("Ripristina applicazione…", "Reset application…"));

    m_infoMenu->setTitle("Info");
    m_exportLogAction->setText(L("Esporta log diagnostico…", "Export diagnostic log…"));
    m_supportAction->setText(L("Supporta il progetto", "Support the project"));
    m_aboutAction->setText("BTC Purchase Tracker");

    if (!m_db.filePath().isEmpty())
        m_dbPath->setText(L("Archivio: ", "Archive: ") + m_db.filePath());
}

void MainWindow::updateSearchPlaceholder() {
    if (!m_searchMode || !m_searchField)
        return;

    const auto field = static_cast<PurchaseSearch::Field>(
        m_searchMode->currentData().toInt()
    );

    switch (field) {
    case PurchaseSearch::Field::Date:
        m_searchField->setPlaceholderText(L("es. ", "e.g. ")
            + AppFormatting::date(QDate(2026, 9, 15)) + ", 2026-09-15");
        break;
    case PurchaseSearch::Field::Site:
        m_searchField->setPlaceholderText(L(
            "Nome dell'exchange",
            "Exchange name"
        ));
        break;
    case PurchaseSearch::Field::Amount:
        m_searchField->setPlaceholderText(L("es. 100 oppure ", "e.g. 100 or ") + AppFormatting::amount(10000));
        break;
    case PurchaseSearch::Field::Bitcoin:
        m_searchField->setPlaceholderText(L(
            "BTC decimali oppure satoshi interi",
            "Decimal BTC or whole satoshi"
        ));
        break;
    case PurchaseSearch::Field::Transaction:
        m_searchField->setPlaceholderText(L(
            "TX / ID completo o parziale",
            "Full or partial TX / ID"
        ));
        break;
    case PurchaseSearch::Field::PaymentHash:
        m_searchField->setPlaceholderText(L("Payment Hash completo o parziale", "Full or partial Payment Hash"));
        break;
    case PurchaseSearch::Field::Notes:
        m_searchField->setPlaceholderText(L("Testo delle note o ID ordine", "Notes text or order ID"));
        break;
    case PurchaseSearch::Field::All:
        m_searchField->setPlaceholderText(L(
            "Cerca in tutti i campi",
            "Search all fields"
        ));
        break;
    }
}

void MainWindow::changeLanguage(bool english) {
    const AppLanguage::Language language = english
        ? AppLanguage::Language::English
        : AppLanguage::Language::Italian;

    if (AppLanguage::current() == language) {
        applyLanguage();
        return;
    }

    AppLanguage::setCurrent(language);
    DiagnosticLog::info(english
        ? QStringLiteral("Interface language changed: EN")
        : QStringLiteral("Interface language changed: IT"));
    applyLanguage();
    refresh();
}

void MainWindow::changeDateFormat(int format) {
    AppFormatting::setDateFormat(static_cast<AppFormatting::DateFormat>(format));
    applyLanguage();
    refresh();
}

void MainWindow::resetApplication() {
    QMessageBox first(this);
    first.setIcon(QMessageBox::Warning);
    first.setWindowTitle(L("Ripristina applicazione", "Reset application"));
    first.setText(L(
        "Vuoi ripristinare completamente BTC Purchase Tracker?",
        "Do you want to completely reset BTC Purchase Tracker?"
    ));
    first.setInformativeText(L(
        "Il database corrente e il CSV automatico verranno eliminati definitivamente. I file nella cartella Allegati saranno conservati. "
        "Saranno cancellate anche tutte le impostazioni dell'applicazione.\n\n"
        "I backup manuali e i file CSV/PDF esportati NON verranno eliminati. "
        "Il log diagnostico tecnico verrà conservato.",
        "The current database and automatic CSV will be permanently deleted. Files in the Allegati folder will be kept. "
        "All application settings will also be cleared.\n\n"
        "Manual backups and exported CSV/PDF files will NOT be deleted. "
        "The technical diagnostic log will be kept."
    ));
    auto *continueButton = first.addButton(
        L("Continua", "Continue"), QMessageBox::DestructiveRole
    );
    auto *cancelButton = first.addButton(QMessageBox::Cancel);
    first.setDefaultButton(cancelButton);
    first.setEscapeButton(cancelButton);
    first.exec();
    if (first.clickedButton() != continueButton)
        return;

    QMessageBox second(this);
    second.setIcon(QMessageBox::Critical);
    second.setWindowTitle(L("Conferma eliminazione", "Confirm deletion"));
    second.setText(L(
        "ULTIMA CONFERMA: tutti gli acquisti presenti nel database corrente saranno persi.",
        "FINAL CONFIRMATION: all purchases in the current database will be lost."
    ));
    auto *deleteButton = second.addButton(
        L("ELIMINA TUTTO", "DELETE EVERYTHING"), QMessageBox::DestructiveRole
    );
    auto *cancelButton2 = second.addButton(QMessageBox::Cancel);
    second.setDefaultButton(cancelButton2);
    second.setEscapeButton(cancelButton2);
    second.exec();
    if (second.clickedButton() != deleteButton)
        return;

    DiagnosticLog::warning(QStringLiteral("Application reset confirmed"));

    const QString databasePath = m_db.filePath();
    const QString automaticCsvPath = databasePath.isEmpty()
        ? QString()
        : QFileInfo(databasePath).absoluteDir().filePath(kAutoCsvName);

    // Chiudiamo SQLite prima della cancellazione: è indispensabile soprattutto
    // su Windows, dove un file aperto non può essere rimosso in sicurezza.
    m_db.close();

    if (!databasePath.isEmpty() && QFile::exists(databasePath) && !QFile::remove(databasePath)) {
        DiagnosticLog::error(QStringLiteral("Application reset failed: database file could not be removed"));
        QMessageBox::critical(
            this,
            L("Ripristino non riuscito", "Reset failed"),
            L(
                "Non è stato possibile eliminare il database. Nessuna impostazione è stata cancellata.",
                "The database could not be deleted. No application settings were cleared."
            ) + QStringLiteral("\n\n") + databasePath
        );
        // Proviamo a riaprire il database per lasciare l'app in uno stato usabile.
        QString reopenError;
        if (!m_db.open(databasePath, &reopenError)) {
            DiagnosticLog::error(QStringLiteral("Database reopen after failed reset also failed: %1").arg(reopenError));
            QMessageBox::critical(
                this,
                L("Errore database", "Database error"),
                reopenError
            );
            QMetaObject::invokeMethod(qApp, &QApplication::quit, Qt::QueuedConnection);
        }
        return;
    }

    if (!automaticCsvPath.isEmpty() && QFile::exists(automaticCsvPath))
        QFile::remove(automaticCsvPath);

    // QSettings è persistente anche se si elimina o si riestrae l'eseguibile:
    // su Windows normalmente risiede nel Registro, su Linux nella config utente.
    // clear() è quindi ciò che rende il prossimo avvio una vera "prima apertura".
    QSettings settings(kOrg, kApp);
    settings.clear();
    settings.sync();

    DiagnosticLog::info(QStringLiteral("Application reset completed; diagnostic log retained"));

    QMessageBox::information(
        this,
        L("Ripristino completato", "Reset complete"),
        L(
            "L'applicazione è stata ripristinata. Ora verrà chiusa.\n\n"
            "Al prossimo avvio potrai creare un archivio, aprirne uno esistente o ripristinare un backup.",
            "The application has been reset and will now close.\n\n"
            "On the next launch you can create an archive, open an existing one or restore a backup."
        )
    );

    QMetaObject::invokeMethod(qApp, &QApplication::quit, Qt::QueuedConnection);
}

void MainWindow::exportDiagnosticLog() {
    DiagnosticLog::info(QStringLiteral("Diagnostic log export requested"));

    QString path = QFileDialog::getSaveFileName(
        this,
        L("Esporta log diagnostico", "Export diagnostic log"),
        QStringLiteral("btc-purchase-tracker-diagnostic.log"),
        L("File log (*.log);;Tutti i file (*)", "Log files (*.log);;All files (*)")
    );
    if (path.isEmpty()) {
        DiagnosticLog::info(QStringLiteral("Diagnostic log export cancelled"));
        return;
    }
    if (!path.endsWith(QStringLiteral(".log"), Qt::CaseInsensitive))
        path += QStringLiteral(".log");

    QString error;
    if (!DiagnosticLog::exportSnapshot(path, &error)) {
        DiagnosticLog::error(QStringLiteral("Diagnostic log export failed: %1").arg(error));
        QMessageBox::critical(
            this,
            L("Errore", "Error"),
            L("Impossibile esportare il log diagnostico:\n\n", "Unable to export the diagnostic log:\n\n") + error
        );
        return;
    }

    QMessageBox::information(
        this,
        L("Log diagnostico esportato", "Diagnostic log exported"),
        L(
            "Log salvato correttamente.\n\n"
            "Contiene solo eventi tecnici dell'applicazione e non include importi, BTC/sats, note, TX/ID, Payment Hash, contenuti degli allegati o la BOLT12 Offer.",
            "Log saved successfully.\n\n"
            "It contains only technical application events and does not include amounts, BTC/sats, notes, TX/IDs, Payment Hashes, attachment contents or the BOLT12 Offer."
        )
    );
}

void MainWindow::showSupport() {
    static const QString kBolt12Offer = QStringLiteral(
        "lno1zrxq8pjw7qjlm68mtp7e3yvxee4y5xrgjhhyf2fxhlphpckrvevh50u0qfkkfnmh2d739044ttxpgpapuydfhdfyw3ydpxg4pxv744ht0alhwqszcnlggl8f30d2znup025rkfk273yacql657rhcqsnjejfpwlsu68sqveshamd756lt74t64ndh3s73lhk84ycy2w849spgnp0qcf7e34z7urtk342w344s53squgvk5wew52pzugqq06apaddtxkue25tj2chn6y5wc74u5dku38ghp0nd6l2p7c7xvy3uqqsnux4s49xwspgcgszj7mack5aqv"
    );

    QDialog dialog(this);
    dialog.setWindowTitle(L("Supporta il progetto", "Support the project"));
    dialog.setModal(true);
    dialog.setMinimumWidth(460);

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(14);

    auto *title = new QLabel(L("⚡ Offrimi sats", "⚡ Tip sats"), &dialog);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *description = new QLabel(
        L(
            "Se BTC Purchase Tracker ti è utile, puoi supportare il progetto con un'offerta in sats via Lightning.",
            "If BTC Purchase Tracker is useful to you, you can support the project with a tip in sats via Lightning."
        ),
        &dialog
    );
    description->setWordWrap(true);
    description->setAlignment(Qt::AlignCenter);

    auto *qrLabel = new QLabel(&dialog);
    const QPixmap qrPixmap(QStringLiteral(":/support/phoenix_bolt12_offer.png"));
    qrLabel->setPixmap(qrPixmap);
    qrLabel->setAlignment(Qt::AlignCenter);
    qrLabel->setToolTip("BOLT12");

    auto *offerType = new QLabel(
        L("BOLT12 Offer · Phoenix", "BOLT12 Offer · Phoenix"),
        &dialog
    );
    QFont offerFont = offerType->font();
    offerFont.setBold(true);
    offerType->setFont(offerFont);
    offerType->setAlignment(Qt::AlignCenter);

    auto *copyButton = new QPushButton(
        L("Copia BOLT12 Offer", "Copy BOLT12 Offer"),
        &dialog
    );
    connect(copyButton, &QPushButton::clicked, &dialog, [copyButton] {
        QApplication::clipboard()->setText(kBolt12Offer);
        copyButton->setText(L("✓ Copiata", "✓ Copied"));
    });

    auto *note = new QLabel(
        L(
            "Scansiona il QR con un wallet Lightning compatibile oppure copia la BOLT12 Offer.",
            "Scan the QR with a compatible Lightning wallet or copy the BOLT12 Offer."
        ),
        &dialog
    );
    note->setWordWrap(true);
    note->setAlignment(Qt::AlignCenter);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setText(L("Chiudi", "Close"));
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    layout->addWidget(title);
    layout->addWidget(description);
    layout->addWidget(qrLabel, 0, Qt::AlignCenter);
    layout->addWidget(offerType);
    layout->addWidget(copyButton);
    layout->addWidget(note);
    layout->addSpacing(4);
    layout->addWidget(buttons);

    dialog.exec();
}

void MainWindow::showAbout() {
    QDialog dialog(this);
    dialog.setWindowTitle("BTC Purchase Tracker · 1.7.0");
    dialog.setModal(true);
    dialog.setMinimumWidth(500);

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 20);
    layout->setSpacing(14);

    auto *title = new QLabel("₿  BTC Purchase Tracker", &dialog);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 5);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *version = new QLabel(L("Versione 1.7.0", "Version 1.7.0"), &dialog);
    version->setAlignment(Qt::AlignCenter);

    auto *description = new QLabel(
        L(
            "Un semplice tracker offline per registrare gli acquisti Bitcoin nel tempo.<br>"
            "Nessun account, nessun cloud, nessun collegamento al wallet.<br>"
            "I tuoi dati restano sul tuo computer.",
            "A simple offline tracker for recording Bitcoin purchases over time.<br>"
            "No account, no cloud, no wallet connection.<br>"
            "Your data stays on your computer."
        ),
        &dialog
    );
    description->setTextFormat(Qt::RichText);
    description->setWordWrap(true);
    description->setAlignment(Qt::AlignCenter);

    auto *thanks = new QLabel(
        L(
            "Grazie per aver scaricato e utilizzato BTC Purchase Tracker.",
            "Thank you for downloading and using BTC Purchase Tracker."
        ),
        &dialog
    );
    thanks->setWordWrap(true);
    thanks->setAlignment(Qt::AlignCenter);

    auto *disclaimer = new QLabel(
        L(
            "BTC Purchase Tracker non è un wallet e non fornisce consulenza finanziaria.",
            "BTC Purchase Tracker is not a wallet and does not provide financial advice."
        ),
        &dialog
    );
    disclaimer->setWordWrap(true);
    disclaimer->setAlignment(Qt::AlignCenter);

    const QString contactAddress = QStringLiteral("darkvector.shimmy735@passfwd.com");
    auto *contactCaption = new QLabel(
        L("Contatta lo sviluppatore", "Contact the developer"), &dialog);
    contactCaption->setObjectName("contactCaption");
    contactCaption->setAlignment(Qt::AlignCenter);

    auto *contactEmail = new QLabel(
        QStringLiteral("<a href=\"mailto:%1\" style=\"color:%2;\">%1</a>")
            .arg(contactAddress, dialog.palette().color(QPalette::Text).name()), &dialog);
    contactEmail->setObjectName("contactEmail");
    contactEmail->setTextFormat(Qt::RichText);
    contactEmail->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    contactEmail->setAlignment(Qt::AlignCenter);
    connect(contactEmail, &QLabel::linkActivated, &dialog, [&dialog](const QString &link) {
        if (!QDesktopServices::openUrl(QUrl(link)))
            QMessageBox::information(&dialog,
                L("Contatto email", "Email contact"),
                L("Impossibile aprire il programma di posta. Usa Copia email e incolla l'indirizzo nel tuo servizio di posta.",
                  "Unable to open the email application. Use Copy email and paste the address into your email service."));
    });

    auto *copyContactEmail = new QPushButton(L("Copia email", "Copy email"), &dialog);
    copyContactEmail->setObjectName("copyContactEmail");
    connect(copyContactEmail, &QPushButton::clicked, &dialog, [contactAddress] {
        QApplication::clipboard()->setText(contactAddress);
    });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setText(L("Chiudi", "Close"));
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    layout->addWidget(title);
    layout->addWidget(version);
    layout->addSpacing(4);
    layout->addWidget(description);
    layout->addSpacing(4);
    layout->addWidget(thanks);
    layout->addSpacing(4);
    layout->addWidget(contactCaption);
    layout->addWidget(contactEmail);
    layout->addWidget(copyContactEmail, 0, Qt::AlignCenter);
    layout->addSpacing(4);
    layout->addWidget(disclaimer);
    layout->addSpacing(4);
    layout->addWidget(buttons);

    dialog.exec();
}

void MainWindow::refresh() {
    QString error;
    const auto allRows = m_db.purchases(&error);
    if (!error.isEmpty()) {
        DiagnosticLog::error(QStringLiteral("Database refresh failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore database", "Database error"), error);
        return;
    }

    // Ricostruisce l'elenco degli anni presenti senza perdere il filtro selezionato.
    int selectedYear = 0;
    if (m_yearFilter)
        selectedYear = m_yearFilter->currentData().toInt();

    QSet<int> yearSet;
    for (const auto &p : allRows) {
        if (p.date.isValid())
            yearSet.insert(p.date.year());
    }

    QList<int> years = yearSet.values();
    std::sort(years.begin(), years.end(), std::greater<int>());

    {
        QSignalBlocker blocker(m_yearFilter);
        m_yearFilter->clear();
        m_yearFilter->addItem(L("Tutti gli anni", "All years"), 0);

        for (const int year : years)
            m_yearFilter->addItem(QString::number(year), year);

        const int wantedIndex = m_yearFilter->findData(selectedYear);
        m_yearFilter->setCurrentIndex(wantedIndex >= 0 ? wantedIndex : 0);
    }

    selectedYear = m_yearFilter->currentData().toInt();

    m_siteNames = ArchiveAnalysis::suggestions(allRows);
    m_filterSummary->setText(ArchiveViews::describe(m_advanced));
    m_filterSummary->setVisible(m_advanced.active());
    m_clearFilters->setVisible(m_advanced.active());
    QVector<Purchase> rows = filteredPurchases(allRows, selectedYear);

    qint64 amountCents = 0;
    qint64 sats = 0;

    for (const auto &p : rows) {
        amountCents += p.euroCents;
        sats += p.sats;
    }

    int purchasesInSelectedYear = 0;
    for (const auto &p : allRows) {
        if (selectedYear == 0 || p.date.year() == selectedYear)
            ++purchasesInSelectedYear;
    }

    const bool searchActive = m_advanced.active() || !m_searchField->text().trimmed().isEmpty();
    const auto purchaseCountText = [](int count) {
        if (AppLanguage::isEnglish())
            return count == 1
                ? QStringLiteral("1 purchase")
                : QString("%1 purchases").arg(AppFormatting::integer(count));
        return count == 1
            ? QStringLiteral("1 acquisto")
            : QString("%1 acquisti").arg(AppFormatting::integer(count));
    };
    m_resultsLabel->setText(searchActive
        ? (AppLanguage::isEnglish()
            ? QString("%1 of %2").arg(AppFormatting::integer(rows.size())).arg(purchaseCountText(purchasesInSelectedYear))
            : QString("%1 di %2").arg(AppFormatting::integer(rows.size())).arg(purchaseCountText(purchasesInSelectedYear)))
        : purchaseCountText(rows.size()));

    m_table->setSortingEnabled(false);
    m_table->setRowCount(rows.size());
    m_emptyState->setText(allRows.isEmpty()
        ? L("Non hai ancora registrato acquisti. Premi Nuovo acquisto per iniziare.",
            "You have not recorded any purchases yet. Click New purchase to get started.")
        : L("Nessun acquisto corrisponde ai filtri di ricerca.", "No purchases match your search filters."));
    m_emptyState->setVisible(rows.isEmpty());

    const auto currency = m_db.currency();
    QVector<PurchaseChartPoint> chartPoints;
    chartPoints.reserve(rows.size());

    for (int r = 0; r < rows.size(); ++r) {
        const auto &p = rows[r];

        auto set = [&](int c, const QString &text) {
            auto *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            item->setData(Qt::UserRole, p.id);
            m_table->setItem(r, c, item);
        };

        auto setSortable = [&](int c, const QString &text, auto sortValue) {
            auto *item = new SortableNumberItem(text, sortValue);
            item->setTextAlignment(Qt::AlignCenter);
            item->setData(Qt::UserRole, p.id);
            m_table->setItem(r, c, item);
        };

        setSortable(0, AppFormatting::date(p.date), p.date.toJulianDay());
        set(1, p.site);
        setSortable(2, CsvUtils::formatMoney(p.euroCents, m_db.currency()), p.euroCents);
        setSortable(3, AppFormatting::btc(p.sats), p.sats);
        setSortable(4, AppFormatting::integer(p.sats), p.sats);
        if (p.euroCents > 0 && p.sats > 0) {
            // Calcola il valore una volta sola per la tabella e per il grafico.
            const double price = static_cast<double>(
                static_cast<long double>(p.euroCents) * 1000000.0L /
                static_cast<long double>(p.sats)
            );
            setSortable(5, formatPurchasePrice(price, currency), price);
            chartPoints.append({p.date, price, p.euroCents, p.id, p.site, p.sats});
        } else {
            setSortable(5, QStringLiteral("—"), 0.0);
        }
        set(6, p.txid);
        set(hashColumn, p.paymentHash);
        if (!p.paymentHash.isEmpty())
            m_table->item(r, hashColumn)->setToolTip(p.paymentHash.toHtmlEscaped()
                + L("\nClic destro per copiare", "\nRight-click to copy"));
        QString preview = p.notes.simplified();
        if (preview.size() > 70) preview = preview.left(70) + QStringLiteral("…");
        set(notesColumn, preview);
        m_table->item(r, notesColumn)->setToolTip("<qt>" + p.notes.toHtmlEscaped().replace("\n", "<br>") + "</qt>");
        QStringList types;
        if (!p.screenshot.isEmpty()) types << "Screenshot";
        if (!p.transactionJson.isEmpty()) types << "JSON";
        set(attachmentsColumn, types.join(" · "));
        if (!types.isEmpty()) {
            auto *item = m_table->item(r, attachmentsColumn);
            item->setData(Qt::UserRole + 1, p.screenshot);
            item->setData(Qt::UserRole + 2, p.transactionJson);
            item->setData(Qt::UserRole + 3, m_db.filePath());
            item->setToolTip(L("Clicca sul tipo di allegato per aprirlo.",
                               "Click an attachment type to open it."));
        }
    }

    m_table->setSortingEnabled(true);

    m_totalEuro->setText(CsvUtils::formatMoney(amountCents, m_db.currency()));
    m_totalBtc->setText(AppFormatting::btc(sats) + " BTC");
    m_totalSats->setText(AppFormatting::integer(sats) + " sats");
    m_totalSats->setObjectName("totalSatoshi");

    const MonthlySummary monthlySummary = MonthlyStats::calculate(
        rows, selectedYear, QDate::currentDate(), m_advanced.from, m_advanced.to
    );
    if (!rows.isEmpty() && !monthlySummary.months.isEmpty()) {
        m_monthlyAverage->setText(
            CsvUtils::formatMoney(monthlySummary.averageCents, m_db.currency())
        );
        m_monthlyAverage->setProperty(
            "clipboardValue",
            AppFormatting::amount(monthlySummary.averageCents)
        );
    } else {
        m_monthlyAverage->setText("—");
        m_monthlyAverage->setProperty("clipboardValue", QString());
    }

    // Prezzo medio di acquisto: valuta investita / BTC acquistati.
    // È solo un valore di visualizzazione: i dati salvati restano interi
    // (centesimi della valuta scelta e satoshi).
    double averageFiatPerBtc = 0.0;

    if (sats > 0) {
        const long double average =
            static_cast<long double>(amountCents) * 1000000.0L /
            static_cast<long double>(sats);

        averageFiatPerBtc = static_cast<double>(average);

        m_averagePrice->setText(
            AppCurrency::formatMajor(averageFiatPerBtc, m_db.currency(), 2)
        );

        const QString averageClipboard = AppFormatting::decimal(averageFiatPerBtc, 2, false);
        m_averagePrice->setProperty("clipboardValue", averageClipboard);
    } else {
        m_averagePrice->setText("—");
        m_averagePrice->setProperty("clipboardValue", QString());
    }

    if (m_priceChart)
        m_priceChart->setData(chartPoints, averageFiatPerBtc);

    // Valori puliti copiati negli appunti al clic sui totali.
    m_totalEuro->setProperty(
        "clipboardValue",
        AppFormatting::amount(amountCents)
    );
    m_totalBtc->setProperty(
        "clipboardValue",
        AppFormatting::btc(sats, false)
    );
    m_totalSats->setProperty(
        "clipboardValue",
        QString::number(sats)
    );

    m_dbPath->setText(L("Archivio: ", "Archive: ") + m_db.filePath());
}

QVector<Purchase> MainWindow::filteredPurchases(
    const QVector<Purchase> &allRows,
    int selectedYear
) const {
    QVector<Purchase> filtered;
    filtered.reserve(allRows.size());

    const QString query = m_searchField
        ? m_searchField->text().trimmed()
        : QString();
    const auto field = m_searchMode
        ? static_cast<PurchaseSearch::Field>(m_searchMode->currentData().toInt())
        : PurchaseSearch::Field::All;

    for (const auto &purchase : allRows) {
        if (selectedYear != 0 && purchase.date.year() != selectedYear)
            continue;
        if (!m_advanced.matches(purchase)) continue;
        if (!PurchaseSearch::matches(purchase, query, field, m_db.currency()))
            continue;
        filtered.push_back(purchase);
    }

    return filtered;
}

qint64 MainWindow::selectedId() const {
    const auto rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) return -1;
    auto *item = m_table->item(rows.first().row(), 0);
    return item ? item->data(Qt::UserRole).toLongLong() : -1;
}

Purchase MainWindow::selectedPurchase() const {
    const qint64 id = selectedId();
    for (const auto &p : m_db.purchases()) if (p.id == id) return p;
    return {};
}

bool MainWindow::confirmIdentifiers(const Purchase &p) {
    QStringList duplicates;
    if (m_db.txidExists(p.txid, p.id)) duplicates << "TX / ID";
    if (m_db.paymentHashExists(p.paymentHash, p.id)) duplicates << "Payment Hash";
    return duplicates.isEmpty() || QMessageBox::question(this,
        L("Identificativo già presente", "Identifier already exists"),
        L("Già presente in un altro acquisto (%1). Salvare comunque?",
          "Already used by another purchase (%1). Save anyway?").arg(duplicates.join(", ")),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

void MainWindow::addPurchase() {
    PurchaseDialog dlg(this, m_db.currency(), nullptr, m_db.filePath(), m_siteNames);
    if (dlg.exec() != QDialog::Accepted) return;
    Purchase p = dlg.purchase();
    if (!confirmIdentifiers(p)) return;
    QString error;
    if (!m_db.addPurchase(p, &error)) {
        DiagnosticLog::error(QStringLiteral("Add purchase failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore", "Error"), error);
        return;
    }
    DiagnosticLog::info(QStringLiteral("Purchase added"));

    QString csvError;
    if (!writeAutomaticCsvBackup(m_db, &csvError)) {
        DiagnosticLog::warning(QStringLiteral("Automatic CSV backup failed after add: %1").arg(csvError));
        QMessageBox::warning(
            this,
            L("Backup CSV automatico", "Automatic CSV backup"),
            L(
                "L'operazione è stata salvata nel database, ma non è stato possibile aggiornare il CSV automatico:\n\n",
                "The operation was saved to the database, but the automatic CSV backup could not be updated:\n\n"
            ) + csvError
        );
    }
    refresh();
}

void MainWindow::editPurchase() {
    Purchase p = selectedPurchase();
    if (p.id < 0) {
        QMessageBox::information(
            this,
            L("Selezione", "Selection"),
            L("Seleziona prima un acquisto.", "Select a purchase first.")
        );
        return;
    }

    PurchaseDialog dlg(this, m_db.currency(), &p, m_db.filePath(), m_siteNames);
    if (dlg.exec() != QDialog::Accepted) return;
    Purchase updated = dlg.purchase();

    if (!confirmIdentifiers(updated)) return;
    QString error;
    if (!m_db.updatePurchase(updated, &error)) {
        DiagnosticLog::error(QStringLiteral("Edit purchase failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore", "Error"), error);
        return;
    }
    DiagnosticLog::info(QStringLiteral("Purchase edited"));

    QString csvError;
    if (!writeAutomaticCsvBackup(m_db, &csvError)) {
        DiagnosticLog::warning(QStringLiteral("Automatic CSV backup failed after edit: %1").arg(csvError));
        QMessageBox::warning(
            this,
            L("Backup CSV automatico", "Automatic CSV backup"),
            L(
                "L'operazione è stata salvata nel database, ma non è stato possibile aggiornare il CSV automatico:\n\n",
                "The operation was saved to the database, but the automatic CSV backup could not be updated:\n\n"
            ) + csvError
        );
    }
    refresh();
}

void MainWindow::deletePurchase() {
    Purchase p = selectedPurchase();
    if (p.id < 0) {
        QMessageBox::information(
            this,
            L("Selezione", "Selection"),
            L("Seleziona prima un acquisto.", "Select a purchase first.")
        );
        return;
    }

    const QString question = AppLanguage::isEnglish()
        ? QString("Delete the purchase from %1 on %2?").arg(AppFormatting::date(p.date), p.site)
        : QString("Eliminare l'acquisto del %1 su %2?").arg(AppFormatting::date(p.date), p.site);

    if (QMessageBox::question(
            this,
            L("Conferma eliminazione", "Confirm deletion"),
            question
        ) != QMessageBox::Yes) return;

    QString error;
    if (!m_db.deletePurchase(p.id, &error)) {
        DiagnosticLog::error(QStringLiteral("Delete purchase failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore", "Error"), error);
        return;
    }
    DiagnosticLog::info(QStringLiteral("Purchase deleted"));

    QString csvError;
    if (!writeAutomaticCsvBackup(m_db, &csvError)) {
        DiagnosticLog::warning(QStringLiteral("Automatic CSV backup failed after delete: %1").arg(csvError));
        QMessageBox::warning(
            this,
            L("Backup CSV automatico", "Automatic CSV backup"),
            L(
                "L'operazione è stata salvata nel database, ma non è stato possibile aggiornare il CSV automatico:\n\n",
                "The operation was saved to the database, but the automatic CSV backup could not be updated:\n\n"
            ) + csvError
        );
    }
    refresh();
}

void MainWindow::importCsv() {
    const QString filter = L("File CSV (*.csv);;Tutti i file (*)", "CSV files (*.csv);;All files (*)");
    const QString path = QFileDialog::getOpenFileName(
        this,
        L("Importa CSV", "Import CSV"),
        QString(),
        filter
    );
    if (path.isEmpty()) return;

    DiagnosticLog::info(QStringLiteral("CSV import started"));
    const auto result = CsvUtils::importFile(path, m_db);
    int missing = 0;
    for (const auto &p : result.validRows) {
        if (!p.screenshot.isEmpty() && p.screenshotSource.isEmpty()
            && !Attachments::verify(m_db.filePath(), p.screenshot, nullptr)) ++missing;
        if (!p.transactionJson.isEmpty() && p.jsonSource.isEmpty()
            && !Attachments::verify(m_db.filePath(), p.transactionJson, nullptr)) ++missing;
    }
    if (missing > 0)
        QMessageBox::information(this, L("Allegati nel CSV", "CSV attachments"),
            L("Allegati non disponibili (%1). Puoi ricollegarli da Modifica acquisto. "
              "Per trasferire tutto usa il backup completo.",
              "Unavailable attachments (%1). Reattach them in Edit purchase. "
              "Use Full backup to transfer everything.").arg(missing));
    if (result.validRows.isEmpty()) {
        DiagnosticLog::warning(QStringLiteral("CSV import found no valid rows | duplicates=%1 | errors=%2")
            .arg(result.duplicateRows).arg(result.errors.size()));
        QString msg = L("Nessuna riga valida da importare.", "No valid rows to import.");
        if (result.duplicateRows)
            msg += L("\nDuplicati ignorati (TX/ID o Payment Hash) %1", "\nDuplicates skipped (TX/ID or Payment Hash) %1").arg(result.duplicateRows);
        if (!result.errors.isEmpty()) msg += "\n\n" + result.errors.mid(0,10).join("\n");
        QMessageBox::warning(this, L("Importazione CSV", "CSV import"), msg);
        return;
    }

    QString summary = AppLanguage::isEnglish()
        ? QString("Valid rows: %1\nDuplicate rows skipped (TX/ID or Payment Hash): %2\nRows with errors: %3")
              .arg(result.validRows.size()).arg(result.duplicateRows).arg(result.errors.size())
        : QString("Righe valide: %1\nDuplicati ignorati (TX/ID o Payment Hash): %2\nRighe con errori: %3")
              .arg(result.validRows.size()).arg(result.duplicateRows).arg(result.errors.size());

    if (!result.errors.isEmpty())
        summary += L("\n\nPrimi errori:\n", "\n\nFirst errors:\n") + result.errors.mid(0,8).join("\n");

    summary += L("\n\nImportare le righe valide?", "\n\nImport the valid rows?");

    if (QMessageBox::question(
            this,
            L("Anteprima importazione CSV", "CSV import preview"),
            summary
        ) != QMessageBox::Yes) return;

    QString error;
    if (!m_db.addPurchasesTransaction(result.validRows, &error)) {
        DiagnosticLog::error(QStringLiteral("CSV import database transaction failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore importazione", "Import error"), error);
        return;
    }
    DiagnosticLog::info(QStringLiteral("CSV import completed | rows=%1 | duplicates=%2 | parse_errors=%3")
        .arg(result.validRows.size()).arg(result.duplicateRows).arg(result.errors.size()));

    QString csvError;
    if (!writeAutomaticCsvBackup(m_db, &csvError)) {
        DiagnosticLog::warning(QStringLiteral("Automatic CSV backup failed after import: %1").arg(csvError));
        QMessageBox::warning(
            this,
            L("Backup CSV automatico", "Automatic CSV backup"),
            L(
                "L'operazione è stata salvata nel database, ma non è stato possibile aggiornare il CSV automatico:\n\n",
                "The operation was saved to the database, but the automatic CSV backup could not be updated:\n\n"
            ) + csvError
        );
    }

    refresh();
    QMessageBox::information(
        this,
        L("Importazione completata", "Import complete"),
        AppLanguage::isEnglish()
            ? QString("Imported %1 rows.").arg(result.validRows.size())
            : QString("Importate %1 righe.").arg(result.validRows.size())
    );
}

void MainWindow::showMonthlySummary() {
    QString error;
    const auto purchases = m_db.purchases(&error);
    if (!error.isEmpty()) {
        DiagnosticLog::error(QStringLiteral("Monthly summary query failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore database", "Database error"), error);
        return;
    }

    const int selectedYear = m_yearFilter
        ? m_yearFilter->currentData().toInt()
        : 0;
    const QVector<Purchase> filtered = filteredPurchases(purchases, selectedYear);
    const MonthlySummary summary = MonthlyStats::calculate(
        filtered, selectedYear, QDate::currentDate(), m_advanced.from, m_advanced.to);

    QString searchText = m_searchField
        ? m_searchField->text().trimmed()
        : QString();
    if (m_advanced.active()) {
        if (!searchText.isEmpty()) searchText += " · ";
        searchText += ArchiveViews::describe(m_advanced);
    }
    MonthlySummaryDialog dialog(summary, selectedYear, m_db.currency(), searchText, this);
    dialog.exec();
}

bool MainWindow::confirmExport(const QString &format) {
    QMessageBox prompt(this);
    prompt.setObjectName("exportWarning");
    prompt.setIcon(QMessageBox::Warning);
    prompt.setWindowTitle(L("Esporta %1", "Export %1").arg(format));
    prompt.setText(L("Il file %1 non è un backup completo.",
                     "The %1 file is not a full backup.").arg(format));
    prompt.setInformativeText(L(
        "Il file riporta i riferimenti agli allegati, ma non contiene gli screenshot né i file JSON.\n\n"
        "Per salvare il database e tutti gli allegati collegati in uno ZIP, scegli Backup completo. "
        "Puoi farlo anche da Archivio → Crea backup completo…",
        "The file lists attachment paths but does not include screenshots or JSON files.\n\n"
        "Choose Full backup to save the database and all linked attachments in a ZIP file. "
        "You can also use Archive → Create full backup…"
    ));
    auto *proceed = prompt.addButton(L("Esporta %1", "Export %1").arg(format), QMessageBox::AcceptRole);
    auto *backup = prompt.addButton(m_backupButton->text(), QMessageBox::ActionRole);
    auto *cancel = prompt.addButton(L("Annulla", "Cancel"), QMessageBox::RejectRole);
    prompt.setDefaultButton(cancel);
    prompt.setEscapeButton(cancel);
    prompt.exec();

    if (prompt.clickedButton() == backup)
        backupDatabase();
    return prompt.clickedButton() == proceed;
}

void MainWindow::exportCsv() {
    const auto rows = m_db.purchases();
    if (rows.isEmpty()) {
        QMessageBox::information(
            this,
            L("Esporta CSV", "Export CSV"),
            L("Non ci sono acquisti da esportare.", "There are no purchases to export.")
        );
        return;
    }

    if (!confirmExport("CSV")) return;

    const QString defaultName = AppLanguage::isEnglish()
        ? QStringLiteral("btc_purchases.csv")
        : QStringLiteral("btc_acquisti.csv");

    const QString path = QFileDialog::getSaveFileName(
        this,
        L("Esporta CSV", "Export CSV"),
        defaultName,
        L("File CSV (*.csv)", "CSV files (*.csv)")
    );
    if (path.isEmpty()) return;

    QString error;
    if (!CsvUtils::writeFile(path.endsWith(".csv", Qt::CaseInsensitive) ? path : path + ".csv",
                             rows, m_db.currency(), &error)) {
        DiagnosticLog::error(QStringLiteral("CSV export failed: %1").arg(error));
        QMessageBox::critical(this, L("Errore", "Error"), error);
        return;
    }

    DiagnosticLog::info(QStringLiteral("CSV export completed"));
    QMessageBox::information(
        this,
        L("Esportazione completata", "Export complete"),
        L("CSV salvato correttamente.", "CSV saved successfully.")
    );
}

void MainWindow::exportPdf() {
    const auto rows = m_db.purchases();
    if (rows.isEmpty()) {
        QMessageBox::information(
            this,
            L("Esporta PDF", "Export PDF"),
            L("Non ci sono acquisti da esportare.", "There are no purchases to export.")
        );
        return;
    }

    if (!confirmExport("PDF")) return;

    const QString defaultName = AppLanguage::isEnglish()
        ? QStringLiteral("btc_purchases.pdf")
        : QStringLiteral("btc_acquisti.pdf");

    QString path = QFileDialog::getSaveFileName(
        this,
        L("Esporta PDF", "Export PDF"),
        defaultName,
        "PDF (*.pdf)"
    );
    if (path.isEmpty()) return;
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";

    QPdfWriter writer(path);
    writer.setTitle(L(
        "BTC Purchase Tracker - Report acquisti",
        "BTC Purchase Tracker - Purchase report"
    ));
    writer.setCreator("BTC Purchase Tracker");
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setResolution(120);

    const auto [amountCents,sats] = m_db.totals();
    QString html = "<html><head><style>body{font-family:sans-serif;font-size:9pt;}h1{font-size:18pt;}"
                   "table{border-collapse:collapse;width:100%;}th,td{border:1px solid #aaa;padding:5px;}"
                   "th{background:#eee;}td.num{text-align:right;} .tot{font-size:11pt;margin:12px 0;}</style></head><body>";

    html += "<h1>" + L(
        "BTC Purchase Tracker — Report acquisti",
        "BTC Purchase Tracker — Purchase report"
    ) + "</h1>";

    html += QString("<div class='tot'><b>%1:</b> %2 &nbsp;&nbsp; <b>%3:</b> %4 &nbsp;&nbsp; <b>%5:</b> %6</div>")
        .arg(
            m_db.currency() == AppCurrency::Currency::UsDollar
                ? L("Totale dollari spesi", "Total USD spent")
                : L("Totale euro spesi", "Total euro spent"),
            htmlEscape(CsvUtils::formatMoney(amountCents, m_db.currency())),
            L("Totale BTC", "Total BTC"),
            AppFormatting::btc(sats),
            L("Totale satoshi", "Total satoshi"),
            htmlEscape(AppFormatting::integer(sats))
        );

    html += QString("<table><tr><th>%1</th><th>%2</th><th>%3</th><th>BTC</th><th>Satoshi</th><th>%4</th></tr>")
        .arg(
            L("Data", "Date"),
            L("Sito / exchange", "Site / exchange"),
            AppCurrency::code(m_db.currency()),
            L("TX / ID transazione", "TX / Transaction ID")
        );

    for (const auto &p : rows) {
        html += QString("<tr><td>%1</td><td>%2</td><td class='num'>%3</td><td class='num'>%4</td><td class='num'>%5</td><td>%6</td></tr>")
            .arg(
                AppFormatting::date(p.date),
                htmlEscape(p.site),
                htmlEscape(CsvUtils::formatMoney(p.euroCents, m_db.currency())),
                AppFormatting::btc(p.sats),
                htmlEscape(AppFormatting::integer(p.sats)),
                htmlEscape(p.txid)
            );
        if (!p.paymentHash.isEmpty())
            html += "<tr><td colspan='6'><b>Payment Hash</b> " + htmlEscape(p.paymentHash) + "</td></tr>";
        if (!p.notes.isEmpty())
            html += "<tr><td colspan='6'><b>" + L("Note", "Notes") + "</b> "
                + htmlEscape(p.notes).replace("\n", "<br>") + "</td></tr>";
        if (!p.screenshot.isEmpty())
            html += "<tr><td colspan='6'>Screenshot "
                + htmlEscape(p.screenshot) + "</td></tr>";
        if (!p.transactionJson.isEmpty())
            html += "<tr><td colspan='6'>JSON " + htmlEscape(p.transactionJson) + "</td></tr>";
    }

    html += "</table>";
    html += QString("<p>%1 %2</p></body></html>")
        .arg(
            L("Generato il", "Generated on"),
            AppFormatting::date(QDate::currentDate()) + QTime::currentTime().toString(" HH:mm")
        );

    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&writer);

    DiagnosticLog::info(QStringLiteral("PDF export completed"));
    QMessageBox::information(
        this,
        L("Esportazione completata", "Export complete"),
        L("PDF salvato correttamente.", "PDF saved successfully.")
    );
}

void MainWindow::backupDatabase() {
    const QString suggestedName = QStringLiteral("btc-purchase-tracker-backup-%1.zip")
        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss"));
    QString path = QFileDialog::getSaveFileName(this,
        L("Backup completo", "Full backup"), suggestedName, "ZIP (*.zip)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".zip", Qt::CaseInsensitive)) path += ".zip";
    QString error;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool saved = FullBackup::create(m_db, path, &error);
    QApplication::restoreOverrideCursor();
    if (!saved) {
        QMessageBox::critical(this, L("Errore backup", "Backup error"), error);
        return;
    }
    QMessageBox::information(this, L("Backup completato", "Backup complete"),
        L("Database e allegati salvati nello ZIP.", "Database and attachments saved in the ZIP."));
}

void MainWindow::restoreBackup() {
    if (restoreBackupAndOpen(false)) refresh();
}

bool MainWindow::restoreBackupAndOpen(bool firstSetup) {
    const QString source = QFileDialog::getOpenFileName(this,
        L("Ripristina un backup", "Restore a backup"),
        QString(),
        firstSetup ? QStringLiteral("ZIP (*.zip)")
                   : L("Backup (*.zip *.sqlite *.db)", "Backups (*.zip *.sqlite *.db)"));
    if (source.isEmpty()) return false;
    const QString parent = chooseDatabaseFolder(
        L("Scegli dove creare la cartella ripristinata", "Choose where to create the restored folder"));
    if (parent.isEmpty()) return false;
    QString restoredFolder, error;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool restored = FullBackup::restore(source, parent, &restoredFolder, &error);
    QApplication::restoreOverrideCursor();
    if (!restored) {
        QMessageBox::critical(this, L("Errore ripristino", "Restore error"), error);
        return false;
    }
    const QString oldPath = m_db.filePath();
    if (!openDatabaseAt(restoredFolder, true)) {
        if (!oldPath.isEmpty()) m_db.open(oldPath, &error);
        else m_db.close();
        return false;
    }
    int missing = 0;
    for (const auto &p : m_db.purchases()) {
        for (const auto &ref : {p.screenshot, p.transactionJson})
            if (!ref.isEmpty() && !Attachments::verify(m_db.filePath(), ref, nullptr)) ++missing;
    }
    if (missing > 0)
        QMessageBox::warning(this, L("Allegati mancanti", "Missing attachments"),
            L("Il backup SQLite contiene %1 riferimenti senza file. Ricollegali da Modifica acquisto.",
              "The SQLite backup contains %1 references without files. Reattach them in Edit purchase.").arg(missing));
    QMessageBox::information(this, L("Backup ripristinato", "Backup restored"),
        L("Il database ripristinato è ora attivo nella nuova cartella:\n",
          "The restored database is now active in the new folder:\n") + restoredFolder);
    return true;
}

void MainWindow::showDatabasePath() {
    QMessageBox::information(
        this,
        L("Percorso database", "Database path"),
        m_db.filePath()
    );
}

void MainWindow::changeDatabaseFolder() {
    const QString oldPath = m_db.filePath();
    const QString folder = chooseDatabaseFolder(
        L("Scegli la nuova cartella del database", "Choose the new database folder"),
        QFileInfo(oldPath).absolutePath()
    );
    if (folder.isEmpty()) return;

    const QString newPath = QDir(folder).filePath(kDbName);
    if (QFileInfo(newPath).absoluteFilePath() == QFileInfo(oldPath).absoluteFilePath()) return;

    if (QFile::exists(newPath)) {
        DiagnosticLog::warning(QStringLiteral("Database move cancelled: destination database already exists"));
        QMessageBox::warning(
            this,
            L("File già presente", "File already exists"),
            L(
                "Nella cartella scelta esiste già un database con lo stesso nome. Operazione annullata.",
                "A database with the same name already exists in the selected folder. Operation cancelled."
            )
        );
        return;
    }

    QString error;
    if (!m_db.backupTo(newPath, &error)) {
        DiagnosticLog::error(QStringLiteral("Database move failed: %1").arg(error));
        QMessageBox::critical(
            this,
            L("Errore", "Error"),
            L(
                "Impossibile copiare il database nella nuova cartella.\n\n",
                "Unable to copy the database to the new folder.\n\n"
            ) + error
        );
        return;
    }

    Database copiedDatabase;
    if (!copiedDatabase.open(newPath, &error)) {
        QFile::remove(newPath);
        QMessageBox::critical(this, L("Errore copia", "Copy error"), error);
        return;
    }
    const auto copiedRows = copiedDatabase.purchases(&error);
    copiedDatabase.close();
    if (!error.isEmpty() || !Attachments::copyReferenced(oldPath, newPath, copiedRows, &error)) {
        QFile::remove(newPath);
        QMessageBox::critical(this, L("Errore copia allegati", "Attachment copy error"), error);
        return;
    }
    if (!openDatabaseAt(folder, true)) {
        m_db.open(oldPath, &error);
        return;
    }

    refresh();
    DiagnosticLog::info(QStringLiteral("Database moved to a new folder; original retained as safety copy"));
    QMessageBox::information(
        this,
        L("Database spostato", "Database moved"),
        L(
            "Il database è stato copiato nella nuova cartella.\n\nIl vecchio file non è stato cancellato, così resta come copia di sicurezza.",
            "The database was copied to the new folder.\n\nThe old file was not deleted, so it remains as a safety copy."
        )
    );
}
