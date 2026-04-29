#ifndef DOCUMENTLIST_H
#define DOCUMENTLIST_H

#include <QWidget>
#include <QListView>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include "document.h"

class DocumentList : public QWidget
{
    Q_OBJECT

public:
    explicit DocumentList(QWidget *parent = nullptr);

    void setDocuments(const QList<Document> &docs);
    void addDocument(const Document &doc);
    void updateDocument(const Document &doc);
    void removeDocument(int id);
    Document selectedDocument() const;
    void refreshForCategory(int categoryId);

    DocumentModel *model() { return m_model; }

signals:
    void documentSelected(const Document &doc);
    void documentDoubleClicked(const Document &doc);
    void importRequested();

private slots:
    void onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void onDoubleClicked(const QModelIndex &index);

private:
    QListView *m_listView;
    DocumentModel *m_model;
    QPushButton *m_importBtn;
    QLabel *m_countLabel;
};

#endif // DOCUMENTLIST_H
