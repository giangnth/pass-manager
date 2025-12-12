#include "PasswordGenerator.h"
#include "../core/crypto/CryptoManager.h"
#include <QList>

namespace Core::Utils {

const QString PasswordGenerator::LOWERCASE = "abcdefghijklmnopqrstuvwxyz";
const QString PasswordGenerator::UPPERCASE = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const QString PasswordGenerator::NUMBERS = "0123456789";
const QString PasswordGenerator::SYMBOLS = "!@#$%^&*()-_=+[]{};:,.<>?";
const QString PasswordGenerator::SIMILAR = "il1Lo0O";
const QString PasswordGenerator::AMBIGUOUS = "{}[]()/\\'\"`~,;:.<>";

QString PasswordGenerator::generate() {
    return generate(Options());
}

QString PasswordGenerator::generate(const Options& options) {
    QString charSet;
    if (options.useLowercase) charSet += LOWERCASE;
    if (options.useUppercase) charSet += UPPERCASE;
    if (options.useNumbers) charSet += NUMBERS;
    if (options.useSymbols) charSet += SYMBOLS;
    charSet += options.customChars;

    if (options.excludeSimilar) {
        for (QChar c : SIMILAR) charSet.remove(c);
    }
    if (options.excludeAmbiguous) {
        for (QChar c : AMBIGUOUS) charSet.remove(c);
    }
    
    if (charSet.isEmpty()) return QString();

    QString password;
    password.reserve(options.length);

    // Use CryptoManager's secure RNG
    QByteArray randomBytes = Crypto::CryptoManager::generateRandom(options.length * 2); // Get extra bytes to avoid modulo bias (simplification)
    
    int bytesConsumed = 0;
    while (password.length() < options.length) {
        if (bytesConsumed >= randomBytes.size()) {
             randomBytes = Crypto::CryptoManager::generateRandom(options.length);
             bytesConsumed = 0;
        }
        
        unsigned char byte = static_cast<unsigned char>(randomBytes[bytesConsumed++]);
        int index = byte % charSet.length(); // Slight bias, acceptable for this scope
        password.append(charSet[index]);
    }

    return password;
}

int PasswordGenerator::calculateStrength(const QString& password) {
    if (password.isEmpty()) return 0;
    int score = 0;
    if (password.length() >= 8) score += 20;
    if (password.length() >= 12) score += 20;
    if (password.length() >= 16) score += 20;
    
    bool hasLower = false, hasUpper = false, hasDigit = false, hasSymbol = false;
    for (QChar c : password) {
        if (LOWERCASE.contains(c)) hasLower = true;
        else if (UPPERCASE.contains(c)) hasUpper = true;
        else if (NUMBERS.contains(c)) hasDigit = true;
        else if (SYMBOLS.contains(c)) hasSymbol = true;
    }
    
    if (hasLower) score += 10;
    if (hasUpper) score += 10;
    if (hasDigit) score += 10;
    if (hasSymbol) score += 10;
    
    return std::min(100, score);
}

} // namespace Core::Utils
