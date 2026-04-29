#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "database.h"
#include "categorypanel.h"
#include "documentlist.h"
#include "documenteditor.h"
#include "searchbar.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onCategorySelected(int categoryId);
    void onDocumentSelected(const Document &doc);
    void onDocumentDoubleClicked(const Document &doc);
    void onImportFiles();
    void onSearchRequested(const QString &query);
    void onSearchCleared();
    void onDocumentSaved(const Document &doc);
    void onDocumentDeleted(int id);
    void onNewDocument();

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void loadStyleSheet();
    void refreshAll();
    void showStatusMessage(const QString &msg);

    SearchBar *m_searchBar;
    CategoryPanel *m_categoryPanel;
    DocumentList *m_docList;
    DocumentEditor *m_editor;
    int m_currentCategoryId = -1;
};

#endif // MAINWINDOW_H
