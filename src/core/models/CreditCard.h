#pragma once

#include <QString>
#include <QDateTime>
#include "../crypto/SecureString.h"

namespace Core {
namespace Models {

class CreditCard {
public:
    CreditCard();

    // Getters
    int id() const;
    QString uuid() const;
    QString cardholderName() const;
    Crypto::SecureString cardNumber() const;
    int expiryMonth() const;
    int expiryYear() const;
    Crypto::SecureString cvv() const;
    QString bankName() const;
    QString notes() const;
    int categoryId() const;
    QDateTime createdAt() const;
    QDateTime updatedAt() const;
    qint64 modifiedAtUtc() const;
    bool isDeleted() const;

    // Helpers
    bool isExpired() const;
    QString maskedNumber() const;

    // Setters
    void setId(int id);
    void setUuid(const QString& uuid);
    void setCardholderName(const QString& name);
    void setCardNumber(const Crypto::SecureString& number);
    void setExpiryMonth(int month);
    void setExpiryYear(int year);
    void setCvv(const Crypto::SecureString& cvv);
    void setBankName(const QString& name);
    void setNotes(const QString& notes);
    void setCategoryId(int categoryId);
    void setCreatedAt(const QDateTime& dt);
    void setUpdatedAt(const QDateTime& dt);
    void setModifiedAtUtc(qint64 val);
    void setIsDeleted(bool deleted);

private:
    int m_id = 0;
    QString m_uuid;
    QString m_cardholderName;
    Crypto::SecureString m_cardNumber;
    int m_expiryMonth = 0;
    int m_expiryYear = 0;
    Crypto::SecureString m_cvv;
    QString m_bankName;
    QString m_notes;
    int m_categoryId = 0;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
    qint64 m_modifiedAtUtc = 0;
    bool m_isDeleted = false;
};

} // namespace Models
} // namespace Core
