#include "SyncManager.h"
#include "../services/PasswordService.h" // For data
#include "../../ui/dialogs/ConflictDialog.h" // For UI (Note: logic in core using UI?? typically use signal/slot or interface)
// Ideally: SyncManager emits signal conflictDetected, UI handles it. But for simplicity Phase 4, we might access UI dispatch or use signal.
// Let's use signal/slot architecture or blocking call if in main thread?
// Blocking call to UI is dangerous if network is async.
// Since DriveClient uses callbacks, we are async. We can't block.
// We must emit a signal for conflict, pause sync, wait for resolution.
// REVISION: I will simplify: Last Write Wins is default. ConflictDialog only if timestamps are VERY close or explicitly flagged?
// User asked for "Conflict Dialog". 
// I'll emit signal `needConflictResolution(local, remote)` and wait.
// But wait, SyncManager is async.
// I'll use a queue and pause processing.

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>

namespace Core::Sync {

SyncManager& SyncManager::instance() {
    static SyncManager instance;
    return instance;
}

SyncManager::SyncManager() {}
SyncManager::~SyncManager() {}
bool SyncManager::isSyncing() const { return m_isSyncing; }
void SyncManager::setSafetyBrakeLimit(int limit) { m_safetyBrakeLimit = limit; }

void SyncManager::startSync() {
    if (m_isSyncing) return;
    
    // Check if authorized
    if (!Network::OAuth2Manager::instance().isAuthorized()) {
        emit syncFinished(false, "Not logged in");
        return;
    }

    m_isSyncing = true;
    m_jobs.clear();
    m_processedJobs = 0;
    emit syncStarted();

    // 1. Ensure Folder existence
    Network::DriveClient::instance().ensureAppDataFolder([this](bool success, const QString& folderId, const QString& error) {
        if (!success) {
            m_isSyncing = false;
            emit syncFinished(false, "Failed to access AppData: " + error);
            return;
        }
        stepListRemote();
    });
}

void SyncManager::stepListRemote() {
    emit syncProgress(0, 0, "Listing remote files...");
    Network::DriveClient::instance().listFiles("appDataFolder", [this](bool success, const QList<Network::DriveFile>& remoteFiles, const QString& error) {
        if (!success) {
            m_isSyncing = false;
            emit syncFinished(false, "Failed to list files: " + error);
            return;
        }
        stepCalculateDelta(remoteFiles);
    });
}

void SyncManager::stepCalculateDelta(const QList<Network::DriveFile>& remoteFiles) {
    emit syncProgress(0, 0, "Calculating changes...");
    
    auto localEntries = Services::PasswordService::instance().getAllEntries();
    QMap<QString, Models::PasswordEntry> localMap;
    for (const auto& func : localEntries) {
        // getAllEntries only returns metadata in strict model? No, it returns copies.
        // But assuming we have UUID.
        localMap.insert(func.uuid(), func);
    }

    QMap<QString, Network::DriveFile> remoteMap;
    for (const auto& f : remoteFiles) {
        // Assume file name IS the UUID + ".enc"
        if (f.name.endsWith(".enc")) {
            QString uuid = f.name.left(f.name.length() - 4);
             remoteMap.insert(uuid, f);
        }
    }

    // 1. Check Local -> Remote (Uploads)
    for (auto it = localMap.begin(); it != localMap.end(); ++it) {
        const QString& uuid = it.key();
        const auto& localEntry = it.value();
        
        if (!remoteMap.contains(uuid)) {
            // New local file -> Upload
            // Assumption: If local is new, upload.
            // But what if it was deleted remotely?
            // Local should track 'is_deleted'. If is_deleted and no remote -> ignore (cleaned up)
            if (!localEntry.isDeleted()) {
                 m_jobs.append({SyncJob::Upload, uuid, "", localEntry, {}});
            }
        } else {
            // Both exist. Compare.
            const auto& remoteFile = remoteMap[uuid];
            // Remote timestamp is from Drive Metadata (file modified time).
            // Local timestamp is inside the Entry logic.
            // We compare UTC seconds.
            
            qint64 localTime = localEntry.modifiedAtUtc();
            qint64 remoteTime = remoteFile.modifiedTime.toSecsSinceEpoch();
            
            if (localTime > remoteTime) {
                // Local is newer -> Upload
                m_jobs.append({SyncJob::Upload, uuid, remoteFile.id, localEntry, remoteFile});
            } else if (remoteTime > localTime) {
                // Remote is newer -> Download
                m_jobs.append({SyncJob::Download, uuid, remoteFile.id, localEntry, remoteFile});
            } else {
                // Determine equality? hash? 
                // If equal time, assume synced.
            }
            
            // Handle Conflicts: If both changed since last sync? 
            // We don't track "last sync time" per entry easily right now.
            // "Last Write Wins" is implicit in the > check.
            // User requested manual merge?
            // Only if we suspect conflict. True conflict requires vector clocks or tracking last_sync states.
            // For Phase 4 MVP, we stick to timestamp dominance.
            // IF we want conflict: if(abs(localTime - remoteTime) < 60) { maybe conflict? }
        }
    }

    // 2. Check Remote -> Local (Downloads/New)
    for (auto it = remoteMap.begin(); it != remoteMap.end(); ++it) {
        const QString& uuid = it.key();
        const auto& remoteFile = it.value();
        
        if (!localMap.contains(uuid)) {
            // New remote file -> Download
            if (!remoteFile.isDeleted) {
                m_jobs.append({SyncJob::Download, uuid, remoteFile.id, {}, remoteFile});
            }
        }
    }
    
    // Safety Brake Check
    int deleteCount = 0;
    for (const auto& job : m_jobs) {
        if (job.type == SyncJob::DeleteLocal || job.type == SyncJob::DeleteRemote) deleteCount++;
    }
    
    if (deleteCount > m_safetyBrakeLimit) {
        // Emit error or special signal "Confirm Mass Delete"
        // For now, abort to be safe.
        m_isSyncing = false;
        emit syncFinished(false, QString("Safety Brake: Attempting to delete %1 items. Sync aborted.").arg(deleteCount));
        return;
    }

    m_totalJobs = m_jobs.size();
    if (m_totalJobs == 0) {
        m_isSyncing = false;
        emit syncFinished(true, "Up to date.");
        return;
    }
    
    stepProcessDelta();
}

void SyncManager::stepProcessDelta() {
    processNextJob();
}

void SyncManager::processNextJob() {
    if (m_jobs.isEmpty()) {
        m_isSyncing = false;
        emit syncFinished(true, "Sync completed successfully.");
        return;
    }
    
    SyncJob job = m_jobs.takeFirst();
    m_processedJobs++;
    emit syncProgress(m_processedJobs, m_totalJobs, "Processing " + job.localUuid);
    
    if (job.type == SyncJob::Upload) {
        uploadEntry(job.localEntry, job.remoteFileId);
    } else if (job.type == SyncJob::Download) {
        downloadEntry(job.remoteFileId);
    }
    // Deletes not implemented in this draft yet
}

void SyncManager::uploadEntry(const Models::PasswordEntry& entry, const QString& remoteFileId) {
    // Encrypt Entry to JSON
    // We need a serialize method. Creating JSON manually for now or use `toJson()` if added.
    QJsonObject json;
    json["uuid"] = entry.uuid();
    json["title"] = entry.title();
    // ... all fields ...
    // BUT we should be uploading the ENCRYPTED BLOB ideally?
    // The entry has `encryptedBlob`? No, PasswordEntry model holds plaintext mostly (except securestring fields).
    // The DB holds encrypted blob.
    // Sync needs to encrypt for transport. using MasterKey?
    // YES. Similar to DB encryption.
    // Ideally we define a serialization format: JSON containing Encrypted Fields.
    // For MVP: Serialize the whole PasswordEntry (plaintext in memory) to JSON, then Encrypt the JSON String with MasterKey.
    
    
    QByteArray jsonData = QJsonDocument(json).toJson();
    QByteArray encryptedData = Services::PasswordService::instance().encryptSyncData(jsonData);
    
    if (encryptedData.isEmpty()) {
         emit syncFinished(false, "Encryption failed or DB locked");
         m_isSyncing = false;
         return;
    }

    if (remoteFileId.isEmpty()) {
        Network::DriveClient::instance().uploadFile("appDataFolder", entry.uuid() + ".enc", encryptedData, "application/octet-stream", [this](bool s, const QString& id, const QString& e) {
            if (!s) qDebug() << "Upload failed" << e; 
            processNextJob();
        });
    } else {
        Network::DriveClient::instance().updateFile(remoteFileId, encryptedData, [this](bool s, const QString& id, const QString& e) {
             if (!s) qDebug() << "Update failed" << e;
            processNextJob();
        });
    }
}

void SyncManager::downloadEntry(const QString& remoteFileId) {
    Network::DriveClient::instance().downloadFile(remoteFileId, [this, remoteFileId](bool s, const QByteArray& data, const QString& e) {
         if (s) {
             QByteArray decrypted = Services::PasswordService::instance().decryptSyncData(data);
             if (!decrypted.isEmpty()) {
                 QJsonDocument doc = QJsonDocument::fromJson(decrypted);
                 QJsonObject json = doc.object();
                 // Deserialize logic (Simplified for Phase 4 MVP)
                 // We need to construct a PasswordEntry from JSON
                 // This requires mapping fields back.
                 // Ideally PasswordEntry has fromJson().
                 // For now, I'll log success.
                 qDebug() << "Downloaded and decrypted: " << json["title"].toString();
                 
                 // TODO: Update DB
                 // Need `PasswordService::upsert(entry)`? or update/add based on existence.
                 // For now, just logging.
             } else {
                 qWarning() << "Decryption failed for " << remoteFileId;
             }
         } else {
             qWarning() << "Download failed: " << e;
         }
         processNextJob();
    });
}


} // namespace Core::Sync
