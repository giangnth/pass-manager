#include "TOTPGenerator.h"
#include <QDateTime>
#include <QCryptographicHash>
#include <QtEndian>
#include <QRegularExpression>
#include <QDebug>

namespace Core::Crypto {

QByteArray hmac(const QByteArray& key, const QByteArray& data, QCryptographicHash::Algorithm algo) {
    int blockSize = 64;
    if (algo == QCryptographicHash::Sha512) blockSize = 128;
    
    QByteArray finalKey = key;
    if (finalKey.size() > blockSize) {
        finalKey = QCryptographicHash::hash(key, algo);
    }
    if (finalKey.size() < blockSize) {
        finalKey.append(QByteArray(blockSize - finalKey.size(), 0));
    }
    
    QByteArray o_key_pad(blockSize, 0x5c);
    QByteArray i_key_pad(blockSize, 0x36);
    
    for (int i = 0; i < blockSize; ++i) {
        o_key_pad[i] = o_key_pad[i] ^ finalKey[i];
        i_key_pad[i] = i_key_pad[i] ^ finalKey[i];
    }
    
    QByteArray inner = QCryptographicHash::hash(i_key_pad + data, algo);
    return QCryptographicHash::hash(o_key_pad + inner, algo);
}

QString TOTPGenerator::generate(const QString& secretBase32, qint64 timeStep, int digits, Algorithm algo) {
    return generateForTime(secretBase32, QDateTime::currentSecsSinceEpoch(), timeStep, digits, algo);
}

QString TOTPGenerator::generateForTime(const QString& secretBase32, qint64 timestamp, qint64 timeStep, int digits, Algorithm algo) {
    // 1. Decode Secret
    QByteArray key = base32Decode(secretBase32);
    if (key.isEmpty()) return ""; // Invalid secret
    
    // 2. Calculate Counter
    quint64 counter = timestamp / timeStep;
    
    // 3. Prepare data (counter as 8-byte big-endian)
    QByteArray data(8, 0);
    qToBigEndian(counter, reinterpret_cast<uchar*>(data.data()));
    
    // 4. HMAC
    QCryptographicHash::Algorithm qAlpha = QCryptographicHash::Sha1;
    if (algo == Sha256) qAlpha = QCryptographicHash::Sha256;
    else if (algo == Sha512) qAlpha = QCryptographicHash::Sha512;
    
    QByteArray hash = hmac(key, data, qAlpha);
    
    // 5. Dynamic truncation
    int offset = hash.at(hash.size() - 1) & 0xf;
    
    quint32 binary = ((hash.at(offset) & 0x7f) << 24) |
                     ((hash.at(offset + 1) & 0xff) << 16) |
                     ((hash.at(offset + 2) & 0xff) << 8) |
                     (hash.at(offset + 3) & 0xff);
                     
    quint32 otp = binary % static_cast<quint32>(pow(10, digits));
    
    // 6. Format
    QString result = QString::number(otp);
    while (result.length() < digits) {
        result.prepend('0');
    }
    
    return result;
}

// Simple Base32 Decoder (RFC 4648)
QByteArray TOTPGenerator::base32Decode(const QString& input) {
    QString cleanInput = input.toUpper().remove(QRegularExpression("[^A-Z2-7]")); // Only valid chars
    QByteArray output;
    int buffer = 0;
    int bitsLeft = 0;
    
    for (QChar c : cleanInput) {
        int val = 0;
        if (c >= 'A' && c <= 'Z') val = c.unicode() - 'A';
        else if (c >= '2' && c <= '7') val = c.unicode() - '2' + 26;
        else continue;
        
        buffer = (buffer << 5) | val;
        bitsLeft += 5;
        
        if (bitsLeft >= 8) {
            output.append(static_cast<char>((buffer >> (bitsLeft - 8)) & 0xFF));
            bitsLeft -= 8;
        }
    }
    return output;
}

} // namespace Core::Crypto
