#include "mainwindow.h"
#include "importdialog.h"
#include <QApplication>
#include <QSplitter>
#include <QStatusBar>
#include <QMenuBar>
#include <QToolBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QCloseEvent>
#include <QShortcut>
#include <QKeySequence>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    setupMenuBar();
    loadStyleSheet();
    refreshAll();

    // Restore window geometry
    QSettings settings("KnowledgeBase", "KnowledgeBase");
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());

    showStatusMessage("就绪");
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    setWindowTitle("知识库 - Knowledge Base");
    setMinimumSize(1000, 650);
    resize(1200, 750);

    // Central widget with splitters
    auto *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Search bar at top
    m_searchBar = new SearchBar(this);
    m_searchBar->setObjectName("searchBar");
    mainLayout->addWidget(m_searchBar);

    // Main content area with splitters
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName("mainSplitter");
    splitter->setHandleWidth(1);

    // Left: Category panel
    m_categoryPanel = new CategoryPanel(this);
    m_categoryPanel->setObjectName("categoryPanel");
    m_categoryPanel->setFixedWidth(200);
    m_categoryPanel->setMinimumWidth(160);
    splitter->addWidget(m_categoryPanel);

    // Center: Document list
    m_docList = new DocumentList(this);
    m_docList->setObjectName("docListPanel");
    m_docList->setMinimumWidth(280);
    splitter->addWidget(m_docList);

    // Right: Document editor/viewer
    m_editor = new DocumentEditor(this);
    m_editor->setObjectName("editorPanel");
    m_editor->setMinimumWidth(350);
    splitter->addWidget(m_editor);

    // Set splitter sizes
    splitter->setStretchFactor(0, 0);  // Category: fixed
    splitter->setStretchFactor(1, 1);  // Doc list: flexible
    splitter->setStretchFactor(2, 2);  // Editor: more flexible
    splitter->setSizes({200, 350, 650});

    mainLayout->addWidget(splitter, 1);

    // Status bar
    statusBar()->showMessage("就绪");
    statusBar()->setObjectName("statusBar");

    // Connections
    connect(m_categoryPanel, &CategoryPanel::categorySelected,
            this, &MainWindow::onCategorySelected);
    connect(m_docList, &DocumentList::documentSelected,
            this, &MainWindow::onDocumentSelected);
    connect(m_docList, &DocumentList::documentDoubleClicked,
            this, &MainWindow::onDocumentDoubleClicked);
    connect(m_docList, &DocumentList::importRequested,
            this, &MainWindow::onImportFiles);
    connect(m_searchBar, &SearchBar::searchRequested,
            this, &MainWindow::onSearchRequested);
    connect(m_searchBar, &SearchBar::cleared,
            this, &MainWindow::onSearchCleared);
    connect(m_editor, &DocumentEditor::documentSaved,
            this, &MainWindow::onDocumentSaved);
    connect(m_editor, &DocumentEditor::documentDeleted,
            this, &MainWindow::onDocumentDeleted);

    // Keyboard shortcuts
    auto *importShortcut = new QShortcut(QKeySequence("Ctrl+I"), this);
    connect(importShortcut, &QShortcut::activated, this, &MainWindow::onImportFiles);

    auto *searchShortcut = new QShortcut(QKeySequence("Ctrl+F"), this);
    connect(searchShortcut, &QShortcut::activated, m_searchBar, [this]() {
        m_searchBar->setFocus();
    });

    auto *newShortcut = new QShortcut(QKeySequence("Ctrl+N"), this);
    connect(newShortcut, &QShortcut::activated, this, &MainWindow::onNewDocument);
}

void MainWindow::setupMenuBar()
{
    // File menu
    auto *fileMenu = menuBar()->addMenu("文件(&F)");

    auto *newAction = fileMenu->addAction("新建文档(&N)");
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewDocument);

    auto *importAction = fileMenu->addAction("导入文件(&I)...");
    importAction->setShortcut(QKeySequence("Ctrl+I"));
    connect(importAction, &QAction::triggered, this, &MainWindow::onImportFiles);

    fileMenu->addSeparator();

    auto *exitAction = fileMenu->addAction("退出(&Q)");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    // Edit menu
    auto *editMenu = menuBar()->addMenu("编辑(&E)");

    auto *searchAction = editMenu->addAction("搜索(&F)...");
    searchAction->setShortcut(QKeySequence::Find);
    connect(searchAction, &QAction::triggered, this, [this]() {
        m_searchBar->setFocus();
    });

    // Help menu
    auto *helpMenu = menuBar()->addMenu("帮助(&H)");
    auto *aboutAction = helpMenu->addAction("关于(&A)");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "关于知识库",
            "<h3>知识库 Knowledge Base</h3>"
            "<p>版本 1.0.0</p>"
            "<p>本地知识库桌面客户端</p>"
            "<p>支持 TXT / Markdown / PDF 文件导入</p>"
            "<p>基于 Qt6 + SQLite3 构建</p>");
    });
}

void MainWindow::loadStyleSheet()
{
    QFile styleFile(":/styles.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString style = QString::fromUtf8(styleFile.readAll());
        qApp->setStyleSheet(style);
        styleFile.close();
    }
}

void MainWindow::refreshAll()
{
    m_categoryPanel->refresh();
    m_docList->refreshForCategory(m_currentCategoryId);
    m_editor->showEmpty();
}

void MainWindow::onCategorySelected(int categoryId)
{
    m_currentCategoryId = categoryId;
    m_docList->refreshForCategory(categoryId);
    m_editor->showEmpty();
    showStatusMessage(QString("分类: %1").arg(categoryId < 0 ? "全部" : "ID " + QString::number(categoryId)));
}

void MainWindow::onDocumentSelected(const Document &doc)
{
    m_editor->showDocument(doc);
}

void MainWindow::onDocumentDoubleClicked(const Document &doc)
{
    m_editor->showDocument(doc);
    m_editor->enterEditMode();
}

void MainWindow::onImportFiles()
{
    ImportDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        QList<Document> imported = dlg.importedDocuments();
        if (!imported.isEmpty()) {
            for (const auto &doc : imported) {
                m_docList->addDocument(doc);
            }
            m_categoryPanel->refresh();
            showStatusMessage(QString("已导入 %1 个文件").arg(imported.size()));
        }
    }
}

void MainWindow::onSearchRequested(const QString &query)
{
    if (query.isEmpty()) return;

    QList<Document> results = Database::instance().searchDocuments(query);
    m_docList->setDocuments(results);
    m_editor->showEmpty();
    showStatusMessage(QString("搜索「%1」找到 %2 个结果").arg(query).arg(results.size()));
}

void MainWindow::onSearchCleared()
{
    m_docList->refreshForCategory(m_currentCategoryId);
    showStatusMessage("就绪");
}

void MainWindow::onDocumentSaved(const Document &doc)
{
    m_docList->updateDocument(doc);
    m_categoryPanel->refresh();
    showStatusMessage(QString("已保存: %1").arg(doc.title));
}

void MainWindow::onDocumentDeleted(int id)
{
    m_docList->removeDocument(id);
    m_categoryPanel->refresh();
    showStatusMessage("文档已删除");
}

void MainWindow::onNewDocument()
{
    Document doc;
    doc.title = "新建文档";
    doc.content = "";
    doc.fileType = "md";
    doc.categoryId = m_currentCategoryId > 0 ? m_currentCategoryId : 0;

    int id = Database::instance().addDocument(doc);
    if (id > 0) {
        doc.id = id;
        doc = Database::instance().getDocument(id);
        m_docList->addDocument(doc);
        m_editor->showDocument(doc);
        m_editor->enterEditMode();
        m_categoryPanel->refresh();
        showStatusMessage("新建文档");
    }
}

void MainWindow::showStatusMessage(const QString &msg)
{
    statusBar()->showMessage(msg);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings("KnowledgeBase", "KnowledgeBase");
    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
    event->accept();
}
