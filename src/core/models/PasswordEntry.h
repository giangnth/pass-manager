#pragma once

#include <QString>
#include <QDateTime>
#include <QUuid>
#include "../crypto/SecureString.h"

namespace Core::Models {

class PasswordEntry {
public:
    PasswordEntry();
    
    // Copy/Move
    PasswordEntry(const PasswordEntry& other);
    PasswordEntry& operator=(const PasswordEntry& other);
    PasswordEntry(PasswordEntry&& other) noexcept = default;
    PasswordEntry& operator=(PasswordEntry&& other) noexcept = default;
    
    // Getters
    int id() const { return m_id; }
    QString uuid() const { return m_uuid; }
    QString title() const { return m_title; }
    QString username() const { return m_username; }
    Crypto::SecureString password() const { return m_password.clone(); }
    QString url() const { return m_url; }
    QString notes() const { return m_notes; }
    int categoryId() const { return m_categoryId; }
    QDateTime createdAt() const { return m_createdAt; }
    QDateTime updatedAt() const { return m_updatedAt; }
    qint64 modifiedAtUtc() const { return m_modifiedAtUtc; }
    bool isDeleted() const { return m_isDeleted; }

    // Setters
    void setId(int id) { m_id = id; }
    void setUuid(const QString& uuid) { m_uuid = uuid; }
    void setTitle(const QString& title) { m_title = title; }
    void setUsername(const QString& username) { m_username = username; }
    void setPassword(const Crypto::SecureString& password);
    void setUrl(const QString& url) { m_url = url; }
    void setNotes(const QString& notes) { m_notes = notes; }
    void setCategoryId(int id) { m_categoryId = id; }
    void setCreatedAt(const QDateTime& dt) { m_createdAt = dt; }
    void setUpdatedAt(const QDateTime& dt) { m_updatedAt = dt; }
    void setModifiedAtUtc(qint64 ts) { m_modifiedAtUtc = ts; }
    void setIsDeleted(bool deleted) { m_isDeleted = deleted; }

    // Helper to generate new UUID
    static QString generateUuid();

private:
    int m_id = -1;
    QString m_uuid;
    QString m_title;
    QString m_username;
    Crypto::SecureString m_password;
    QString m_url;
    QString m_notes;
    int m_categoryId = 0;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
    
    // Sync Fields
    qint64 m_modifiedAtUtc = 0;
    bool m_isDeleted = false;
};

} // namespace Core::Models
