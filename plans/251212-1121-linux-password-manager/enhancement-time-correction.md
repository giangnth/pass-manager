# Enhancement: TOTP Time Correction

**Status**: Deferred (Post-Phase 4)
**Priority**: Medium
**Problem**: TOTP codes depend on the device's system clock. If the user's clock is skewed (e.g., manual time setting, dead CMOS battery), the generated codes will be invalid.

## Proposed Solution
Implement a "Time Correction" mechanism that calculates the offset between the local device time and a reliable NTP server (or Google's server during Sync) without modifying the system clock.

## Technical Approach
1.  **NTP Client**:
    - Query `pool.ntp.org` or Google Date header.
    - Calculate `offset = NetworkTime - SystemTime`.
2.  **TOTP Adjustment**:
    - When generating token: `timestamp = currentSystemTime() + offset`.
3.  **UI Feedback**:
    - Show warning icon if skew is > 10 seconds.
    - "Sync Time" button in settings to recalculate offset.

## Future Implementation Steps
- [ ] Add `TimeService` class.
- [ ] Add network request to check time.
- [ ] Persist `time_offset_ms` in settings.
- [ ] Update `TOTPGenerator` to use `TimeService::now()`.
