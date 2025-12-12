#pragma once

#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QFuture>
#include <functional>
#include "../crypto/SecureString.h"

namespace Core::Network {

struct OAuth2Token {
    QString accessToken;
    QString refreshToken;
    QString tokenType;
    qint64 expiresIn; // Seconds
    qint64 receivedAt; // Epoch seconds
    
    bool isValid() const;
    bool isExpired() const;
};

class OAuth2Manager : public QObject {
    Q_OBJECT

public:
    static OAuth2Manager& instance();
    
    // Config
    void setCredentials(const QString& clientId, const QString& clientSecret);
    
    // Auth Flow
    void startAuthorization(); // Opens browser
    bool isAuthorized() const;
    QString accessToken(); // Returns valid access token (refreshes if needed)
    void logout();

signals:
    void authSuccess();
    void authFailed(const QString& error);

private:
    OAuth2Manager();
    ~OAuth2Manager();
    
    // PKCE
    QString generateCodeVerifier();
    QString generateCodeChallenge(const QString& verifier);
    
    // Loopback Listener
    void startLocalServer();
    void handleCallback(const QString& code);
    
    // Token Management
    void exchangeCodeForToken(const QString& code, const QString& codeVerifier);
    void refreshAccessToken();
    void saveTokens();
    void loadTokens();
    
    QString m_clientId;
    QString m_clientSecret;
    QString m_redirectUri = "http://127.0.0.1:8386/callback";
    quint16 m_port = 8386;
    
    std::unique_ptr<QTcpServer> m_server;
    OAuth2Token m_token;
    QString m_pendingCodeVerifier;
};

} // namespace Core::Network
