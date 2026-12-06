#pragma once

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QWidget>

namespace FolderPicker {

inline QString existingStartDirectory(const QString &initial) {
    if (initial.isEmpty()) return QDir::homePath();
    QFileInfo info(QDir::cleanPath(initial));
    // The suggested application-data folder need not exist before first use.
    // Start from its closest existing ancestor without creating directories.
    QString path = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    while (!QFileInfo(path).isDir()) {
        const QString parent = QFileInfo(path).absolutePath();
        if (parent == path) return QDir::homePath();
        path = parent;
    }
    return path;
}

inline QString chooseDirectory(QWidget *parent, const QString &title, const QString &initial) {
    QFileDialog::Options options = QFileDialog::ShowDirsOnly;
#ifdef Q_OS_MACOS
    // Avoid the Cocoa directory panel for these flows, including nested first
    // setup and restore before MainWindow is shown. Pass options when creating
    // the dialog, rather than trying to change its native backend afterwards.
    options |= QFileDialog::DontUseNativeDialog | QFileDialog::DontUseCustomDirectoryIcons;
    if (parent && !parent->isVisible()) parent = nullptr;
#endif
    return QFileDialog::getExistingDirectory(parent, title, existingStartDirectory(initial), options);
}

} // namespace FolderPicker
