#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QString>
#include <QList>
#include <QVariantMap>
#include <QSqlDatabase>

struct Document {
    int id = -1;
    QString title;
    QString content;
    QString filePath;
    QString fileType;     // txt, md, pdf
    int categoryId = 0;
    QString categoryName;
    QString createdAt;
    QString updatedAt;
    QString tags;
};

struct Category {
    int id = -1;
    QString name;
    int parentId = 0;
    int documentCount = 0;
};

class Database : public QObject
{
    Q_OBJECT

public:
    static Database& instance();

    bool initialize(const QString &dbPath = QString());
    void close();

    // Document operations
    int addDocument(const Document &doc);
    bool updateDocument(const Document &doc);
    bool deleteDocument(int id);
    Document getDocument(int id);
    QList<Document> getAllDocuments(int categoryId = -1);
    QList<Document> searchDocuments(const QString &query);

    // Category operations
    int addCategory(const Category &cat);
    bool updateCategory(const Category &cat);
    bool deleteCategory(int id);
    QList<Category> getAllCategories();
    Category getCategory(int id);

    // Utility
    QString lastError() const;
    int documentCount(int categoryId = -1);

private:
    Database();
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool createTables();
    Document documentFromQuery(const QSqlQuery &query);

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASE_H
