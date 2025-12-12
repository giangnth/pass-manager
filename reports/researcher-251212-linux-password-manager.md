# Linux Password Manager Security Research Report

## Executive Summary

This report analyzes Linux password storage mechanisms, security best practices, and technical recommendations for building a secure Linux password manager GUI application. Findings indicate that leveraging existing Linux security infrastructure (shadow files, keyrings, system authentication) combined with strong encryption provides optimal security.

## 1. Linux System Password Storage Mechanisms

### 1.1 Shadow Files (/etc/shadow)
- Traditional UNIX/Linux password storage
- Format: `$algorithm$salt$hash`
- Algorithms: SHA-512 (default), bcrypt, yescrypt
- Permissions: 640 (root:shadow)
- Suitable for system authentication only, not application-level storage

### 1.2 Keyring Services
- **GNOME Keyring**: Integrated with GNOME desktop
  - Uses libsecret API
  - Encrypted storage with login password
  - Supports multiple keyrings (login, default)
- **KWallet**: KDE counterpart
  - Similar functionality for KDE desktops
- **Secret Service**: D-Bus API
  - Desktop-agnostic
  - Standardized interface across DEs

### 1.3 Systemd Credentials
- New systemd feature for encrypted credentials
- `/var/lib/systemd/credential/` directory
- Encrypted with host keys
- Not yet widely adopted for user applications

## 2. Security Best Practices for Local Password Storage

### 2.1 Core Principles
- Never store passwords in plaintext
- Use memory-safe languages (Rust, Go) or secure practices in others
- Implement zero-knowledge architecture where possible
- Follow principle of least privilege

### 2.2 File Protection
```bash
# Recommended file permissions
chmod 600 ~/.password-manager/
chmod 700 ~/.password-manager/
# Or use ACLs for finer control
setfacl -m u:$USER:rwx ~/.password-manager/
```

### 2.3 Secure Memory Handling
- Use `mlock()` to prevent swapping
- Zero memory after use (explicit_bzero)
- Consider ASLR and stack protection
- Avoid memory dumps (coredump configuration)

## 3. Encryption Methods for Local Password Managers

### 3.1 Symmetric Encryption
- **AES-256-GCM**: Gold standard
  - Authenticated encryption
  - Hardware acceleration (AES-NI)
  - Widely supported
- **ChaCha20-Poly1305**: Alternative
  - Better performance without AES-NI
  - Resistant to timing attacks
  - No special hardware requirements

### 3.2 Key Derivation
- **Argon2id**: Winner of PHC
  - Memory-hard function
  - Configurable time/memory parameters
  - Resistant to GPU attacks
  - Recommended: 19 MiB memory, 2 passes, 1-4 threads
- **scrypt**: Established alternative
- **PBKDF2**: Fallback for compatibility

### 3.3 Encryption Structure
```
[Header: Version/Algorithm][Salt][IV][Encrypted Data][Auth Tag]
```

## 4. Authentication Mechanisms

### 4.1 System Authentication Integration
- **PAM (Pluggable Authentication Modules)**
  - `/etc/pam.d/` configuration
  - Can leverage existing auth mechanisms
  - Supports two-factor, biometrics

- **Polkit**: PolicyKit for privilege escalation
  - Fine-grained permission control
  - GUI integration

### 4.2 Biometric Authentication
- **fprintd**: Fingerprint authentication daemon
  - libfprint library integration
  - PAM module available
  - Device-specific support

- **howdy**: Face recognition
  - Uses infrared camera
  - PAM integration
  - Windows Hello alternative

### 4.3 Hardware Security Keys
- **U2F/FIDO2**: Standard support
  - libu2f-host library
  - WebAuthn API through browsers
  - Native apps via libfido2

## 5. Comparison with Existing Solutions

### 5.1 Google Authenticator
- TOTP-based 2FA only
- Not a password manager
- Limited to 2FA codes
- No cross-device sync

### 5.2 KeePassXC
- Local-first approach
- Uses AES-256 with key derivation
- Auto-type functionality
- Browser integration
- Open source (GPL)
- **Strengths**: Offline capable, proven encryption
- **Weaknesses**: Desktop-only, no cloud sync

### 5.3 Bitwarden
- Client-server architecture
- End-to-end encryption
- Cross-platform support
- Open source (AGPL)
- **Strengths**: Cloud sync, mobile apps
- **Weaknesses**: Requires server infrastructure

## 6. Linux GUI Framework Options for Security Applications

### 6.1 Native Options
- **GTK4** (C/Vala/Python)
  - Mature, widely used
  - libsecret integration
  - Good memory safety
  - GStreamer for multimedia

- **Qt6** (C++/Python)
  - Cross-platform
  - QKeychain for keyring access
  - Commercial-friendly licensing

### 6.2 Web Technologies
- **Electron** (JavaScript/TypeScript)
  - Rapid development
  - Cross-platform
  - NodeCrypto for encryption
  - **Concerns**: Larger attack surface, memory usage

- **Tauri** (Rust/JavaScript)
  - Rust-based backend
  - Web frontend
  - Smaller footprint
  - Memory-safe backend

### 6.3 Security-Specific Libraries
- **libsecret**: Secret Service API
- **GPGME**: GPG integration
- **libsodium**: Modern crypto library
- **OpenSSL**: Established crypto (use carefully)

## Technical Recommendations

### Architecture
1. Use system keyring for master password storage
2. Implement Argon2id for key derivation
3. Use AES-256-GCM for data encryption
4. Separate authentication from encryption
5. Implement secure auto-lock with system idle detection

### Security Features
1. Memory protection (mlock, zeroing)
2. Clipboard timeout and clearing
3. Database integrity checking
4. Import/export with encryption
5. Audit logging for sensitive operations

### Implementation Stack Recommendation
- **Language**: Rust or Python with memory-safe extensions
- **GUI**: GTK4 or Tauri (Rust + Web)
- **Crypto**: libsodium or cryptographic Rust crates
- **Storage**: SQLite with SQLCipher extension
- **Integration**: libsecret for system keyring

## Security Checklist
- [ ] Zero-knowledge architecture
- [ ] Memory protection implementation
- [ ] Proper file permissions
- [ ] Encrypted database backup
- [ ] Secure key derivation
- [ ] Authentication timeout
- [ ] Audit trail
- [ ] Penetration testing
- [ ] Security audit of dependencies
- [ ] Regular security updates

## Unresolved Questions
1. Optimal balance between security and usability for Linux desktop integration
2. Best approach for cloud synchronization while maintaining security
3. Standardization of password exchange format across Linux password managers
4. Future-proofing against quantum computing threats
5. Optimal hardware key integration methods

## Conclusion
Building a secure Linux password manager requires leveraging existing system security infrastructure while implementing proven cryptographic practices. Focus on system integration, memory safety, and user experience while maintaining strong encryption standards.