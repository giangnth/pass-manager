#pragma once

#include <QString>

namespace Core::Utils {

class PasswordGenerator {
public:
    struct Options {
        int length = 16;
        bool useLowercase = true;
        bool useUppercase = true;
        bool useNumbers = true;
        bool useSymbols = true;
        bool excludeSimilar = false; // e.g., i, l, 1, L, o, 0, O
        bool excludeAmbiguous = false; // e.g., { } [ ] ( ) / \ ' " ` ~ , ; : . < >
        QString customChars;
    };

    static QString generate();
    static QString generate(const Options& options);
    static int calculateStrength(const QString& password);

private:
    static const QString LOWERCASE;
    static const QString UPPERCASE;
    static const QString NUMBERS;
    static const QString SYMBOLS;
    static const QString SIMILAR;
    static const QString AMBIGUOUS;
};

} // namespace Core::Utils
