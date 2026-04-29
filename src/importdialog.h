#ifndef IMPORTDIALOG_H
#define IMPORTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include "database.h"

class ImportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ImportDialog(QWidget *parent = nullptr);

    QList<Document> importedDocuments() const;

private slots:
    void onBrowseFiles();
    void onRemoveSelected();
    void onImport();

private:
    void setupUI();
    QString extractFileContent(const QString &filePath, QString &outFileType);

    QListWidget *m_fileList;
    QLineEdit *m_tagsEdit;
    QComboBox *m_categoryCombo;
    QPushButton *m_importBtn;

    QList<Document> m_importedDocs;
};

#endif // IMPORTDIALOG_H
