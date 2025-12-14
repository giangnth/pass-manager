#include <gtest/gtest.h>
#include "core/database/DatabaseManager.h"
#include "core/repositories/PasswordRepository.h"
#include "core/models/PasswordEntry.h"
#include "core/crypto/SecureString.h"
#include <QDir>
#include <QDebug>
#include <chrono>

class PerformanceTests : public ::testing::Test {
protected:
    QString dbPath;
    std::unique_ptr<Core::Database::DatabaseManager> db;
    Core::Crypto::SecureString masterKey;

    PerformanceTests() {
         // Create a valid 32-byte key for testing
         std::string k(32, 'k');
         masterKey = Core::Crypto::SecureString(k);
    }

    void SetUp() override {
        dbPath = "test_perf_db.sqlite";
        // Clean up previous run
        if (QFile::exists(dbPath)) {
            QFile::remove(dbPath);
        }

        db.reset(new Core::Database::DatabaseManager());
        ASSERT_TRUE(db->open(dbPath, masterKey));
        ASSERT_TRUE(db->initializeSchema());
    }

    void TearDown() override {
        db->close();
        if (QFile::exists(dbPath)) {
            QFile::remove(dbPath);
        }
    }
};

TEST_F(PerformanceTests, LargeDatabaseOperations) {
    Core::Repositories::PasswordRepository repo(*db);
    
    // 1. Insert 1000 Entries
    auto start = std::chrono::high_resolution_clock::now();
    
    db->beginTransaction(); // CRITICAL for bulk performance
    for (int i = 0; i < 1000; ++i) {
        Core::Models::PasswordEntry entry;
        entry.setUuid(QString::number(i));
        entry.setTitle(QString("Entry %1").arg(i));
        entry.setUsername(QString("User %1").arg(i));
        entry.setPassword(Core::Crypto::SecureString("password123"));
        entry.setUrl("https://example.com");
        repo.add(entry, masterKey);
    }
    db->commit();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    qDebug() << "Inserted 1000 entries in:" << duration << "ms";
    // Threshold: 1000 entries < 2000ms (Generous for CI, usually < 200ms)
    EXPECT_LT(duration, 2000); // 2 ops/ms minimum


    // 2. Search Performance (Full Table Scan logic verification)
    // Create query
    // Since AdvancedSearchEngine logic executes raw SQL:
    // "SELECT * FROM entries WHERE is_deleted=0 AND (title LIKE ? OR username LIKE ? ...)"
    // We will benchmark via Repository::getAllStrings or a custom search here if SearchEngine isn't linked easily.
    // The previous implementation plan didn't link SearchEngine to test explicitly, but we linked core sources.
    // We can simulate search by raw SQL execution timing or adding a search method to repo.
    
    start = std::chrono::high_resolution_clock::now();
    
    // Simple naive search simulation: getAllStrings() and filter
    // Real search would use SQL 'LIKE'. 
    // Let's test `getAllStrings` speed which fetches ALL (decrypted headers).
    
    auto results = repo.getAllStrings();
    
    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    qDebug() << "Fetched 1000 entries headers in:" << duration << "ms";
    EXPECT_EQ(results.size(), 1000);
    EXPECT_LT(duration, 500); // Should be very fast
}
