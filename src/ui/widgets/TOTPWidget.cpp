#include "TOTPWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QDateTime>
#include <QClipboard>
#include <QApplication>
#include "../../core/services/PasswordService.h"
#include "../../core/crypto/TOTPGenerator.h"
#include "../dialogs/TOTPSetupDialog.h"

namespace UI::Widgets {

TOTPWidget::TOTPWidget(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    
    // Code Display Area
    QWidget *displayArea = new QWidget(this);
    QHBoxLayout *displayLayout = new QHBoxLayout(displayArea);
    displayLayout->setContentsMargins(0,0,0,0);
    
    m_codeLabel = new QLabel("--- ---", this);
    m_codeLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #00E5FF; letter-spacing: 2px;");
    
    // Copy on click
    // Need custom label or event filter? Simplest: PushButton styled as label?
    // Or just make it selectable.
    m_codeLabel->setCursor(Qt::PointingHandCursor);
    // TODO: Add click event filter
    
    m_deleteBtn = new QPushButton("Del", this);
    m_deleteBtn->setFixedSize(30, 20);
    m_deleteBtn->setStyleSheet("background: #D32F2F; color: white; border: none; font-size: 10px;");
    connect(m_deleteBtn, &QPushButton::clicked, this, &TOTPWidget::onDeleteClicked);
    
    displayLayout->addWidget(m_codeLabel);
    displayLayout->addStretch();
    displayLayout->addWidget(m_deleteBtn);
    
    layout->addWidget(displayArea);
    
    m_timeProgress = new QProgressBar(this);
    m_timeProgress->setFixedHeight(4);
    m_timeProgress->setTextVisible(false);
    m_timeProgress->setStyleSheet("QProgressBar::chunk { background-color: #00E5FF; }");
    layout->addWidget(m_timeProgress);
    
    m_setupBtn = new QPushButton("Setup 2FA", this);
    m_setupBtn->setStyleSheet("background-color: #2962FF; color: white;");
    connect(m_setupBtn, &QPushButton::clicked, this, &TOTPWidget::onSetupClicked);
    layout->addWidget(m_setupBtn);
    
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &TOTPWidget::onTick);
    m_timer->start(100); // 100ms for smooth progress
}

void TOTPWidget::setEntry(const QString& uuid) {
    m_currentUuid = uuid;
    updateUI();
}

void TOTPWidget::updateUI() {
    if (m_currentUuid.isEmpty()) {
        hide();
        return;
    }
    show();
    
    auto secret = Core::Services::PasswordService::instance().getTotpSecret(m_currentUuid);
    m_hasSecret = secret.has_value();
    
    if (m_hasSecret) {
        m_setupBtn->hide();
        m_codeLabel->show();
        m_timeProgress->show();
        m_deleteBtn->show();
        onTick(); // Immediate update
    } else {
        m_setupBtn->show();
        m_codeLabel->hide();
        m_timeProgress->hide();
        m_deleteBtn->hide();
    }
}

void TOTPWidget::onTick() {
    if (!m_hasSecret) return;
    
    auto secretSecure = Core::Services::PasswordService::instance().getTotpSecret(m_currentUuid);
    if (!secretSecure) {
        m_hasSecret = false;
        updateUI();
        return;
    }
    QString secret = QString::fromUtf8(secretSecure->data()); // Convert SecureString to QString for Generator
    
    QString code = Core::Crypto::TOTPGenerator::generate(secret);
    m_codeLabel->setText(code.mid(0,3) + " " + code.mid(3));
    
    qint64 now = QDateTime::currentSecsSinceEpoch();
    int period = 30;
    int remain = period - (now % period);
    
    m_timeProgress->setRange(0, period * 10); // *10 for smoothness
    // Calculate progress: We want it to decrease? Or loop?
    // Standard: Decrease from 30 to 0.
    qint64 ms = QDateTime::currentMSecsSinceEpoch();
    int msRemain = (period * 1000) - (ms % (period * 1000));
    
    m_timeProgress->setValue(msRemain / 100);
    
    if (remain <= 5) {
        m_timeProgress->setStyleSheet("QProgressBar::chunk { background-color: #D32F2F; }");
        m_codeLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #D32F2F; letter-spacing: 2px;");
    } else {
        m_timeProgress->setStyleSheet("QProgressBar::chunk { background-color: #00E5FF; }");
        m_codeLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #00E5FF; letter-spacing: 2px;");
    }
}

void TOTPWidget::onSetupClicked() {
    UI::Dialogs::TOTPSetupDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        QString secret = dlg.getSecretKey();
        Core::Crypto::SecureString secStr(secret.toStdString());
        if (Core::Services::PasswordService::instance().setTotpSecret(m_currentUuid, secStr)) {
            updateUI();
        }
    }
}

void TOTPWidget::onDeleteClicked() {
    if (QMessageBox::question(this, "Remove 2FA", "Are you sure you want to remove the 2FA secret for this entry?") == QMessageBox::Yes) {
        if (Core::Services::PasswordService::instance().removeTotpSecret(m_currentUuid)) {
            updateUI();
        } else {
             QMessageBox::warning(this, "Error", "Failed to remove 2FA secret.");
        }
    }
}

} // namespace UI::Widgets
