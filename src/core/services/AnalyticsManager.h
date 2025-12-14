#pragma once

#include <QObject>
#include <QMap>
#include <QStringList>
#include "../repositories/PasswordRepository.h"
#include "../services/PasswordService.h"

namespace Core::Services {

class AnalyticsManager {
public:
    struct SecurityScore {
        int totalScore = 100;
        int weakPasswords = 0;
        int reusedPasswords = 0;
        int oldPasswords = 0; // > 1 year
        double strengthAverage = 0.0;
        QStringList recommendations;
    };

    explicit AnalyticsManager(Repositories::PasswordRepository& repo);
    
    // Requires master key to decrypt and analyze passwords
    SecurityScore calculateSecurityScore(const Crypto::SecureString& masterKey);
    
    // Returns a map of Strength -> Count (e.g. "Weak": 5, "Strong": 10)
    QMap<QString, int> getPasswordStrengthDistribution(const Crypto::SecureString& masterKey);

private:
    Repositories::PasswordRepository& m_repo;
    
    int evaluateStrength(const QString& password); // 0-100
};

} // namespace Core::Services
