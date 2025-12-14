#pragma once

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>

namespace Utils {

class SystemTrayManager : public QObject {
    Q_OBJECT
public:
    explicit SystemTrayManager(QObject* parent = nullptr);
    ~SystemTrayManager() override;

    void show();
    void hide();
    void showMessage(const QString& title, const QString& msg, QSystemTrayIcon::MessageIcon icon = QSystemTrayIcon::Information);
    
    // Actions management
    void setLocked(bool locked);

signals:
    void showWindowRequested();
    void lockRequested();
    void quitRequested();

private:
    void setupMenu();
    
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_menu;
    QAction* m_showAction;
    QAction* m_lockAction;
    QAction* m_quitAction;
};

} // namespace Utils
