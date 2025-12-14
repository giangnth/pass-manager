#include <gtest/gtest.h>
#include "core/models/PasswordEntry.h"
#include "core/models/SecureNote.h"
#include "core/models/CreditCard.h"
#include "core/crypto/SecureString.h"
#include <QDateTime>

using namespace Core::Models;

class ModelValidationTests : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(ModelValidationTests, PasswordEntryValidation) {
    PasswordEntry entry;
    
    // Default state
    EXPECT_FALSE(entry.uuid().isEmpty()); // UUID generated in constructor
    EXPECT_EQ(entry.categoryId(), 0);
    EXPECT_FALSE(entry.isDeleted());

    // Setters/Getters
    entry.setTitle("Test Title");
    EXPECT_EQ(entry.title(), "Test Title");
    
    entry.setUsername("user@example.com");
    EXPECT_EQ(entry.username(), "user@example.com");

    entry.setUrl("https://example.com");
    EXPECT_EQ(entry.url(), "https://example.com");
    
    // SecureString handling
    Core::Crypto::SecureString pass("secure123");
    entry.setPassword(pass);
    EXPECT_EQ(entry.password().toStdString(), "secure123");
}

TEST_F(ModelValidationTests, CreditCardValidation) {
    CreditCard card;
    
    // Test Expiry Validation logic if it exists, or just getters setters
    card.setExpiryMonth(13); // Invalid
    // Assuming we might want to add validation logic in the model itself later
    // For now, just checking data holding capability
    EXPECT_EQ(card.expiryMonth(), 13);
    
    card.setExpiryYear(2025);
    EXPECT_EQ(card.expiryYear(), 2025);
    
    Core::Crypto::SecureString num("1234567890123456");
    card.setCardNumber(num);
    EXPECT_EQ(card.cardNumber().toStdString(), "1234567890123456");
}

TEST_F(ModelValidationTests, SecureNoteValidation) {
    SecureNote note;
    
    note.setTitle("My Note");
    EXPECT_EQ(note.title(), "My Note");
    
    Core::Crypto::SecureString content("Secret Content\nLine 2");
    note.setContent(content);
    EXPECT_EQ(note.content().toStdString(), "Secret Content\nLine 2");
}
