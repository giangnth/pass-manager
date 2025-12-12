#include "CreditCard.h"
#include <QDate>

namespace Core::Models {

CreditCard::CreditCard() {}

int CreditCard::id() const { return m_id; }
QString CreditCard::uuid() const { return m_uuid; }
QString CreditCard::cardholderName() const { return m_cardholderName; }
Crypto::SecureString CreditCard::cardNumber() const { return m_cardNumber.clone(); }
int CreditCard::expiryMonth() const { return m_expiryMonth; }
int CreditCard::expiryYear() const { return m_expiryYear; }
Crypto::SecureString CreditCard::cvv() const { return m_cvv.clone(); }
QString CreditCard::bankName() const { return m_bankName; }
QString CreditCard::notes() const { return m_notes; }
int CreditCard::categoryId() const { return m_categoryId; }
QDateTime CreditCard::createdAt() const { return m_createdAt; }
QDateTime CreditCard::updatedAt() const { return m_updatedAt; }
qint64 CreditCard::modifiedAtUtc() const { return m_modifiedAtUtc; }
bool CreditCard::isDeleted() const { return m_isDeleted; }

bool CreditCard::isExpired() const {
    QDate now = QDate::currentDate();
    if (m_expiryYear < now.year()) return true;
    if (m_expiryYear == now.year() && m_expiryMonth < now.month()) return true;
    return false;
}

QString CreditCard::maskedNumber() const {
    QString raw = QString::fromUtf8(m_cardNumber.data(), m_cardNumber.size());
    if (raw.length() <= 4) return raw;
    return QString("*").repeated(raw.length() - 4) + raw.right(4);
}

void CreditCard::setId(int id) { m_id = id; }
void CreditCard::setUuid(const QString& uuid) { m_uuid = uuid; }
void CreditCard::setCardholderName(const QString& name) { m_cardholderName = name; }
void CreditCard::setCardNumber(const Crypto::SecureString& number) { m_cardNumber = number.clone(); }
void CreditCard::setExpiryMonth(int month) { m_expiryMonth = month; }
void CreditCard::setExpiryYear(int year) { m_expiryYear = year; }
void CreditCard::setCvv(const Crypto::SecureString& cvv) { m_cvv = cvv.clone(); }
void CreditCard::setBankName(const QString& name) { m_bankName = name; }
void CreditCard::setNotes(const QString& notes) { m_notes = notes; }
void CreditCard::setCategoryId(int categoryId) { m_categoryId = categoryId; }
void CreditCard::setCreatedAt(const QDateTime& dt) { m_createdAt = dt; }
void CreditCard::setUpdatedAt(const QDateTime& dt) { m_updatedAt = dt; }
void CreditCard::setModifiedAtUtc(qint64 val) { m_modifiedAtUtc = val; }
void CreditCard::setIsDeleted(bool deleted) { m_isDeleted = deleted; }

} // namespace Core::Models
