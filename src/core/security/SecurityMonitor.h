#pragma once

#include <QObject>
#include <QTimer>
#include <QDateTime>

namespace Core::Security {

class SecurityMonitor : public QObject {
    Q_OBJECT

public:
    static SecurityMonitor& instance();

    void startMonitoring();
    void stopMonitoring();
    void resetIdleTimer();
    
    // Configuration
    void setAutoLockTimeout(int minutes);
    int autoLockTimeout() const;

    // Actions
    void scheduleClipboardClear(int seconds = 60);


signals:
    void lockRequested();

private:
    SecurityMonitor();
    
    QTimer *m_idleTimer;
    int m_timeoutMinutes = 5; // Default 5 mins
};

} // namespace Core::Security
