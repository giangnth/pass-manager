#pragma once

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include "../../core/models/PasswordEntry.h"
#include "TOTPWidget.h"

namespace UI::Widgets {

class EntryDetailWidget : public QWidget {
    Q_OBJECT

public:
    explicit EntryDetailWidget(QWidget *parent = nullptr);
    void setEntry(const Core::Models::PasswordEntry& entry);
    void clear();

private slots:
    void onCopyPassword();
    void onCopyUsername();

private:
    void setupUi();
    
    QLabel *m_titleLabel;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit; // Read-only, or hidden? Show dots.
    QLineEdit *m_urlEdit;
    QTextEdit *m_notesEdit;
    TOTPWidget *m_totpWidget;
    
    Core::Models::PasswordEntry m_currentEntry;
};

} // namespace UI::Widgets
