#include "MainWindow.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTimer>
#include <QApplication>

#include "../dialogs/SetupDialog.h"
#include "../dialogs/LoginDialog.h"

#include "../dialogs/AddEntryDialog.h"
#include "../../core/services/PasswordService.h"
#include "../../core/crypto/SecureString.h"
#include "../../core/models/PasswordEntry.h"
#include "../../core/sync/SyncManager.h"
#include "../dialogs/RecoveryDialog.h"
#include "../dialogs/AboutDialog.h"
#include <QMenu>
#include <QFileDialog>
#include <QMessageBox>
#include "../../core/services/ImportExportManager.h"
#include "../../utils/ShortcutManager.h"
#include "../../utils/AnimationController.h"
#include "../../utils/SystemTrayManager.h"
#include "../../utils/NotificationManager.h"
#include <QAction>



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // DB Path
    QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/passmanager.db";
    
    auto& service = Core::Services::PasswordService::instance();
    bool authenticated = false;

    if (!service.isConfigured()) {
        // Show Setup
        auto pass = UI::Dialogs::SetupDialog::showSetup(this);
        if (pass) {
            // First time unlock/create
            QDir().mkpath(QFileInfo(dbPath).path()); // Ensure dir
            if (service.unlockDatabase(dbPath, *pass)) {
                authenticated = true;
            }
        }
    } else {
        // Show Login
        auto pass = UI::Dialogs::LoginDialog::showLogin(dbPath, this);
        if (pass) {
            if (service.unlockDatabase(dbPath, *pass)) {
                authenticated = true;
            }
        }
    }
    
    if (!authenticated) {
        // Close app if cancelled or failed
        QTimer::singleShot(0, qApp, &QApplication::quit);
        return;
    }

    setupUi();

    // Listen for Auto-Lock
    connect(&Core::Services::PasswordService::instance(), &Core::Services::PasswordService::databaseLocked,
            this, [this, dbPath]() {
                this->hide();
                auto pass = UI::Dialogs::LoginDialog::showLogin(dbPath, nullptr); 
                if (pass) {
                    if (Core::Services::PasswordService::instance().unlockDatabase(dbPath, *pass)) {
                        this->show();
                        this->refreshList(); 
                        return;
                    }
                }
                QApplication::quit();
            });

    refreshList();
    
    // Setup System Tray
    m_trayManager = new Utils::SystemTrayManager(this);
    m_trayManager->show();
    
    connect(m_trayManager, &Utils::SystemTrayManager::showWindowRequested, this, [this]() {
        this->show();
        this->raise();
        this->activateWindow();
    });
    
    connect(m_trayManager, &Utils::SystemTrayManager::lockRequested, &Core::Services::PasswordService::instance(), &Core::Services::PasswordService::lockDatabase);
    
    connect(m_trayManager, &Utils::SystemTrayManager::quitRequested, qApp, &QApplication::quit);
    
    // Setup Notifications
    connect(&Utils::NotificationManager::instance(), &Utils::NotificationManager::notificationRequested,
            this, [this](const QString& title, const QString& msg, Utils::NotificationManager::Type type) {
                QSystemTrayIcon::MessageIcon icon = QSystemTrayIcon::Information;
                if (type == Utils::NotificationManager::Type::Warning) icon = QSystemTrayIcon::Warning;
                if (type == Utils::NotificationManager::Type::Error) icon = QSystemTrayIcon::Critical;
                
                m_trayManager->showMessage(title, msg, icon);
            });
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    setWindowTitle("PassManager");
    resize(1200, 800);

    // Main layout container
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Pane 1: Sidebar
    QWidget *sidebar = new QWidget(this);
    sidebar->setFixedWidth(250);
    // sidebar->setStyleSheet("background-color: #1E1E1E; color: white;"); // Themes handle this
    
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    QLabel *logoLabel = new QLabel("PassManager", sidebar);
    // logoLabel->setStyleSheet("font-weight: bold; font-size: 18px; padding: 10px;");
    sidebarLayout->addWidget(logoLabel);
    
    QListWidget *navMenu = new QListWidget(sidebar);
    navMenu->addItem("All Items");
    navMenu->addItem("Favorites");
    navMenu->addItem("Trash");
    // navMenu->setStyleSheet("border: none; background: transparent;");
    sidebarLayout->addWidget(navMenu);
    
    sidebarLayout->addStretch();
    
    QLabel *syncStatus = new QLabel("Synced with Google Drive", sidebar);
    // syncStatus->setStyleSheet("color: #00E5FF; padding: 10px;");
    
    // Sync UI Area
    QWidget *syncContainer = new QWidget(sidebar);
    QVBoxLayout *syncLayout = new QVBoxLayout(syncContainer);
    
    m_syncBtn = new QPushButton("Sync Now", syncContainer);
    // m_syncBtn->setStyleSheet("background-color: #2962FF; color: white; padding: 5px;");
    connect(m_syncBtn, &QPushButton::clicked, this, &MainWindow::onSyncClicked);
    
    m_syncStatusLabel = new QLabel("Ready", syncContainer);
    // m_syncStatusLabel->setStyleSheet("color: #888; font-size: 10px;");
    
    m_syncProgressBar = new QProgressBar(syncContainer);
    m_syncProgressBar->setTextVisible(false);
    m_syncProgressBar->setFixedHeight(5);
    m_syncProgressBar->hide();
    
    syncLayout->addWidget(m_syncBtn);
    syncLayout->addWidget(m_syncStatusLabel);
    syncLayout->addWidget(m_syncProgressBar);
    
    // Recovery Button
    QPushButton *recoveryBtn = new QPushButton("Recovery", syncContainer);
    // recoveryBtn->setStyleSheet("background-color: #388E3C; color: white; padding: 5px; margin-top: 5px;");
    connect(recoveryBtn, &QPushButton::clicked, this, [this]() {
        UI::Dialogs::RecoveryDialog dialog(this);
        dialog.exec();
    });
    syncLayout->addWidget(recoveryBtn);

    // About Button
    QPushButton *aboutBtn = new QPushButton("About", syncContainer);
    // aboutBtn->setStyleSheet("background-color: #555; color: white; padding: 5px; margin-top: 5px;");
    connect(aboutBtn, &QPushButton::clicked, this, [this]() {
        UI::Dialogs::AboutDialog dialog(this);
        dialog.exec();
    });
    syncLayout->addWidget(aboutBtn);

    // Export Button
    QPushButton *exportBtn = new QPushButton("Export CSV", syncContainer);
    // exportBtn->setStyleSheet("background-color: #555; color: white; padding: 5px; margin-top: 5px;");
    connect(exportBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getSaveFileName(this, "Export CSV", "", "CSV Files (*.csv)");
        if (!path.isEmpty()) {
            auto entries = Core::Services::PasswordService::instance().getAllEntries();
            std::vector<Core::Models::PasswordEntry> fullEntries;
            for(const auto& meta : entries) {
                auto detail = Core::Services::PasswordService::instance().getEntryDetail(meta.id());
                if(detail) fullEntries.push_back(*detail);
            }
            if (Core::Services::ImportExportManager::exportToCSV(path, fullEntries)) {
                QMessageBox::information(this, "Success", "Export successful!");
            } else {
                QMessageBox::warning(this, "Error", "Failed to export data.");
            }
        }
    });
    syncLayout->addWidget(exportBtn);

    // Import Button
    QPushButton *importBtn = new QPushButton("Import CSV", syncContainer);
    // importBtn->setStyleSheet("background-color: #555; color: white; padding: 5px; margin-top: 5px;");
    connect(importBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "Import CSV", "", "CSV Files (*.csv)");
        if (!path.isEmpty()) {
            auto entries = Core::Services::ImportExportManager::importFromCSV(path);
            int count = 0;
            for (auto& entry : entries) {
                if (Core::Services::PasswordService::instance().addEntry(entry)) count++;
            }
            QMessageBox::information(this, "Import", QString("Imported %1 entries.").arg(count));
            refreshList();
        }
    });
    syncLayout->addWidget(importBtn);

    sidebarLayout->addWidget(syncContainer);


    // Pane 2: Entry List
    QWidget *listPane = new QWidget(this);
    listPane->setFixedWidth(300);
    // listPane->setStyleSheet("background-color: #252526; border-right: 1px solid #333;");
    
    QVBoxLayout *listLayout = new QVBoxLayout(listPane);
    listLayout->setContentsMargins(0,0,0,0);
    
    // List Header
    QWidget *listHeader = new QWidget(listPane);
    QHBoxLayout *lhLayout = new QHBoxLayout(listHeader);
    lhLayout->addWidget(new QLabel("Entries"));
    lhLayout->addStretch();
    QPushButton *addButton = new QPushButton("+");
    addButton->setFixedSize(30,30);
    addButton->setProperty("primary", true); // Use ID for theme
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddItemClicked);
    lhLayout->addWidget(addButton);
    listLayout->addWidget(listHeader);

    // Search Bar
    m_searchBar = new QLineEdit(listPane);
    m_searchBar->setPlaceholderText("Search...");
    // m_searchBar->setStyleSheet("background-color: #333; color: white; border: 1px solid #555; padding: 5px; margin: 5px; border-radius: 4px;");
    connect(m_searchBar, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    listLayout->addWidget(m_searchBar);

    m_entryList = new QListWidget(listPane);
    // m_entryList->setStyleSheet("border: none; background: transparent; color: #ddd;");
    connect(m_entryList, &QListWidget::itemClicked, this, &MainWindow::onEntrySelected);
    listLayout->addWidget(m_entryList);

    // Pane 3: Detail View
    QWidget *detailPane = new QWidget(this);
    // detailPane->setStyleSheet("background-color: #121212;");
    
    QVBoxLayout *detailLayout = new QVBoxLayout(detailPane);
    m_centralStack = new QStackedWidget(detailPane);
    
    QLabel *placeholder = new QLabel("Select an item to view details", m_centralStack);
    placeholder->setAlignment(Qt::AlignCenter);
    // placeholder->setStyleSheet("color: #757575; font-size: 16px;");
    m_centralStack->addWidget(placeholder);
    
    m_detailWidget = new UI::Widgets::EntryDetailWidget(m_centralStack);
    m_centralStack->addWidget(m_detailWidget);
    
    detailLayout->addWidget(m_centralStack);


    // Assemble Main Layout
    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(listPane);
    mainLayout->addWidget(detailPane);

    // Sync Signals
    connect(&Core::Sync::SyncManager::instance(), &Core::Sync::SyncManager::syncStarted, this, [this]() {
        m_syncBtn->setEnabled(false);
        m_syncStatusLabel->setText("Syncing...");
        m_syncProgressBar->show();
        m_syncProgressBar->setRange(0, 0); // Indeterminate
    });
    
    connect(&Core::Sync::SyncManager::instance(), &Core::Sync::SyncManager::syncFinished, this, [this](bool success, QString msg) {
        m_syncBtn->setEnabled(true);
        m_syncStatusLabel->setText(success ? "Synced" : "Error");
        m_syncStatusLabel->setToolTip(msg);
        m_syncProgressBar->hide();
        if (success) refreshList(); // Refresh UI after sync
        
        // Visual Feedback via Animation
        Utils::AnimationController::instance().shake(m_syncBtn);
    });
    
    connect(&Core::Sync::SyncManager::instance(), &Core::Sync::SyncManager::syncProgress, this, [this](int val, int max, QString status) {
        m_syncStatusLabel->setText(status);
        if (max > 0) {
            m_syncProgressBar->setRange(0, max);
            m_syncProgressBar->setValue(val);
        } else {
            m_syncProgressBar->setRange(0, 0);
        }
    });
    
    setupShortcuts();
}

void MainWindow::setupShortcuts() {
    auto& shortcuts = Utils::ShortcutManager::instance();
    
    // Add Entry: Ctrl+N
    QAction* addAction = new QAction(this);
    connect(addAction, &QAction::triggered, this, &MainWindow::onAddItemClicked);
    shortcuts.registerAction("entry.add", "Add New Entry", QKeySequence("Ctrl+N"), addAction);
    this->addAction(addAction);
    
    // Lock: Ctrl+Shift+L
    QAction* lockAction = new QAction(this);
    connect(lockAction, &QAction::triggered, &Core::Services::PasswordService::instance(), &Core::Services::PasswordService::lockDatabase);
    shortcuts.registerAction("app.lock", "Lock Application", QKeySequence("Ctrl+Shift+L"), lockAction);
    this->addAction(lockAction);
    
    // Search: Ctrl+F
    QAction* searchAction = new QAction(this);
    connect(searchAction, &QAction::triggered, m_searchBar, QOverload<>::of(&QLineEdit::setFocus)); // Simplified focus
    shortcuts.registerAction("app.search", "Focus Search", QKeySequence("Ctrl+F"), searchAction);
    this->addAction(searchAction);
    
    // Sync: Ctrl+S
    QAction* syncAction = new QAction(this);
    connect(syncAction, &QAction::triggered, this, &MainWindow::onSyncClicked);
    shortcuts.registerAction("app.sync", "Sync Now", QKeySequence("Ctrl+S"), syncAction);
    this->addAction(syncAction);
}

void MainWindow::onSyncClicked() {
    Core::Sync::SyncManager::instance().setSafetyBrakeLimit(5); // Default
    Core::Sync::SyncManager::instance().startSync();
}

void MainWindow::onEntrySelected(QListWidgetItem *item) {
    int id = item->data(Qt::UserRole).toInt();
    auto detail = Core::Services::PasswordService::instance().getEntryDetail(id);
    
    if (detail) {
        m_detailWidget->setEntry(*detail);
        m_centralStack->setCurrentWidget(m_detailWidget);
    }
}



void MainWindow::onAddItemClicked() {
    if (UI::Dialogs::AddEntryDialog::showDialog(this)) {
        refreshList();
    }
}

void MainWindow::refreshList() {
    m_entryList->clear();
    auto entries = Core::Services::PasswordService::instance().getAllEntries();
    for (const auto& entry : entries) {
        QListWidgetItem *item = new QListWidgetItem(entry.title(), m_entryList);
        item->setData(Qt::UserRole, entry.id());
        // item->setSubtitle(entry.username()); // Custom widget needed for subtitle
    }
    // Re-apply filter if exists
    if (!m_searchBar->text().isEmpty()) {
        onSearchTextChanged(m_searchBar->text());
    }
}

void MainWindow::onSearchTextChanged(const QString &text) {
    for (int i = 0; i < m_entryList->count(); ++i) {
        QListWidgetItem *item = m_entryList->item(i);
        bool match = item->text().contains(text, Qt::CaseInsensitive);
        item->setHidden(!match);
    }
}
