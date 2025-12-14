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
    QString icon;
    int parentId = 0;
    QString autoRule;
};

class CategoryRepository {
public:
    explicit CategoryRepository(Database::DatabaseManager& db);

    bool add(const QString& name, const QString& color = "#007ACC", const QString& icon = "", int parentId = 0, const QString& autoRule = "");
    bool update(int id, const QString& name, const QString& color, const QString& icon, int parentId, const QString& autoRule);
    bool remove(int id);
    QList<Category> getAll() const;
    Category get(int id) const;

private:
    Database::DatabaseManager& m_db;
};

} // namespace Core::Repositories

#endif // CATEGORYREPOSITORY_H
