#include "PasswordStrengthAnalyzer.h"
#include <cmath>
#include <QSet>

namespace Core::Security {

PasswordStrengthAnalyzer::StrengthResult PasswordStrengthAnalyzer::analyze(const QString& password) {
    StrengthResult result;
    result.entropybits = calculateEntropy(password);
    
    // Basic scoring based on entropy
    if (result.entropybits < 28) {
        result.score = VeryWeak;
        result.feedback = "Very weak. Easily correctable.";
    } else if (result.entropybits < 36) {
        result.score = Weak;
        result.feedback = "Weak. Avoid common words.";
    } else if (result.entropybits < 60) {
        result.score = Medium;
        result.feedback = "Moderate. Good for non-critical accounts.";
    } else if (result.entropybits < 128) {
        result.score = Strong;
        result.feedback = "Strong. Good for most uses.";
    } else {
        result.score = VeryStrong;
        result.feedback = "Excellent. Very hard to crack.";
    }

    if (password.length() < 8) {
        result.feedback = "Too short. Use at least 8 characters.";
        if (result.score > Weak) result.score = Weak;
    }

    return result;
}

double PasswordStrengthAnalyzer::calculateEntropy(const QString& password) {
    if (password.isEmpty()) return 0.0;

    int poolSize = 0;
    bool hasLower = false;
    bool hasUpper = false;
    bool hasDigit = false;
    bool hasSymbol = false;

    // Determine character pool size
    for (QChar c : password) {
        if (c.isLower()) hasLower = true;
        else if (c.isUpper()) hasUpper = true;
        else if (c.isDigit()) hasDigit = true;
        else if (c.isSymbol() || c.isPunct()) hasSymbol = true;
    }

    if (hasLower) poolSize += 26;
    if (hasUpper) poolSize += 26;
    if (hasDigit) poolSize += 10;
    if (hasSymbol) poolSize += 32; // Approx common symbols
    
    if (poolSize == 0) poolSize = 26; // Fallback

    // Entropy = Length * log2(PoolSize)
    return password.length() * std::log2(poolSize);
}

} // namespace Core::Security
