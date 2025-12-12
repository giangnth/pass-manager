#pragma once

#include <QObject>
#include <vector>
#include <memory>
#include "../crypto/SecureString.h"
#include "../repositories/CategoryRepository.h"
#include "../models/PasswordEntry.h"

// Forward declaration
namespace Core::Repositories {
    class PasswordRepository;
}

namespace Core::Services {

class PasswordService : public QObject {
    Q_OBJECT

public:
    static PasswordService& instance();

signals:
    void databaseLocked();
    void databaseUnlocked();

public:
    // Session Management
    bool isConfigured();
    bool unlockDatabase(const QString& path, const Crypto::SecureString& masterPassword);
    void lockDatabase();
    bool isUnlocked() const;

    // CRUD Facade
    bool addEntry(Models::PasswordEntry& entry);
    std::vector<Models::PasswordEntry> getAllEntries(); // Returns metadata only
    std::optional<Models::PasswordEntry> getEntryDetail(int id);
    bool updateEntry(const Models::PasswordEntry& entry);
    bool deleteEntry(int id);
    
    // Categories
    QList<Repositories::Category> getAllCategories();
    bool addCategory(const QString& name, const QString& color = "#cccccc");
    Repositories::Category getCategory(int id);

    // TOTP
    bool setTotpSecret(const QString& uuid, const Crypto::SecureString& secret);
    std::optional<Crypto::SecureString> getTotpSecret(const QString& uuid);
    bool removeTotpSecret(const QString& uuid);

    // Sync Encryption Helpers
    QByteArray encryptSyncData(const QByteArray& data);
    QByteArray decryptSyncData(const QByteArray& data);

private:
    PasswordService();
    ~PasswordService();

    std::unique_ptr<Repositories::PasswordRepository> m_repo;
    std::unique_ptr<Repositories::CategoryRepository> m_categoryRepo;
    Crypto::SecureString m_masterKey; // Derived key for encryption
    bool m_isUnlocked = false;
};

} // namespace Core::Services
