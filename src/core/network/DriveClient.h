#pragma once

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFuture>
#include <functional>
#include "OAuth2Manager.h"

namespace Core::Network {

struct DriveFile {
    QString id;
    QString name;
    QString mimeType;
    qint64 size;
    QDateTime modifiedTime;
    bool isDeleted = false; // For trash/tombstones if supported
};

class DriveClient : public QObject {
    Q_OBJECT

public:
    static DriveClient& instance();
    
    // Config
    void initialize(); // Setup network manager
    
    // Core Operations
    // Note: Using callbacks for simplicity, could be Promises/Futures
    using ListCallback = std::function<void(bool success, const QList<DriveFile>& files, const QString& error)>;
    using FileCallback = std::function<void(bool success, const QByteArray& data, const QString& error)>;
    using IdCallback = std::function<void(bool success, const QString& fileId, const QString& error)>;
    using VoidCallback = std::function<void(bool success, const QString& error)>;
    
    void ensureAppDataFolder(IdCallback callback);
    void listFiles(const QString& folderId, ListCallback callback);
    void uploadFile(const QString& folderId, const QString& name, const QByteArray& data, const QString& mimeType, IdCallback callback);
    void updateFile(const QString& fileId, const QByteArray& data, IdCallback callback);
    void downloadFile(const QString& fileId, FileCallback callback);
    void deleteFile(const QString& fileId, VoidCallback callback);

private:
    DriveClient();
    ~DriveClient();
    
    void sendRequest(const QString& method, const QUrl& url, const QByteArray& data, 
                     std::function<void(QNetworkReply*)> handler);
    
    QNetworkAccessManager *m_nam = nullptr;
    QString m_appDataFolderId;
};

} // namespace Core::Network
