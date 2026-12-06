#pragma once

#include "currency.h"
#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

class StartupDialog : public QDialog {
    Q_OBJECT
public:
    enum class Choice { Create, Open, Restore };
    explicit StartupDialog(QWidget *parent = nullptr, bool missingArchive = false);
    Choice choice() const { return m_choice; }
    QString folder() const;
    AppCurrency::Currency currency() const;
    void showCreatePage();

signals:
    void languageChanged();
    void dateFormatChanged();

private:
    void applyLanguage();
    void createArchive();
    QStackedWidget *m_pages{};
    QComboBox *m_language{};
    QComboBox *m_dateFormat{};
    QLabel *m_dateFormatLabel{}, *m_dateFormatHelp{};
    QLabel *m_languageLabel{}, *m_welcome{}, *m_subtitle{}, *m_github{}, *m_creator{}, *m_contact{};
    QLabel *m_question{}, *m_local{}, *m_missing{}, *m_createTitle{}, *m_createHelp{};
    QLabel *m_currencyLabel{}, *m_currencyHelp{}, *m_folderLabel{};
    QPushButton *m_new{}, *m_open{}, *m_restore{}, *m_back{}, *m_changeFolder{}, *m_create{};
    QComboBox *m_currency{};
    QLineEdit *m_folder{};
    Choice m_choice{Choice::Create};
};
