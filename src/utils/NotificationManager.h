#pragma once

#include <QObject>
#include <QString>

namespace Utils {

class NotificationManager : public QObject {
    Q_OBJECT
public:
    enum class Type {
        Info,
        Success,
        Warning,
        Error
    };

    static NotificationManager& instance();

    void notify(const QString& title, const QString& message, Type type = Type::Info);

signals:
    void notificationRequested(const QString& title, const QString& message, Utils::NotificationManager::Type type);

private:
    NotificationManager() = default;
};

} // namespace Utils
