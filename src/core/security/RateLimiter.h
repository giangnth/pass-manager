#ifndef RATELIMITER_H
#define RATELIMITER_H

#include <QString>
#include <QDateTime>
#include <QMap>
#include <QMutex>

namespace Core::Security {

class RateLimiter {
public:
    static RateLimiter& instance();

    // Returns true if action is allowed, false if blocked
    bool isBlocked(const QString& actionId) const;

    // Returns seconds remaining until block lifts. 0 if not blocked.
    qint64 secondsRemaining(const QString& actionId) const;

    // Record a failed attempt. Increases backoff duration.
    void recordFailure(const QString& actionId);

    // Reset attempts on success
    void reset(const QString& actionId);

private:
    RateLimiter() = default;
    
    struct State {
        int failures = 0;
        QDateTime blockUntil;
    };

    mutable QMutex m_mutex;
    QMap<QString, State> m_states;
};

} // namespace Core::Security

#endif // RATELIMITER_H
