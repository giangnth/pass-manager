#include "CryptoManager.h"
#include <stdexcept>

namespace Core::Crypto {

CryptoManager& CryptoManager::instance() {
    static CryptoManager instance;
    return instance;
}

SecureString CryptoManager::deriveKey(const SecureString& password, const QByteArray& salt) {
    if (salt.size() != crypto_pwhash_SALTBYTES) {
        throw std::invalid_argument("Invalid salt size");
    }

    SecureString derivedKey("", crypto_secretbox_KEYBYTES); // Allocate key buffer

    // Argon2id
    if (crypto_pwhash(
            reinterpret_cast<unsigned char*>(const_cast<char*>(derivedKey.data())),
            derivedKey.size(),
            password.data(),
            password.size(),
            reinterpret_cast<const unsigned char*>(salt.constData()),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE,
            crypto_pwhash_ALG_ARGON2ID13) != 0) {
        throw std::runtime_error("Key derivation failed");
    }

    return derivedKey;
}

QByteArray CryptoManager::encrypt(const SecureString& plaintext, const SecureString& key) {
    // We use XChaCha20-Poly1305
    // Format: [Nonce (24 bytes)][Ciphertext + Tag]
    
    QByteArray nonce = generateRandom(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
    
    unsigned long long ciphertextLen;
    QByteArray ciphertext(plaintext.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES, 0);

    crypto_aead_xchacha20poly1305_ietf_encrypt(
        reinterpret_cast<unsigned char*>(ciphertext.data()),
        &ciphertextLen,
        reinterpret_cast<const unsigned char*>(plaintext.data()),
        plaintext.size(),
        nullptr, 0, // No AD
        nullptr,
        reinterpret_cast<const unsigned char*>(nonce.constData()),
        reinterpret_cast<const unsigned char*>(key.data())
    );
    
    ciphertext.resize(ciphertextLen);
    return nonce + ciphertext;
}

SecureString CryptoManager::decrypt(const QByteArray& encryptedData, const SecureString& key) {
    if (encryptedData.size() < crypto_aead_xchacha20poly1305_ietf_NPUBBYTES) {
        throw std::invalid_argument("Invalid cipher data");
    }

    QByteArray nonce = encryptedData.left(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
    QByteArray ciphertext = encryptedData.mid(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
    
    unsigned long long decryptedLen;
    // Max size is ciphertext size - MAC size, but we allocate ciphertext size to be safe
    SecureString decrypted("", ciphertext.size()); 

    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
            reinterpret_cast<unsigned char*>(const_cast<char*>(decrypted.data())),
            &decryptedLen,
            nullptr,
            reinterpret_cast<const unsigned char*>(ciphertext.constData()),
            ciphertext.size(),
            nullptr, 0,
            reinterpret_cast<const unsigned char*>(nonce.constData()),
            reinterpret_cast<const unsigned char*>(key.data())
        ) != 0) {
        throw std::runtime_error("Decryption failed (Corrupted data or wrong key)");
    }

    // Resize the SecureString... ah, SecureString is fixed size alloc.
    // We really should just return a new one or handle size.
    // My SecureString wrapper is simple. 
    // Let's create a perfectly sized one and copy.
    SecureString finalDecrypted(decrypted.data(), decryptedLen);
    return finalDecrypted;
}

QByteArray CryptoManager::generateRandom(size_t size) {
    QByteArray data(size, 0);
    randombytes_buf(data.data(), size);
    return data;
}

QByteArray CryptoManager::generateSalt() {
    return generateRandom(crypto_pwhash_SALTBYTES);
}

QByteArray CryptoManager::generateNonce() {
    return generateRandom(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES);
}

CryptoManager::EncryptedData CryptoManager::encryptDetached(const SecureString& plaintext, const SecureString& key) {
    EncryptedData result;
    result.nonce = generateNonce();
    result.ciphertext.resize(plaintext.size());
    result.tag.resize(crypto_aead_xchacha20poly1305_ietf_ABYTES);
    
    unsigned long long macLen;
    
    crypto_aead_xchacha20poly1305_ietf_encrypt_detached(
        reinterpret_cast<unsigned char*>(result.ciphertext.data()),
        reinterpret_cast<unsigned char*>(result.tag.data()),
        &macLen,
        reinterpret_cast<const unsigned char*>(plaintext.data()),
        plaintext.size(),
        nullptr, 0, // No AD
        nullptr,
        reinterpret_cast<const unsigned char*>(result.nonce.constData()),
        reinterpret_cast<const unsigned char*>(key.data())
    );
    
    return result;
}

SecureString CryptoManager::decryptDetached(const QByteArray& ciphertext, const SecureString& key, const QByteArray& nonce, const QByteArray& tag) {
    SecureString decrypted("", ciphertext.size());
    
    if (crypto_aead_xchacha20poly1305_ietf_decrypt_detached(
            reinterpret_cast<unsigned char*>(const_cast<char*>(decrypted.data())),
            nullptr,
            reinterpret_cast<const unsigned char*>(ciphertext.constData()),
            ciphertext.size(),
            reinterpret_cast<const unsigned char*>(tag.constData()),
            nullptr, 0,
            reinterpret_cast<const unsigned char*>(nonce.constData()),
            reinterpret_cast<const unsigned char*>(key.data())
        ) != 0) {
        throw std::runtime_error("Decryption failed (Detached)");
    }
    
    return decrypted;
}


} // namespace Core::Crypto
