#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>
#include "../../core/crypto/SecureString.h"

namespace UI::Dialogs {

class SetupDialog : public QDialog {
    Q_OBJECT

public:
    explicit SetupDialog(QWidget *parent = nullptr);
    
    // Returns the new master password if successful, or empty if cancelled
    static std::optional<Core::Crypto::SecureString> showSetup(QWidget *parent = nullptr);

private slots:
    void onCreate();
    void onPasswordChanged(const QString& text);

private:
    void setupUi();
    
    QLineEdit *m_passwordEdit;
    QLineEdit *m_confirmEdit;
    QPushButton *m_createBtn;
    QLabel *m_strengthLabel;
    QCheckBox *m_saveToKeyring;
};

} // namespace UI::Dialogs
