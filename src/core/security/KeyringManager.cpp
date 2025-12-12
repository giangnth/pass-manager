#include <libsecret/secret.h>
#include "KeyringManager.h"
#include <QDebug>

namespace Core::Security {

// Define the schema for our keyring items
const SecretSchema* get_passmanager_schema() {
    static const SecretSchema schema = {
        "org.passmanager.SafeStorage", SECRET_SCHEMA_NONE,
        {
            {  "service", SECRET_SCHEMA_ATTRIBUTE_STRING },
            {  "account", SECRET_SCHEMA_ATTRIBUTE_STRING },
            {  NULL, SECRET_SCHEMA_ATTRIBUTE_STRING },
        }
    };
    return &schema;
}

std::unique_ptr<KeyringManager> KeyringManager::create() {
    return std::make_unique<LibsecretKeyring>();
}

LibsecretKeyring::LibsecretKeyring() {
    m_schema = get_passmanager_schema();
}

bool LibsecretKeyring::isAvailable() const {
    return true; 
}

bool LibsecretKeyring::storePassword(const QString& service, const QString& account, const QString& password) {
    GError *error = nullptr;
    const SecretSchema* schema = static_cast<const SecretSchema*>(m_schema);
    
    gboolean result = secret_password_store_sync(
        schema,
        SECRET_COLLECTION_DEFAULT,
        (service + " - " + account).toUtf8().constData(), // Label
        password.toUtf8().constData(),
        nullptr, // Cancellable
        &error,
        "service", service.toUtf8().constData(),
        "account", account.toUtf8().constData(),
        NULL
    );

    if (error != nullptr) {
        qCritical() << "Keyring Store Error:" << error->message;
        g_error_free(error);
        return false;
    }

    return result;
}

QString LibsecretKeyring::getPassword(const QString& service, const QString& account) {
    GError *error = nullptr;
    const SecretSchema* schema = static_cast<const SecretSchema*>(m_schema);

    gchar *password = secret_password_lookup_sync(
        schema,
        nullptr,
        &error,
        "service", service.toUtf8().constData(),
        "account", account.toUtf8().constData(),
        NULL
    );

    if (error != nullptr) {
        qWarning() << "Keyring Lookup Error:" << error->message;
        g_error_free(error);
        return QString();
    }

    QString result;
    if (password) {
        result = QString::fromUtf8(password);
        secret_password_free(password);
    }
    return result;
}

bool LibsecretKeyring::deletePassword(const QString& service, const QString& account) {
    GError *error = nullptr;
    const SecretSchema* schema = static_cast<const SecretSchema*>(m_schema);

    gboolean result = secret_password_clear_sync(
        schema,
        nullptr,
        &error,
        "service", service.toUtf8().constData(),
        "account", account.toUtf8().constData(),
        NULL
    );

    if (error != nullptr) {
        qCritical() << "Keyring Delete Error:" << error->message;
        g_error_free(error);
        return false;
    }
    
    return result;
}

} // namespace Core::Security
