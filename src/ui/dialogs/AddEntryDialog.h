#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>

namespace UI::Dialogs {

class AddEntryDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddEntryDialog(QWidget *parent = nullptr);
    
    // Returns true if entry was added
    static bool showDialog(QWidget *parent = nullptr);

private slots:
    void onGeneratePassword();
    void onSave();

private:
    void setupUi();
    
    QLineEdit *m_titleEdit;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLineEdit *m_urlEdit;
    QTextEdit *m_notesEdit;
    QComboBox *m_categoryCombo;
    QPushButton *m_saveBtn;
    QPushButton *m_cancelBtn;
};

} // namespace UI::Dialogs
