#pragma once

#include <QWidget>
#include <QObject>

namespace Utils {

class AnimationController : public QObject {
    Q_OBJECT
public:
    static AnimationController& instance();

    // Standard animations
    void fadeIn(QWidget* widget, int duration = 300);
    void fadeOut(QWidget* widget, int duration = 300);
    
    // Slide animations
    enum class Direction { Left, Right, Up, Down };
    void slideIn(QWidget* widget, Direction direction, int duration = 250);
    
    // Shake animation for errors (e.g., bad password)
    void shake(QWidget* widget);

private:
    AnimationController() = default;
    
    // Security check: Returns true if widget contains sensitive data
    // and should NOT be animated via opacity/transforms that might leak to compositor
    bool isSecureWidget(QWidget* widget) const;
};

} // namespace Utils
