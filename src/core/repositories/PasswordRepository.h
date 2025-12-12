#pragma once

#include <vector>
#include <optional>
#include "../models/PasswordEntry.h"
#include "../crypto/SecureString.h"
#include "../database/DatabaseManager.h"

namespace Core::Repositories {

class PasswordRepository {
public:
    explicit PasswordRepository(Database::DatabaseManager& db);

    // CRUD
    bool add(Models::PasswordEntry& entry, const Crypto::SecureString& masterKey);
    bool update(const Models::PasswordEntry& entry, const Crypto::SecureString& masterKey);
    bool remove(int id); // Soft delete
    
    // Retrieval
    // Returns lightweight entries (password field is empty)
    std::vector<Models::PasswordEntry> getAllStrings(); // Plaintext metadata mainly
    
    // TOTP
    bool setTotpSecret(const QString& uuid, const QByteArray& encryptedSecret, const QByteArray& nonce, const QByteArray& tag);
    std::optional<QByteArray> getTotpSecret(const QString& uuid, QByteArray& outNonce, QByteArray& outTag);
    bool removeTotpSecret(const QString& uuid);

    
    // Returns full entry with decrypted password
    std::optional<Models::PasswordEntry> getById(int id, const Crypto::SecureString& masterKey);
    
    // Sync related
    std::vector<Models::PasswordEntry> getModifiedSince(qint64 timestampUtc);
    bool upsertFromSync(const Models::PasswordEntry& entry); 

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories
