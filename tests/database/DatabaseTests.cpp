#include <gtest/gtest.h>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include "core/database/DatabaseManager.h"
#include "core/repositories/PasswordRepository.h"
#include "core/repositories/CategoryRepository.h"
#include "core/crypto/CryptoManager.h"

class DatabaseTests : public ::testing::Test {
protected:
    void SetUp() override {
        // Use a temporary database file
        dbPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/test_passmanager.db";
        // Ensure clean state
        QFile::remove(dbPath);
        
        // Use new because make_unique can't access private constructor easily without tricks
        db.reset(new Core::Database::DatabaseManager());
        ASSERT_TRUE(db->open(dbPath, masterKey)); // Open with password
        ASSERT_TRUE(db->initializeSchema()); // Create tables
    }

    void TearDown() override {
        // Close DB if needed (DatabaseManager destructor helps)
        db.reset();
        QFile::remove(dbPath);
    }

    QString dbPath;
    std::unique_ptr<Core::Database::DatabaseManager> db;
    // Key must be 32 bytes for XChaCha20
    Core::Crypto::SecureString masterKey;

    DatabaseTests() {
         // Create a valid 32-byte key for testing
         // Just filling with 'k'
         std::string k(32, 'k');
         masterKey = Core::Crypto::SecureString(k);
    }
};

TEST_F(DatabaseTests, SchemaInitialization) {
    // Tests implicit init called in SetUp
    // Verify tables exist
    EXPECT_TRUE(db->execute("SELECT 1 FROM entries LIMIT 1"));
    EXPECT_TRUE(db->execute("SELECT 1 FROM categories LIMIT 1"));
}

TEST_F(DatabaseTests, CategoryCRUD) {
    Core::Repositories::CategoryRepository repo(*db);
    
    // Add
    EXPECT_TRUE(repo.add("Test Category", "#FF0000", "icon", 0, ""));
    
    // Get All
    auto list = repo.getAll();
    ASSERT_EQ(list.size(), 1);
    EXPECT_EQ(list[0].name, "Test Category");
    
    // Update
    EXPECT_TRUE(repo.update(list[0].id, "Updated Name", "#00FF00", "newIcon", 0, ""));
    auto updated = repo.get(list[0].id);
    EXPECT_EQ(updated.name, "Updated Name");
    
    // Delete
    EXPECT_TRUE(repo.remove(list[0].id));
    // Verify soft delete or hard delete (repo.getAll excludes deleted?)
    // Based on my previous view, getAll filters deleted? 
    // Repo Code: "SELECT ... FROM categories WHERE is_deleted = 0"
    auto emptyList = repo.getAll();
    EXPECT_TRUE(emptyList.isEmpty());
}

TEST_F(DatabaseTests, PasswordEntryCRUD) {
    Core::Repositories::PasswordRepository repo(*db);
    
    Core::Models::PasswordEntry entry;
    entry.setTitle("Test Title");
    entry.setUsername("user");
    entry.setPassword(Core::Crypto::SecureString("secret"));
    entry.setUrl("http://example.com");
    
    // Add
    EXPECT_TRUE(repo.add(entry, masterKey));
    ASSERT_GT(entry.id(), 0);
    
    // Get
    auto retrieved = repo.getById(entry.id(), masterKey);
    ASSERT_TRUE(retrieved.has_value());
    EXPECT_EQ(retrieved->title(), "Test Title");
    EXPECT_EQ(retrieved->username(), "user");
    
    // Verify Decryption
    auto decryptedPass = retrieved->password();
    EXPECT_STREQ(decryptedPass.data(), "secret");
    
    // Update
    // Passwords rely on UUID for some update logic? No, usually ID or UUID.
    // Repo::update uses entry.id()
    retrieved->setTitle("Updated Title");
    EXPECT_TRUE(repo.update(*retrieved, masterKey));
    
    auto updated = repo.getById(entry.id(), masterKey);
    EXPECT_EQ(updated->title(), "Updated Title");
    
    // Delete
    EXPECT_TRUE(repo.remove(entry.id()));
    auto check = repo.getById(entry.id(), masterKey);
    // getById might return soft deleted items? Need to check implementation.
    // Repo usually filters deleted.
    // If soft delete, getById might return null or deleted flag.
    // Let's check if getAllStrings excludes it.
    auto all = repo.getAllStrings();
    bool found = false;
    for(const auto& e : all) {
        if(e.id() == entry.id()) found = true;
    }
    EXPECT_FALSE(found);
}
