#pragma once

#include "database.h"
#include "archiveanalysis.h"
#include "searchfilter.h"
#include <QMainWindow>
#include <optional>

class QLabel;
class QTableWidget;
class QComboBox;
class QLineEdit;
class QPushButton;
class QMenu;
class QAction;
class PurchasePriceChart;
class QCloseEvent;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    bool isReady() const { return m_ready; }

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addPurchase();
    void editPurchase();
    void deletePurchase();
    void importCsv();
    void exportCsv();
    void exportPdf();
    void showMonthlySummary();
    void backupDatabase();
    void restoreBackup();
    void showDatabasePath();
    void newArchive();
    void openArchive();
    void changeDatabaseFolder();
    void resetApplication();
    void exportDiagnosticLog();
    void showSupport();
    void showAbout();

private:
    bool initializeDatabase();
    bool runStartup(bool missingArchive = false, bool createPage = false);
    bool chooseExistingArchive();
    bool restoreBackupAndOpen(bool firstSetup);
    bool openDatabaseAt(const QString &folder, bool remember = true);
    bool openDatabaseFile(const QString &path, bool remember = true,
                          std::optional<AppCurrency::Currency> newCurrency = std::nullopt);
    bool confirmExport(const QString &format);
    bool confirmIdentifiers(const Purchase &purchase);
    void buildUi();
    void applyLanguage();
    void changeLanguage(bool english);
    void changeDateFormat(int format);
    void refresh();
    void updateSearchPlaceholder();
    void restoreUiState();
    void saveUiState() const;
    qint64 selectedId() const;
    Purchase selectedPurchase() const;
    QVector<Purchase> filteredPurchases(
        const QVector<Purchase> &allRows,
        int selectedYear
    ) const;
    QString chooseDatabaseFolder(const QString &title, const QString &initial = QString());

    Database m_db;
    bool m_ready{false};
    QTableWidget *m_table{};
    QLabel *m_totalEuro{};
    QLabel *m_totalBtc{};
    QLabel *m_totalSats{};
    QLabel *m_averagePrice{};
    QLabel *m_monthlyAverage{};
    QComboBox *m_yearFilter{};
    PurchasePriceChart *m_priceChart{};
    QLabel *m_dbPath{};

    QLabel *m_cardEuroCaption{};
    QLabel *m_cardBtcCaption{};
    QLabel *m_cardSatsCaption{};
    QLabel *m_cardAverageCaption{};
    QLabel *m_cardMonthlyAverageCaption{};
    QLabel *m_filterLabel{};
    QLabel *m_searchLabel{};
    QLabel *m_resultsLabel{};
    QLabel *m_chartTitle{};

    QComboBox *m_searchMode{};
    QLineEdit *m_searchField{};

    QPushButton *m_addButton{};
    QPushButton *m_editButton{};
    QPushButton *m_deleteButton{};
    QPushButton *m_importButton{};
    QPushButton *m_exportCsvButton{};
    QPushButton *m_exportPdfButton{};
    ArchiveAnalysis::Filters m_advanced;
    QStringList m_siteNames;
    QPushButton *m_advancedButton{}, *m_platformButton{}, *m_clearFilters{};
    QAction *m_integrityAction{};
    QLabel *m_filterSummary{};
    QPushButton *m_monthlySummaryButton{};
    QPushButton *m_backupButton{};
    QLabel *m_emptyState{};

    QMenu *m_databaseMenu{};
    QMenu *m_settingsMenu{};
    QMenu *m_languageMenu{};
    QMenu *m_dateFormatMenu{};
    QAction *m_dateDmyAction{}, *m_dateMdyAction{}, *m_dateIsoAction{};
    QMenu *m_themeMenu{};
    QAction *m_lightThemeAction{};
    QAction *m_darkThemeAction{};
    QMenu *m_infoMenu{};

    QAction *m_showPathAction{};
    QAction *m_newArchiveAction{};
    QAction *m_openArchiveAction{};
    QAction *m_fullBackupAction{};
    QAction *m_changeFolderAction{};
    QAction *m_restoreBackupAction{};
    QAction *m_italianAction{};
    QAction *m_englishAction{};
    QAction *m_resetAction{};
    QAction *m_exportLogAction{};
    QAction *m_supportAction{};
    QAction *m_aboutAction{};
};
