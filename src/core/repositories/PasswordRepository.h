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
    
    // History
    struct HistoryItem {
        int id;
        Crypto::SecureString password;
        QString changeReason;
        QDateTime createdAt;
    };
    std::vector<HistoryItem> getHistory(int entryId, const Crypto::SecureString& masterKey);

    // TOTP
    void saveTOTPSecret(const QString& entryUuid, const Crypto::SecureString& secret,
                        int digits, int period, const QString& algorithm, const Crypto::SecureString& masterKey);
    QVariantMap getTOTPSecret(const QString& entryUuid, const Crypto::SecureString& masterKey);
    void deleteTOTPSecret(const QString& entryUuid); // Corrected syntax based on common patterns
    bool removeTotpSecret(const QString& uuid); // This line was present in the user's snippet, keeping it.

    
    // Returns full entry with decrypted password
    std::optional<Models::PasswordEntry> getById(int id, const Crypto::SecureString& masterKey);
    
    // Sync related
    std::vector<Models::PasswordEntry> getModifiedSince(qint64 timestampUtc);
    bool upsertFromSync(const Models::PasswordEntry& entry); 

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories
