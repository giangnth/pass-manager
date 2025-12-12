#include "SecurityMonitor.h"
#include <QDebug>
#include <QApplication>
#include <QClipboard>
#include <QTimer>

namespace Core::Security {

SecurityMonitor& SecurityMonitor::instance() {
    static SecurityMonitor instance;
    return instance;
}

SecurityMonitor::SecurityMonitor() {
    m_idleTimer = new QTimer(this);
    m_idleTimer->setSingleShot(true);
    connect(m_idleTimer, &QTimer::timeout, this, &SecurityMonitor::lockRequested);
}

void SecurityMonitor::startMonitoring() {
    // In a real app, we'd install an event filter on QApplication to detect mouse/keyboard
    // For now, simpler timeout logic (lock X minutes after start/reset).
    // Let's assume we call resetIdleTimer() on interaction.
    resetIdleTimer();
}

void SecurityMonitor::stopMonitoring() {
    m_idleTimer->stop();
}

void SecurityMonitor::resetIdleTimer() {
    if (m_timeoutMinutes > 0) {
        m_idleTimer->start(m_timeoutMinutes * 60 * 1000);
    }
}

void SecurityMonitor::setAutoLockTimeout(int minutes) {
    m_timeoutMinutes = minutes;
    if (minutes > 0) {
        resetIdleTimer();
    } else {
        stopMonitoring();
    }
}

int SecurityMonitor::autoLockTimeout() const {
    return m_timeoutMinutes;
}

void SecurityMonitor::scheduleClipboardClear(int seconds) {
    QTimer::singleShot(seconds * 1000, this, []() {
        QClipboard *clipboard = QApplication::clipboard();
        if (clipboard) {
            clipboard->clear();
            qDebug() << "Clipboard cleared for security.";
        }
    });
}

} // namespace Core::Security
