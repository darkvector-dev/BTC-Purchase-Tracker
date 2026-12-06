#pragma once

#include <QSettings>
#include <QString>
#include <QLocale>
#include <QCoreApplication>
#include <QTranslator>
#include <QHash>

namespace AppLanguage {

enum class Language {
    Italian,
    English
};

inline Language g_currentLanguage = Language::English;

inline Language forLocale(const QLocale &locale) {
    return locale.language() == QLocale::Italian ? Language::Italian : Language::English;
}

inline QLocale locale() {
    return g_currentLanguage == Language::Italian
        ? QLocale(QLocale::Italian, QLocale::Italy)
        : QLocale(QLocale::English, QLocale::UnitedStates);
}

inline void load() {
    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    const QString code = settings.value("ui/language").toString().toLower();
    g_currentLanguage = code == "it" ? Language::Italian
        : code == "en" ? Language::English : forLocale(QLocale::system());
    QLocale::setDefault(locale());
}

inline Language current() {
    return g_currentLanguage;
}

inline void setCurrent(Language language) {
    g_currentLanguage = language;
    QLocale::setDefault(locale());

    QSettings settings("BTCPurchaseTracker", "BTCPurchaseTracker");
    settings.setValue(
        "ui/language",
        language == Language::English ? QStringLiteral("en") : QStringLiteral("it")
    );
    settings.sync();
}

inline bool isEnglish() {
    return current() == Language::English;
}

inline QString text(const char *italian, const char *english) {
    return QString::fromUtf8(isEnglish() ? english : italian);
}

// Qt's standard buttons must follow the app language even when no optional
// system translation package is installed. Native OS dialogs use OS labels.
class StandardUiTranslator final : public QTranslator {
public:
    using QTranslator::QTranslator;
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *source,
                      const char * = nullptr, int = -1) const override {
        const QByteArray ctx(context);
        if (ctx != "QPlatformTheme" && ctx != "QDialogButtonBox" && ctx != "QMessageBox"
            && ctx != "QFileDialog" && ctx != "QLineEdit" && ctx != "QWidgetTextControl"
            && ctx != "QFileSystemModel" && ctx != "QFileIconProvider" && ctx != "QSidebar")
            return {};
        if (isEnglish()) return QString::fromUtf8(source);
        static const QHash<QString, QString> labels{
            {"OK", "OK"}, {"Cancel", "Annulla"}, {"Close", "Chiudi"},
            {"Yes", "Sì"}, {"No", "No"}, {"Save", "Salva"}, {"Open", "Apri"},
            {"Apply", "Applica"}, {"Reset", "Ripristina"}, {"Help", "Aiuto"},
            {"Discard", "Scarta"}, {"Abort", "Interrompi"}, {"Retry", "Riprova"},
            {"Ignore", "Ignora"}, {"Yes to All", "Sì a tutti"}, {"No to All", "No a tutti"},
            {"Restore Defaults", "Ripristina predefiniti"}, {"Choose", "Scegli"},
            {"Select Folder", "Seleziona cartella"}, {"Choose Directory", "Scegli cartella"},
            {"Look in:", "Cerca in:"}, {"File name:", "Nome file:"},
            {"Files of type:", "Tipo file:"}, {"Save as type:", "Salva come:"},
            {"Directory:", "Cartella:"}, {"Folder:", "Cartella:"},
            {"Back", "Indietro"}, {"Forward", "Avanti"},
            {"Parent Directory", "Cartella superiore"}, {"Create New Folder", "Crea nuova cartella"},
            {"List View", "Vista elenco"}, {"Detail View", "Vista dettagli"},
            {"Name", "Nome"}, {"Size", "Dimensione"}, {"Type", "Tipo"}, {"Kind", "Tipo"},
            {"Date Modified", "Data di modifica"}, {"Folder", "Cartella"},
            {"File Folder", "Cartella"}, {"File", "File"},
            {"Computer", "Computer"}, {"My Computer", "Computer"}, {"Home", "Cartella personale"},
            {"Show hidden files", "Mostra file nascosti"}, {"All Files (*)", "Tutti i file (*)"},
            {"Show Details...", "Mostra dettagli…"}, {"Hide Details...", "Nascondi dettagli…"},
            {"Copy", "Copia"}, {"Paste", "Incolla"}, {"Cut", "Taglia"},
            {"Select All", "Seleziona tutto"}, {"Undo", "Annulla"}, {"Redo", "Ripeti"},
            {"Delete", "Elimina"}
        };
        QString key = QString::fromUtf8(source);
        key.remove('&');
        return labels.value(key);
    }
};

inline void installQtTranslations() {
    static bool installed = false;
    if (!installed && QCoreApplication::instance()) {
        auto *translator = new StandardUiTranslator(QCoreApplication::instance());
        QCoreApplication::installTranslator(translator);
        installed = true;
    }
}

} // namespace AppLanguage
