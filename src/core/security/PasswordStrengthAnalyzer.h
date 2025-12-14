#ifndef PASSWORDSTRENGTHANALYZER_H
#define PASSWORDSTRENGTHANALYZER_H

#include <QString>

namespace Core::Security {

class PasswordStrengthAnalyzer {
public:
    enum Strength {
        VeryWeak = 0,
        Weak,
        Medium,
        Strong,
        VeryStrong
    };

    struct StrengthResult {
        Strength score;
        double entropybits;
        QString feedback;
    };

    static StrengthResult analyze(const QString& password);

private:
    static double calculateEntropy(const QString& password);
};

} // namespace Core::Security

#endif // PASSWORDSTRENGTHANALYZER_H
