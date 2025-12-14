#include "ThemeManager.h"
#include <QPalette>
#include <QDebug>

namespace Utils {

ThemeManager& ThemeManager::instance() {
    static ThemeManager instance;
    return instance;
}

ThemeManager::ThemeManager() : m_currentTheme(Theme::Dark) { // Default to Dark
    loadBuiltInTheme(m_currentTheme);
}

void ThemeManager::setTheme(Theme theme) {
    if (m_currentTheme == theme) return;
    
    m_currentTheme = theme;
    loadBuiltInTheme(theme);
    
    // Apply to application
    qApp->setStyleSheet(m_styleSheet);
    
    emit themeChanged(m_currentTheme);
}

ThemeManager::Theme ThemeManager::currentTheme() const {
    return m_currentTheme;
}

QColor ThemeManager::getColor(const QString& key) const {
    return m_colors.value(key, Qt::white);
}

QString ThemeManager::getStyleSheet() const {
    return m_styleSheet;
}

ThemeManager::Palette ThemeManager::getPalette() const {
    // Return structured palette based on current map
    return {
        getColor("primary"),
        getColor("secondary"),
        getColor("background"),
        getColor("surface"),
        getColor("text"),
        getColor("error"),
        getColor("success")
    };
}

void ThemeManager::loadBuiltInTheme(Theme theme) {
    m_colors.clear();
    
    if (theme == Theme::Light) {
        m_colors["primary"] = QColor("#1976D2");
        m_colors["secondary"] = QColor("#424242");
        m_colors["background"] = QColor("#F5F5F5"); // Off-white
        m_colors["surface"] = QColor("#FFFFFF");
        m_colors["text"] = QColor("#212121");
        m_colors["error"] = QColor("#D32F2F");
        m_colors["success"] = QColor("#388E3C");
        
        m_styleSheet = R"(
            QMainWindow, QDialog { background-color: #F5F5F5; color: #212121; }
            QWidget { font-family: 'Segoe UI', 'Roboto', sans-serif; font-size: 14px; }
            QLineEdit { padding: 8px; border: 1px solid #CCC; border-radius: 4px; background: #FFF; color: #212121; }
            QPushButton { padding: 8px 16px; border-radius: 4px; background: #E0E0E0; border: none; }
            QPushButton:hover { background: #D5D5D5; }
            QPushButton[primary="true"] { background-color: #1976D2; color: white; }
            QPushButton[primary="true"]:hover { background-color: #1565C0; }
            QListWidget { background: #FFFFFF; border: 1px solid #DDD; }
            QListWidget::item:selected { background: #E3F2FD; color: #1976D2; }
            QLabel { color: #212121; }
        )";
        
    } else if (theme == Theme::Dark) {
        m_colors["primary"] = QColor("#90CAF9");
        m_colors["secondary"] = QColor("#B0BEC5");
        m_colors["background"] = QColor("#121212"); // Deep dark
        m_colors["surface"] = QColor("#1E1E1E");
        m_colors["text"] = QColor("#FAFAFA"); // High contrast white
        m_colors["error"] = QColor("#EF5350"); // Lighter red for dark mode
        m_colors["success"] = QColor("#66BB6A"); // Lighter green
        
        m_styleSheet = R"(
            QMainWindow, QDialog { background-color: #121212; color: #FAFAFA; }
            QWidget { font-family: 'Segoe UI', 'Roboto', sans-serif; font-size: 14px; }
            QLineEdit { padding: 8px; border: 1px solid #424242; border-radius: 4px; background: #2C2C2C; color: #FAFAFA; }
            QLineEdit:focus { border: 1px solid #90CAF9; }
            QPushButton { padding: 8px 16px; border-radius: 4px; background: #333; color: #FFF; border: 1px solid #444; }
            QPushButton:hover { background: #424242; }
            QPushButton[primary="true"] { background-color: #1565C0; border: none; } /* Darker blue bg, light text */
            QPushButton[primary="true"]:hover { background-color: #0D47A1; }
            QListWidget { background: #1E1E1E; border: 1px solid #333; color: #FAFAFA; outline: none; }
            QListWidget::item { padding: 8px; border-bottom: 1px solid #2C2C2C; }
            QListWidget::item:selected { background: #1565C0; color: #FFF; }
            QListWidget::item:hover { background: #2C2C2C; }
            QLabel { color: #FAFAFA; }
            QGroupBox { border: 1px solid #424242; margin-top: 20px; }
            QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px; color: #90CAF9; }
        )";
    }
}

} // namespace Utils
