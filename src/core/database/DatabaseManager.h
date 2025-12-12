#pragma once

#include <QString>
#include <QList>
#include <QVariantMap>
#include <memory>
#include "../crypto/SecureString.h"

// Forward declaration to avoid exposing sqlite3 headers extensively
struct sqlite3;
struct sqlite3_stmt;

namespace Core::Repositories { class PasswordRepository; }
namespace Core::Repositories { class SecureNoteRepository; }
namespace Core::Repositories { class CreditCardRepository; }

namespace Core::Database {

class DatabaseManager {
public:
    static DatabaseManager& instance();

    bool open(const QString& path, const Crypto::SecureString& password);
    void close();
    bool isOpen() const;

    // Transaction support
    bool beginTransaction();
    bool commit();
    bool rollback();

    // Migration
    bool initializeSchema();

    friend class TestDatabase; 
    friend class Core::Repositories::PasswordRepository;
    friend class Core::Repositories::SecureNoteRepository;
    friend class Core::Repositories::CreditCardRepository;

    // Helper to run query with results
    using QueryCallback = std::function<void(sqlite3_stmt*)>;
    bool executeQuery(const QString& sql, const QVariantList& args, QueryCallback callback);


private:
    DatabaseManager();
    ~DatabaseManager();
    
    // Disable copy/move
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool execute(const QString& sql);
    bool execute(const QString& sql, const QVariantList& args);

    sqlite3* m_db = nullptr;
    QString m_dbPath;
};

} // namespace Core::Database
