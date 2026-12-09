#include "mainwindow.h"
#include "diagnosticlog.h"
#include "language.h"
#include "theme.h"
#include "formatting.h"

#include <QApplication>
#include <QIcon>
#include <QStyleFactory>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("BTCPurchaseTracker");
    QApplication::setApplicationName("BTCPurchaseTracker");
    QApplication::setApplicationVersion("1.5.1");

    AppTheme::initialize();
    AppLanguage::load();
    AppFormatting::loadDateFormat();
    AppLanguage::installQtTranslations();
    DiagnosticLog::initialize();
    DiagnosticLog::info(AppLanguage::isEnglish()
        ? QStringLiteral("Interface language loaded: EN")
        : QStringLiteral("Interface language loaded: IT"));

    QObject::connect(&app, &QCoreApplication::aboutToQuit, [] {
        DiagnosticLog::info(QStringLiteral("Application closing"));
    });

    // L'icona è incorporata nell'eseguibile tramite Qt Resource System,
    // quindi funziona anche dentro l'AppImage e indipendentemente
    // dalla cartella da cui viene avviata l'app.
    app.setWindowIcon(QIcon(":/icons/btc_purchase_tracker_icon.png"));

    MainWindow w;
    if (!w.isReady()) return 0;
    w.show();
    return app.exec();
}
