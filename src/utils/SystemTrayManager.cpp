#include "SystemTrayManager.h"
#include <QApplication>
#include <QStyle>

namespace Utils {

SystemTrayManager::SystemTrayManager(QObject* parent) 
    : QObject(parent)
{
    m_trayIcon = new QSystemTrayIcon(this);
    // Use a standard icon for now, or app icon if set
    m_trayIcon->setIcon(QIcon::fromTheme("security-high", QApplication::style()->standardIcon(QStyle::SP_ComputerIcon)));
    
    setupMenu();
    
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            emit showWindowRequested();
        }
    });
}

SystemTrayManager::~SystemTrayManager() {
    // Cleanup handled by QObject tree
}

void SystemTrayManager::setupMenu() {
    m_menu = new QMenu();
    
    m_showAction = m_menu->addAction("Show PassManager");
    connect(m_showAction, &QAction::triggered, this, &SystemTrayManager::showWindowRequested);
    
    m_menu->addSeparator();
    
    m_lockAction = m_menu->addAction("Lock");
    connect(m_lockAction, &QAction::triggered, this, &SystemTrayManager::lockRequested);
    
    m_menu->addSeparator();
    
    m_quitAction = m_menu->addAction("Quit");
    connect(m_quitAction, &QAction::triggered, this, &SystemTrayManager::quitRequested);
    
    m_trayIcon->setContextMenu(m_menu);
}

void SystemTrayManager::show() {
    m_trayIcon->show();
}

void SystemTrayManager::hide() {
    m_trayIcon->hide();
}

void SystemTrayManager::showMessage(const QString& title, const QString& msg, QSystemTrayIcon::MessageIcon icon) {
    m_trayIcon->showMessage(title, msg, icon, 3000);
}

void SystemTrayManager::setLocked(bool locked) {
    m_lockAction->setEnabled(!locked);
    m_showAction->setText(locked ? "Unlock PassManager" : "Show PassManager");
    
    // Update icon potentially
    if (locked) {
        m_trayIcon->setToolTip("PassManager (Locked)");
    } else {
        m_trayIcon->setToolTip("PassManager (Unlocked)");
    }
}

} // namespace Utils
