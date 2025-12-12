#include "CreditCardRepository.h"
#include "../crypto/CryptoManager.h"
#include <sqlite3.h>
#include <QVariant>
#include <QDateTime>
#include <QDebug>

namespace Core::Repositories {

CreditCardRepository::CreditCardRepository(Database::DatabaseManager& db)
    : m_db(db) {}

bool CreditCardRepository::add(Models::CreditCard& card, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();
    
    // Encrypt Card Number
    QByteArray encNumber = crypto.encrypt(card.cardNumber(), masterKey);
    QByteArray nonceNum = encNumber.left(24);
    QByteArray cipherNum = encNumber.mid(24);
    
    // Encrypt CVV
    QByteArray encCvv = crypto.encrypt(card.cvv(), masterKey);
    // We likely need separate nonces for separate columns if we want to be strict,
    // OR we reuse the same logic. 
    // Wait, the DB Table `credit_cards` has `nonce` and `tag`. ONE nonce.
    // If we have multiple encrypted fields (number, cvv), we CANNOT reuse the same nonce safely if key is same.
    // Actually, XChaCha20Poly1305 nonce is large (24 bytes), collision is negligible.
    // BUT we should stick to "One Nonce per message".
    // My Schema has `nonce BLOB`. 
    // If I use the same nonce for Number and CVV, I am reusing nonce+key -> Very Bad.
    // I need distinct nonces or valid architecture.
    // Strategy: Store CVV encrypted WITH the Card Number? No, they are separate fields.
    // Schema Update Check: `card_number_encrypted`, `cvv_encrypted`.
    // I should generate a NEW nonce for CVV. But where do I store it?
    // The table has only one `nonce` column.
    // Flaw in Schema? 
    // "One nonce column" usually implies one encrypted payload.
    // Solution: Serialize the whole Credit Card sensitive data into JSON and encrypt into one blob?
    // OR: Pack the nonce with the field (Nonce+Cipher) in the BLOB itself.
    // `card_number_encrypted` = Nonce1 + Cipher1
    // `cvv_encrypted` = Nonce2 + Cipher2
    // The `nonce` column in DB might be redundant or used for the "primary" field.
    // Let's use the Packed approach (lines 19-20 in PasswordRepository `encrypt` returns exactly this).
    // So `card_number_encrypted` will container its OWN nonce.
    // `cvv_encrypted` will contain its OWN nonce.
    // The global `nonce` column in `credit_cards`... can be ignored or used for one of them modification check.
    
    // Let's use packed blobs.
    
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    card.setCreatedAt(QDateTime::currentDateTime());
    card.setUpdatedAt(QDateTime::currentDateTime());
    card.setModifiedAtUtc(now);
    
    QString sql = "INSERT INTO credit_cards (uuid, cardholder_name, card_number_encrypted, expiry_month, expiry_year, cvv_encrypted, bank_name, notes, category_id, created_at, updated_at, modified_at_utc, is_deleted, nonce, tag) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
                  
    QVariantList args;
    args << card.uuid() << card.cardholderName() << encNumber // (Nonce+Cipher) 
         << card.expiryMonth() << card.expiryYear() 
         << encCvv // (Nonce+Cipher)
         << card.bankName() << card.notes() << card.categoryId()
         << card.createdAt().toMSecsSinceEpoch() << card.updatedAt().toMSecsSinceEpoch()
         << card.modifiedAtUtc() << (card.isDeleted() ? 1 : 0)
         << nonceNum // Store primary nonce in column just in case for Sync modification check? Or just empty.
         << QByteArray();

    return m_db.execute(sql, args);
}

bool CreditCardRepository::update(const Models::CreditCard& card, const Crypto::SecureString& masterKey) {
    auto& crypto = Crypto::CryptoManager::instance();
    
    QByteArray encNumber = crypto.encrypt(card.cardNumber(), masterKey);
    QByteArray encCvv = crypto.encrypt(card.cvv(), masterKey);
    QByteArray nonceNum = encNumber.left(24);
    
    qint64 now = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    
    QString sql = "UPDATE credit_cards SET cardholder_name=?, card_number_encrypted=?, expiry_month=?, expiry_year=?, cvv_encrypted=?, bank_name=?, notes=?, category_id=?, updated_at=?, modified_at_utc=?, nonce=? WHERE id=?";
    
    QVariantList args;
    args << card.cardholderName() << encNumber << card.expiryMonth() << card.expiryYear()
         << encCvv << card.bankName() << card.notes() << card.categoryId()
         << now << now << nonceNum << card.id();
         
    return m_db.execute(sql, args);
}

bool CreditCardRepository::remove(int id) {
    return m_db.execute("DELETE FROM credit_cards WHERE id = ?", {id});
}

std::vector<Models::CreditCard> CreditCardRepository::getAllMetadata() {
    std::vector<Models::CreditCard> results;
    QString sql = "SELECT id, uuid, cardholder_name, expiry_month, expiry_year, bank_name, category_id, created_at, updated_at, modified_at_utc FROM credit_cards WHERE is_deleted = 0";
    
    m_db.executeQuery(sql, {}, [&](sqlite3_stmt* stmt) {
        ::Core::Models::CreditCard card;
        card.setId(sqlite3_column_int(stmt, 0));
        card.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        card.setCardholderName(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        card.setExpiryMonth(sqlite3_column_int(stmt, 3));
        card.setExpiryYear(sqlite3_column_int(stmt, 4));
        card.setBankName(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5))));
        card.setCategoryId(sqlite3_column_int(stmt, 6));
        card.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 7)));
        card.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 8)));
        card.setModifiedAtUtc(sqlite3_column_int64(stmt, 9));
        
        results.push_back(std::move(card));
    });
    
    return results;
}

std::optional<Models::CreditCard> CreditCardRepository::getById(int id, const Crypto::SecureString& masterKey) {
    std::optional<Models::CreditCard> result;
    QString sql = "SELECT id, uuid, cardholder_name, card_number_encrypted, expiry_month, expiry_year, cvv_encrypted, bank_name, notes, category_id, created_at, updated_at, modified_at_utc FROM credit_cards WHERE id = ?";
    
    m_db.executeQuery(sql, {id}, [&](sqlite3_stmt* stmt) {
        ::Core::Models::CreditCard card;
        card.setId(sqlite3_column_int(stmt, 0));
        card.setUuid(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))));
        card.setCardholderName(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))));
        
        // Decrypt Number
        const void* numBlob = sqlite3_column_blob(stmt, 3);
        int numLen = sqlite3_column_bytes(stmt, 3);
        if (numBlob) {
             QByteArray combined(static_cast<const char*>(numBlob), numLen);
             try {
                 auto& crypto = Crypto::CryptoManager::instance();
                 card.setCardNumber(crypto.decrypt(combined, masterKey));
             } catch (...) {}
        }
        
        card.setExpiryMonth(sqlite3_column_int(stmt, 4));
        card.setExpiryYear(sqlite3_column_int(stmt, 5));
        
        // Decrypt CVV
        const void* cvvBlob = sqlite3_column_blob(stmt, 6);
        int cvvLen = sqlite3_column_bytes(stmt, 6);
        if (cvvBlob) {
             QByteArray combined(static_cast<const char*>(cvvBlob), cvvLen);
             try {
                 auto& crypto = Crypto::CryptoManager::instance();
                 card.setCvv(crypto.decrypt(combined, masterKey));
             } catch (...) {}
        }

        card.setBankName(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7))));
        card.setNotes(QString::fromUtf8(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8))));
        card.setCategoryId(sqlite3_column_int(stmt, 9));
        card.setCreatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 10)));
        card.setUpdatedAt(QDateTime::fromMSecsSinceEpoch(sqlite3_column_int64(stmt, 11)));
        card.setModifiedAtUtc(sqlite3_column_int64(stmt, 12));
        
        result = std::move(card);
    });
    
    return result;
}

} // namespace Core::Repositories
