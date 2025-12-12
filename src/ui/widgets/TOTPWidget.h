#pragma once

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>

namespace UI::Widgets {

class TOTPWidget : public QWidget {
    Q_OBJECT

public:
    explicit TOTPWidget(QWidget *parent = nullptr);
    void setEntry(const QString& uuid);

private slots:
    void onTick();
    void onSetupClicked();
    void onDeleteClicked();

private:
    void updateUI();
    
    QString m_currentUuid;
    bool m_hasSecret = false;
    
    QLabel *m_codeLabel;
    QProgressBar *m_timeProgress;
    QPushButton *m_setupBtn;
    QPushButton *m_deleteBtn; // Small trash icon or similar
    QTimer *m_timer;
};

} // namespace UI::Widgets
