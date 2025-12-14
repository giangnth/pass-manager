#include "RateLimiter.h"
#include <cmath>

namespace Core::Security {

RateLimiter& RateLimiter::instance() {
    static RateLimiter instance;
    return instance;
}

bool RateLimiter::isBlocked(const QString& actionId) const {
    return secondsRemaining(actionId) > 0;
}

qint64 RateLimiter::secondsRemaining(const QString& actionId) const {
    QMutexLocker locker(&m_mutex);
    if (!m_states.contains(actionId)) {
        return 0;
    }

    const auto& state = m_states[actionId];
    if (state.blockUntil.isValid() && state.blockUntil > QDateTime::currentDateTime()) {
        return QDateTime::currentDateTime().secsTo(state.blockUntil);
    }
    return 0;
}

void RateLimiter::recordFailure(const QString& actionId) {
    QMutexLocker locker(&m_mutex);
    State& state = m_states[actionId]; // Creates if not exists
    state.failures++;

    // Exponential backoff: 2^(failures-1). 
    // 1st fail: 0s (warn)
    // 2nd fail: 0s (warn)
    // 3rd fail: 2s
    // 4th fail: 4s
    // 5th fail: 8s
    // Cap at some reasonable max (e.g., 60s or 5 mins)
    
    // Let's be aggressive for security:
    // Fail 1-3: Free
    // Fail 4: 2s
    // Fail 5: 4s
    // ...
    
    if (state.failures >= 3) {
        int power = state.failures - 3; 
        // 2^0 = 1, 2^1=2, etc.
        int delay = std::pow(2, power); 
        if (delay > 300) delay = 300; // Cap at 5 mins

        state.blockUntil = QDateTime::currentDateTime().addSecs(delay);
    }
}

void RateLimiter::reset(const QString& actionId) {
    QMutexLocker locker(&m_mutex);
    m_states.remove(actionId);
}

} // namespace Core::Security
