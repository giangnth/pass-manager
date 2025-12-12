#include "SecureNoteRepository.h"
#include "../crypto/CryptoManager.h"
#include <sqlite3.h>
#include <QVariant>
#include <QDateTime> // Fix compile error
#include <QDebug>

namespace Core::Repositories {

SecureNoteRepository::SecureNoteRepository(Database::DatabaseManager& db)
    : m_db(db) {}

bool SecureNoteRepository::add(Models::SecureNote& note, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();
    
    QByteArray encryptedBlob = crypto.encrypt(note.content(), masterKey);
    QByteArray nonce = encryptedBlob.left(24);
    QByteArray cipher = encryptedBlob.mid(24);
    
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    note.setCreatedAt(QDateTime::currentDateTime());
    note.setUpdatedAt(QDateTime::currentDateTime());
    note.setModifiedAtUtc(now);
    
    QString sql = "INSERT INTO secure_notes (uuid, title, content_encrypted, category_id, created_at, updated_at, modified_at_utc, is_deleted, nonce, tag) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
                  
    QVariantList args;
    args << note.uuid() << note.title() << cipher << note.categoryId() 
         << note.createdAt().toMSecsSinceEpoch() << note.updatedAt().toMSecsSinceEpoch() 
         << note.modifiedAtUtc() << (note.isDeleted() ? 1 : 0) << nonce << QByteArray();

    return m_db.execute(sql, args);
}

bool SecureNoteRepository::update(const Models::SecureNote& note, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();
    
    QByteArray encryptedBlob = crypto.encrypt(note.content(), masterKey);
    QByteArray nonce = encryptedBlob.left(24);
    QByteArray cipher = encryptedBlob.mid(24);
    
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    
    QString sql = "UPDATE secure_notes SET title=?, content_encrypted=?, category_id=?, updated_at=?, modified_at_utc=?, nonce=? WHERE id=?";
    
    QVariantList args;
    args << note.title() << cipher << note.categoryId() << now << now << nonce << note.id();
    
    return m_db.execute(sql, args);
}

bool SecureNoteRepository::remove(int id) {
    return m_db.execute("DELETE FROM secure_notes WHERE id = ?", {id});
}

std::vector<Models::SecureNote> SecureNoteRepository::getAllMetadata() {
    std::vector<Models::SecureNote> results;
    QString sql = "SELECT id, uuid, title, category_id, created_at, updated_at, modified_at_utc FROM secure_notes WHERE is_deleted = 0";
    
    m_db.executeQuery(sql, {}, [&](sqlite3_stmt* stmt) {
        ::Core::Models::SecureNote note;
        note.setId(sqlite3_column_int(stmt, 0));
        note.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        note.setTitle(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        note.setCategoryId(sqlite3_column_int(stmt, 3));
        note.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 4)));
        note.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 5)));
        note.setModifiedAtUtc(sqlite3_column_int64(stmt, 6));
        results.push_back(std::move(note));
    });
    
    return results;
}

std::optional<Models::SecureNote> SecureNoteRepository::getById(int id, const Crypto::SecureString& masterKey) {
    std::optional<Models::SecureNote> result;
    QString sql = "SELECT id, uuid, title, content_encrypted, category_id, created_at, updated_at, modified_at_utc, nonce FROM secure_notes WHERE id = ?";
    
    m_db.executeQuery(sql, {id}, [&](sqlite3_stmt* stmt) {
        ::Core::Models::SecureNote note;
        note.setId(sqlite3_column_int(stmt, 0));
        note.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        note.setTitle(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        
        const void* cipherBlob = sqlite3_column_blob(stmt, 3);
        int cipherLen = sqlite3_column_bytes(stmt, 3);
        const void* nonceBlob = sqlite3_column_blob(stmt, 8);
        int nonceLen = sqlite3_column_bytes(stmt, 8);
        
        if (cipherBlob && nonceBlob) {
             QByteArray cipher(static_cast<const char*>(cipherBlob), cipherLen);
             QByteArray nonce(static_cast<const char*>(nonceBlob), nonceLen);
             QByteArray combined = nonce + cipher;
             try {
                auto& crypto = Crypto::CryptoManager::instance();
                note.setContent(crypto.decrypt(combined, masterKey));
             } catch (...) {
                 qWarning() << "Failed to decrypt note" << id;
             }
        }
        
        note.setCategoryId(sqlite3_column_int(stmt, 4));
        note.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 5)));
        note.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 6)));
        note.setModifiedAtUtc(sqlite3_column_int64(stmt, 7));
        
        result = std::move(note);
    });
    
    return result;
}

} // namespace Core::Repositories
