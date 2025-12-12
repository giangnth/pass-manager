# Phase 4: Cloud Synchronization & TOTP
**Duration**: Weeks 7-8
**Objective**: Implement Google Drive Synchronization and TOTP support

## Tasks Breakdown

### Week 7: Cloud Synchronization (Google Drive)

#### Day 1-2: Google OAuth2 & Authorization
- [ ] Register Google Cloud Project (Client ID/Secret)
- [ ] Implement `OAuth2Manager` with Loopback Listener (port 8080/random)
- [ ] Implement secure Token Storage (Keyring/Encrypted File)
- [ ] Handle Token Refresh logic

**OAuth2 Flow**:
1. App generates PCKE verifier/challenge.
2. Opens System Browser to `accounts.google.com`.
3. User approves scope `https://www.googleapis.com/auth/drive.appdata`.
4. Browser redirects to `http://127.0.0.1:PORT/callback`.
5. App captures `code`, exchanges for `access_token` and `refresh_token`.

#### Day 3: Sync Engine Core
- [ ] Implement `DriveClient` (REST API v3)
- [ ] **Strategy**:
    - Use `AppData` folder (hidden from user)
    - File `pass_manager_db.json.enc` (Encrypted JSON of all records)
- [ ] Implement `SyncManager`:
    - `pull()`: Download remote -> Decrypt -> Compare with Local
    - `push()`: Encrypt Local -> Upload

#### Day 4-5: Conflict Resolution & Merging
- [ ] Implement "Last Write Wins" logic using `modified_at_utc`
- [ ] Handle "Soft Deletes" (Tombstones)
- [ ] Merge Logic:
    - If Remote.UUID not in Local -> Insert
    - If Local.UUID not in Remote -> Check Tombstone -> Push or Ignore
    - If Both exist -> Compare `modified_at_utc` -> Keep Newest
- [ ] Update Local DB with Merged State
- [ ] Push Merged State to Remote

### Week 8: TOTP Core Implementation

#### Day 1-2: TOTP Algorithm Implementation
- [ ] Implement RFC 6238 TOTP algorithm
- [ ] Create TOTPGenerator class

**TOTP Entry Model**:
```cpp
class TOTPEntry {
public:
    struct BackupCodes {
        QStringList codes;
        QDateTime generatedAt;
        int usedCount = 0;
    };

    int id() const;
    QString issuer() const;
    QString accountName() const;
    QString secret() const;
    TOTPGenerator::HashAlgorithm algorithm() const;
    int digits() const;
    int period() const;
    QString getCurrentToken() const;
    int getRemainingSeconds() const;
    BackupCodes getBackupCodes() const;
    void generateBackupCodes();
    bool verifyBackupCode(const QString& code);

private:
    QByteArray m_encryptedSecret;
    QByteArray m_encryptedBackupCodes;
    TOTPGenerator m_generator;
};
```

#### Day 5: QR Code Handling
- [ ] Implement QR code generation (qrencode)
- [ ] Create QR code scanning (zbar)
- [ ] Add manual TOTP entry
- [ ] Create TOTP URI parser
- [ ] Support for multiple TOTP formats

**TOTP Entry Model**:
```cpp
// (Same as previous plan)
class TOTPEntry { ... }
```

#### Day 3-5: QR Code & TOTP UI
- [ ] Implement QR code generation (qrencode)
- [ ] Create QR code scanning (zbar)
- [ ] Create TOTPListWidget & TOTP display
- [ ] Integrate TOTP with `SyncManager` (sync secrets securely)

### Week 8 continued: Testing & Polish

(Moved efficiently into Day 3-5)

## TOTP URI Format Support

```
otpauth://totp/Issuer:Account?secret=BASE32SECRET&issuer=Issuer&algorithm=SHA256&digits=6&period=30
```

Supported parameters:
- `secret`: Base32 encoded secret (required)
- `issuer`: Organization/service name
- `algorithm`: SHA1, SHA256, SHA512
- `digits`: 6 or 8
- `period`: Time step in seconds

## Security Considerations for Phase 4

1. **Secret Protection**:
   - Encrypt TOTP secrets at rest
   - Secure memory handling for secrets
   - Never expose secrets in logs
   - Clear secrets from memory after use

2. **Time Synchronization**:
   - Handle clock drift gracefully
   - Allow time adjustment for verification
   - Implement NTP sync check
   - Warn users about time issues

3. **Backup Code Security**:
   - Encrypt backup codes
   - Single-use validation
   - Secure storage of used codes
   - Periodic backup code regeneration

5. **Sync Security**:
   - Never sync `access_token` or `refresh_token`
   - Encrypt json payload with Master Key before upload
   - Validate server certs strictly
   - Handle "Replay Attacks" via nonce check in Sync

## Implementation Details

### Database Schema Extension
```sql
-- TOTP entries table
CREATE TABLE totp_entries (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issuer TEXT NOT NULL,
    account_name TEXT NOT NULL,
    secret_encrypted BLOB NOT NULL,
    algorithm INTEGER NOT NULL DEFAULT 0, -- 0=SHA1, 1=SHA256, 2=SHA512
    digits INTEGER NOT NULL DEFAULT 6,
    period INTEGER NOT NULL DEFAULT 30,
    category_id INTEGER,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    nonce BLOB NOT NULL,
    tag BLOB NOT NULL,
    FOREIGN KEY (category_id) REFERENCES categories(id)
);

-- TOTP backup codes
CREATE TABLE totp_backup_codes (
    entry_id INTEGER NOT NULL,
    code_encrypted BLOB NOT NULL,
    used_at INTEGER,
    created_at INTEGER NOT NULL,
    PRIMARY KEY (entry_id, code_id),
    FOREIGN KEY (entry_id) REFERENCES totp_entries(id) ON DELETE CASCADE
);
```

### TOTP Token Generation Algorithm
```cpp
QString TOTPGenerator::generateToken(quint64 timestamp) const {
    if (timestamp == 0) {
        timestamp = QDateTime::currentMSecsSinceEpoch() / 1000;
    }

    quint64 counter = timestamp / m_period;

    // Convert counter to big-endian bytes
    QByteArray counterBytes(8, 0);
    for (int i = 7; i >= 0; i--) {
        counterBytes[i] = counter & 0xff;
        counter >>= 8;
    }

    // HMAC with appropriate hash
    QByteArray hash;
    switch (m_algorithm) {
        case SHA1:
            hash = QMessageAuthenticationCode::hash(
                counterBytes, m_secret, QCryptographicHash::Sha1);
            break;
        case SHA256:
            hash = QMessageAuthenticationCode::hash(
                counterBytes, m_secret, QCryptographicHash::Sha256);
            break;
        case SHA512:
            hash = QMessageAuthenticationCode::hash(
                counterBytes, m_secret, QCryptographicHash::Sha512);
            break;
    }

    // Dynamic truncation
    int offset = hash[hash.size() - 1] & 0x0f;
    quint32 binary = ((hash[offset] & 0x7f) << 24) |
                     ((hash[offset + 1] & 0xff) << 16) |
                     ((hash[offset + 2] & 0xff) << 8) |
                     (hash[offset + 3] & 0xff);

    quint32 token = binary % static_cast<quint32>(pow(10, m_digits));

    return QString("%1").arg(token, m_digits, 10, QChar('0'));
}
```

## Testing Strategy

### Unit Tests
- TOTP algorithm test vectors (RFC 6238)
- QR code generation/parsing
- Base32 encoding/decoding
- Time synchronization edge cases

### Integration Tests
- End-to-end TOTP setup
- QR code scanning workflow
- Backup code generation/usage
- Import from Google Authenticator

### Security Tests
- Secret encryption/decryption
- Backup code security
- QR code validation
- Time attack resistance

## Performance Targets

- Token generation: <5ms
- QR code generation: <100ms
- QR code scanning: <500ms
- TOTP list refresh: <50ms for 100 entries

## Deliverables

1. Full TOTP implementation (RFC 6238)
2. QR code generation and scanning
3. TOTP entry management UI
4. Backup codes system
5. TOTP import/export
6. Real-time token display with countdown

## Acceptance Criteria

- [ ] Generated TOTP tokens match official test vectors
- [ ] QR codes can be generated and scanned correctly
- [ ] TOTP tokens refresh automatically
- [ ] Backup codes work as single-use tokens
- [ ] Import from Google Authenticator works
- [ ] All TOTP data remains encrypted

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Time synchronization issues | Medium | High | NTP check, time adjustment |
| QR code parsing vulnerabilities | Low | Medium | Input validation, sanitization |
| Secret exposure in memory | Low | High | Secure memory handling |
| TOTP token reuse | Low | Medium | Proper time window handling |

## Next Phase Preparation

- [ ] Design secure notes storage
- [ ] Plan credit card storage PCI compliance
- [ ] Research cloud synchronization
- [ ] Design advanced search with filters