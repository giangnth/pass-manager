#include "AboutDialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

namespace UI::Dialogs {

AboutDialog::AboutDialog(QWidget *parent) 
    : QDialog(parent) 
{
    setupUi();
}

AboutDialog::~AboutDialog() = default;

void AboutDialog::setupUi() {
    setWindowTitle("About PassManager");
    resize(400, 300);

    QVBoxLayout *layout = new QVBoxLayout(this);

    // App Icon/Title
    QLabel *titleLabel = new QLabel("PassManager", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; margin-bottom: 10px;");
    layout->addWidget(titleLabel);

    QLabel *versionLabel = new QLabel(QString("Version: %1").arg(qApp->applicationVersion().isEmpty() ? "1.0.0" : qApp->applicationVersion()), this);
    versionLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(versionLabel);

    // Description
    QLabel *descLabel = new QLabel("A secure, local-first password manager built with Qt and Libsodium.", this);
    descLabel->setWordWrap(true);
    descLabel->setAlignment(Qt::AlignCenter);
    descLabel->setStyleSheet("margin: 20px; color: #aaa;");
    layout->addWidget(descLabel);

    // Libraries
    QLabel *libsLabel = new QLabel("Powered by:\n- Qt 6\n- Libsodium (Encryption)\n- SQLCipher (Database)\n- Libsecret (Keyring)", this);
    libsLabel->setAlignment(Qt::AlignCenter);
    libsLabel->setStyleSheet("color: #888; margin-bottom: 20px;");
    layout->addWidget(libsLabel);

    layout->addStretch();

    // Close Button
    QPushButton *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &AboutDialog::accept);
    layout->addWidget(closeBtn);
}

} // namespace UI::Dialogs
