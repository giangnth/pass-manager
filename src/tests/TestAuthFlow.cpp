#include <iostream>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <cassert>
#include "../core/database/DatabaseManager.h"
#include "../core/crypto/SecureString.h"
#include "../core/crypto/CryptoManager.h"
#include "../core/repositories/PasswordRepository.h"
#include "../core/models/PasswordEntry.h"

// Simple assertion helper
void assert_true(bool condition, const QString& message) {
    if (!condition) {
        qCritical() << "FAIL:" << message;
        std::exit(1);
    } else {
        qDebug() << "PASS:" << message;
    }
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    qDebug() << "=== Comprehensive Auth Flow Test ===";

    // 0. Crypto Init
    try {
        Core::Crypto::SecureString::init();
        qDebug() << "Crypto Initialized.";
    } catch (const std::exception& e) {
        qCritical() << "Crypto Init Failed:" << e.what();
        return 1;
    }

    QString dbPath = "auth_flow_test.db";
    if (QFile::exists(dbPath)) QFile::remove(dbPath);

    Core::Crypto::SecureString masterPass("MySuperSecretPassword123!");
    Core::Crypto::SecureString wrongPass("WrongPassword");

    // ==========================================
    // TEST 1: Registration (Setup Flow)
    // ==========================================
    qDebug() << "\n--- TEST 1: Registration (Setup) ---";
    
    // 1.1 Open (Create) DB
    bool openResult = Core::Database::DatabaseManager::instance().open(dbPath, masterPass);
    assert_true(openResult, "Database creation with master password");
    
    // 1.2 Init Schema
    bool schemaResult = Core::Database::DatabaseManager::instance().initializeSchema();
    assert_true(schemaResult, "Schema initialization");

    // Derive Master Key for Application Encryption
    qDebug() << "Deriving Master Key...";
    QByteArray salt = Core::Crypto::CryptoManager::generateSalt();
    Core::Crypto::SecureString masterKey = Core::Crypto::CryptoManager::instance().deriveKey(masterPass, salt);
    qDebug() << "Master Key derived. Size:" << masterKey.size();

    // 1.3 Add Data (To verify encryption persistence)
    Core::Repositories::PasswordRepository repo(Core::Database::DatabaseManager::instance());
    Core::Models::PasswordEntry newEntry;
    newEntry.setTitle("Test Entry");
    newEntry.setUsername("jdoe");
    newEntry.setPassword(Core::Crypto::SecureString("secret123"));
    newEntry.setUrl("example.com");
    newEntry.setUuid("550e8400-e29b-41d4-a716-446655440000");
    
    // Insert a dummy category to satisfy FK
    Core::Database::DatabaseManager::instance().executeQuery(
        "INSERT INTO categories (id, uuid, name, created_at, updated_at, modified_at_utc) VALUES (1, 'cat-uuid', 'General', 0, 0, 0)",
        {}, nullptr
    );
    newEntry.setCategoryId(1);

    newEntry.setCreatedAt(QDateTime::currentDateTime());
    newEntry.setUpdatedAt(QDateTime::currentDateTime());
    
    // Use Derived Key
    bool addResult = repo.add(newEntry, masterKey);
    assert_true(addResult, "Adding test entry");

    // Verify persistence of Salt? (In real app we store it)
    // For this test, we need the SAME salt to derive key in Login phase.
    // Store salt for Test 3.


    // 1.4 Close Session
    Core::Database::DatabaseManager::instance().close();
    qDebug() << "Session Closed.";


    // ==========================================
    // TEST 2: Login Failure (Wrong Password)
    // ==========================================
    qDebug() << "\n--- TEST 2: Login Failure ---";
    
    bool wrongResult = Core::Database::DatabaseManager::instance().open(dbPath, wrongPass);
    // Note: SQLCipher `sqlite3_key` doesn't fail IMMEDIATELY on open usually, until you try to read.
    // But `DatabaseManager::open` typically runs a quick check (e.g. `SELECT count(*) FROM sqlite_master`) to verify the key.
    // If implementation is robust, it returns false.
    assert_true(!wrongResult, "Database should NOT open with wrong password");
    
    // Ensure closed (in case open returned true but is invalid state, though open() should handle clean up)
    if (wrongResult) Core::Database::DatabaseManager::instance().close();

    // ==========================================
    // TEST 3: Login Success (Correct Password)
    // ==========================================
    qDebug() << "\n--- TEST 3: Login Success ---";
    
    bool correctResult = Core::Database::DatabaseManager::instance().open(dbPath, masterPass);
    assert_true(correctResult, "Database re-opening with correct password");

    // Derive Key again
    Core::Crypto::SecureString loginKey = Core::Crypto::CryptoManager::instance().deriveKey(masterPass, salt);

    // 3.1 Verify Data Integrity
    auto list = repo.getAllStrings();
    assert_true(!list.empty(), "Entry list not empty");
    
    int targetId = -1;
    for (const auto& e : list) {
        if (e.title() == "Test Entry") {
            targetId = e.id();
            break;
        }
    }
    assert_true(targetId != -1, "Found created entry in listing");
    
    auto fullEntry = repo.getById(targetId, loginKey);
    assert_true(fullEntry.has_value(), "Retrieved full entry details");
    
    // 3.2 Verify Decryption
    QString decryptedPass = QString::fromUtf8(fullEntry->password().data(), fullEntry->password().size());
    assert_true(decryptedPass == "secret123", "Password decrypted correctly");

    Core::Database::DatabaseManager::instance().close();

    qDebug() << "\n=== All Tests Passed ===";
    return 0;
}
