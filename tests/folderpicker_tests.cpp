#include "folderpicker.h"
#include "startupdialog.h"
#include "language.h"
#include "theme.h"

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QAbstractButton>
#include <QTreeView>
#include <QAbstractItemModel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool valid, const char *description) {
    if (!valid) throw std::runtime_error(description);
}

// On macOS this test deliberately runs WITHOUT AA_DontUseNativeDialogs. The
// production picker must select the Qt backend itself, or its widgets cannot be
// inspected/driven and the watchdog fails the test on the macOS CI runner.
class PickerDriver {
public:
    QString selected;
    bool cancel{false};
    int seen{0};
    bool valid{true};
    QWidget *expectedParent{};
    QString expectedStart;
    QTimer timer;

    PickerDriver() {
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
            if (!dialog) return;
            ++seen;
            if (!AppLanguage::isEnglish()) {
                const QStringList untranslatedTips{"Back", "Forward", "Parent Directory", "Create New Folder", "List View", "Detail View"};
                for (auto *button : dialog->findChildren<QAbstractButton *>())
                    if (button->isVisible()) valid = valid && !untranslatedTips.contains(button->toolTip());
                if (auto *tree = dialog->findChild<QTreeView *>("treeView"))
                    valid = valid && tree->model()->headerData(0, Qt::Horizontal).toString() == "Nome";
            }
            valid = valid && dialog->isVisible() && dialog->isModal()
                && dialog->fileMode() == QFileDialog::Directory;
#ifdef Q_OS_MACOS
            valid = valid && dialog->testOption(QFileDialog::DontUseNativeDialog)
                && dialog->testOption(QFileDialog::DontUseCustomDirectoryIcons)
                && dialog->parentWidget() == expectedParent
                && !QApplication::testAttribute(Qt::AA_DontUseNativeDialogs);
#endif
            if (!expectedStart.isEmpty())
                valid = valid && QFileInfo(dialog->directory().absolutePath()).canonicalFilePath()
                    == QFileInfo(expectedStart).canonicalFilePath();
            if (cancel) { dialog->reject(); return; }
            dialog->selectFile(selected);
            if (auto *edit = dialog->findChild<QLineEdit *>("fileNameEdit")) edit->setText(selected);
            QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
        });
        timer.start(5);
    }
};
}

int main(int argc, char **argv) {
#ifndef Q_OS_MACOS
    // Windows native dialogs do not dispatch the QTimer used for automation.
    // The macOS run above must rely exclusively on production picker options.
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
#endif
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QTemporaryDir root;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, root.filePath("settings"));
    QApplication::setOrganizationName("BTCPurchaseTracker");
    QApplication::setApplicationName("BTCPurchaseTracker");
    AppTheme::initialize(); AppLanguage::installQtTranslations();
    QTimer watchdog;
    QObject::connect(&watchdog, &QTimer::timeout, [] { std::cerr << "Folder dialog did not complete\n"; std::exit(2); });
    watchdog.start(20000);
    try {
        const QString selected = root.filePath(QString::fromUtf8("Cartella prova à con spazi"));
        require(QDir().mkpath(selected), "create selected folder");
        const QString missing = root.filePath("not-created/Archive");
        require(FolderPicker::existingStartDirectory(missing) == root.path(), "start from existing ancestor");
        QWidget hiddenMain;
        {
            PickerDriver driver; driver.selected = selected; driver.expectedStart = root.path();
            const QString result = FolderPicker::chooseDirectory(&hiddenMain, "Choose folder", missing);
            require(QFileInfo(result).canonicalFilePath() == QFileInfo(selected).canonicalFilePath()
                && driver.seen == 1 && driver.valid, "picker opens before main window is visible");
            require(!QFileInfo::exists(root.filePath("not-created")), "opening picker creates no folders");
        }
        hiddenMain.show(); QApplication::processEvents();
        {
            PickerDriver driver; driver.selected = selected; driver.expectedParent = &hiddenMain;
            const QString result = FolderPicker::chooseDirectory(&hiddenMain, "Choose folder", root.path());
            require(QFileInfo(result).canonicalFilePath() == QFileInfo(selected).canonicalFilePath()
                && driver.seen == 1 && driver.valid, "picker opens over visible main window");
        }
        for (auto language : {AppLanguage::Language::Italian, AppLanguage::Language::English}) {
            AppLanguage::setCurrent(language);
            StartupDialog setup(&hiddenMain); setup.showCreatePage();
            auto *folder = setup.findChild<QLineEdit *>("startupFolder");
            auto *choose = setup.findChild<QPushButton *>("startupChangeFolder");
            require(folder && choose, "startup folder controls");
            const QString original = setup.folder();
            bool accepted = false, cancelled = false;
            QString acceptedFolder;
            PickerDriver driver; driver.selected = selected; driver.expectedParent = &setup;
            QTimer::singleShot(0, &setup, [&] {
                choose->click();
                acceptedFolder = setup.folder();
                accepted = QFileInfo(acceptedFolder).canonicalFilePath() == QFileInfo(selected).canonicalFilePath() && driver.valid;
                driver.cancel = true;
                choose->click();
                cancelled = setup.folder() == acceptedFolder && driver.valid;
                setup.reject();
            });
            setup.exec();
            require(accepted && cancelled && driver.seen == 2, "modal welcome selects folder and preserves it on cancel");
            require(!QFileInfo::exists(QDir(original).filePath("btc-purchase-tracker.sqlite")), "picker does not create database");
        }
        std::cout << "Folder picker tests passed (hidden/visible parent, modal welcome, select/cancel, IT/EN)\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n'; return 1;
    }
    return 0;
}
