#pragma once

#include <QString>
#include <QList>
#include <QVariantMap>
#include <memory>
#include "../crypto/SecureString.h"

// Forward declaration to avoid exposing sqlite3 headers extensively
struct sqlite3;
struct sqlite3_stmt;
class DatabaseTests;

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
    friend class ::DatabaseTests;
    friend class Core::Repositories::PasswordRepository;
    friend class Core::Repositories::SecureNoteRepository;
    friend class Core::Repositories::CreditCardRepository;

    // Helper to run query with results
    using QueryCallback = std::function<void(sqlite3_stmt*)>;
    bool executeQuery(const QString& sql, const QVariantList& args, QueryCallback callback);

    long long getLastInsertId() const;

    // Public for Testing
    DatabaseManager();
    ~DatabaseManager();

private:
    // DatabaseManager(); // Moved to public
    // ~DatabaseManager(); // Moved to public
    
    // Disable copy/move
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    // Public for internal/testing use
public:
    bool execute(const QString& sql);
    bool execute(const QString& sql, const QVariantList& args);

private:
    sqlite3* m_db = nullptr;
    QString m_dbPath;
};

} // namespace Core::Database
