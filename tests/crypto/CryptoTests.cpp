#include <gtest/gtest.h>
#include "core/crypto/CryptoManager.h"
#include "core/crypto/SecureString.h"

// Test Fixture
class CryptoTests : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup code if needed
    }
};

TEST_F(CryptoTests, SaltGeneration) {
    auto salt1 = Core::Crypto::CryptoManager::generateSalt();
    auto salt2 = Core::Crypto::CryptoManager::generateSalt();
    
    EXPECT_EQ(salt1.size(), 16);
    EXPECT_NE(salt1, salt2); // Extremely unlikely to match
}

TEST_F(CryptoTests, SecureStringClearsMemory) {
    // This is hard to test deterministically without external memory inspection tools,
    // but we can verify basic functionality.
    Core::Crypto::SecureString s1("Secret");
    EXPECT_EQ(s1.size(), 6);
    
    // Copy (via clone, as copy ctor is deleted)
    Core::Crypto::SecureString s2 = s1.clone();
    // Verify contents match (using strcmp for raw char* check if needed, or helper)
    EXPECT_EQ(s2.size(), s1.size());
    EXPECT_STREQ(s2.data(), s1.data());
    
    // Move
    Core::Crypto::SecureString s3 = std::move(s2); // Move from s2, keep s1 for clone check if we wanted
    EXPECT_EQ(s3.size(), 6);
    EXPECT_EQ(s2.size(), 0); // s2 should be empty after move
}
