#include <QApplication>
#include "ui/windows/MainWindow.h"
#include "core/crypto/SecureString.h"
#include <QMessageBox>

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

    try {
        Core::Crypto::SecureString::init();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Fatal Error", 
            QString("Failed to initialize security subsystem: %1").arg(e.what()));
        return 1;
    }

    MainWindow window;
    window.show();

    return app.exec();
}
