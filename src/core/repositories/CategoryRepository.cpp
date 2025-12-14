#include "CategoryRepository.h"
#include <QVariant>
#include <QDebug>
#include <QUuid>
#include <QDateTime>

namespace Core::Repositories {

CategoryRepository::CategoryRepository(Database::DatabaseManager& db)
    : m_db(db)
{
}

bool CategoryRepository::add(const QString& name, const QString& color, const QString& icon, int parentId, const QString& autoRule) {
    auto uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    qint64 now = QDateTime::currentSecsSinceEpoch();
    return m_db.executeQuery(
        "INSERT INTO categories (uuid, name, color, icon, parent_id, auto_rule, created_at, updated_at, modified_at_utc) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
        {uuid, name, color, icon, parentId, autoRule, now, now, now},
        nullptr
    );
}

bool CategoryRepository::update(int id, const QString& name, const QString& color, const QString& icon, int parentId, const QString& autoRule) {
    qint64 now = QDateTime::currentSecsSinceEpoch();
    return m_db.executeQuery(
        "UPDATE categories SET name = ?, color = ?, icon = ?, parent_id = ?, auto_rule = ?, updated_at = ?, modified_at_utc = ? WHERE id = ?",
        {name, color, icon, parentId, autoRule, now, now, id},
        nullptr
    );
}

bool CategoryRepository::remove(int id) {
    // Note: We might want to set category_id to NULL for entries referencing this category
    // But for now, let's keep it simple. SQLite foreign keys might be OFF or plain.
    return m_db.executeQuery("DELETE FROM categories WHERE id = ?", {id}, nullptr);
}

#include <sqlite3.h>

// ...

QList<Category> CategoryRepository::getAll() const {
    QList<Category> list;
    m_db.executeQuery("SELECT id, name, color, icon, parent_id, auto_rule FROM categories WHERE is_deleted = 0 ORDER BY name ASC", {}, [&](sqlite3_stmt* stmt) {
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        const unsigned char* color = sqlite3_column_text(stmt, 2);
        const unsigned char* icon = sqlite3_column_text(stmt, 3);
        int parentId = sqlite3_column_int(stmt, 4);
        const unsigned char* autoRule = sqlite3_column_text(stmt, 5);
        
        list.append({
            id,
            name ? QString::fromUtf8((const char*)name) : QString(),
            color ? QString::fromUtf8((const char*)color) : QString(),
            icon ? QString::fromUtf8((const char*)icon) : QString(),
            parentId,
            autoRule ? QString::fromUtf8((const char*)autoRule) : QString()
        });
    });
    return list;
}

Category CategoryRepository::get(int id) const {
    Category cat = {0, "", "", "", 0, ""};
    m_db.executeQuery("SELECT id, name, color, icon, parent_id, auto_rule FROM categories WHERE id = ?", {id}, [&](sqlite3_stmt* stmt) {
        int catId = sqlite3_column_int(stmt, 0);
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        const unsigned char* color = sqlite3_column_text(stmt, 2);
        const unsigned char* icon = sqlite3_column_text(stmt, 3);
        int parentId = sqlite3_column_int(stmt, 4);
        const unsigned char* autoRule = sqlite3_column_text(stmt, 5);
        
        cat.id = catId;
        cat.name = name ? QString::fromUtf8((const char*)name) : QString();
        cat.color = color ? QString::fromUtf8((const char*)color) : QString();
        cat.icon = icon ? QString::fromUtf8((const char*)icon) : QString();
        cat.parentId = parentId;
        cat.autoRule = autoRule ? QString::fromUtf8((const char*)autoRule) : QString();
    });
    return cat;
}

} // namespace Core::Repositories
