#include <gtest/gtest.h>
#include "core/security/RateLimiter.h"
#include "core/security/PasswordStrengthAnalyzer.h"
#include <thread>

using namespace Core::Security;

class SecurityTests : public ::testing::Test {
protected:
    void SetUp() override {
        // Reset singleton for testing (not thread safe in general, but ok for sequential tests)
        RateLimiter::instance().reset("test_action");
    }
};

TEST_F(SecurityTests, RateLimiterBackoff) {
    auto& limiter = RateLimiter::instance();
    QString action = "test_action";

    // 1st failure: No block
    limiter.recordFailure(action);
    EXPECT_FALSE(limiter.isBlocked(action));
    EXPECT_EQ(limiter.secondsRemaining(action), 0);

    // 2nd failure: No block
    limiter.recordFailure(action);
    EXPECT_FALSE(limiter.isBlocked(action));

    // 3rd failure: Blocked for 2^0 = 1 sec (Wait.. logic says failures >= 3 means power=0 -> 1s)
    // Correct logic in code: if failures >= 3: delay = pow(2, failures-3). 
    // 3rd fail: pow(2, 0) = 1s.
    limiter.recordFailure(action);
    EXPECT_TRUE(limiter.isBlocked(action));
    EXPECT_GT(limiter.secondsRemaining(action), 0);
    
    // Wait for block to expire
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    EXPECT_FALSE(limiter.isBlocked(action));
    
    // 4th failure: Blocked for 2^(4-3) = 2s
    limiter.recordFailure(action);
    EXPECT_TRUE(limiter.isBlocked(action));
    EXPECT_GT(limiter.secondsRemaining(action), 1);
}

TEST_F(SecurityTests, PasswordEntropy) {
    // Very Weak
    auto result = PasswordStrengthAnalyzer::analyze("12345");
    EXPECT_EQ(result.score, PasswordStrengthAnalyzer::VeryWeak);
    EXPECT_LT(result.entropybits, 28);

    // Stronger (Lower + Upper + Digit)
    // "Password123" -> length 11, pool 26+26+10 = 62.
    // Entropy = 11 * log2(62) = 11 * 5.95 = 65.5 bits -> Strong (checking logic: Strong >= 60)
    result = PasswordStrengthAnalyzer::analyze("Password123");
    EXPECT_GE(result.score, PasswordStrengthAnalyzer::Strong);
    EXPECT_GT(result.entropybits, 60);

    // Complex
    // "C0rrect-H0rse-B4ttery-St4ple"
    result = PasswordStrengthAnalyzer::analyze("C0rrect-H0rse-B4ttery-St4ple");
    EXPECT_EQ(result.score, PasswordStrengthAnalyzer::VeryStrong);
    EXPECT_GT(result.entropybits, 100);
}
