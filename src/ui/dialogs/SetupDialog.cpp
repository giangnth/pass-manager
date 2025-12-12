#include "SetupDialog.h"
#include "../../utils/PasswordGenerator.h"
#include "../../core/services/PasswordService.h"
#include "../../core/security/KeyringManager.h"
#include <QVBoxLayout>
#include <QMessageBox>

namespace UI::Dialogs {

SetupDialog::SetupDialog(QWidget *parent) : QDialog(parent) {
    setupUi();
}

std::optional<Core::Crypto::SecureString> SetupDialog::showSetup(QWidget *parent) {
    SetupDialog dialog(parent);
    if (dialog.exec() == QDialog::Accepted) {
        return Core::Crypto::SecureString(dialog.m_passwordEdit->text().toStdString());
    }
    return std::nullopt;
}

void SetupDialog::setupUi() {
    setWindowTitle("Welcome to PassManager");
    setFixedSize(400, 300);
    setStyleSheet("background-color: #2D2D2D; color: white;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    
    QLabel *header = new QLabel("Create Master Password");
    header->setStyleSheet("font-size: 18px; font-weight: bold; margin-bottom: 10px;");
    header->setAlignment(Qt::AlignCenter);
    layout->addWidget(header);
    
    QLabel *desc = new QLabel("Your Master Password is the only key to your vault.\nIf you lose it, your data cannot be recovered.");
    desc->setStyleSheet("color: #BBB; margin-bottom: 20px;");
    desc->setWordWrap(true);
    desc->setAlignment(Qt::AlignCenter);
    layout->addWidget(desc);

    m_passwordEdit = new QLineEdit();
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("New Master Password");
    m_passwordEdit->setStyleSheet("padding: 8px; background: #333; border: 1px solid #555; border-radius: 4px; color: white;");
    connect(m_passwordEdit, &QLineEdit::textChanged, this, &SetupDialog::onPasswordChanged);
    layout->addWidget(m_passwordEdit);
    
    m_strengthLabel = new QLabel("Strength: ");
    m_strengthLabel->setStyleSheet("font-size: 11px; margin-bottom: 5px;");
    layout->addWidget(m_strengthLabel);

    m_confirmEdit = new QLineEdit();
    m_confirmEdit->setEchoMode(QLineEdit::Password);
    m_confirmEdit->setPlaceholderText("Confirm Password");
    m_confirmEdit->setStyleSheet("padding: 8px; background: #333; border: 1px solid #555; border-radius: 4px; color: white;");
    layout->addWidget(m_confirmEdit);
    
    m_saveToKeyring = new QCheckBox("Save to System Keyring (Recommended)");
    m_saveToKeyring->setChecked(true);
    layout->addWidget(m_saveToKeyring);
    
    layout->addStretch();

    m_createBtn = new QPushButton("Create Vault");
    m_createBtn->setDefault(true);
    m_createBtn->setStyleSheet("background-color: #00E5FF; color: black; font-weight: bold; padding: 10px; border-radius: 4px;");
    connect(m_createBtn, &QPushButton::clicked, this, &SetupDialog::onCreate);
    layout->addWidget(m_createBtn);
}

void SetupDialog::onPasswordChanged(const QString& text) {
    int score = Core::Utils::PasswordGenerator::calculateStrength(text);
    QString color = "#FF5252"; // Red
    QString textScore = "Weak";
    
    if (score > 60) { color = "#FFD740"; textScore = "Medium"; } // Yellow
    if (score > 80) { color = "#69F0AE"; textScore = "Strong"; } // Green
    
    m_strengthLabel->setText(QString("Strength: <span style='color:%1'>%2</span>").arg(color, textScore));
}

void SetupDialog::onCreate() {
    QString p1 = m_passwordEdit->text();
    QString p2 = m_confirmEdit->text();
    
    if (p1.length() < 8) {
        QMessageBox::warning(this, "Weak Password", "Password must be at least 8 characters long.");
        return;
    }
    
    if (p1 != p2) {
        QMessageBox::warning(this, "Mismatch", "Passwords do not match.");
        return;
    }

    // Logic to initialize DB happens in Service?
    // We just return success and let caller handle initialization.
    // But we might want to save to keyring here.
    
    if (m_saveToKeyring->isChecked()) {
         auto keyring = Core::Security::KeyringManager::create();
         if (keyring && keyring->isAvailable()) {
             keyring->storePassword("PassManager", "MasterPassword", p1);
         }
    }
    
    accept();
}

} // namespace UI::Dialogs
