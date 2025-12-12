#include "DatabaseManager.h"
#include <sqlite3.h> 
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>

namespace Core::Database {

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager() {}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open(const QString& path, const Crypto::SecureString& password) {
    if (isOpen()) {
        close();
    }

    // Ensure directory exists
    QFileInfo info(path);
    if (!info.absoluteDir().exists()) {
        QDir().mkpath(info.absolutePath());
    }

    int rc = sqlite3_open(path.toUtf8().constData(), &m_db);
    if (rc != SQLITE_OK) {
        qCritical() << "Failed to open database:" << sqlite3_errmsg(m_db);
        close();
        return false;
    }

    // Set Key (SQLCipher)
    // Note: sqlite3_key expects the key pointer and length
    rc = sqlite3_key(m_db, password.data(), static_cast<int>(password.size()));
    if (rc != SQLITE_OK) {
        qCritical() << "Failed to set key:" << sqlite3_errmsg(m_db);
        close();
        return false;
    }

    // Verify key by reading something (e.g. check integration)
    // We'll perform a quick check by running a vacuum or count
    // But for a new DB, just creating tables is enough verification on first write
    if (sqlite3_exec(m_db, "SELECT count(*) FROM sqlite_master;", nullptr, nullptr, nullptr) != SQLITE_OK) {
         qCritical() << "Failed to verify key (incorrect password?):" << sqlite3_errmsg(m_db);
         close();
         return false;
    }

    // Set sensible defaults for security and performance
    execute("PRAGMA foreign_keys = ON;");
    execute("PRAGMA journal_mode = WAL;");
    execute("PRAGMA secure_delete = ON;"); // Security feature

    m_dbPath = path;
    return true;
}

void DatabaseManager::close() {
    if (m_db) {
        sqlite3_close_v2(m_db);
        m_db = nullptr;
    }
}

bool DatabaseManager::isOpen() const {
    return m_db != nullptr;
}

bool DatabaseManager::execute(const QString& sql) {
    return execute(sql, {});
}

bool DatabaseManager::execute(const QString& sql, const QVariantList& args) {
    return executeQuery(sql, args, nullptr);
}

bool DatabaseManager::executeQuery(const QString& sql, const QVariantList& args, QueryCallback callback) {
    if (!m_db) return false;

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql.toUtf8().constData(), -1, &stmt, nullptr) != SQLITE_OK) {
        qCritical() << "Prepare failed:" << sqlite3_errmsg(m_db);
        return false;
    }

    // Bind args
    for (int i = 0; i < args.size(); ++i) {
        int idx = i + 1;
        const QVariant& arg = args[i];
        if (arg.typeId() == QMetaType::Int || arg.typeId() == QMetaType::LongLong) {
            sqlite3_bind_int64(stmt, idx, arg.toLongLong());
        } else if (arg.typeId() == QMetaType::Double) {
            sqlite3_bind_double(stmt, idx, arg.toDouble());
        } else if (arg.typeId() == QMetaType::QString) {
            QByteArray utf8 = arg.toString().toUtf8();
            sqlite3_bind_text(stmt, idx, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
        } else if (arg.typeId() == QMetaType::QByteArray) {
            QByteArray blob = arg.toByteArray();
            sqlite3_bind_blob(stmt, idx, blob.constData(), blob.size(), SQLITE_TRANSIENT);
        } else {
             // Fallback for string
             QByteArray utf8 = arg.toString().toUtf8();
             sqlite3_bind_text(stmt, idx, utf8.constData(), utf8.size(), SQLITE_TRANSIENT);
        }
    }

    bool success = true;
    while (true) {
        int rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
            if (callback) callback(stmt);
        } else if (rc == SQLITE_DONE) {
            break;
        } else {
            qCritical() << "Step failed:" << sqlite3_errmsg(m_db);
            success = false;
            break;
        }
    }

    sqlite3_finalize(stmt);
    return success;
}

bool DatabaseManager::initializeSchema() {
    if (!isOpen()) return false;

    // Phase 1 Schema with Sync support (UUID, Timestamps, Tombstones)
    // Phase 1 Schema with Sync support (UUID, Timestamps, Tombstones)
    QStringList statements = {
        R"(CREATE TABLE IF NOT EXISTS metadata (
            key TEXT PRIMARY KEY,
            value TEXT
        ))",

        R"(CREATE TABLE IF NOT EXISTS categories (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            uuid TEXT UNIQUE NOT NULL,
            name TEXT NOT NULL,
            color TEXT,
            created_at INTEGER NOT NULL,
            updated_at INTEGER NOT NULL,
            modified_at_utc INTEGER NOT NULL,
            is_deleted INTEGER DEFAULT 0
        ))",

        R"(CREATE TABLE IF NOT EXISTS entries (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            uuid TEXT UNIQUE NOT NULL,
            title TEXT NOT NULL,
            username TEXT,
            password_encrypted BLOB NOT NULL,
            url TEXT,
            notes TEXT,
            category_id INTEGER,
            created_at INTEGER NOT NULL,
            updated_at INTEGER NOT NULL,
            modified_at_utc INTEGER NOT NULL,
            is_deleted INTEGER DEFAULT 0,
            nonce BLOB NOT NULL,
            tag BLOB NOT NULL,
            FOREIGN KEY (category_id) REFERENCES categories(id)
        ))",

        R"(CREATE TABLE IF NOT EXISTS totp_secrets (
            entry_uuid TEXT PRIMARY KEY,
            secret_encrypted BLOB NOT NULL,
            nonce BLOB NOT NULL,
            tag BLOB NOT NULL,
            digits INTEGER DEFAULT 6,
            period INTEGER DEFAULT 30,
            algorithm TEXT DEFAULT 'SHA1',
            FOREIGN KEY (entry_uuid) REFERENCES entries(uuid) ON DELETE CASCADE
        ))",
        
        "CREATE INDEX IF NOT EXISTS idx_entries_uuid ON entries(uuid)",
        "CREATE INDEX IF NOT EXISTS idx_entries_modified ON entries(modified_at_utc)"
    };

    // Run schema creation
    for (const auto& stmt : statements) {
        if (!execute(stmt)) {
            qCritical() << "Schema Init Failed on statement:" << stmt;
            return false;
        }
    }
    return true;
}

bool DatabaseManager::beginTransaction() {
    return execute("BEGIN TRANSACTION;");
}

bool DatabaseManager::commit() {
    return execute("COMMIT;");
}

bool DatabaseManager::rollback() {
    return execute("ROLLBACK;");
}

} // namespace Core::Database
