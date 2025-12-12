#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>
#include "../../core/crypto/SecureString.h"

namespace UI::Dialogs {

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(const QString& dbPath, QWidget *parent = nullptr);
    
    // Returns the master password if successful, or empty if cancelled
    static std::optional<Core::Crypto::SecureString> showLogin(const QString& dbPath, QWidget *parent = nullptr);

private slots:
    void onLogin();

private:
    void setupUi();
    void checkKeyring();

    QString m_dbPath;
    QLineEdit *m_passwordEdit;
    QPushButton *m_loginBtn;
    QLabel *m_statusLabel;
    QCheckBox *m_saveToKeyring;
};

} // namespace UI::Dialogs
