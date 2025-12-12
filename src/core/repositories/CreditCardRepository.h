#pragma once

#include <vector>
#include <optional>
#include "../models/CreditCard.h"
#include "../database/DatabaseManager.h"
#include "../crypto/SecureString.h"

namespace Core::Repositories {

class CreditCardRepository {
public:
    explicit CreditCardRepository(Database::DatabaseManager& db);

    bool add(::Core::Models::CreditCard& card, const Crypto::SecureString& masterKey);
    bool update(const ::Core::Models::CreditCard& card, const Crypto::SecureString& masterKey);
    bool remove(int id);
    
    std::vector<::Core::Models::CreditCard> getAllMetadata();
    std::optional<::Core::Models::CreditCard> getById(int id, const Crypto::SecureString& masterKey);

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories
