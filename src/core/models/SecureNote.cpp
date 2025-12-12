#include "SecureNote.h"

namespace Core::Models {

SecureNote::SecureNote() {}

int SecureNote::id() const { return m_id; }
QString SecureNote::uuid() const { return m_uuid; }
QString SecureNote::title() const { return m_title; }
Crypto::SecureString SecureNote::content() const { return m_content.clone(); }
int SecureNote::categoryId() const { return m_categoryId; }
QDateTime SecureNote::createdAt() const { return m_createdAt; }
QDateTime SecureNote::updatedAt() const { return m_updatedAt; }
qint64 SecureNote::modifiedAtUtc() const { return m_modifiedAtUtc; }
bool SecureNote::isDeleted() const { return m_isDeleted; }
QList<SecureNote::Attachment> SecureNote::attachments() const { return m_attachments; }

void SecureNote::setId(int id) { m_id = id; }
void SecureNote::setUuid(const QString& uuid) { m_uuid = uuid; }
void SecureNote::setTitle(const QString& title) { m_title = title; }
void SecureNote::setContent(const Crypto::SecureString& content) { m_content = content.clone(); }
void SecureNote::setCategoryId(int categoryId) { m_categoryId = categoryId; }
void SecureNote::setCreatedAt(const QDateTime& dt) { m_createdAt = dt; }
void SecureNote::setUpdatedAt(const QDateTime& dt) { m_updatedAt = dt; }
void SecureNote::setModifiedAtUtc(qint64 val) { m_modifiedAtUtc = val; }
void SecureNote::setIsDeleted(bool deleted) { m_isDeleted = deleted; }
void SecureNote::setAttachments(const QList<Attachment>& attachments) { m_attachments = attachments; }

} // namespace Core::Models
