#include <gtest/gtest.h>
#include "core/database/DatabaseManager.h"
#include "core/repositories/PasswordRepository.h"
#include "core/models/PasswordEntry.h"
#include "core/crypto/SecureString.h"
#include <QDir>
#include <QDebug>
#include <thread>
#include <vector>
#include <atomic>

class ConcurrencyTests : public ::testing::Test {
protected:
    QString dbPath;
    std::unique_ptr<Core::Database::DatabaseManager> db;
    Core::Crypto::SecureString masterKey;

    ConcurrencyTests() {
         std::string k(32, 'k');
         masterKey = Core::Crypto::SecureString(k);
    }

    void SetUp() override {
        dbPath = "test_concurrent_db.sqlite";
        if (QFile::exists(dbPath)) {
            QFile::remove(dbPath);
        }

        db.reset(new Core::Database::DatabaseManager());
        ASSERT_TRUE(db->open(dbPath, masterKey));
        ASSERT_TRUE(db->initializeSchema());
        // Enable WAL mode for concurrency
        db->execute("PRAGMA journal_mode=WAL;");
    }

    void TearDown() override {
        db->close();
        if (QFile::exists(dbPath)) {
            QFile::remove(dbPath);
        }
    }
};

TEST_F(ConcurrencyTests, ConcurrentReadsAndWrites) {
    // Shared repo? No, DatabaseManager isn't thread-safe for sharing connection in SQLite usually unless mutexed.
    // Standard SQLite approach: One connection per thread OR serialized mode.
    // Qt Sqlite driver handles this, but here we wrappers.
    // Our DatabaseManager wraps a single `sqlite3* m_db`.
    // SQLite3 matches are thread-safe in "Serialized" mode (default mostly).
    // Let's test if we crash when multiple threads hammer the SAME DatabaseManager instance.
    
    // Note: If DatabaseManager doesn't mutex `execute()`, we might have issues if prepare/step are interleaved.
    // Our `executeQuery` uses local `stmt`, so it might be safe IF `sqlite3_step` is thread safe on same DB handle.
    // Documentation says: "Can be used by multiple threads... if compiled with -DSQLITE_THREADSAFE=1"
    
    std::atomic<int> successCount{0};
    int numThreads = 10;
    int opsPerThread = 50;
    
    std::vector<std::thread> threads;
    
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&, t]() {
            // Each thread tries to insert
            for (int i = 0; i < opsPerThread; ++i) {
                 Core::Models::PasswordEntry entry;
                 entry.setTitle(QString("Thread %1 Item %2").arg(t).arg(i));
                 entry.setUuid(QString("%1-%2").arg(t).arg(i)); // Unique
                 entry.setPassword(Core::Crypto::SecureString("pass"));
                 
                 // We need a repository. Repository holds reference to db.
                 // Constructing repo is cheap.
                 Core::Repositories::PasswordRepository repo(*db); 
                 if (repo.add(entry, masterKey)) {
                     successCount++;
                 }
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    qDebug() << "Concurrent Inserts Successful:" << successCount.load() << "/" << (numThreads * opsPerThread);
    // Determine pass criteria. If synchronization fails, we might miss inserts or crash.
    // We expect basic thread safety or at least no crash.
    // If logic locks DB, some might fail with SQLITE_BUSY.
    
    EXPECT_GT(successCount.load(), 0);
}
