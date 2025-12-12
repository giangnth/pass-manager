#pragma once

#include <QObject>
#include <QMap>
#include <QDateTime>
#include "../network/DriveClient.h"
#include "../models/PasswordEntry.h"

namespace Core::Sync {

class SyncManager : public QObject {
    Q_OBJECT

public:
    static SyncManager& instance();
    
    void startSync(); // Main entry point
    bool isSyncing() const;

    // Configuration
    void setSafetyBrakeLimit(int limit);

signals:
    void syncStarted();
    void syncFinished(bool success, const QString& message);
    void syncProgress(int current, int total, const QString& status);

private:
    SyncManager();
    ~SyncManager();

    // Steps
    void stepListRemote();
    void stepCalculateDelta(const QList<Network::DriveFile>& remoteFiles);
    void stepProcessDelta();
    void processNextJob();
    
    // Actions
    void uploadEntry(const Models::PasswordEntry& entry, const QString& remoteFileId); // remoteFileId empty if new
    void downloadEntry(const QString& remoteFileId); 
    void deleteRemoteEntry(const QString& remoteFileId);
    void resolveConflict(const Models::PasswordEntry& local, const QString& remoteFileId);

    bool m_isSyncing = false;
    int m_safetyBrakeLimit = 5;
    
    struct SyncJob {
        enum Type { Upload, Download, DeleteRemote, DeleteLocal, Conflict };
        Type type;
        QString localUuid; // For Lookup
        QString remoteFileId;
        Models::PasswordEntry localEntry; // Copy for context if needed
        Network::DriveFile remoteFile;
    };
    
    QList<SyncJob> m_jobs;
    int m_totalJobs = 0;
    int m_processedJobs = 0;
};

} // namespace Core::Sync
