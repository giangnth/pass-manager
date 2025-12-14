#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include <QDateTime>
#include <QMap>
#include "../repositories/PasswordRepository.h"
#include "../repositories/SecureNoteRepository.h"
#include "../repositories/CreditCardRepository.h"
#include "../repositories/CategoryRepository.h"

namespace Core::Services {

class AdvancedSearchEngine {
public:
    struct SearchQuery {
        QString text;
        QList<int> categories; // Category IDs
        QDateTime dateFrom;
        QDateTime dateTo;
        bool includePasswords = true;
        bool includeNotes = true;
        bool includeCards = true;
        bool includeTOTP = false; // Optional, might fold into passwords
    };

    struct SearchResult {
        int id;
        QString uuid;
        QString type; // "password", "note", "card"
        QString title;
        QString subtitle; // Username, Card Holder, etc.
        double relevanceScore;
        QDateTime modifiedAt;
    };

    explicit AdvancedSearchEngine(
        Repositories::PasswordRepository& passwordRepo,
        Repositories::SecureNoteRepository& noteRepo,
        Repositories::CreditCardRepository& cardRepo
    );

    QList<SearchResult> search(const SearchQuery& query);

private:
    Repositories::PasswordRepository& m_passwordRepo;
    Repositories::SecureNoteRepository& m_noteRepo;
    Repositories::CreditCardRepository& m_cardRepo;

    double calculateScore(const QString& text, const QString& title, const QString& subtitle);
};

} // namespace Core::Services
