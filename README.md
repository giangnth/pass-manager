# PassManager

**PassManager** is a secure, modern, and open-source password manager designed specifically for the Linux desktop. It combines strong local encryption with convenient cloud synchronization, giving you control over your data without sacrificing usability.

![PassManager UI](packaging/passmanager.svg)

## 🔒 Key Features

*   **Zero-Knowledge Architecture**: Your data is encrypted locally using **AES-256-GCM** and **SQLCipher** before it ever leaves your device. We cannot see your passwords.
*   **Strong Encryption**: Master passwords are hashed using **Argon2id** (via libsodium), the gold standard for password hashing.
*   **Cloud Synchronization**: Optional seamless sync with **Google Drive**. Your encrypted database is synced, keeping your passwords available across devices while remaining secure.
*   **TOTP Authenticator**: Built-in 2FA code generator (Time-based One-Time Password) compatible with Google Authenticator.
*   **Native Linux Experience**: Fast, responsive Qt6 interface with dark mode support, system tray integration, and clipboard security (auto-clear).
*   **Secure Memory**: Uses `libsodium`'s secure memory guards to prevent sensitive data from being swapped to disk.
*   **Import/Export**: Easily migrate from other tools using CSV import/export.

## 🚀 Installation

### Option 1: AppImage (Recommended)
The AppImage works on most Linux distributions (Ubuntu, Fedora, Arch, openSUSE, etc.).

1.  Download the latest Release from the [Releases Page](#).
2.  Make it executable:
    ```bash
    chmod +x PassManager-*-x86_64.AppImage
    ```
3.  Run it:
    ```bash
    ./PassManager-*-x86_64.AppImage
    ```

### Option 2: Flatpak
*Coming soon to Flathub!*

### Option 3: Build from Source

**Prerequisites**:
*   CMake >= 3.20
*   Qt6 (Core, Gui, Widgets, Sql, Network, Concurrent)
*   libsodium-dev
*   libsqlcipher-dev
*   libsecret-1-dev
*   libqrencode-dev
*   libzbar-dev

**Build Instructions**:
```bash
# Clone the repository
git clone https://github.com/your-repo/passmanager.git
cd passmanager

# Build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# Install (Optional)
sudo cmake --build build --target install
```

## 📖 Usage

### First Run
1.  Launch **PassManager**.
2.  You will be prompted to create a **Master Password**. Choose a strong, memorable password. This key encrypts your entire vault. **Do not lose it**; there is no way to recover your data without it.

### Adding Entries
1.  Click the **+ (Add)** button.
2.  Enter the Title, Username, Password, and URL.
3.  (Optional) Add notes or assign a category.
4.  Click **Save**.

### Setting up Sync
1.  Go to **Settings > Sync**.
2.  Click **Connect Google Drive**.
3.  Authenticate in your browser. PassManager will create a distinct folder in your Drive for its encrypted database.

### Using TOTP
1.  Edit an entry.
2.  Enter the Secret Key provided by the service (or scan a QR code if webcam available).
3.  The main view will now show a rotating 6-digit code for 2FA.

## 🛡️ Security Technicals

*   **Database**: SQLite encrypted with SQLCipher (AES-256-CBC page encryption).
*   **Key Derivation**: Argon2id (OpsLimit: 3, MemLimit: 64MB).
*   **Field Encryption**: Individual secrets (passwords, TOTP keys) are additionally encrypted with `crypto_secretbox_easy` (XSalsa20-Poly1305).
*   **Memory Protection**: Sensitive strings use `sodium_malloc` (guarded pages, no swap) and are zeroed out immediately upon destruction.

## 🤝 Contributing

Contributions are welcome! Please check the `CONTRIBUTING.md` file for guidelines.

## 📄 License

This project is licensed under the **GPL-3.0 License**. See the `LICENSE` file for details.
