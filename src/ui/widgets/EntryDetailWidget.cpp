#include "EntryDetailWidget.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QApplication>
#include <QClipboard>

namespace UI::Widgets {

EntryDetailWidget::EntryDetailWidget(QWidget *parent) : QWidget(parent) {
    setupUi();
}

void EntryDetailWidget::setupUi() {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);
    
    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: white; margin-bottom: 20px;");
    layout->addWidget(m_titleLabel);
    
    QFormLayout *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    
    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setReadOnly(true);
    QPushButton *copyUser = new QPushButton("Copy", this);
    copyUser->setFixedWidth(60);
    connect(copyUser, &QPushButton::clicked, this, &EntryDetailWidget::onCopyUsername);
    QHBoxLayout *userLay = new QHBoxLayout();
    userLay->addWidget(m_usernameEdit);
    userLay->addWidget(copyUser);
    form->addRow("Username:", userLay);
    
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setReadOnly(true);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    QPushButton *copyPass = new QPushButton("Copy", this);
    copyPass->setFixedWidth(60);
    connect(copyPass, &QPushButton::clicked, this, &EntryDetailWidget::onCopyPassword);
    QHBoxLayout *passLay = new QHBoxLayout();
    passLay->addWidget(m_passwordEdit);
    passLay->addWidget(copyPass);
    form->addRow("Password:", passLay);
    
    m_urlEdit = new QLineEdit(this);
    m_urlEdit->setReadOnly(true);
    form->addRow("URL:", m_urlEdit);
    
    layout->addLayout(form);
    
    layout->addWidget(new QLabel("Notes:"));
    m_notesEdit = new QTextEdit(this);
    m_notesEdit->setReadOnly(true);
    m_notesEdit->setMaximumHeight(100);
    layout->addWidget(m_notesEdit);
    
    // TOTP Section
    layout->addSpacing(20);
    layout->addWidget(new QLabel("Time-based One-Time Password (2FA):"));
    m_totpWidget = new TOTPWidget(this);
    layout->addWidget(m_totpWidget);
    
    layout->addStretch();
}

void EntryDetailWidget::setEntry(const Core::Models::PasswordEntry& entry) {
    m_currentEntry = entry;
    m_titleLabel->setText(entry.title());
    m_usernameEdit->setText(entry.username());
    auto pass = entry.password();
    m_passwordEdit->setText(QString::fromUtf8(pass.data(), pass.size()));
    m_passwordEdit->setCursorPosition(0); // Reset scroll
    m_urlEdit->setText(entry.url());
    m_notesEdit->setText(entry.notes());
    
    m_totpWidget->setEntry(entry.uuid());
}

void EntryDetailWidget::clear() {
    m_titleLabel->clear();
    m_usernameEdit->clear();
    m_passwordEdit->clear();
    m_urlEdit->clear();
    m_notesEdit->clear();
    m_totpWidget->hide();
}

void EntryDetailWidget::onCopyUsername() {
    QApplication::clipboard()->setText(m_currentEntry.username());
}

void EntryDetailWidget::onCopyPassword() {
    auto pass = m_currentEntry.password();
    QApplication::clipboard()->setText(QString::fromUtf8(pass.data(), pass.size()));
}

} // namespace UI::Widgets
