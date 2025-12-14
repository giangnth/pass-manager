#include "AnalyticsManager.h"
#include <QDateTime>
#include <QRegularExpression>

namespace Core::Services {

AnalyticsManager::AnalyticsManager(Repositories::PasswordRepository& repo)
    : m_repo(repo)
{
}

AnalyticsManager::SecurityScore AnalyticsManager::calculateSecurityScore(const Crypto::SecureString& masterKey) {
    SecurityScore score;
    auto entries = m_repo.getAllStrings(); // Get IDs to iterate
    
    if (entries.empty()) return score;

    QMap<QString, int> passwordCounts;
    double totalStrength = 0;
    int processedCount = 0;
    qint64 oneYearAgo = QDateTime::currentDateTime().addYears(-1).toSecsSinceEpoch();

    for (const auto& meta : entries) {
        auto fullEntry = m_repo.getById(meta.id(), masterKey);
        if (!fullEntry) continue;
        
        QString pass = QString::fromUtf8(fullEntry->password().data(), fullEntry->password().size());
        
        // Strength
        int strength = evaluateStrength(pass);
        totalStrength += strength;
        if (strength < 50) score.weakPasswords++;
        
        // Reuse
        if (!pass.isEmpty()) {
            passwordCounts[pass]++;
        }
        
        // Age
        if (fullEntry->modifiedAtUtc() < oneYearAgo) {
            score.oldPasswords++;
        }
        
        processedCount++;
    }

    // Reuse Calculation
    for (auto count : passwordCounts) {
        if (count > 1) score.reusedPasswords += count;
    }

    // Average Strength
    if (processedCount > 0) {
        score.strengthAverage = totalStrength / processedCount;
    }

    // Total Score Calculation (Arbitrary weighting)
    // Start at 100
    // Deduct for weak, reused, old
    int deductions = (score.weakPasswords * 5) + (score.reusedPasswords * 3) + (score.oldPasswords * 1);
    score.totalScore = std::max(0, 100 - deductions);

    // Recommendations
    if (score.weakPasswords > 0) score.recommendations << QString("Update %1 weak passwords.").arg(score.weakPasswords);
    if (score.reusedPasswords > 0) score.recommendations << QString("Fix %1 reused passwords.").arg(score.reusedPasswords);
    if (score.oldPasswords > 0) score.recommendations << QString("Rotate %1 old passwords.").arg(score.oldPasswords);

    return score;
}

QMap<QString, int> AnalyticsManager::getPasswordStrengthDistribution(const Crypto::SecureString& masterKey) {
    QMap<QString, int> dist;
    auto entries = m_repo.getAllStrings();
    
    for (const auto& meta : entries) {
        auto fullEntry = m_repo.getById(meta.id(), masterKey);
        if (!fullEntry) continue;

        QString pass = QString::fromUtf8(fullEntry->password().data(), fullEntry->password().size());
        int strength = evaluateStrength(pass);
        
        if (strength < 40) dist["Weak"]++;
        else if (strength < 70) dist["Medium"]++;
        else dist["Strong"]++;
    }
    return dist;
}

int AnalyticsManager::evaluateStrength(const QString& password) {
    if (password.isEmpty()) return 0;
    int score = 0;
    if (password.length() >= 8) score += 20;
    if (password.length() >= 12) score += 20;
    if (password.contains(QRegularExpression("[A-Z]"))) score += 15;
    if (password.contains(QRegularExpression("[a-z]"))) score += 15;
    if (password.contains(QRegularExpression("[0-9]"))) score += 15;
    if (password.contains(QRegularExpression("[^A-Za-z0-9]"))) score += 15;
    return std::min(100, score);
}

} // namespace Core::Services
