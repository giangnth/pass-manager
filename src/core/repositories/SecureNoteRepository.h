#pragma once

#include <vector>
#include <optional>
#include "../models/SecureNote.h"
#include "../database/DatabaseManager.h"
#include "../crypto/SecureString.h"

namespace Core::Repositories {

class SecureNoteRepository {
public:
    explicit SecureNoteRepository(Database::DatabaseManager& db);

    bool add(::Core::Models::SecureNote& note, const Crypto::SecureString& masterKey);
    bool update(const ::Core::Models::SecureNote& note, const Crypto::SecureString& masterKey);
    bool remove(int id);
    
    std::vector<::Core::Models::SecureNote> getAllMetadata(); 
    std::optional<::Core::Models::SecureNote> getById(int id, const Crypto::SecureString& masterKey);

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories
