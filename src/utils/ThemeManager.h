#pragma once

#include <QObject>
#include <QColor>
#include <QMap>
#include <QApplication>

namespace Utils {

class ThemeManager : public QObject {
    Q_OBJECT
public:
    enum class Theme {
        Light,
        Dark,
        HighContrast
    };

    static ThemeManager& instance();

    void setTheme(Theme theme);
    Theme currentTheme() const;
    
    // safe colors access
    QColor getColor(const QString& key) const;
    QString getStyleSheet() const;

    struct Palette {
        QColor primary;
        QColor secondary;
        QColor background;
        QColor surface;
        QColor text;
        QColor error;
        QColor success;
    };
    Palette getPalette() const;

signals:
    void themeChanged(Theme newTheme);

private:
    ThemeManager();
    void loadBuiltInTheme(Theme theme);
    
    Theme m_currentTheme;
    QMap<QString, QColor> m_colors;
    QString m_styleSheet;
};

} // namespace Utils
