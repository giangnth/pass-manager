#include "AddEntryDialog.h"
#include "../../core/services/PasswordService.h"
#include "../../utils/PasswordGenerator.h"
#include "../../core/models/PasswordEntry.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>

namespace UI::Dialogs {

AddEntryDialog::AddEntryDialog(QWidget *parent) : QDialog(parent) {
    setupUi();
}

bool AddEntryDialog::showDialog(QWidget *parent) {
    AddEntryDialog dialog(parent);
    return dialog.exec() == QDialog::Accepted;
}

void AddEntryDialog::setupUi() {
    setWindowTitle("Add New Entry");
    resize(400, 500);
    setStyleSheet("background-color: #2D2D2D; color: white; QLineEdit { padding: 5px; background: #333; border: 1px solid #555; color: white; }");

    auto layout = new QVBoxLayout(this);
    
    // Title
    layout->addWidget(new QLabel("Title:"));
    m_titleEdit = new QLineEdit();
    layout->addWidget(m_titleEdit);
    
    // Username
    layout->addWidget(new QLabel("Username:"));
    m_usernameEdit = new QLineEdit();
    layout->addWidget(m_usernameEdit);
    
    // Password
    layout->addWidget(new QLabel("Password:"));
    auto passLayout = new QHBoxLayout();
    m_passwordEdit = new QLineEdit();
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    passLayout->addWidget(m_passwordEdit);
    
    auto genBtn = new QPushButton("Generate");
    connect(genBtn, &QPushButton::clicked, this, &AddEntryDialog::onGeneratePassword);
    passLayout->addWidget(genBtn);
    layout->addLayout(passLayout);
    
    // URL
    layout->addWidget(new QLabel("URL:"));
    m_urlEdit = new QLineEdit();
    layout->addWidget(m_urlEdit);
    
    // Category
    layout->addWidget(new QLabel("Category:"));
    m_categoryCombo = new QComboBox();
    m_categoryCombo->addItems({"Uncategorized", "Social", "Work", "Finance"}); // Placeholder
    layout->addWidget(m_categoryCombo);
    
    // Notes
    layout->addWidget(new QLabel("Notes:"));
    m_notesEdit = new QTextEdit();
    layout->addWidget(m_notesEdit);
    
    // Buttons
    auto btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    
    m_cancelBtn = new QPushButton("Cancel");
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(m_cancelBtn);
    
    m_saveBtn = new QPushButton("Save");
    m_saveBtn->setDefault(true);
    m_saveBtn->setStyleSheet("background-color: #00E5FF; color: black; font-weight: bold;");
    connect(m_saveBtn, &QPushButton::clicked, this, &AddEntryDialog::onSave);
    btnLayout->addWidget(m_saveBtn);
    
    layout->addLayout(btnLayout);
}

void AddEntryDialog::onGeneratePassword() {
    m_passwordEdit->setText(Core::Utils::PasswordGenerator::generate());
    m_passwordEdit->setEchoMode(QLineEdit::Normal); // Show generated pass temporarily
}

void AddEntryDialog::onSave() {
    if (m_titleEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Validation Error", "Title is required.");
        return;
    }

    Core::Models::PasswordEntry entry;
    entry.setTitle(m_titleEdit->text());
    entry.setUsername(m_usernameEdit->text());
    entry.setPassword(Core::Crypto::SecureString(m_passwordEdit->text().toStdString()));
    entry.setUrl(m_urlEdit->text());
    entry.setNotes(m_notesEdit->toPlainText());
    // category mapping todo
    
    if (Core::Services::PasswordService::instance().addEntry(entry)) {
        accept();
    } else {
        QMessageBox::critical(this, "Error", "Failed to add entry. Database might be locked or invalid.");
    }
}

} // namespace UI::Dialogs
