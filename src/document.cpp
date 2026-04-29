#include "document.h"

// ========== DocumentModel ==========

DocumentModel::DocumentModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int DocumentModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_documents.size();
}

QVariant DocumentModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_documents.size())
        return QVariant();

    const Document &doc = m_documents.at(index.row());

    switch (role) {
    case IdRole:          return doc.id;
    case TitleRole:       return doc.title;
    case ContentRole:     return doc.content;
    case FilePathRole:    return doc.filePath;
    case FileTypeRole:    return doc.fileType;
    case CategoryIdRole:  return doc.categoryId;
    case CategoryNameRole:return doc.categoryName;
    case TagsRole:        return doc.tags;
    case CreatedAtRole:   return doc.createdAt;
    case UpdatedAtRole:   return doc.updatedAt;
    case SnippetRole:     return doc.content.left(120).replace('\n', ' ');
    default:              return QVariant();
    }
}

QHash<int, QByteArray> DocumentModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "docId";
    roles[TitleRole] = "docTitle";
    roles[ContentRole] = "docContent";
    roles[FilePathRole] = "docFilePath";
    roles[FileTypeRole] = "docFileType";
    roles[CategoryIdRole] = "docCategoryId";
    roles[CategoryNameRole] = "docCategoryName";
    roles[TagsRole] = "docTags";
    roles[CreatedAtRole] = "docCreatedAt";
    roles[UpdatedAtRole] = "docUpdatedAt";
    roles[SnippetRole] = "docSnippet";
    return roles;
}

void DocumentModel::setDocuments(const QList<Document> &docs)
{
    beginResetModel();
    m_documents = docs;
    endResetModel();
}

void DocumentModel::addDocument(const Document &doc)
{
    beginInsertRows(QModelIndex(), m_documents.size(), m_documents.size());
    m_documents.prepend(doc);
    endInsertRows();
}

void DocumentModel::updateDocument(const Document &doc)
{
    for (int i = 0; i < m_documents.size(); ++i) {
        if (m_documents[i].id == doc.id) {
            m_documents[i] = doc;
            emit dataChanged(index(i), index(i));
            return;
        }
    }
}

void DocumentModel::removeDocument(int id)
{
    for (int i = 0; i < m_documents.size(); ++i) {
        if (m_documents[i].id == id) {
            beginRemoveRows(QModelIndex(), i, i);
            m_documents.removeAt(i);
            endRemoveRows();
            return;
        }
    }
}

Document DocumentModel::getDocumentAt(int row) const
{
    if (row >= 0 && row < m_documents.size())
        return m_documents.at(row);
    return Document();
}

void DocumentModel::clear()
{
    beginResetModel();
    m_documents.clear();
    endResetModel();
}

// ========== CategoryModel ==========

CategoryModel::CategoryModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CategoryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_categories.size();
}

QVariant CategoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_categories.size())
        return QVariant();

    const Category &cat = m_categories.at(index.row());

    if (role == Qt::DisplayRole) {
        if (cat.documentCount > 0)
            return QString("%1 (%2)").arg(cat.name).arg(cat.documentCount);
        return cat.name;
    } else if (role == Qt::UserRole) {
        return cat.id;
    }
    return QVariant();
}

void CategoryModel::setCategories(const QList<Category> &cats)
{
    beginResetModel();
    m_categories = cats;
    endResetModel();
}

Category CategoryModel::getCategoryAt(int row) const
{
    if (row >= 0 && row < m_categories.size())
        return m_categories.at(row);
    return Category();
}

void CategoryModel::refresh()
{
    setCategories(Database::instance().getAllCategories());
}
