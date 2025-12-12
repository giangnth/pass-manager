#pragma once

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include "../../core/models/PasswordEntry.h"

namespace UI::Dialogs {

class ConflictDialog : public QDialog {
    Q_OBJECT

public:
    enum Resolution {
        KeepLocal,
        KeepRemote
    };

    ConflictDialog(const Core::Models::PasswordEntry& local, const Core::Models::PasswordEntry& remote, QWidget *parent = nullptr);
    
    Resolution resolution() const;

private slots:
    void onKeepLocal();
    void onKeepRemote();

private:
    void setupUi();
    QWidget* createEntryWidget(const Core::Models::PasswordEntry& entry, const QString& title, const QString& color);

    Core::Models::PasswordEntry m_local;
    Core::Models::PasswordEntry m_remote;
    Resolution m_resolution = KeepLocal;
};

} // namespace UI::Dialogs
