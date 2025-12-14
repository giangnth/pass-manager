# Phase 6: Polish & User Experience
**Duration**: Weeks 11-12
**Objective**: Refine UI/UX and add quality-of-life features

## Tasks Breakdown

### Week 11: Theme System & Visual Polish

#### Day 1-2: Theme Implementation
- [ ] Create theme manager with dark/light modes
- [ ] Implement system theme detection
- [ ] Add custom theme support
- [ ] Create theme switching animation
- [ ] Ensure accessibility compliance (WCAG 2.1)

**Theme Manager**:
```cpp
class ThemeManager {
public:
    enum class Theme {
        Light,
        Dark,
        System,
        Custom
    };

    void setTheme(Theme theme);
    void setCustomTheme(const QString& themePath);
    Theme currentTheme() const;
    QColor getColor(const QString& key) const;
    QString getStyleSheet() const;

    // Color palette
    struct Palette {
        QColor primary;
        QColor secondary;
        QColor background;
        QColor surface;
        QColor text;
        QColor textSecondary;
        QColor accent;
        QColor error;
        QColor warning;
        QColor success;
    };

    Palette getPalette() const;

private:
    void loadTheme(const QString& themePath);
    void applyTheme();
};
```

#### Day 3-4: UI Animation & Transitions
- [ ] Implement smooth transitions
- [ ] Add loading animations
- [ ] Create slide-in effects for dialogs
- [ ] Add hover states and micro-interactions
- [ ] Implement progress indicators

**Animation Controller**:
```cpp
class AnimationController {
public:
    void fadeIn(QWidget* widget, int duration = 300);
    void slideIn(QWidget* widget, Direction direction, int duration = 250);
    void animateButton(QPushButton* button, AnimationType type);
    void setTransition(QWidget* widget, const QString& property);

    // Predefined animations
    static void showSuccess(QWidget* parent, const QString& message);
    static void showError(QWidget* parent, const QString& message);
    static void showNotification(QWidget* parent, const QString& message, int timeout = 3000);
};
```

#### Day 5: Icons & Visual Assets
- [ ] Design consistent icon set
- [ ] Add SVG icon support with theme colors
- [ ] Create application logo and branding
- [ ] Implement icon library management
- [ ] Add custom icon pack support

### Week 12: User Experience Enhancements

#### Day 1-2: Keyboard Shortcuts & Accessibility
- [ ] Implement comprehensive keyboard shortcuts
- [ ] Create shortcut editor dialog
- [ ] Add full keyboard navigation
- [ ] Implement screen reader support
- [ ] Create high contrast mode

**Keyboard Shortcuts**:
```cpp
class ShortcutManager {
public:
    struct Shortcut {
        QString action;
        QKeySequence defaultKey;
        QKeySequence currentKey;
        QString description;
    };

    void registerShortcut(const QString& action, const QKeySequence& key);
    void setShortcut(const QString& action, const QKeySequence& key);
    QKeySequence getShortcut(const QString& action) const;
    void showShortcutDialog();
    QList<Shortcut> getAllShortcuts() const;

    // Default shortcuts
    void setupDefaultShortcuts();
};
```

#### Day 3-4: System Integration
- [ ] Implement system tray icon
- [ ] Add global hotkeys
- [ ] Create desktop entry file
- [ ] Add file association handling
- [ ] Implement D-Bus integration

**System Tray Integration**:
```cpp
class SystemTrayManager : public QObject {
    Q_OBJECT
public:
    SystemTrayManager(QObject* parent = nullptr);

    void show();
    void hide();
    void updateIcon(bool locked);
    void updateMenu();
    void showNotification(const QString& title, const QString& message);

signals:
    void showRequested();
    void lockRequested();
    void quitRequested();

private:
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_contextMenu;
    QAction* m_lockAction;
    QAction* m_showAction;
    QAction* m_quitAction;
};
```

#### Day 5: Notifications & Reminders
- [ ] Create notification system
- [ ] Add password expiration reminders
- [ ] Implement breach alerts
- [ ] Create backup reminders
- [ ] Add usage statistics

**Notification Manager**:
```cpp
class NotificationManager {
public:
    struct Notification {
        QString title;
        QString message;
        QString type; // "info", "warning", "error", "success"
        QDateTime timestamp;
        bool persistent = false;
        QString action;
    };

    void showNotification(const Notification& notification);
    void scheduleNotification(const Notification& notification, const QDateTime& when);
    void dismissNotification(int notificationId);
    QList<Notification> getActiveNotifications() const;

    // Reminders
    void enablePasswordExpirationReminder(int daysBefore);
    void enableBackupReminder(int daysInterval);
    void enableBreachAlertCheck(int daysInterval);
};
```

### Security & Accessibilty Mitigations (Refined)

1.  **Compositor Leak Prevention**: 
    - `AnimationController` will explicitly skip any opacity/transform animations on `SecureLineEdit` or widgets containing sensitive data.
    - Use `Qt::WA_OpaquePaintEvent` on sensitive containers to hint the compositor.

2.  **Accessibility Compliance**:
    - **Double Coding**: Never rely on color alone. Security strength will show Icon + Text + Color.
    - **High Contrast**: Ensure `Dark Mode` meets 7:1 contrast ratio for text.

3.  **Latency Optimization**:
    - **Zero-Copy Startup**: Default themes (Light/Dark) must be compiled into binary (`.qrc`).
    - **Lazy Loading**: Only load `LoginDialog` styles initially; load main window styles after auth.

4.  **Shortcut Safety**:
    - Default Lock shortcut: `Ctrl+Shift+L` (Avoids OS collision).
    - Shortcuts must be configurable via `settings.json`.

## Theme System Design

### CSS Structure
```css
/* Light theme variables */
:root {
    --primary-color: #1976d2;
    --secondary-color: #424242;
    --background-color: #ffffff;
    --surface-color: #f5f5f5;
    --text-color: #212121;
    --text-secondary-color: #757575;
    --border-radius: 8px;
    --shadow: 0 2px 4px rgba(0,0,0,0.1);
}

/* Dark theme variables */
[data-theme="dark"] {
    --primary-color: #90caf9;
    --secondary-color: #b0bec5;
    --background-color: #121212;
    --surface-color: #1e1e1e;
    --text-color: #ffffff;
    --text-secondary-color: #b0bec5;
    --shadow: 0 2px 4px rgba(0,0,0,0.3);
}
```

### Theme Components
- Color palettes for light/dark modes
- Typography scale
- Spacing system
- Component styles
- Animation durations

## Keyboard Shortcuts Map

| Category | Action | Shortcut | Description |
|----------|--------|----------|-------------|
| File | New Database | Ctrl+N | Create new password database |
| File | Open Database | Ctrl+O | Open existing database |
| File | Lock | Ctrl+L | Lock the application |
| Edit | Add Entry | Ctrl+N | Add new password entry |
| Edit | Add TOTP | Ctrl+T | Add new TOTP entry |
| Edit | Add Note | Ctrl+Shift+N | Add new secure note |
| Edit | Search | Ctrl+F | Focus search bar |
| Edit | Copy Password | Ctrl+C | Copy selected password |
| Edit | Copy Username | Ctrl+Shift+C | Copy selected username |
| View | Toggle Dark Mode | Ctrl+Shift+D | Switch theme |
| View | Show All | Ctrl+0 | Show all entries |
| View | Show Favorites | Ctrl+1 | Show favorite entries |
| Tools | Generate Password | Ctrl+G | Open password generator |
| Tools | Security Audit | Ctrl+Shift+S | Run security check |

## UI/UX Improvements

### Visual Hierarchy
1. **Primary Actions**: Prominent buttons with accent colors
2. **Secondary Actions**: Subtle styling with borders
3. **Information**: Muted colors and smaller fonts
4. **Navigation**: Clear separators and grouping

### Micro-interactions
- Button hover effects with subtle shadows
- Ripple effect on button clicks
- Smooth list item selection
- Progress indicators for operations
- Success/error animations

### Responsive Design
- Minimum window size: 800x600
- Adaptive layouts for different sizes
- Scaling support for HiDPI displays
- Touch-friendly controls on tablets

## Accessibility Features

### Visual Accessibility
- High contrast mode
- Adjustable font sizes
- Color blind friendly palettes
- Focus indicators

### Keyboard Accessibility
- Tab order follows logical flow
- All features accessible via keyboard
- Mnemonics for common actions
- Skip navigation links

### Screen Reader Support
- ARIA labels for all controls
- Live regions for notifications
- Descriptive text for icons
- Form validation announcements

## Performance Optimizations

### UI Performance
1. **Lazy Loading**:
   - Load entry details on demand
   - Virtual scrolling for large lists
   - Defer non-critical UI elements

2. **Caching**:
   - Cache rendered icons
   - Preload theme resources
   - Keep decrypted data in memory with TTL

3. **Animation Optimization**:
   - Use GPU acceleration
   - Reduce repaints
   - Debounce rapid actions

## Testing Strategy

### UI Testing
- Automated UI tests with Qt Test
- Visual regression tests
- Accessibility testing (axe-core)
- Cross-platform consistency checks

### UX Testing
- User journey testing
- A/B testing for features
- Performance perception testing
- Learnability assessments

## Deliverables

1. Complete theme system with dark/light modes
2. Comprehensive keyboard shortcuts
3. System tray integration
4. Notification and reminder system
5. Accessibility compliance
6. Visual polish and animations

## Acceptance Criteria

- [ ] Theme switching applies immediately without restart
- [ ] All features accessible via keyboard
- [ ] System tray provides quick actions
- [ ] Notifications are timely and informative
- [ ] UI passes accessibility tests
- [ ] Application feels responsive and polished

## Risks & Mitigations

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Theme inconsistencies | Medium | Medium | Design system, thorough review |
| Performance impact from animations | Low | Medium | GPU acceleration, user settings |
| Accessibility non-compliance | Low | High | Automated testing, manual audit |
| System integration issues | Medium | Medium | Test across distributions |

## Next Phase Preparation

- [ ] Prepare test automation infrastructure
- [ ] Design security audit checklist
- [ ] Plan user beta testing program
- [ ] Prepare deployment pipeline