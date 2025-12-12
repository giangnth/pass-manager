#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <vector>
#include "../crypto/SecureString.h"

namespace Core::Security {

class RecoveryManager : public QObject {
    Q_OBJECT

public:
    static RecoveryManager& instance();

    // Admin
    // Generates 10 new keys, encrypts the current MasterPassword with them, and saves to recovery.json
    // Returns the plain text keys for the user to print/save.
    QStringList generateRecoveryKeys(const Crypto::SecureString& masterPassword);
    
    int getRemainingKeyCount() const;
    
    // Recovery Action
    // Returns the Master Password if successful.
    // Also deletes the used key from storage.
    std::optional<Crypto::SecureString> recover(const QString& recoveryKey);

private:
    RecoveryManager();
    
    QString getRecoveryFilePath() const;
    QVariantMap loadRecoveryData() const;
    void saveRecoveryData(const QVariantMap& data);
};

} // namespace Core::Security
