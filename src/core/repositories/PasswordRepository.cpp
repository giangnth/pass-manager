#include "PasswordRepository.h"
#include "../crypto/CryptoManager.h"
#include <sqlite3.h>
#include <QVariant>
#include <QDateTime>
#include <QDebug>

namespace Core::Repositories {

PasswordRepository::PasswordRepository(Database::DatabaseManager& db)
    : m_db(db) {}

bool PasswordRepository::add(Models::PasswordEntry& entry, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();


    
    // Encrypt Password
    // Format: [Nonce(24)][Ciphertext+Tag]
    QByteArray encryptedBlob = crypto.encrypt(entry.password(), masterKey);
    
    QByteArray nonce = encryptedBlob.left(24);
    QByteArray cipher = encryptedBlob.mid(24);
    
    // Update Sync Fields
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    entry.setCreatedAt(QDateTime::currentDateTime());
    entry.setUpdatedAt(QDateTime::currentDateTime());
    entry.setModifiedAtUtc(now);
    
    // SQL
    QString sql = "INSERT INTO entries (uuid, title, username, password_encrypted, url, notes, category_id, created_at, updated_at, modified_at_utc, is_deleted, nonce, tag) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    
    // qDebug() << "Preparing args for INSERT...";
    QVariantList args;
    args << entry.uuid()
         << entry.title()
         << entry.username()
         << cipher
         << entry.url()
         << entry.notes()
         << entry.categoryId()
         << entry.createdAt().toMSecsSinceEpoch()
         << entry.updatedAt().toMSecsSinceEpoch()
         << entry.modifiedAtUtc()
         << (entry.isDeleted() ? 1 : 0)
         << nonce
         << QByteArray(); 

    // Debug print
    qDebug() << "Executing INSERT with" << args.size() << "args. Cipher size:" << cipher.size() << "Nonce size:" << nonce.size();

    // Execute via friend access
    return m_db.execute(sql, args);
}

std::vector<Models::PasswordEntry> PasswordRepository::getAllStrings() {
    std::vector<Models::PasswordEntry> results;
    
    QString sql = "SELECT id, uuid, title, username, url, notes, category_id, created_at, updated_at, modified_at_utc, is_deleted FROM entries WHERE is_deleted = 0";
    
    m_db.executeQuery(sql, {}, [&](sqlite3_stmt* stmt) {
        Models::PasswordEntry entry;
        entry.setId(sqlite3_column_int(stmt, 0));
        entry.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        entry.setTitle(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        entry.setUsername(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3))));
        entry.setUrl(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4))));
        entry.setNotes(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5))));
        entry.setCategoryId(sqlite3_column_int(stmt, 6));
        entry.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 7)));
        entry.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 8)));
        entry.setModifiedAtUtc(sqlite3_column_int64(stmt, 9));
        entry.setIsDeleted(sqlite3_column_int(stmt, 10) != 0);
        
        // Password is left empty (SecureString default)
        results.push_back(std::move(entry));
    });
    
    return results;
}

std::optional<Models::PasswordEntry> PasswordRepository::getById(int id, const Crypto::SecureString& masterKey) {
    std::optional<Models::PasswordEntry> result;
    
    QString sql = "SELECT id, uuid, title, username, password_encrypted, url, notes, category_id, created_at, updated_at, modified_at_utc, is_deleted, nonce FROM entries WHERE id = ?";
    
    QVariantList args;
    args << id;

    m_db.executeQuery(sql, args, [&](sqlite3_stmt* stmt) {
        Models::PasswordEntry entry;
        entry.setId(sqlite3_column_int(stmt, 0));
        entry.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        entry.setTitle(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        entry.setUsername(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3))));
        
        // Decrypt Password
        const void* cipherBlob = sqlite3_column_blob(stmt, 4);
        int cipherLen = sqlite3_column_bytes(stmt, 4);
        const void* nonceBlob = sqlite3_column_blob(stmt, 12);
        int nonceLen = sqlite3_column_bytes(stmt, 12);
        
        if (cipherBlob && nonceBlob) {
            QByteArray cipher(static_cast<const char*>(cipherBlob), cipherLen);
            QByteArray nonce(static_cast<const char*>(nonceBlob), nonceLen);
            
            // Reconstruct [Nonce][Ciphertext] for CryptoManager
            QByteArray combined = nonce + cipher;
            try {
                auto& crypto = Crypto::CryptoManager::instance();
                entry.setPassword(crypto.decrypt(combined, masterKey));
            } catch (...) {
                qWarning() << "Failed to decrypt password for entry" << id;
            }
        }

        entry.setUrl(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5))));
        entry.setNotes(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6))));
        entry.setCategoryId(sqlite3_column_int(stmt, 7));
        entry.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 8)));
        entry.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 9)));
        entry.setModifiedAtUtc(sqlite3_column_int64(stmt, 10));
        entry.setIsDeleted(sqlite3_column_int(stmt, 11) != 0);
        
        result = std::move(entry);
    });

    return result;
}

bool PasswordRepository::update(const Models::PasswordEntry& entry, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();
    QByteArray encryptedBlob = crypto.encrypt(entry.password(), masterKey);
    QByteArray nonce = encryptedBlob.left(24);
    QByteArray cipher = encryptedBlob.mid(24);
    
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    
    QString sql = "UPDATE entries SET title=?, username=?, password_encrypted=?, url=?, notes=?, category_id=?, updated_at=?, modified_at_utc=?, nonce=? WHERE id=?";
    
    QVariantList args;
    args << entry.title() << entry.username() << cipher << entry.url() << entry.notes() 
         << entry.categoryId() << now << now << nonce << entry.id();
         
    return m_db.execute(sql, args);
}

bool PasswordRepository::remove(int id) {
    return m_db.execute("DELETE FROM entries WHERE id = ?", {id});
}

bool PasswordRepository::setTotpSecret(const QString& uuid, const QByteArray& encryptedSecret, const QByteArray& nonce, const QByteArray& tag) {
    // Check if exists
    bool exists = false;
    m_db.executeQuery("SELECT entry_uuid FROM totp_secrets WHERE entry_uuid = ?", {uuid}, [&](sqlite3_stmt*) {
        exists = true;
    });

    if (exists) {
        return m_db.execute("UPDATE totp_secrets SET secret_encrypted=?, nonce=?, tag=? WHERE entry_uuid=?",
                            {encryptedSecret, nonce, tag, uuid});
    }
    
    return m_db.execute("INSERT INTO totp_secrets (entry_uuid, secret_encrypted, nonce, tag) VALUES (?, ?, ?, ?)",
                        {uuid, encryptedSecret, nonce, tag});
}

std::optional<QByteArray> PasswordRepository::getTotpSecret(const QString& uuid, QByteArray& outNonce, QByteArray& outTag) {
    std::optional<QByteArray> result;
    
    m_db.executeQuery("SELECT secret_encrypted, nonce, tag FROM totp_secrets WHERE entry_uuid = ?", {uuid}, [&](sqlite3_stmt* stmt) {
        outNonce = QByteArray(static_cast<const char*>(sqlite3_column_blob(stmt, 1)), sqlite3_column_bytes(stmt, 1));
        outTag = QByteArray(static_cast<const char*>(sqlite3_column_blob(stmt, 2)), sqlite3_column_bytes(stmt, 2));
        result = QByteArray(static_cast<const char*>(sqlite3_column_blob(stmt, 0)), sqlite3_column_bytes(stmt, 0));
    });
    
    return result;
}

bool PasswordRepository::removeTotpSecret(const QString& uuid) {
    return m_db.execute("DELETE FROM totp_secrets WHERE entry_uuid = ?", {uuid});
}

// Placeholder implementation for Sync hooks

std::vector<Models::PasswordEntry> PasswordRepository::getModifiedSince(qint64 timestampUtc) {
    return {}; 
}

bool PasswordRepository::upsertFromSync(const Models::PasswordEntry& entry) {
    return true;
}

} // namespace Core::Repositories
