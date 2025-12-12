#ifndef CATEGORYREPOSITORY_H
#define CATEGORYREPOSITORY_H

#include "../database/DatabaseManager.h"
#include <QString>
#include <QList>

namespace Core::Repositories {

struct Category {
    int id;
    QString name;
    QString color;
};

class CategoryRepository {
public:
    explicit CategoryRepository(Database::DatabaseManager& db);

    bool add(const QString& name, const QString& color = "#007ACC");
    bool update(int id, const QString& name, const QString& color);
    bool remove(int id);
    QList<Category> getAll() const;
    Category get(int id) const;

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories

#endif // CATEGORYREPOSITORY_H
