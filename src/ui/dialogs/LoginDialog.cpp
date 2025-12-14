#include "LoginDialog.h"
#include "../../core/services/PasswordService.h"
#include "../../core/security/KeyringManager.h"
#include "../../core/security/RateLimiter.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

namespace UI::Dialogs {

LoginDialog::LoginDialog(const QString& dbPath, QWidget *parent) 
    : QDialog(parent), m_dbPath(dbPath) 
{
    setupUi();
    checkKeyring();
}

std::optional<Core::Crypto::SecureString> LoginDialog::showLogin(const QString& dbPath, QWidget *parent) {
    LoginDialog dialog(dbPath, parent);
    // Modal loop
    if (dialog.exec() == QDialog::Accepted) {
        return Core::Crypto::SecureString(dialog.m_passwordEdit->text().toStdString());
    }
    return std::nullopt;
}

void LoginDialog::setupUi() {
    setWindowTitle("Unlock PassManager");
    setFixedSize(350, 200);
    setStyleSheet("background-color: #2D2D2D; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    
    QLabel *header = new QLabel("Enter Master Password");
    header->setStyleSheet("font-size: 16px; font-weight: bold; margin-bottom: 10px;");
    header->setAlignment(Qt::AlignCenter);
    layout->addWidget(header);

    m_passwordEdit = new QLineEdit();
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("Master Password");
    m_passwordEdit->setStyleSheet("padding: 8px; background: #333; border: 1px solid #555; border-radius: 4px; color: white;");
    layout->addWidget(m_passwordEdit);
    
    m_saveToKeyring = new QCheckBox("Save to System Keyring");
    layout->addWidget(m_saveToKeyring);

    m_statusLabel = new QLabel("");
    m_statusLabel->setStyleSheet("color: #FF5252; font-size: 12px;");
    layout->addWidget(m_statusLabel);
    
    layout->addStretch();

    m_loginBtn = new QPushButton("Unlock");
    m_loginBtn->setDefault(true);
    m_loginBtn->setStyleSheet("background-color: #00E5FF; color: black; font-weight: bold; padding: 10px; border-radius: 4px;");
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLogin);
    layout->addWidget(m_loginBtn);
}

void LoginDialog::checkKeyring() {
    // Check if password is in keyring
    auto keyring = Core::Security::KeyringManager::create();
    if (keyring && keyring->isAvailable()) {
        QString savedPass = keyring->getPassword("PassManager", "MasterPassword");
        if (!savedPass.isEmpty()) {
            m_passwordEdit->setText(savedPass);
            m_saveToKeyring->setChecked(true);
        }
    } else {
        m_saveToKeyring->setEnabled(false);
        m_saveToKeyring->setToolTip("System Keyring not available");
    }
}

void LoginDialog::onLogin() {
    auto& rateLimiter = Core::Security::RateLimiter::instance();
    const QString actionId = "master_login";

    if (rateLimiter.isBlocked(actionId)) {
        qint64 seconds = rateLimiter.secondsRemaining(actionId);
        m_statusLabel->setText(QString("Too many attempts. Try again in %1s.").arg(seconds));
        return;
    }

    QString password = m_passwordEdit->text();
    if (password.isEmpty()) {
        m_statusLabel->setText("Password cannot be empty.");
        return;
    }

    Core::Crypto::SecureString securePass(password.toStdString());
    
    // Try to unlock
    if (Core::Services::PasswordService::instance().unlockDatabase(m_dbPath, securePass)) {
        // Success
        rateLimiter.reset(actionId);

        // Save to keyring if requested
        if (m_saveToKeyring->isChecked()) {
             auto keyring = Core::Security::KeyringManager::create();
             if (keyring) {
                 keyring->storePassword("PassManager", "MasterPassword", password);
             }
        }
        accept();
    } else {
        // Failure
        rateLimiter.recordFailure(actionId);
        if (rateLimiter.isBlocked(actionId)) {
             qint64 seconds = rateLimiter.secondsRemaining(actionId);
             m_statusLabel->setText(QString("Incorrect password. Locked for %1s.").arg(seconds));
        } else {
             m_statusLabel->setText("Incorrect password or corrupt database.");
        }
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
    }
}

} // namespace UI::Dialogs

