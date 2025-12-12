#pragma once

#include <QString>
#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QVariantMap>
#include "../crypto/SecureString.h"

namespace Core {
namespace Models {

class SecureNote {
public:
    struct Attachment {
        int id = 0;
        QString filename;
        QString mimeType;
        QByteArray dataEncrypted; 
        QByteArray nonce;
        QByteArray tag;
    };

    SecureNote();

    // Getters
    int id() const;
    QString uuid() const;
    QString title() const;
    Crypto::SecureString content() const; // For plain text notes, it's still sensitive
    int categoryId() const;
    QDateTime createdAt() const;
    QDateTime updatedAt() const;
    qint64 modifiedAtUtc() const;
    bool isDeleted() const;
    QList<Attachment> attachments() const;

    // Setters
    void setId(int id);
    void setUuid(const QString& uuid);
    void setTitle(const QString& title);
    void setContent(const Crypto::SecureString& content);
    void setCategoryId(int categoryId);
    void setCreatedAt(const QDateTime& dt);
    void setUpdatedAt(const QDateTime& dt);
    void setModifiedAtUtc(qint64 val);
    void setIsDeleted(bool deleted);
    void setAttachments(const QList<Attachment>& attachments);

private:
    int m_id = 0;
    QString m_uuid;
    QString m_title;
    Crypto::SecureString m_content;
    int m_categoryId = 0;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
    qint64 m_modifiedAtUtc = 0;
    bool m_isDeleted = false;
    QList<Attachment> m_attachments;
};

} // namespace Models
} // namespace Core
