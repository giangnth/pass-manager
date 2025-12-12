#pragma once

#include <string>
#include <vector>
#include <sodium.h>
#include <stdexcept>
#include <cstring>
#include <QDebug>

namespace Core::Crypto {

class SecureString {
public:
    SecureString();
    explicit SecureString(const char* str);
    explicit SecureString(const std::string& str);
    explicit SecureString(const char* str, size_t length);
    
    // Rule of 5
    ~SecureString();
    SecureString(const SecureString& other) = delete; // No implicit copy
    SecureString& operator=(const SecureString& other) = delete;
    SecureString(SecureString&& other) noexcept;
    SecureString& operator=(SecureString&& other) noexcept;

    // Explicit copy if really needed
    SecureString clone() const;

    const char* data() const;
    size_t size() const;
    bool empty() const;
    void clear();

    // Comparison for testing
    bool operator==(const SecureString& other) const;
    bool operator==(const char* other) const;
    
    // Conversion helpers (Use with caution)
    std::string toStdString() const;

    static void init() {
        if (sodium_init() < 0) {
            throw std::runtime_error("libsodium initialization failed");
        }
    }

private:
    char* m_data = nullptr;
    size_t m_size = 0;

    void allocate(size_t size);
    void deallocate();
};

} // namespace Core::Crypto
