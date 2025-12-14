#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <cassert>
#include "../core/database/DatabaseManager.h"
#include "../core/repositories/PasswordRepository.h"
#include "../core/repositories/CategoryRepository.h"
#include "../core/models/PasswordEntry.h"
#include "../core/crypto/SecureString.h"
#include "../core/crypto/CryptoManager.h"
#include "../core/services/ImportExportManager.h"

void testCategoryRepository(Core::Database::DatabaseManager& db) {
    qDebug() << "Testing CategoryRepository...";
    Core::Repositories::CategoryRepository catRepo(db);

    // 1. Add Category
    bool added = catRepo.add("Work", "#FF0000");
    assert(added);
    
    // 2. Get All
    auto cats = catRepo.getAll();
    assert(!cats.isEmpty());
    bool found = false;
    int workId = -1;
    for (const auto& c : cats) {
        if (c.name == "Work") {
            found = true;
            workId = c.id;
            assert(c.color == "#FF0000");
        }
    }
    assert(found);

    // Update
    bool updated = catRepo.update(workId, "Work Updated", "#0000FF", "", 0, "");
    // QVERIFY is not available in this context, using assert for consistency
    assert(updated);
    auto c = catRepo.get(workId);
    assert(c.name == "Work Updated");
    assert(c.color == "#00FF00");

    qDebug() << "CategoryRepository Tests Passed.";
}

void testPasswordRepository(Core::Database::DatabaseManager& db, const Core::Crypto::SecureString& key) {
    qDebug() << "Testing PasswordRepository...";
    Core::Repositories::PasswordRepository repo(db);

    // Create a category for FK constraint
    Core::Repositories::CategoryRepository catRepo(db);
    catRepo.add("Default", "#000");
    auto cats = catRepo.getAll();
    int catId = cats.isEmpty() ? 0 : cats.first().id;

    // 1. Add Entry
    Core::Models::PasswordEntry entry;
    entry.setTitle("Test Site");
    entry.setUsername("user");
    entry.setPassword(Core::Crypto::SecureString("secret123"));
    entry.setUrl("https://example.com");
    entry.setNotes("My Notes");
    entry.setCategoryId(catId);
    
    bool added = repo.add(entry, key);
    assert(added);
    assert(entry.id() != 0); // ID should be set

    // 2. Get By ID
    auto fetched = repo.getById(entry.id(), key);
    assert(fetched.has_value());
    assert(fetched->title() == "Test Site");
    assert(fetched->username() == "user");
    assert(fetched->password() == "secret123"); // Verify decryption

    // 3. Update
    entry.setUsername("user_new");
    bool up = repo.update(entry, key);
    assert(up);
    auto fetched2 = repo.getById(entry.id(), key);
    assert(fetched2->username() == "user_new");

    // 4. Delete
    bool del = repo.remove(entry.id());
    assert(del);
    auto fetched3 = repo.getById(entry.id(), key);
    assert(!fetched3.has_value());

    qDebug() << "PasswordRepository Tests Passed.";
}

void testImportExport() {
    qDebug() << "Testing ImportExportManager...";
    
    // Prepare Data
    std::vector<Core::Models::PasswordEntry> entries;
    Core::Models::PasswordEntry e1;
    e1.setTitle("ExportItem1");
    e1.setUsername("u1");
    e1.setPassword(Core::Crypto::SecureString("p1"));
    entries.push_back(e1);

    QString path = "test_export.csv";
    
    // 1. Export
    bool exported = Core::Services::ImportExportManager::exportToCSV(path, entries);
    assert(exported);
    assert(QFile::exists(path));

    // 2. Import
    auto imported = Core::Services::ImportExportManager::importFromCSV(path);
    assert(imported.size() == 1);
    assert(imported[0].title() == "ExportItem1");
    assert(imported[0].username() == "u1");
    assert(imported[0].password() == "p1");

    // Cleanup
    QFile::remove(path);

    qDebug() << "ImportExportManager Tests Passed.";
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    Core::Crypto::SecureString::init(); // Libsodium init

    QString dbPath = "test_phase2_core.db";
    QFile::remove(dbPath); // Clean start

    auto& db = Core::Database::DatabaseManager::instance();
    Core::Crypto::SecureString masterPass("masterkey");
    
    if (!db.open(dbPath, masterPass)) {
        qCritical() << "Failed to open DB";
        return 1;
    }
    db.initializeSchema();
    
    // We need a derived key for field encryption, mimicking PasswordService logic
    // For test, just use a dummy key
    Core::Crypto::SecureString fieldKey("00000000000000000000000000000000"); // 32 bytes

    testCategoryRepository(db);
    testPasswordRepository(db, fieldKey);
    testImportExport();

    qDebug() << "All Phase 2 Core Tests Passed!";
    return 0;
}
