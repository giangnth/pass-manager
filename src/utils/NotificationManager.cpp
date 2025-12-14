#include "NotificationManager.h"

namespace Utils {

NotificationManager& NotificationManager::instance() {
    static NotificationManager instance;
    return instance;
}

void NotificationManager::notify(const QString& title, const QString& message, Type type) {
    emit notificationRequested(title, message, type);
}

} // namespace Utils
