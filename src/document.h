#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "database.h"
#include <QAbstractListModel>
#include <QSortFilterProxyModel>

// Document list model
class DocumentModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        ContentRole,
        FilePathRole,
        FileTypeRole,
        CategoryIdRole,
        CategoryNameRole,
        TagsRole,
        CreatedAtRole,
        UpdatedAtRole,
        SnippetRole
    };

    explicit DocumentModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setDocuments(const QList<Document> &docs);
    void addDocument(const Document &doc);
    void updateDocument(const Document &doc);
    void removeDocument(int id);
    Document getDocumentAt(int row) const;
    void clear();

private:
    QList<Document> m_documents;
};

// Category model for combo boxes
class CategoryModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit CategoryModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;

    void setCategories(const QList<Category> &cats);
    Category getCategoryAt(int row) const;
    void refresh();

private:
    QList<Category> m_categories;
};

#endif // DOCUMENT_H
