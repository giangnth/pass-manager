#include "ShortcutManager.h"
#include <QDebug>

namespace Utils {

ShortcutManager& ShortcutManager::instance() {
    static ShortcutManager instance;
    return instance;
}

void ShortcutManager::registerAction(const QString& id, const QString& description, const QKeySequence& defaultSequence, std::function<void()> callback) {
    QAction* action = new QAction(nullptr); // Parentless action, strictly for shortcut tracking? No, usually attached to window.
    // Actually, for global/window-wide shortcuts, we often attach them to the MainWindow.
    // But here we might just want to manage the binding.
    // Let's assume the caller provides the callback, we create an action but where do we add it?
    // Using a QAction* overload is better for existing UI actions.
    
    // If we just want to store metadata:
    action->setShortcut(defaultSequence);
    connect(action, &QAction::triggered, callback);
    
    registerAction(id, description, defaultSequence, action);
}

void ShortcutManager::registerAction(const QString& id, const QString& description, const QKeySequence& defaultSequence, QAction* action) {
    if (!action) return;
    
    ShortcutInfo info;
    info.description = description;
    info.sequence = defaultSequence;
    info.action = action;
    
    // Apply shortcut
    action->setShortcut(defaultSequence);
    action->setShortcutContext(Qt::ApplicationShortcut); // Or WindowShortcut
    
    m_shortcuts[id] = info;
}

QKeySequence ShortcutManager::getShortcut(const QString& id) const {
    return m_shortcuts.value(id).sequence;
}

QString ShortcutManager::getDescription(const QString& id) const {
    return m_shortcuts.value(id).description;
}

} // namespace Utils
