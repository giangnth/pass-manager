#include "TOTPSetupDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QTimer>
#include "../../core/crypto/TOTPGenerator.h"

namespace UI::Dialogs {

TOTPSetupDialog::TOTPSetupDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Setup TOTP");
    resize(350, 200);
    setupUi();
    
    // Timer to update preview
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        QString secret = m_secretInput->text().remove(" ");
        if (!secret.isEmpty()) {
            QString code = Core::Crypto::TOTPGenerator::generate(secret);
            m_previewCodeLabel->setText(code.isEmpty() ? "Invalid Key" : code);
        }
    });
    timer->start(1000);
}

void TOTPSetupDialog::setupUi() {
    QVBoxLayout *layout = new QVBoxLayout(this);
    
    QLabel *info = new QLabel("Enter the Secret Key provided by the service (Base32).");
    info->setWordWrap(true);
    layout->addWidget(info);
    
    m_secretInput = new QLineEdit(this);
    m_secretInput->setPlaceholderText("e.g. JBSWY3DPEHPK3PXP");
    layout->addWidget(m_secretInput);
    
    layout->addWidget(new QLabel("Current Code Preview:"));
    m_previewCodeLabel = new QLabel("------", this);
    QFont f = m_previewCodeLabel->font();
    f.setPointSize(18);
    f.setBold(true);
    m_previewCodeLabel->setFont(f);
    m_previewCodeLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_previewCodeLabel);
    
    QPushButton *saveBtn = new QPushButton("Save", this);
    saveBtn->setStyleSheet("background-color: #2962FF; color: white; padding: 5px;");
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        QString s = m_secretInput->text().remove(" ");
        if (s.isEmpty()) return;
        
        // Validate Base32?
        if (Core::Crypto::TOTPGenerator::generate(s).isEmpty()) {
             QMessageBox::warning(this, "Error", "Invalid Secret Key format.");
             return;
        }
        
        m_finalSecret = s;
        accept();
    });
    layout->addWidget(saveBtn);
}

QString TOTPSetupDialog::getSecretKey() const {
    return m_finalSecret; // Plaintext for now, caller functions encrypt it
}

} // namespace UI::Dialogs
