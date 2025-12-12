#pragma once

#include <QDialog>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include "../../core/crypto/SecureString.h"

namespace UI::Dialogs {

class RecoveryDialog : public QDialog {
    Q_OBJECT

public:
    explicit RecoveryDialog(QWidget *parent = nullptr);

private slots:
    void onGenerateClicked();

private:
    void setupUi();
    
    QTextEdit *m_keysDisplay;
    QPushButton *m_generateBtn;
    QLabel *m_statusLabel;
};

} // namespace UI::Dialogs
