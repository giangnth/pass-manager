#pragma once

#include <QString>
#include <QByteArray>
#include <memory>

// Forward decl


namespace Core::Security {

class KeyringManager {
public:
    virtual ~KeyringManager() = default;

    // Factory
    static std::unique_ptr<KeyringManager> create();

    // Interface
    virtual bool isAvailable() const = 0;
    virtual bool storePassword(const QString& service, const QString& account, const QString& password) = 0;
    virtual QString getPassword(const QString& service, const QString& account) = 0;
    virtual bool deletePassword(const QString& service, const QString& account) = 0;
};

// Libsecret Implementation
class LibsecretKeyring : public KeyringManager {
public:
    LibsecretKeyring();
    bool isAvailable() const override;
    bool storePassword(const QString& service, const QString& account, const QString& password) override;
    QString getPassword(const QString& service, const QString& account) override;
    bool deletePassword(const QString& service, const QString& account) override;

private:
    const void* m_schema;
};

} // namespace Core::Security
