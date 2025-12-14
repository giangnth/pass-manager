#include "AnimationController.h"
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QSequentialAnimationGroup>
#include <QDebug>
#include "../ui/widgets/SecureLineEdit.h"

namespace Utils {

AnimationController& AnimationController::instance() {
    static AnimationController instance;
    return instance;
}

bool AnimationController::isSecureWidget(QWidget* widget) const {
    if (!widget) return false;
    
    // Check if it IS a SecureLineEdit
    if (qobject_cast<UI::Widgets::SecureLineEdit*>(widget)) {
        return true;
    }
    
    // Check recursively if it contains one? 
    // For now, simpler check: check secure property or class name
    // Assuming UI::Widgets::SecureLineEdit is the main concern.
    const QObjectList& children = widget->children();
    for (QObject* child : children) {
        if (qobject_cast<UI::Widgets::SecureLineEdit*>(child)) {
            return true;
        }
    }
    
    return false;
}

void AnimationController::fadeIn(QWidget* widget, int duration) {
    if (!widget) return;
    
    // Security Bypass
    if (isSecureWidget(widget)) {
        widget->show();
        // Maybe ensure fully opaque just in case
        return; 
    }

    QGraphicsOpacityEffect* effect = new QGraphicsOpacityEffect(widget);
    widget->setGraphicsEffect(effect);
    
    QPropertyAnimation* animation = new QPropertyAnimation(effect, "opacity");
    animation->setDuration(duration);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutQuad);
    
    widget->show();
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void AnimationController::fadeOut(QWidget* widget, int duration) {
    if (!widget) return;
    
    if (isSecureWidget(widget)) {
        widget->hide();
        return;
    }

    QGraphicsOpacityEffect* effect = new QGraphicsOpacityEffect(widget);
    widget->setGraphicsEffect(effect);
    
    QPropertyAnimation* animation = new QPropertyAnimation(effect, "opacity");
    animation->setDuration(duration);
    animation->setStartValue(1.0);
    animation->setEndValue(0.0);
    animation->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(animation, &QPropertyAnimation::finished, widget, &QWidget::hide);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void AnimationController::slideIn(QWidget* widget, Direction direction, int duration) {
    if (!widget) return;
    
    if (isSecureWidget(widget)) {
        widget->show();
        return;
    }

    // Geometry animation
    QRect finalGeometry = widget->geometry();
    QRect startGeometry = finalGeometry;
    
    switch (direction) {
        case Direction::Left: startGeometry.translate(widget->width(), 0); break;
        case Direction::Right: startGeometry.translate(-widget->width(), 0); break;
        case Direction::Up: startGeometry.translate(0, widget->height()); break;
        case Direction::Down: startGeometry.translate(0, -widget->height()); break;
    }
    
    widget->setGeometry(startGeometry);
    widget->show();
    
    QPropertyAnimation* animation = new QPropertyAnimation(widget, "geometry");
    animation->setDuration(duration);
    animation->setStartValue(startGeometry);
    animation->setEndValue(finalGeometry);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void AnimationController::shake(QWidget* widget) {
    if (!widget) return;
    
    // Shake is generally safe for security (it's movement, not transparency/snapshotting),
    // but implies valid window contents. Let's allow it for feedback.
    
    QPropertyAnimation* animation = new QPropertyAnimation(widget, "pos");
    animation->setDuration(300);
    animation->setLoopCount(3);
    
    QPoint pos = widget->pos();
    animation->setKeyValueAt(0, pos);
    animation->setKeyValueAt(0.25, pos + QPoint(-5, 0));
    animation->setKeyValueAt(0.75, pos + QPoint(5, 0));
    animation->setKeyValueAt(1, pos);
    
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace Utils
