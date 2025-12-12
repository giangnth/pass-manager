#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <cassert>
#include "../core/database/DatabaseManager.h"
#include "../core/repositories/PasswordRepository.h"
#include "../core/repositories/SecureNoteRepository.h"
#include "../core/repositories/CreditCardRepository.h"
#include "../core/crypto/CryptoManager.h"
#include "../core/models/SecureNote.h"
#include "../core/models/CreditCard.h"

using namespace Core::Database;
using namespace Core::Repositories;
using namespace Core::Models;
using namespace Core::Crypto;

// Helper to seed a category
void seedCategory(DatabaseManager& db) {
    // Insert a category with ID 1
    // We disable FK checks temporarily? No, category table has no FKs.
    QString sql = "INSERT INTO categories (id, uuid, name, created_at, updated_at, modified_at_utc, is_deleted) "
                  "VALUES (1, 'uuid-cat-1', 'General', 0, 0, 0, 0)";
    // We need to access execute method. DatabaseManager execute is private but friend of TestDatabase?
    // TestPhase5 is not TestDatabase.
    // But we can use a raw sqlite command? Or assume execute is public?
    // DatabaseManager.h says execute is private.
    // But initializeSchema is public.
    // We can't easily execute arbitrary SQL from here unless we add a method or friend class.
    // OR we can use the Repositories if we had CategoryRepository. We don't.
    // Wait, executeQuery is PUBLIC! (Declared in Step 1362 line 38).
    // It takes a callback. We can use it for INSERT too? 
    // Usually executeQuery works for any SQL.
    
    db.executeQuery(sql, {}, [&](sqlite3_stmt*){});
}

void testPasswordHistory() {
    qDebug() << "Testing Password History...";
    auto& db = DatabaseManager::instance();
    auto fromQStr = [](const QString& s) { return SecureString(s.toUtf8().data(), s.toUtf8().size()); };
    SecureString masterKey(QByteArray(32, 'k').data(), 32);
    PasswordRepository repo(db);

    PasswordEntry entry;
    entry.setUuid("uuid-history-test");
    entry.setTitle("History Test");
    entry.setUsername("user");
    entry.setPassword(fromQStr("pass_v1"));
    entry.setCategoryId(1); // Use valid category
    entry.setCreatedAt(QDateTime::currentDateTime());
    entry.setUpdatedAt(QDateTime::currentDateTime());
    
    assert(repo.add(entry, masterKey));
    
    int id = 0;
    auto all = repo.getAllStrings();
    for(const auto& e : all) { if (e.uuid() == "uuid-history-test") id = e.id(); }
    assert(id != 0);

    entry.setId(id);
    entry.setPassword(fromQStr("pass_v2"));
    assert(repo.update(entry, masterKey));

    auto history = repo.getHistory(id, masterKey);
    assert(history.size() == 1);
    assert(history[0].password.toStdString() == "pass_v1");

    entry.setPassword(fromQStr("pass_v3"));
    assert(repo.update(entry, masterKey));

    history = repo.getHistory(id, masterKey);
    assert(history.size() == 2);
    assert(history[0].password.toStdString() == "pass_v2");
    assert(history[1].password.toStdString() == "pass_v1");

    qDebug() << "Password History Test Passed.";
}

void testSecureNotes() {
    qDebug() << "Testing Secure Notes...";
    auto& db = DatabaseManager::instance();
    auto fromQStr = [](const QString& s) { return SecureString(s.toUtf8().data(), s.toUtf8().size()); };
    SecureString masterKey(QByteArray(32, 'k').data(), 32);
    SecureNoteRepository repo(db);

    SecureNote note;
    note.setUuid("uuid-note-test");
    note.setTitle("My Secret Note");
    note.setContent(fromQStr("This is a secret plain text note."));
    note.setCategoryId(1);
    
    assert(repo.add(note, masterKey));
    
    int id = 0;
    auto all = repo.getAllMetadata();
    for(const auto& n : all) { if (n.uuid() == "uuid-note-test") id = n.id(); }
    assert(id != 0);
    
    auto fetchedOpt = repo.getById(id, masterKey);
    assert(fetchedOpt.has_value());
    assert(fetchedOpt->content().toStdString() == "This is a secret plain text note.");
    
    fetchedOpt->setContent(fromQStr("Updated content."));
    assert(repo.update(*fetchedOpt, masterKey));
    
    auto updatedOpt = repo.getById(id, masterKey);
    assert(updatedOpt->content().toStdString() == "Updated content.");
    
    qDebug() << "Secure Notes Test Passed.";
}

void testCreditCards() {
    qDebug() << "Testing Credit Cards...";
    auto& db = DatabaseManager::instance();
    auto fromQStr = [](const QString& s) { return SecureString(s.toUtf8().data(), s.toUtf8().size()); };
    SecureString masterKey(QByteArray(32, 'k').data(), 32);
    CreditCardRepository repo(db);

    CreditCard card;
    card.setUuid("uuid-card-test");
    card.setCardholderName("John Doe");
    card.setCardNumber(fromQStr("1234567812345678"));
    card.setExpiryMonth(12);
    card.setExpiryYear(2030);
    card.setCvv(fromQStr("123"));
    card.setBankName("Test Bank");
    card.setCategoryId(1);
    
    assert(repo.add(card, masterKey));
    
    int id = 0;
    auto allCards = repo.getAllMetadata();
    for(const auto& c : allCards) { if (c.uuid() == "uuid-card-test") id = c.id(); }
    assert(id != 0);
    
    auto fetchedOpt = repo.getById(id, masterKey);
    assert(fetchedOpt.has_value());
    assert(fetchedOpt->cardNumber().toStdString() == "1234567812345678");

    qDebug() << "Credit Cards Test Passed.";
}

void testTOTP() {
    qDebug() << "Testing TOTP Secrets...";
    auto& db = DatabaseManager::instance();
    auto fromQStr = [](const QString& s) { return SecureString(s.toUtf8().data(), s.toUtf8().size()); };
    SecureString masterKey(QByteArray(32, 'k').data(), 32);
    PasswordRepository repo(db);

    // Create Entry first for FK
    PasswordEntry entry;
    entry.setUuid("uuid-totp-test");
    entry.setTitle("TOTP Test Entry");
    entry.setUsername("user");
    entry.setPassword(fromQStr("pass"));
    entry.setCategoryId(1);
    assert(repo.add(entry, masterKey));

    QString uuid = "uuid-totp-test";
    SecureString secret = fromQStr("JBSWY3DPEHPK3PXP"); 

    repo.saveTOTPSecret(uuid, secret, 6, 30, "SHA1", masterKey);
    
    QVariantMap map = repo.getTOTPSecret(uuid, masterKey);
    assert(map.contains("secret"));
    assert(map["secret"].toString() == "JBSWY3DPEHPK3PXP");
    
    repo.deleteTOTPSecret(uuid);
    map = repo.getTOTPSecret(uuid, masterKey);
    assert(map.isEmpty() || !map.contains("secret"));
    
    qDebug() << "TOTP Test Passed.";
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    Core::Crypto::SecureString::init(); 

    QString dbPath = "phase5_test.db";
    QFile::remove(dbPath); 
    
    auto& db = DatabaseManager::instance();
    std::string key = "master123";
    if (!db.open(dbPath, SecureString(key.data(), key.size()))) {
        qCritical() << "Failed to open DB";
        return 1;
    }
    if (!db.initializeSchema()) {
        qCritical() << "Failed to init schema";
        return 1;
    }
    
    // Seed category
    seedCategory(db);

    testPasswordHistory();
    testSecureNotes();
    testCreditCards();
    testTOTP();
    
    qDebug() << "ALL PHASE 5 TESTS PASSED.";
    return 0;
}
