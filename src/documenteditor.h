#ifndef DOCUMENTEDITOR_H
#define DOCUMENTEDITOR_H

#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QStackedWidget>
#include "database.h"

class DocumentEditor : public QWidget
{
    Q_OBJECT

public:
    explicit DocumentEditor(QWidget *parent = nullptr);

    void showDocument(const Document &doc);
    void showEmpty();
    void enterEditMode();
    void enterViewMode();

    Document currentDocument() const;

signals:
    void documentSaved(const Document &doc);
    void documentDeleted(int id);
    void editCancelled();

private slots:
    void onSave();
    void onDelete();
    void onEdit();
    void onCancel();

private:
    void setupUI();
    void updateMetaBar();

    QStackedWidget *m_stack;
    // View mode widgets
    QWidget *m_viewWidget;
    QLabel *m_titleLabel;
    QLabel *m_metaLabel;
    QTextEdit *m_contentView;
    // Edit mode widgets
    QWidget *m_editWidget;
    QLineEdit *m_titleEdit;
    QTextEdit *m_contentEdit;
    // Buttons
    QPushButton *m_editBtn;
    QPushButton *m_deleteBtn;
    QPushButton *m_saveBtn;
    QPushButton *m_cancelBtn;

    Document m_currentDoc;
    bool m_isEditing = false;
};

#endif // DOCUMENTEDITOR_H
