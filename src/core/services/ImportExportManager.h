#ifndef IMPORTEXPORTMANAGER_H
#define IMPORTEXPORTMANAGER_H

#include <QString>
#include <QList>
#include "../models/PasswordEntry.h"

namespace Core::Services {

class ImportExportManager {
public:
    static bool exportToCSV(const QString& filePath, const std::vector<Models::PasswordEntry>& entries);
    static std::vector<Models::PasswordEntry> importFromCSV(const QString& filePath);
};

} // namespace Core::Services

#endif // IMPORTEXPORTMANAGER_H
