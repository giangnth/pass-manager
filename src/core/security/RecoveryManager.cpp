#include "RecoveryManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDebug>
#include <QRandomGenerator>
#include <QDir>
#include <QFileInfo>
#include "../crypto/CryptoManager.h"

namespace Core::Security {

RecoveryManager& RecoveryManager::instance() {
    static RecoveryManager instance;
    return instance;
}

RecoveryManager::RecoveryManager() {}

QString RecoveryManager::getRecoveryFilePath() const {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/recovery.json";
}

QVariantMap RecoveryManager::loadRecoveryData() const {
    QFile file(getRecoveryFilePath());
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(file.readAll()).toVariant().toMap();
}

void RecoveryManager::saveRecoveryData(const QVariantMap& data) {
    QString path = getRecoveryFilePath();
    QFileInfo info(path);
    QDir().mkpath(info.absolutePath());

    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument::fromVariant(data).toJson());
    }
}

int RecoveryManager::getRemainingKeyCount() const {
    auto data = loadRecoveryData();
    return data["keys"].toList().size();
}

QStringList RecoveryManager::generateRecoveryKeys(const Crypto::SecureString& masterPassword) {
    QStringList plainKeys;
    QVariantList encryptedBlobs;
    
    for (int i = 0; i < 10; ++i) {
        // 1. Generate Random Key (e.g., 6 groups of 4 chars? or just UUID?)
        // Let's use 32-char hex string for simplicity, or 4 blocks of 4.
        // Format: XXXX-XXXX-XXXX-XXXX
        QString key;
        const QString chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        for (int b = 0; b < 4; ++b) {
            if (b > 0) key += "-";
            for (int k = 0; k < 4; ++k) {
                key += chars[QRandomGenerator::global()->bounded(chars.length())];
            }
        }
        plainKeys.append(key);
        
        // 2. Encrypt MasterPassword with this Key
        // Derive a key from RecoveryKeyString using a NEW random salt provided by CryptoManager?
        // CryptoManager uses Argon2.
        // We handle this manually here or assume CryptoManager::encrypt handles key derivation?
        // CryptoManager::encrypt(plaintext, KEY) takes a PRE-DERIVED Key (SecureString).
        // So we must derive a key first.
        
        QByteArray salt = Crypto::CryptoManager::instance().generateSalt();
        Crypto::SecureString recoveryKeyDerived = Crypto::CryptoManager::instance().deriveKey(
            Crypto::SecureString(key.toStdString()), salt
        );
        
        QByteArray encryptedMP = Crypto::CryptoManager::instance().encrypt(masterPassword, recoveryKeyDerived);
        
        QVariantMap blob;
        blob["salt"] = QString::fromUtf8(salt.toBase64());
        blob["data"] = QString::fromUtf8(encryptedMP.toBase64());
        encryptedBlobs.append(blob);
    }
    
    QVariantMap root;
    root["keys"] = encryptedBlobs;
    saveRecoveryData(root);
    
    return plainKeys;
}

std::optional<Crypto::SecureString> RecoveryManager::recover(const QString& recoveryKey) {
    auto data = loadRecoveryData();
    QVariantList keys = data["keys"].toList();
    
    for (int i = 0; i < keys.size(); ++i) {
        QVariantMap blob = keys[i].toMap();
        QByteArray salt = QByteArray::fromBase64(blob["salt"].toString().toUtf8());
        QByteArray encryptedMP = QByteArray::fromBase64(blob["data"].toString().toUtf8());
        
        // Try to decrypt
        try {
            Crypto::SecureString recoveryKeyDerived = Crypto::CryptoManager::instance().deriveKey(
                Crypto::SecureString(recoveryKey.toUpper().trimmed().toStdString()), salt
            );
            
            Crypto::SecureString masterPassword = Crypto::CryptoManager::instance().decrypt(encryptedMP, recoveryKeyDerived);
            
            // Success! Burn this key.
            keys.removeAt(i);
            data["keys"] = keys;
            saveRecoveryData(data);
            
            return masterPassword; // Return recovered MP
        } catch (...) {
            // Failed to decrypt with this blob. Try next blob?
            // Actually, we iterate all blobs because we don't know WHICH key corresponds to WHICH blob (unless we store an ID/Hash).
            // Optimization: Store a hash of the Recovery Key (salted) to identify the blob quickly.
            // Current approach (Trial & Error 10 times) is acceptable (Argon2 is slow, 10x is 5-10 seconds, acceptable for recovery).
            continue;
        }
    }
    
    return std::nullopt;
}

} // namespace Core::Security
