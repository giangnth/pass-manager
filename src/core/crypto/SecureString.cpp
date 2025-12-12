#include "SecureString.h"

namespace Core::Crypto {

SecureString::SecureString() : m_data(nullptr), m_size(0) {}

SecureString::SecureString(const char* str) {
    if (str) {
        size_t len = std::strlen(str);
        allocate(len);
        std::memcpy(m_data, str, len);
    }
}

SecureString::SecureString(const std::string& str) {
    allocate(str.length());
    std::memcpy(m_data, str.data(), str.length());
}

SecureString::SecureString(const char* str, size_t length) {
    if (str && length > 0) {
        allocate(length);
        std::memcpy(m_data, str, length);
    }
}

SecureString::~SecureString() {
    deallocate();
}

SecureString::SecureString(SecureString&& other) noexcept 
    : m_data(other.m_data), m_size(other.m_size) 
{
    other.m_data = nullptr;
    other.m_size = 0;
}

SecureString& SecureString::operator=(SecureString&& other) noexcept {
    if (this != &other) {
        deallocate();
        m_data = other.m_data;
        m_size = other.m_size;
        other.m_data = nullptr;
        other.m_size = 0;
    }
    return *this;
}

SecureString SecureString::clone() const {
    SecureString copy;
    if (m_size > 0) {
        copy.allocate(m_size);
        std::memcpy(copy.m_data, m_data, m_size);
    }
    return copy;
}

const char* SecureString::data() const {
    return m_data ? m_data : "";
}

size_t SecureString::size() const {
    return m_size;
}

bool SecureString::empty() const {
    return m_size == 0;
}

void SecureString::clear() {
    deallocate();
}

void SecureString::allocate(size_t size) {
    if (size == 0) return;
    
    // sodium_malloc allocates memory on a page boundary, 
    // puts guard pages before and after the region, 
    // and makes the page non-swappable (mlock)
    m_data = static_cast<char*>(sodium_malloc(size + 1)); // +1 for null terminator safety
    if (!m_data) {
        throw std::bad_alloc();
    }
    
    m_size = size;
    sodium_memzero(m_data, m_size + 1);
}

void SecureString::deallocate() {
    if (m_data) {
        // sodium_free automatically zeroes the memory before freeing
        // and unlocks it
        sodium_free(m_data);
        m_data = nullptr;
    }
    m_size = 0;
}

bool SecureString::operator==(const SecureString& other) const {
    if (m_size != other.m_size) return false;
    if (m_size == 0) return true;
    // Constant time comparison
    return sodium_memcmp(m_data, other.m_data, m_size) == 0;
}

bool SecureString::operator==(const char* other) const {
    if (!other) return m_size == 0;
    size_t otherLen = std::strlen(other);
    if (m_size != otherLen) return false;
    // Note: This is NOT constant time, but usually checking against literal isn't the sensitive part
    // For 100% security, 'other' should be SecureString too
    return sodium_memcmp(m_data, other, m_size) == 0;
}

std::string SecureString::toStdString() const {
    if (!m_data) return std::string();
    return std::string(m_data, m_size);
}

} // namespace Core::Crypto
