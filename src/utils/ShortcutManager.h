#pragma once

#include <QObject>
#include <QKeySequence>
#include <QMap>
#include <QAction>

namespace Utils {

class ShortcutManager : public QObject {
    Q_OBJECT
public:
    static ShortcutManager& instance();

    void registerAction(const QString& id, const QString& description, const QKeySequence& defaultSequence, std::function<void()> callback);
    void registerAction(const QString& id, const QString& description, const QKeySequence& defaultSequence, QAction* action);

    QKeySequence getShortcut(const QString& id) const;
    QString getDescription(const QString& id) const;
    
    // Future: Load/Save to settings

private:
    ShortcutManager() = default;

    struct ShortcutInfo {
        QString description;
        QKeySequence sequence;
        QAction* action = nullptr;
    };
    
    QMap<QString, ShortcutInfo> m_shortcuts;
};

} // namespace Utils
