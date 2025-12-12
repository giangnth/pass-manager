#include <iostream>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include "../core/database/DatabaseManager.h"
#include "../core/crypto/SecureString.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    try {
        Core::Crypto::SecureString::init();
    } catch (const std::exception& e) {
        qCritical() << "Sodium init failed:" << e.what();
        return 1;
    }

    QString dbPath = "test_login.db";
    
    // Cleanup
    if (QFile::exists(dbPath)) {
        QFile::remove(dbPath);
    }

    qDebug() << "=== Starting Reproduction Test ===";
    qDebug() << "DB Path:" << dbPath;
    
    Core::Crypto::SecureString pass("securePassword123");
    
    // 1. Setup Phase
    qDebug() << "[Setup] Opening new DB...";
    bool ok = Core::Database::DatabaseManager::instance().open(dbPath, pass);
    if (!ok) {
        qCritical() << "[Setup] FATAL: Failed to open new DB.";
        return 1;
    }
    
    qDebug() << "[Setup] Initializing Schema (Write Operation)...";
    if (!Core::Database::DatabaseManager::instance().initializeSchema()) {
        qCritical() << "[Setup] FATAL: Failed to init schema.";
        return 1;
    }

    qDebug() << "[Setup] Closing DB...";
    Core::Database::DatabaseManager::instance().close();
    
    if (!QFile::exists(dbPath)) {
        qCritical() << "[Check] FATAL: DB file was not created!";
        return 1;
    }
    
    qDebug() << "[Check] File exists. Size:" << QFileInfo(dbPath).size();

    // 2. Login Phase
    qDebug() << "[Login] Re-opening DB with CORRECT password...";
    ok = Core::Database::DatabaseManager::instance().open(dbPath, pass);
    if (ok) {
        qDebug() << "[Login] SUCCESS: Database verified and opened.";
    } else {
        qCritical() << "[Login] FATAL: Failed to open DB with correct password.";
        return 1;
    }
    
    Core::Database::DatabaseManager::instance().close();
    qDebug() << "=== Test Finished Successfully ===";
    
    return 0;
}
