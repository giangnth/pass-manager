# Phase 3: Security Integration
**Duration**: Weeks 5-6
**Objective**: Implement advanced security features and system integration

## Tasks Breakdown

### Week 5: Master Password & Authentication

#### Day 1-2: Master Password Management
- [x] Implement master password setup workflow
- [x] Create password strength requirements (min 12 chars, complexity)
- [ ] Add password hint system
- [ ] Implement master password change functionality
- [ ] Create emergency kit generation

**Master Password Manager**:
```cpp
class MasterPasswordManager {
public:
    struct MasterPasswordConfig {
        int minCharacters = 12;
        bool requireUppercase = true;
        bool requireLowercase = true;
        bool requireNumbers = true;
        bool requireSymbols = true;
        bool preventRepeats = true;
    };

    bool setMasterPassword(const QString& password, const QString& hint = QString());
    bool changeMasterPassword(const QString& current, const QString& newPassword);
    bool verifyMasterPassword(const QString& password);
    int getPasswordStrength(const QString& password);
    void generateEmergencyKit(const QString& filePath);
};
```

#### Day 3-4: System Keyring Integration
- [x] Create KeyringManager abstract interface
- [x] Implement GNOME Keyring integration (libsecret)
- [ ] Implement KWallet integration (KDE)
- [x] Add fallback to encrypted file storage (Implicit in DB encryption)
- [ ] Implement auto-unlock with system keyring

**Keyring Integration**:
```cpp
class KeyringManager {
public:
    enum class KeyringBackend {
        Auto,
        GnomeKeyring,
        KWallet,
        EncryptedFile
    };

    virtual ~KeyringManager() = default;
    virtual bool storePassword(const QString& service, const QString& key, const QString& password) = 0;
    virtual QString getPassword(const QString& service, const QString& key) = 0;
    virtual bool deletePassword(const QString& service, const QString& key) = 0;
    virtual bool isAvailable() = 0;

    // OAuth Token Storage
    virtual bool storeOAuthToken(const QString& tokenType, const QByteArray& token) = 0;
    virtual QByteArray getOAuthToken(const QString& tokenType) = 0; // Returns encrypted byte array

    static std::unique_ptr<KeyringManager> create(KeyringBackend backend = KeyringBackend::Auto);
};
```

#### Day 5: Session Management
- [ ] Implement session token management
- [ ] Create session timeout configuration
- [ ] Add remember master password option
- [ ] Implement secure session storage
- [ ] Add session invalidation on system events

### Week 6: Security Features & Monitoring

#### Day 1-2: Auto-Lock & Security Monitoring
- [x] Implement configurable auto-lock timer
- [x] Create lock screen UI
- [x] Add system idle detection
- [ ] Implement quick lock shortcut
- [ ] Create security audit log system

**Security Monitor**:
```cpp
class SecurityMonitor {
public:
    enum class SecurityEvent {
        DatabaseOpened,
        DatabaseLocked,
        PasswordCopied,
        EntryCreated,
        EntryModified,
        EntryDeleted,
        MasterPasswordChanged,
        FailedLoginAttempt
    };

    void logEvent(SecurityEvent event, const QString& details = QString());
    QList<SecurityEvent> getRecentEvents(int count = 100);
    void clearAuditLog();
    void setAuditLogRetention(int days);
    void enableEventNotifications(bool enable);
};
```

#### Day 3-4: Password Security Features
- [x] Implement password strength meter (Entropy-based)
- [ ] Create breached password detection (HaveIBeenPwned API)
- [ ] Add password expiration tracking
- [ ] Create duplicate password detection
- [ ] Implement password reuse warnings
- [x] Implement Login Rate Limiting (Exponential Backoff)

**Password Security Analyzer**:
```cpp
class PasswordSecurityAnalyzer {
public:
    struct SecurityIssue {
        enum Type {
            WeakPassword,
            ReusedPassword,
            BreachedPassword,
            ExpiringPassword,
            NoTwoFactor
        };

        Type type;
        QString entryId;
        QString description;
        QString recommendation;
    };

    QList<SecurityIssue> analyzePassword(const PasswordEntry& entry);
    QList<SecurityIssue> analyzeAllEntries();
    bool isPasswordBreached(const QString& passwordHash);
    int calculatePasswordStrength(const QString& password);
};
```

#### Day 5: Advanced Security Settings
- [ ] Create security settings dialog
- [ ] Implement clear clipboard timeout
- [ ] Add minimize to tray option
- [ ] Create screen capture protection
- [ ] Implement secure file deletion

## Security Architecture Details

### Authentication Flow
```
1. User enters master password
2. Derive encryption key using Argon2id
3. Decrypt database master key
4. Store derived key in secure memory
5. Initialize session
6. Optional: Store in system keyring for convenience
```

### Encryption Hierarchy
```
Master Password
    ↓ (Argon2id)
Database Master Key
    ↓ (AES-256-GCM)
Entry Encryption Keys (unique per entry)
    ↓ (AES-256-GCM)
Entry Data
```

### Security Event Log Format
```json
{
    "timestamp": "2025-01-15T10:30:00Z",
    "event_type": "PasswordCopied",
    "entry_id": "12345",
    "entry_title": "example.com",
    "user_agent": "PassManager/1.0.0",
    "session_id": "abc123..."
}
```

## Security Considerations for Phase 3

1. **Memory Protection**:
   - Use mprotect to lock sensitive memory pages
   - Implement zeroization on free
   - Avoid swapping of sensitive data

2. **Side-Channel Protection**:
   - Constant-time crypto operations
   - Random delays for sensitive operations
   - Cache eviction after crypto operations

3. **System Integration**:
   - Verify keyring availability before use
   - Handle keyring locked/unlocked states
   - Graceful degradation when services unavailable

4. **Audit Log Security**:
   - Encrypt audit log entries
   - Protect against log tampering
   - Implement log rotation

## UI/UX Design Details

### Security Settings Dialog
- **Master Password**:
  - Change master password
  - Show password hint
  - Emergency kit download

- **Auto-Lock**:
  - Timeout slider (1-60 minutes)
  - Lock on minimize
  - Lock on screen saver

- **Clipboard**:
  - Clear after (10-60 seconds)
  - Show notification

- **Advanced**:
  - Clear recent entries
  - Security audit log viewer
  - Database integrity check

### Lock Screen
- Master password entry
- Emergency kit option
- Biometric unlock (if available)
- Close application option

## Testing Strategy

### Security Tests
- Master password brute force resistance
- Memory dump analysis
- Session hijacking prevention
- Keyring security validation

### Integration Tests
- Auto-lock timer accuracy
- System idle detection
- Keyring backend switching
- Security audit logging

### Performance Tests
- Lock/unlock speed (<500ms)
- Memory usage with security features
- CPU usage for background monitoring

## Security Hardening Checklist

- [ ] Enable compiler security flags (-fstack-protector, -D_FORTIFY_SOURCE)
- [ ] Use RELRO and PIE binaries
- [ ] Implement ASLR
- [ ] Enable seatbelt/sandboxing
- [ ] Validate all inputs
- [ ] Use constant-time comparisons for secrets
- [ ] Implement proper error handling without information leakage
- [ ] Secure temporary file creation

## Deliverables

1. Master password management system
2. System keyring integration
3. Auto-lock and session management
4. Password security analyzer
5. Security audit logging
6. Emergency kit generation
7. Security settings UI

## Acceptance Criteria

- [ ] Master password cannot be recovered if lost
- [ ] Auto-lock triggers reliably after configured time
- [ ] System keyring securely stores master password option
- [ ] Security events are properly logged and auditable
- [ ] Password strength meter provides accurate feedback
- [ ] Breached password detection works with online API

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Keyring integration bugs | Medium | High | Extensive testing, fallback mechanisms |
| Performance impact of security features | Low | Medium | Background processing, optimization |
| User frustration with security measures | High | Medium | User-friendly defaults, education |

## Next Phase Preparation

- [ ] Research TOTP libraries (liboath, oath-toolkit)
- [ ] Design QR code scanning interface
- [ ] Plan cloud sync architecture
- [ ] Design backup/restore system