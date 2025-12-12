#pragma once

#include <QString>
#include <QByteArray>

namespace Core::Crypto {

class TOTPGenerator {
public:
    enum Algorithm { Sha1, Sha256, Sha512 };

    static QString generate(const QString& secretBase32, 
                            qint64 timeStep = 30, 
                            int digits = 6, 
                            Algorithm algo = Sha1);

    static QString generateForTime(const QString& secretBase32, 
                                   qint64 timestamp, 
                                   qint64 timeStep = 30, 
                                   int digits = 6, 
                                   Algorithm algo = Sha1);

    // Helpers
    static QByteArray base32Decode(const QString& input);
};

} // namespace Core::Crypto
