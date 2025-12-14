#include <QApplication>
#include "ui/windows/MainWindow.h"
#include "core/crypto/SecureString.h"
#include "core/security/KeyringManager.h"
#include <QMessageBox>
#include "utils/ThemeManager.h"

#include "core/utils/Logger.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Init Logger
    Core::Utils::Logger::init();
    qInfo() << "Starting PassManager...";

    app.setOrganizationName("Antigravity");
    app.setApplicationName("PassManager");
    
    QCoreApplication::setOrganizationName("Antigravity");
    QCoreApplication::setApplicationName("PassManager");

    // Initialize Security Components
    try {
        Core::Crypto::SecureString::init();
        Core::Security::KeyringManager::create(); // Ensure keyring availability check 
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Fatal Error", 
            QString("Failed to initialize security subsystem: %1").arg(e.what()));
        return 1;
    }

    // Initialize Theme
    Utils::ThemeManager::instance().setTheme(Utils::ThemeManager::Theme::Dark);

    MainWindow window;
    window.show();

    return app.exec();
}
