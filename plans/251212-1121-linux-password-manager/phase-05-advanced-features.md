# Phase 5: Advanced Features
**Duration**: Weeks 9-10
**Objective**: Implement advanced features for power users

## Tasks Breakdown

### Week 9: Password History & Secure Notes

#### Day 1-2: Password History Tracking
- [x] Implement password history storage
- [ ] Create password history viewer
- [ ] Add password change tracking
- [ ] Implement password recovery from history
- [ ] Create password statistics dashboard

**Password History Model**:
```cpp
class PasswordHistory {
public:
    struct HistoryEntry {
        QString password;
        QDateTime createdAt;
        QString changeReason;
    };

    void addPassword(const QString& password, const QString& reason = QString());
    QList<HistoryEntry> getHistory(int entryId) const;
    QList<HistoryEntry> getRecentHistory(int entryId, int count = 10) const;
    void clearHistory(int entryId);
    void clearAllHistory();
    int getHistoryCount(int entryId) const;

private:
    QMap<int, QList<HistoryEntry>> m_history;
    int m_maxHistoryEntries = 50;
};
```

#### Day 3-4: Secure Notes Storage
- [x] Create SecureNote model
- [ ] Implement rich text editor with formatting
- [ ] Add file attachment support
- [ ] Create note categories and tags
- [ ] Implement note search with indexing

**Secure Note Model**:
```cpp
class SecureNote {
public:
    struct Attachment {
        QString filename;
        QByteArray data;
        QString mimeType;
        QByteArray encryptedData;
    };

    int id() const;
    QString title() const;
    QString content() const; // Decrypted on demand
    QStringList tags() const;
    int categoryId() const;
    QDateTime createdAt() const;
    QDateTime updatedAt() const;
    QList<Attachment> attachments() const;

    void addAttachment(const QString& filePath);
    void removeAttachment(const QString& filename);
    QByteArray getAttachmentData(const QString& filename);

private:
    QByteArray m_encryptedContent;
    QList<Attachment> m_attachments;
};
```

#### Day 5: Advanced Search Engine
- [ ] Implement full-text search engine
- [ ] Add search filters (date range, categories, tags)
- [ ] Create saved searches
- [ ] Implement search highlighting
- [ ] Add advanced search syntax

**Advanced Search Engine**:
```cpp
class AdvancedSearchEngine {
public:
    struct SearchQuery {
        QString text;
        QStringList tags;
        QList<int> categories;
        QDateTime dateFrom;
        QDateTime dateTo;
        bool includePasswords = true;
        bool includeNotes = true;
        bool includeTOTP = true;
    };

    struct SearchResult {
        int id;
        QString type; // "password", "note", "totp"
        QString title;
        QString preview;
        double relevanceScore;
    };

    QList<SearchResult> search(const SearchQuery& query);
    void saveSearch(const QString& name, const SearchQuery& query);
    QList<QString> getSavedSearches();
    SearchQuery getSavedSearch(const QString& name);
};
```

### Week 10: Credit Card Storage & Categories

#### Day 1-2: Credit Card Information Storage
- [x] Create CreditCard model with PCI-DSS considerations
- [x] Implement card number encryption
- [ ] Add card expiration tracking
- [ ] Create CVV handling (option to not store)
- [ ] Add card type auto-detection

**Credit Card Model**:
```cpp
class CreditCard {
public:
    struct CardType {
        QString name;
        QString pattern;
        int length;
        QString cvvLength;
    };

    int id() const;
    QString cardholderName() const;
    QString cardNumber() const; // Masked, show last 4
    QString expiryDate() const;
    QString cvv() const; // Optionally stored
    QString bankName() const;
    QString notes() const;
    int categoryId() const;
    bool isExpiringSoon(int days = 30) const;
    bool isExpired() const;

    static CardType detectCardType(const QString& cardNumber);
    static bool validateCardNumber(const QString& cardNumber);
    static QString maskCardNumber(const QString& cardNumber);

private:
    QByteArray m_encryptedCardNumber;
    QByteArray m_encryptedCVV;
};
```

#### Day 3-4: Advanced Categories & Tags
- [ ] Implement hierarchical categories
- [ ] Create tag management system
- [ ] Add category colors and icons
- [ ] Implement smart categories (auto-categorization)
- [ ] Create category usage statistics

**Category Manager**:
```cpp
class CategoryManager {
public:
    struct Category {
        int id;
        QString name;
        int parentId; // For hierarchy
        QString color;
        QString icon;
        QString autoRule; // Auto-categorization rule
    };

    int createCategory(const QString& name, int parentId = 0);
    bool updateCategory(const Category& category);
    bool deleteCategory(int categoryId);
    QList<Category> getCategories() const;
    Category getCategory(int categoryId) const;
    QList<Category> getChildCategories(int parentId) const;

    // Auto-categorization
    void applyAutoRules(const PasswordEntry& entry);
    QString suggestCategory(const PasswordEntry& entry);
};
```

#### Day 5: Data Analytics & Reports
- [ ] Create password strength analytics
- [ ] Implement password reuse detection
- [ ] Add category usage reports
- [ ] Create security score calculation
- [ ] Export analytics data

**Analytics Manager**:
```cpp
class AnalyticsManager {
public:
    struct SecurityScore {
        int totalScore = 100;
        QMap<QString, int> categories; // "strength", "reuse", "age", "breached"
        QStringList recommendations;
    };

    SecurityScore calculateSecurityScore();
    QMap<QString, int> getPasswordStrengthDistribution();
    QList<QString> getReusedPasswords();
    QMap<int, int> getCategoryUsage();
    QMap<QString, int> getDomainStatistics();
    void generateReport(const QString& format = "pdf");
};
```

## Database Schema Extensions

### Password History Table
```sql
CREATE TABLE password_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    entry_id INTEGER NOT NULL,
    password_encrypted BLOB NOT NULL,
    change_reason TEXT,
    created_at INTEGER NOT NULL,
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (entry_id) REFERENCES entries(id) ON DELETE CASCADE
);
```

### Secure Notes Table
```sql
CREATE TABLE secure_notes (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    content_encrypted BLOB NOT NULL,
    category_id INTEGER,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (category_id) REFERENCES categories(id)
);

CREATE TABLE note_attachments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    note_id INTEGER NOT NULL,
    filename TEXT NOT NULL,
    mime_type TEXT,
    data_encrypted BLOB NOT NULL,
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (note_id) REFERENCES secure_notes(id) ON DELETE CASCADE
);

CREATE TABLE note_tags (
    note_id INTEGER NOT NULL,
    tag TEXT NOT NULL,
    PRIMARY KEY (note_id, tag),
    FOREIGN KEY (note_id) REFERENCES secure_notes(id) ON DELETE CASCADE
);
```

### Credit Cards Table
```sql
CREATE TABLE credit_cards (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    cardholder_name TEXT NOT NULL,
    card_number_encrypted BLOB NOT NULL,
    expiry_month INTEGER NOT NULL,
    expiry_year INTEGER NOT NULL,
    cvv_encrypted BLOB,
    bank_name TEXT,
    notes TEXT,
    category_id INTEGER,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (category_id) REFERENCES categories(id)
);
```

### Extended Categories Table
```sql
ALTER TABLE categories ADD COLUMN parent_id INTEGER;
ALTER TABLE categories ADD COLUMN color TEXT DEFAULT '#007ACC';
ALTER TABLE categories ADD COLUMN icon TEXT;
ALTER TABLE categories ADD COLUMN auto_rule TEXT;
```

## Security Considerations for Phase 5

1. **Credit Card Security**:
   - PCI-DSS compliance considerations
   - Optional CVV storage with warning
   - Card number masking in UI
   - Expiration tracking and notifications

2. **Note Security**:
   - Encrypt note content and attachments
   - Sanitize rich text content
   - Validate attachment types
   - Size limits for attachments

3. **Search Security**:
   - Index encrypted content securely
   - Search result permission checks
   - Query injection prevention
   - Search result truncation for sensitive data

## UI/UX Design Details

### Advanced Search Dialog
```
+----------------------------------------+
| Text: [________________] [Search]      |
|                                        |
| Filters:                               |
| ☑ Passwords  ☑ Notes  ☑ TOTP         |
| Date: From [____] To [____]           |
| Category: [Dropdown v]                 |
| Tags: [tag1] [x] [+] Add tag          |
|                                        |
| Save Search: [Name____] [Save]         |
+----------------------------------------+
```

### Credit Card Entry Dialog
```
+----------------------------------------+
| Cardholder Name: [______________]      |
| Card Number: [____-____-____-____]    |
| Expiry: [MM/YY] [Validate]             |
| CVV: [___] ⚠️ Optional - Security Risk |
| Bank: [______________]                 |
| Notes: [______________]                |
| Category: [Dropdown v]                 |
|                                        |
| [Cancel] [Save]                        |
+----------------------------------------+
```

## Performance Optimizations

1. **Search Indexing**:
   - FTS5 full-text search
   - Incremental index updates
   - Background search thread

2. **Large Data Handling**:
   - Lazy loading for lists
   - Pagination for history
   - Compression for attachments

3. **Caching**:
   - Search result caching
   - Category tree caching
   - Decrypted data caching (TTL)

## Testing Strategy

### Unit Tests
- Password history retention
- Credit card validation
- Note encryption/decryption
- Search query parsing

### Integration Tests
- Complex search scenarios
- Auto-categorization
- Credit card expiration alerts
- Note attachment handling

### Performance Tests
- Search with 50k+ entries
- Note attachment size limits
- History query performance

## Deliverables

1. Password history tracking system
2. Secure notes with rich text support
3. Credit card storage with PCI considerations
4. Advanced search engine
5. Hierarchical categories and tags
6. Security analytics dashboard

## Acceptance Criteria

- [ ] Password changes are tracked and retrievable
- [ ] Notes support rich text and attachments
- [ ] Credit cards are stored with appropriate security
- [ ] Advanced search finds results across all data types
- [ ] Categories support hierarchy and auto-categorization
- [ ] Security score accurately reflects password health

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Performance degradation with large datasets | Medium | High | Database indexing, lazy loading |
| PCI compliance issues with credit cards | Low | Critical | Consult compliance, optional CVV |
| Search complexity causing UI lag | Medium | Medium | Background processing, debouncing |
| Data bloat from history and attachments | High | Medium | Cleanup policies, compression |

## Next Phase Preparation

- [ ] Design theme system (dark/light)
- [ ] Plan system tray integration
- [ ] Research keyboard shortcuts standards
- [ ] Design notification system