#include "CategoryRepository.h"
#include <QVariant>
#include <QDebug>

namespace Core::Repositories {

CategoryRepository::CategoryRepository(Database::DatabaseManager& db)
    : m_db(db)
{
}

bool CategoryRepository::add(const QString& name, const QString& color) {
    return m_db.executeQuery(
        "INSERT INTO categories (name, color) VALUES (?, ?)",
        {name, color},
        nullptr
    );
}

bool CategoryRepository::update(int id, const QString& name, const QString& color) {
    return m_db.executeQuery(
        "UPDATE categories SET name = ?, color = ? WHERE id = ?",
        {name, color, id},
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
    m_db.executeQuery("SELECT id, name, color FROM categories ORDER BY name ASC", {}, [&](sqlite3_stmt* stmt) {
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        const unsigned char* color = sqlite3_column_text(stmt, 2);
        
        list.append({
            id,
            name ? QString::fromUtf8((const char*)name) : QString(),
            color ? QString::fromUtf8((const char*)color) : QString()
        });
    });
    return list;
}

Category CategoryRepository::get(int id) const {
    Category cat = {0, "", ""};
    m_db.executeQuery("SELECT id, name, color FROM categories WHERE id = ?", {id}, [&](sqlite3_stmt* stmt) {
        int catId = sqlite3_column_int(stmt, 0);
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        const unsigned char* color = sqlite3_column_text(stmt, 2);
        
        cat.id = catId;
        cat.name = name ? QString::fromUtf8((const char*)name) : QString();
        cat.color = color ? QString::fromUtf8((const char*)color) : QString();
    });
    return cat;
}

} // namespace Core::Repositories
