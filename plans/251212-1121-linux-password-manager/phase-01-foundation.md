# Phase 1: Foundation & Core Architecture
**Duration**: Weeks 1-2
**Objective**: Establish project structure, basic UI, and cryptographic foundation

## Tasks Breakdown

### Week 1: Project Setup & Core Infrastructure

#### Day 1-2: Project Initialization
- [x] Initialize Git repository with proper .gitignore
- [x] Set up CMake build system
- [x] Configure Qt6 dependencies
- [x] Set up CI/CD pipeline (GitHub Actions)
- [x] Create basic project directory structure

**Implementation Details**:
```cmake
# CMakeLists.txt skeleton
cmake_minimum_required(VERSION 3.20)
project(PassManager VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLCIPHER REQUIRED sqlcipher)
pkg_check_modules(SODIUM REQUIRED libsodium)

# Ensure sodium is initialized early
add_definitions(-DSODIUM_STATIC)

```

#### Day 3-4: Basic GUI Framework
- [x] Create main window class inheriting from QMainWindow
- [x] Set up basic menu bar (File, Edit, View, Tools, Help)
- [x] Implement basic layout with central widget
- [x] Add basic styling with Qt Style Sheets
- [x] Create basic about dialog

**Implementation Details**:
```cpp
// MainWindow.h skeleton
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void onNewDatabase();
    void onOpenDatabase();
    void onAbout();

private:
    void setupUI();
    void setupMenus();

    // UI Components
    QWidget *m_centralWidget;
    QStackedWidget *m_stackWidget;
};
```

#### Day 5: Logging & Error Handling
- [x] Implement logging system (spdlog or similar)
- [x] Create error handling framework
- [x] Set up crash reporting (breakpad or similar)
- [x] Add debugging utilities

### Week 2: Cryptography & Database Foundation

#### Day 1-2: Cryptographic Module
- [x] Implement CryptoManager class
- [x] Add Argon2id key derivation
- [x] Implement AES-256-GCM encryption/decryption
- [x] Add secure random number generation
- [x] Create unit tests for all crypto functions

**Implementation Details**:
```cpp
// CryptoManager.h skeleton
class CryptoManager {
public:
    struct EncryptionResult {
        QByteArray ciphertext;
        QByteArray nonce;
        QByteArray tag;
    };

    static QByteArray deriveKey(const QString& password,
                                const QByteArray& salt,
                                uint32_t iterations = 100000);

    static EncryptionResult encrypt(const QByteArray& plaintext,
                                   const QByteArray& key);

    static QByteArray decrypt(const EncryptionResult& encrypted,
                             const QByteArray& key);

    static QByteArray generateSalt(size_t length = 32);
    static QByteArray generateRandomBytes(size_t length);
};
```

```

#### Day 3: Secure Memory Primitives (New)
- [x] Implement `SecureString` class using `sodium_malloc` / `sodium_mlock`
- [x] Create `SecureByteArray` wrapper
- [x] Implement custom `SecureLineEdit` (no Copy-on-Write)
- [x] Verify memory wiping in debugger

**Implementation Details**:
```cpp
class SecureString {
public:
    SecureString(const char* str);
    ~SecureString() { sodium_memzero(m_data, m_size); sodium_free(m_data); }
    // Delete copy constructors to prevent accidental copies
    SecureString(const SecureString&) = delete;
    SecureString& operator=(const SecureString&) = delete;
    
    // Allow move
    SecureString(SecureString&& other);
    
    const char* data() const { return m_data; }
private:
    char* m_data;
    size_t m_size;
};
```

#### Day 4-5: Database Layer
- [x] Create DatabaseManager class
- [x] Set up SQLCipher integration
- [x] Define Sync-Ready database schema
- [x] Implement migration system


**Database Schema**:
```sql
-- Version 1
CREATE TABLE entries (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    uuid TEXT UNIQUE NOT NULL, -- Global ID for Sync
    title TEXT NOT NULL,
    username TEXT,
    password_encrypted BLOB NOT NULL,
    url TEXT,
    notes TEXT,
    category_id INTEGER,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    modified_at_utc INTEGER NOT NULL, -- For Conflict Resolution
    is_deleted BOOLEAN DEFAULT 0, -- Tombstone for Sync
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (category_id) REFERENCES categories(id)
);

CREATE TABLE categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL UNIQUE,
    color TEXT
);

CREATE TABLE metadata (
    key TEXT PRIMARY KEY,
    value TEXT
);
```

#### Day 5: Testing Framework
- [x] Set up Google Test framework
- [x] Create test database utilities
- [x] Implement crypto tests
- [x] Add database tests
- [x] Set up test coverage reporting

## Security Considerations for Phase 1

1. **Memory Security**: Use secure_alloc for sensitive data
2. **Error Handling**: Never log sensitive information
3. **Build Security**: Enable stack protection and ASLR
4. **Dependencies**: Pin all dependency versions

## Deliverables

1. Working application skeleton with main window
2. Complete cryptographic module with tests
3. Database layer with migration support
4. CI/CD pipeline with automated builds
5. Test coverage report (>80% for core modules)

## Acceptance Criteria

- [x] Application launches without crashes
- [x] All cryptographic functions pass NIST test vectors
- [x] Database can be created and encrypted/decrypted
- [x] Test suite runs successfully
- [x] Code builds on Ubuntu 20.04+ without errors

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| SQLCipher integration issues | Medium | High | Early prototyping, fallback plan |
| Qt6 compatibility | Low | Medium | Test on multiple distributions |
| Crypto implementation bugs | Low | Critical | Use existing libs, extensive testing |

## Next Phase Preparation

- [ ] Review database schema for extensibility
- [ ] Design UI mockups for Phase 2
- [ ] Research system keyring APIs
- [ ] Prepare TOTP algorithm research