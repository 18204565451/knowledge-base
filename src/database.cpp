#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QDebug>

Database& Database::instance()
{
    static Database db;
    return db;
}

Database::Database() : QObject(nullptr) {}

Database::~Database()
{
    close();
}

bool Database::initialize(const QString &dbPath)
{
    QString path = dbPath;
    if (path.isEmpty()) {
        QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        path = dataDir + "/knowledge.db";
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE", "knowledge");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        m_lastError = "Failed to open database: " + m_db.lastError().text();
        qCritical() << m_lastError;
        return false;
    }

    // Enable WAL mode for better concurrent performance
    QSqlQuery query(m_db);
    query.exec("PRAGMA journal_mode=WAL");
    query.exec("PRAGMA foreign_keys=ON");
    query.exec("PRAGMA busy_timeout=5000");

    if (!createTables()) {
        return false;
    }

    qDebug() << "Database initialized at:" << path;
    return true;
}

void Database::close()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool Database::createTables()
{
    QSqlQuery query(m_db);

    // Categories table
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS categories ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    name TEXT NOT NULL,"
        "    parent_id INTEGER DEFAULT 0,"
        "    created_at TEXT DEFAULT (datetime('now', 'localtime')),"
        "    FOREIGN KEY(parent_id) REFERENCES categories(id)"
        ")"
    );
    if (!ok) {
        m_lastError = "Failed to create categories table: " + query.lastError().text();
        qCritical() << m_lastError;
        return false;
    }

    // Documents table
    ok = query.exec(
        "CREATE TABLE IF NOT EXISTS documents ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    title TEXT NOT NULL,"
        "    content TEXT DEFAULT '',"
        "    file_path TEXT DEFAULT '',"
        "    file_type TEXT DEFAULT 'txt',"
        "    category_id INTEGER DEFAULT 0,"
        "    tags TEXT DEFAULT '',"
        "    created_at TEXT DEFAULT (datetime('now', 'localtime')),"
        "    updated_at TEXT DEFAULT (datetime('now', 'localtime')),"
        "    FOREIGN KEY(category_id) REFERENCES categories(id) ON DELETE SET NULL"
        ")"
    );
    if (!ok) {
        m_lastError = "Failed to create documents table: " + query.lastError().text();
        qCritical() << m_lastError;
        return false;
    }

    // FTS5 virtual table for full-text search
    ok = query.exec(
        "CREATE VIRTUAL TABLE IF NOT EXISTS documents_fts USING fts5("
        "    title, content, tags, category_name,"
        "    content=documents, content_rowid=id"
        ")"
    );
    if (!ok) {
        // FTS5 might not be available, create a fallback
        qWarning() << "FTS5 not available, using basic search:" << query.lastError().text();
    }

    // Triggers to keep FTS index in sync
    query.exec(
        "CREATE TRIGGER IF NOT EXISTS documents_ai AFTER INSERT ON documents BEGIN"
        "    INSERT INTO documents_fts(rowid, title, content, tags, category_name)"
        "    VALUES (new.id, new.title, new.content, new.tags,"
        "        COALESCE((SELECT name FROM categories WHERE id = new.category_id), '未分类'));"
        " END"
    );
    query.exec(
        "CREATE TRIGGER IF NOT EXISTS documents_ad AFTER DELETE ON documents BEGIN"
        "    INSERT INTO documents_fts(documents_fts, rowid, title, content, tags, category_name)"
        "    VALUES('delete', old.id, old.title, old.content, old.tags,"
        "        COALESCE((SELECT name FROM categories WHERE id = old.category_id), '未分类'));"
        " END"
    );
    query.exec(
        "CREATE TRIGGER IF NOT EXISTS documents_au AFTER UPDATE ON documents BEGIN"
        "    INSERT INTO documents_fts(documents_fts, rowid, title, content, tags, category_name)"
        "    VALUES('delete', old.id, old.title, old.content, old.tags,"
        "        COALESCE((SELECT name FROM categories WHERE id = old.category_id), '未分类'));"
        "    INSERT INTO documents_fts(rowid, title, content, tags, category_name)"
        "    VALUES (new.id, new.title, new.content, new.tags,"
        "        COALESCE((SELECT name FROM categories WHERE id = new.category_id), '未分类'));"
        " END"
    );

    // Insert default category if empty
    query.exec("SELECT COUNT(*) FROM categories");
    if (query.next() && query.value(0).toInt() == 0) {
        query.exec("INSERT INTO categories (name, parent_id) VALUES ('未分类', 0)");
    }

    return true;
}

int Database::addDocument(const Document &doc)
{
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO documents (title, content, file_path, file_type, category_id, tags) "
        "VALUES (:title, :content, :file_path, :file_type, :category_id, :tags)"
    );
    query.bindValue(":title", doc.title);
    query.bindValue(":content", doc.content);
    query.bindValue(":file_path", doc.filePath);
    query.bindValue(":file_type", doc.fileType);
    query.bindValue(":category_id", doc.categoryId > 0 ? doc.categoryId : QVariant());
    query.bindValue(":tags", doc.tags);

    if (!query.exec()) {
        m_lastError = "Failed to add document: " + query.lastError().text();
        qWarning() << m_lastError;
        return -1;
    }

    return query.lastInsertId().toInt();
}

bool Database::updateDocument(const Document &doc)
{
    QSqlQuery query(m_db);
    query.prepare(
        "UPDATE documents SET title = :title, content = :content, "
        "file_path = :file_path, file_type = :file_type, "
        "category_id = :category_id, tags = :tags, "
        "updated_at = datetime('now', 'localtime') "
        "WHERE id = :id"
    );
    query.bindValue(":title", doc.title);
    query.bindValue(":content", doc.content);
    query.bindValue(":file_path", doc.filePath);
    query.bindValue(":file_type", doc.fileType);
    query.bindValue(":category_id", doc.categoryId > 0 ? doc.categoryId : QVariant());
    query.bindValue(":tags", doc.tags);
    query.bindValue(":id", doc.id);

    if (!query.exec()) {
        m_lastError = "Failed to update document: " + query.lastError().text();
        qWarning() << m_lastError;
        return false;
    }
    return true;
}

bool Database::deleteDocument(int id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM documents WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        m_lastError = "Failed to delete document: " + query.lastError().text();
        qWarning() << m_lastError;
        return false;
    }
    return true;
}

Document Database::getDocument(int id)
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT d.*, c.name as category_name FROM documents d "
        "LEFT JOIN categories c ON d.category_id = c.id "
        "WHERE d.id = :id"
    );
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        return documentFromQuery(query);
    }
    return Document();
}

QList<Document> Database::getAllDocuments(int categoryId)
{
    QList<Document> docs;
    QSqlQuery query(m_db);

    if (categoryId >= 0) {
        query.prepare(
            "SELECT d.*, c.name as category_name FROM documents d "
            "LEFT JOIN categories c ON d.category_id = c.id "
            "WHERE d.category_id = :cat_id "
            "ORDER BY d.updated_at DESC"
        );
        query.bindValue(":cat_id", categoryId > 0 ? categoryId : QVariant());
    } else {
        query.exec(
            "SELECT d.*, c.name as category_name FROM documents d "
            "LEFT JOIN categories c ON d.category_id = c.id "
            "ORDER BY d.updated_at DESC"
        );
    }

    if (query.exec()) {
        while (query.next()) {
            docs.append(documentFromQuery(query));
        }
    }
    return docs;
}

QList<Document> Database::searchDocuments(const QString &queryText)
{
    QList<Document> docs;
    QSqlQuery query(m_db);

    // Try FTS5 first
    query.prepare(
        "SELECT d.*, c.name as category_name FROM documents d "
        "LEFT JOIN categories c ON d.category_id = c.id "
        "JOIN documents_fts fts ON d.id = fts.rowid "
        "WHERE documents_fts MATCH :query "
        "ORDER BY rank "
        "LIMIT 100"
    );
    query.bindValue(":query", queryText);

    if (!query.exec()) {
        // Fallback to LIKE search
        qWarning() << "FTS search failed, using LIKE:" << query.lastError().text();
        query.prepare(
            "SELECT d.*, c.name as category_name FROM documents d "
            "LEFT JOIN categories c ON d.category_id = c.id "
            "WHERE d.title LIKE :q1 OR d.content LIKE :q2 OR d.tags LIKE :q3 "
            "ORDER BY d.updated_at DESC "
            "LIMIT 100"
        );
        QString pattern = "%" + queryText + "%";
        query.bindValue(":q1", pattern);
        query.bindValue(":q2", pattern);
        query.bindValue(":q3", pattern);

        if (!query.exec()) {
            m_lastError = "Search failed: " + query.lastError().text();
            return docs;
        }
    }

    while (query.next()) {
        docs.append(documentFromQuery(query));
    }
    return docs;
}

int Database::addCategory(const Category &cat)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO categories (name, parent_id) VALUES (:name, :parent_id)");
    query.bindValue(":name", cat.name);
    query.bindValue(":parent_id", cat.parentId);

    if (!query.exec()) {
        m_lastError = "Failed to add category: " + query.lastError().text();
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool Database::updateCategory(const Category &cat)
{
    QSqlQuery query(m_db);
    query.prepare("UPDATE categories SET name = :name, parent_id = :parent_id WHERE id = :id");
    query.bindValue(":name", cat.name);
    query.bindValue(":parent_id", cat.parentId);
    query.bindValue(":id", cat.id);

    if (!query.exec()) {
        m_lastError = "Failed to update category: " + query.lastError().text();
        return false;
    }
    return true;
}

bool Database::deleteCategory(int id)
{
    QSqlQuery query(m_db);

    // Move documents to default category
    query.prepare("UPDATE documents SET category_id = NULL WHERE category_id = :id");
    query.bindValue(":id", id);
    query.exec();

    // Delete category
    query.prepare("DELETE FROM categories WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        m_lastError = "Failed to delete category: " + query.lastError().text();
        return false;
    }
    return true;
}

QList<Category> Database::getAllCategories()
{
    QList<Category> cats;
    QSqlQuery query(m_db);

    query.exec(
        "SELECT c.*, COUNT(d.id) as doc_count FROM categories c "
        "LEFT JOIN documents d ON c.id = d.category_id "
        "GROUP BY c.id ORDER BY c.name"
    );

    while (query.next()) {
        Category cat;
        cat.id = query.value("id").toInt();
        cat.name = query.value("name").toString();
        cat.parentId = query.value("parent_id").toInt();
        cat.documentCount = query.value("doc_count").toInt();
        cats.append(cat);
    }
    return cats;
}

Category Database::getCategory(int id)
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT c.*, COUNT(d.id) as doc_count FROM categories c "
        "LEFT JOIN documents d ON c.id = d.category_id "
        "WHERE c.id = :id GROUP BY c.id"
    );
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        Category cat;
        cat.id = query.value("id").toInt();
        cat.name = query.value("name").toString();
        cat.parentId = query.value("parent_id").toInt();
        cat.documentCount = query.value("doc_count").toInt();
        return cat;
    }
    return Category();
}

QString Database::lastError() const
{
    return m_lastError;
}

int Database::documentCount(int categoryId)
{
    QSqlQuery query(m_db);
    if (categoryId >= 0) {
        query.prepare("SELECT COUNT(*) FROM documents WHERE category_id = :id");
        query.bindValue(":id", categoryId > 0 ? categoryId : QVariant());
    } else {
        query.prepare("SELECT COUNT(*) FROM documents");
    }

    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

Document Database::documentFromQuery(const QSqlQuery &query)
{
    Document doc;
    doc.id = query.value("id").toInt();
    doc.title = query.value("title").toString();
    doc.content = query.value("content").toString();
    doc.filePath = query.value("file_path").toString();
    doc.fileType = query.value("file_type").toString();
    doc.categoryId = query.value("category_id").toInt();
    doc.categoryName = query.value("category_name").toString();
    doc.tags = query.value("tags").toString();
    doc.createdAt = query.value("created_at").toString();
    doc.updatedAt = query.value("updated_at").toString();
    return doc;
}
