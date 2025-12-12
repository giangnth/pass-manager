#include "ConflictDialog.h"
#include <QGroupBox>

namespace UI::Dialogs {

ConflictDialog::ConflictDialog(const Core::Models::PasswordEntry& local, const Core::Models::PasswordEntry& remote, QWidget *parent)
    : QDialog(parent), m_local(local), m_remote(remote)
{
    setWindowTitle("Sync Conflict Detected");
    setupUi();
}

ConflictDialog::Resolution ConflictDialog::resolution() const {
    return m_resolution;
}

void ConflictDialog::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    QLabel *header = new QLabel("A conflict was detected for entry: <b>" + m_local.title() + "</b>");
    header->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(header);
    
    QHBoxLayout *compareLayout = new QHBoxLayout();
    
    // Local
    compareLayout->addWidget(createEntryWidget(m_local, "Local Version", "#E3F2FD"));
    
    // Remote
    compareLayout->addWidget(createEntryWidget(m_remote, "Remote Version", "#FFF3E0"));
    
    mainLayout->addLayout(compareLayout);
    
    QLabel *help = new QLabel("Which version would you like to keep?");
    help->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(help);
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *btnLocal = new QPushButton("Keep Local");
    QPushButton *btnRemote = new QPushButton("Keep Remote");
    
    connect(btnLocal, &QPushButton::clicked, this, &ConflictDialog::onKeepLocal);
    connect(btnRemote, &QPushButton::clicked, this, &ConflictDialog::onKeepRemote);
    
    btnLayout->addWidget(btnLocal);
    btnLayout->addWidget(btnRemote);
    mainLayout->addLayout(btnLayout);
}

QWidget* ConflictDialog::createEntryWidget(const Core::Models::PasswordEntry& entry, const QString& title, const QString& bg) {
    QGroupBox *box = new QGroupBox(title);
    box->setStyleSheet("QGroupBox { background-color: " + bg + "; font-weight: bold; }");
    
    QVBoxLayout *layout = new QVBoxLayout(box);
    
    auto addRow = [&](const QString& label, const QString& value) {
        layout->addWidget(new QLabel("<b>" + label + ":</b> " + value));
    };
    
    addRow("Title", entry.title());
    addRow("Username", entry.username());
    addRow("Modified", QDateTime::fromSecsSinceEpoch(entry.modifiedAtUtc()).toString());
    // Add more fields if needed
    
    layout->addStretch();
    return box;
}

void ConflictDialog::onKeepLocal() {
    m_resolution = KeepLocal;
    accept();
}

void ConflictDialog::onKeepRemote() {
    m_resolution = KeepRemote;
    accept();
}

} // namespace UI::Dialogs
