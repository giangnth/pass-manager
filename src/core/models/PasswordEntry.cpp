#include "PasswordEntry.h"

namespace Core::Models {

PasswordEntry::PasswordEntry() {
    m_createdAt = QDateTime::currentDateTime();
    m_updatedAt = m_createdAt;
    m_modifiedAtUtc = m_createdAt.toUTC().toMSecsSinceEpoch();
    m_uuid = generateUuid();
}



PasswordEntry::PasswordEntry(const PasswordEntry& other)
    : m_id(other.m_id),
      m_uuid(other.m_uuid),
      m_title(other.m_title),
      m_username(other.m_username),
      m_password(other.m_password.clone()), // Clone secure string
      m_url(other.m_url),
      m_notes(other.m_notes),
      m_categoryId(other.m_categoryId),
      m_createdAt(other.m_createdAt),
      m_updatedAt(other.m_updatedAt),
      m_modifiedAtUtc(other.m_modifiedAtUtc),
      m_isDeleted(other.m_isDeleted)
{
}

PasswordEntry& PasswordEntry::operator=(const PasswordEntry& other) {
    if (this != &other) {
        m_id = other.m_id;
        m_uuid = other.m_uuid;
        m_title = other.m_title;
        m_username = other.m_username;
        m_password = other.m_password.clone();
        m_url = other.m_url;
        m_notes = other.m_notes;
        m_categoryId = other.m_categoryId;
        m_createdAt = other.m_createdAt;
        m_updatedAt = other.m_updatedAt;
        m_modifiedAtUtc = other.m_modifiedAtUtc;
        m_isDeleted = other.m_isDeleted;
    }
    return *this;
}

void PasswordEntry::setPassword(const Crypto::SecureString& password) {
    // We clone here to ensure the model owns its copy of the secure string
    m_password = password.clone();
}

QString PasswordEntry::generateUuid() {
    return QUuid::createUuid().toString(QUuid::Id128); // Standard UUID format without braces
}

} // namespace Core::Models
