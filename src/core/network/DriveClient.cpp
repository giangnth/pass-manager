#include "DriveClient.h"
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QDebug>

namespace Core::Network {

DriveClient& DriveClient::instance() {
    static DriveClient instance;
    return instance;
}

DriveClient::DriveClient() {
    initialize();
}

DriveClient::~DriveClient() {
    if (m_nam) m_nam->deleteLater();
}

void DriveClient::initialize() {
    m_nam = new QNetworkAccessManager(this);
}

void DriveClient::sendRequest(const QString& method, const QUrl& url, const QByteArray& data, 
                             std::function<void(QNetworkReply*)> handler) {
    if (!m_nam) initialize();

    QString token = OAuth2Manager::instance().accessToken();
    if (token.isEmpty()) {
        // Trigger generic error in handler? Or ensure caller checks auth?
        // Ideally prompt auth. For now assume caller checked isAuthorized().
        qWarning() << "DriveClient: No access token available.";
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"); // Default, override if needed
    request.setRawHeader("Authorization", "Bearer " + token.toUtf8());

    QNetworkReply *reply = nullptr;
    if (method == "GET") {
        reply = m_nam->get(request);
    } else if (method == "POST") {
        reply = m_nam->post(request, data);
    } else if (method == "PUT") {
        reply = m_nam->put(request, data);
    } else if (method == "DELETE") {
        reply = m_nam->deleteResource(request);
    } else if (method == "PATCH") {
         reply = m_nam->sendCustomRequest(request, "PATCH", data);
    }

    if (reply) {
        connect(reply, &QNetworkReply::finished, this, [reply, handler]() {
            handler(reply);
            reply->deleteLater();
        });
    }
}

void DriveClient::ensureAppDataFolder(IdCallback callback) {
    if (!m_appDataFolderId.isEmpty()) {
        callback(true, m_appDataFolderId, "");
        return;
    }

    // 1. Search for folder
    // Query: mimeType = 'application/vnd.google-apps.folder' and name = 'PassManagerData' and 'appDataFolder' in parents
    // Actually, we use the specific 'appDataFolder' alias provided by Google Drive.
    // Files in 'appDataFolder' are hidden from user standard view.
    // We don't need a subfolder inside appDataFolder unless we want structure.
    // Let's just use the root 'appDataFolder' directly for now.
    
    m_appDataFolderId = "appDataFolder"; 
    callback(true, m_appDataFolderId, "");
    
    // Implementation Note: If we wanted a NAMED folder inside appDataFolder, we'd list files with q="name='PassManagerData' and 'appDataFolder' in parents"
    // For simplicity, we treat "appDataFolder" as the ID.
}

void DriveClient::listFiles(const QString& folderId, ListCallback callback) {
    QUrl url("https://www.googleapis.com/drive/v3/files");
    QUrlQuery query;
    query.addQueryItem("spaces", "appDataFolder");
    query.addQueryItem("fields", "files(id, name, mimeType, size, modifiedTime, trashed)");
    query.addQueryItem("q", "'appDataFolder' in parents and trashed = false"); 
    url.setQuery(query);

    sendRequest("GET", url, QByteArray(), [callback](QNetworkReply* reply) {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonArray items = doc.object()["files"].toArray();
            QList<DriveFile> files;
            for (const auto& item : items) {
                QJsonObject obj = item.toObject();
                DriveFile f;
                f.id = obj["id"].toString();
                f.name = obj["name"].toString();
                f.mimeType = obj["mimeType"].toString();
                f.size = obj["size"].toString().toLongLong();
                f.modifiedTime = QDateTime::fromString(obj["modifiedTime"].toString(), Qt::ISODate);
                f.isDeleted = obj["trashed"].toBool();
                files.append(f);
            }
            callback(true, files, "");
        } else {
            callback(false, {}, reply->errorString());
        }
    });
}

void DriveClient::uploadFile(const QString& folderId, const QString& name, const QByteArray& data, const QString& mimeType, IdCallback callback) {
    // Simple upload (multipart/related is better for metadata+content, but simple upload for <5MB is fine)
    // Actually, v3 simple upload endpoint: POST /upload/drive/v3/files?uploadType=multipart
    
    // Let's use multipart strategy to set name and parent
    QUrl url("https://www.googleapis.com/upload/drive/v3/files?uploadType=multipart");
    
    QString boundary = "PASSMANAGER_BOUNDARY";
    QByteArray body;
    
    // Part 1: Metadata
    QJsonObject metadata;
    metadata["name"] = name;
    metadata["parents"] = QJsonArray{folderId};
    
    body.append(("--" + boundary + "\r\n").toUtf8());
    body.append("Content-Type: application/json; charset=UTF-8\r\n\r\n");
    body.append(QJsonDocument(metadata).toJson());
    body.append("\r\n");
    
    // Part 2: Content
    body.append(("--" + boundary + "\r\n").toUtf8());
    body.append(("Content-Type: " + mimeType + "\r\n\r\n").toUtf8());
    body.append(data);
    body.append("\r\n");
    body.append(("--" + boundary + "--\r\n").toUtf8());
    
    // We need to override content-type header for multipart
    if (!m_nam) initialize();
    QString token = OAuth2Manager::instance().accessToken();
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "multipart/related; boundary=" + boundary);
    request.setHeader(QNetworkRequest::ContentLengthHeader, body.size());
    request.setRawHeader("Authorization", "Bearer " + token.toUtf8());

    QNetworkReply *reply = m_nam->post(request, body);
    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray respData = reply->readAll();
            QJsonObject root = QJsonDocument::fromJson(respData).object();
            callback(true, root["id"].toString(), "");
        } else {
            callback(false, "", reply->errorString());
        }
        reply->deleteLater();
    });
}

void DriveClient::updateFile(const QString& fileId, const QByteArray& data, IdCallback callback) {
    // Upload content to existing file
    QUrl url("https://www.googleapis.com/upload/drive/v3/files/" + fileId + "?uploadType=media");
    
    if (!m_nam) initialize();
    QString token = OAuth2Manager::instance().accessToken();
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/octet-stream"); // Or specific type
    request.setHeader(QNetworkRequest::ContentLengthHeader, data.size());
    request.setRawHeader("Authorization", "Bearer " + token.toUtf8());

    // PATCH is for metadata, for content it's usually PATCH with uploadType=media?? 
    // Docs say: PATCH https://www.googleapis.com/upload/drive/v3/files/fileId?uploadType=media
    
    QNetworkReply *reply = m_nam->sendCustomRequest(request, "PATCH", data);
     connect(reply, &QNetworkReply::finished, this, [reply, callback, fileId]() {
        if (reply->error() == QNetworkReply::NoError) {
            callback(true, fileId, "");
        } else {
            callback(false, "", reply->errorString());
        }
        reply->deleteLater();
    });
}

void DriveClient::downloadFile(const QString& fileId, FileCallback callback) {
    QUrl url("https://www.googleapis.com/drive/v3/files/" + fileId + "?alt=media");
    sendRequest("GET", url, QByteArray(), [callback](QNetworkReply* reply) {
        if (reply->error() == QNetworkReply::NoError) {
            // Check redirect? QNAM handles redirects automatically usually.
            QByteArray data = reply->readAll();
            callback(true, data, "");
        } else {
            callback(false, QByteArray(), reply->errorString());
        }
    });
}

void DriveClient::deleteFile(const QString& fileId, VoidCallback callback) {
    QUrl url("https://www.googleapis.com/drive/v3/files/" + fileId);
    sendRequest("DELETE", url, QByteArray(), [callback](QNetworkReply* reply) {
        if (reply->error() == QNetworkReply::NoError) {
            callback(true, "");
        } else {
            callback(false, reply->errorString());
        }
    });
}

} // namespace Core::Network
