#include "SecureLineEdit.h"
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <sodium.h>

namespace UI::Widgets {

SecureLineEdit::SecureLineEdit(QWidget *parent)
    : QLineEdit(parent)
{
    // Default to Password mode
    setEchoMode(QLineEdit::Password);
    
    // Disable Undo/Redo to avoid keeping copies in memory
    // QLineEdit doesn't have direct API to disable undo stack completely, 
    // but preventing context menu and shortcuts helps.
}

SecureLineEdit::~SecureLineEdit() {
    clearMemory();
}

void SecureLineEdit::contextMenuEvent(QContextMenuEvent *event) {
    // Disable context menu to prevent Copy/Paste via mouse
    event->ignore();
}

void SecureLineEdit::keyPressEvent(QKeyEvent *event) {
    // Disable Copy/Cut shortcuts
    if (event->matches(QKeySequence::Copy) || event->matches(QKeySequence::Cut)) {
        event->ignore();
        return;
    }
    // Allow Paste (standard behavior for password fields)? Usually fine.
    
    QLineEdit::keyPressEvent(event);
}

void SecureLineEdit::clearMemory() {
    // Best effort to clear internal buffer.
    // NOTE: QString is implicitly shared (COW), so this is not perfect secure memory.
    // For true security, we would need a custom widget drawing text from SecureString.
    // This is a "Phase 1.5" improvement, not a silver bullet.
    QString txt = text();
    if (!txt.isEmpty()) {
        volatile QChar* data = txt.data();
        size_t size = txt.size() * sizeof(QChar);
        sodium_memzero((void*)data, size);
    }
    setText("");
}

} // namespace UI::Widgets
