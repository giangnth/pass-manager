#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>

namespace UI::Dialogs {

class TOTPSetupDialog : public QDialog {
    Q_OBJECT

public:
    explicit TOTPSetupDialog(QWidget *parent = nullptr);
    QString getSecretKey() const;

private slots:


private:
    void setupUi();
    
    QLineEdit *m_secretInput;
    QLineEdit *m_verifyInput; // User types the code they see (not needed? User types Key, we show Code?)
    // Actually standard flow: User scans QR (gets key). We show code. User types code to confirm?
    // Manual: User types Key. We generate Code. User checks if matches Service?
    // More robust: User types Key. We Generate Code. User confirms "Yes, this matches".
    // Or: User types Key. That's it.
    
    // Better flow: User types secret. We show the current code immediately.
    
    QLabel *m_previewCodeLabel;
    QString m_finalSecret;
};

} // namespace UI::Dialogs
