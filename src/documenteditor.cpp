#include "documenteditor.h"
#include <QMessageBox>
#include <QSplitter>
#include <QScrollArea>
#include <QRegularExpression>

DocumentEditor::DocumentEditor(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void DocumentEditor::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_stack = new QStackedWidget(this);

    // === View Mode ===
    m_viewWidget = new QWidget(this);
    auto *viewLayout = new QVBoxLayout(m_viewWidget);
    viewLayout->setContentsMargins(20, 16, 20, 16);
    viewLayout->setSpacing(8);

    // Title bar with buttons
    auto *titleBar = new QHBoxLayout();

    m_titleLabel = new QLabel("选择一个文档查看", this);
    m_titleLabel->setObjectName("docTitle");
    m_titleLabel->setWordWrap(true);
    titleBar->addWidget(m_titleLabel, 1);

    m_editBtn = new QPushButton("编辑", this);
    m_editBtn->setObjectName("editBtn");
    m_editBtn->setFixedSize(70, 30);
    titleBar->addWidget(m_editBtn);

    m_deleteBtn = new QPushButton("删除", this);
    m_deleteBtn->setObjectName("deleteBtn");
    m_deleteBtn->setFixedSize(70, 30);
    titleBar->addWidget(m_deleteBtn);

    viewLayout->addLayout(titleBar);

    // Meta info
    m_metaLabel = new QLabel(this);
    m_metaLabel->setObjectName("docMeta");
    m_metaLabel->setWordWrap(true);
    viewLayout->addWidget(m_metaLabel);

    // Separator
    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("color: #e0e0e0;");
    viewLayout->addWidget(sep);

    // Content view
    m_contentView = new QTextEdit(this);
    m_contentView->setObjectName("docContentView");
    m_contentView->setReadOnly(true);
    m_contentView->setFrameShape(QFrame::NoFrame);
    viewLayout->addWidget(m_contentView);

    m_stack->addWidget(m_viewWidget);

    // === Edit Mode ===
    m_editWidget = new QWidget(this);
    auto *editLayout = new QVBoxLayout(m_editWidget);
    editLayout->setContentsMargins(20, 16, 20, 16);
    editLayout->setSpacing(8);

    auto *editTitleBar = new QHBoxLayout();

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setObjectName("docTitleEdit");
    m_titleEdit->setPlaceholderText("文档标题");
    m_titleEdit->setMinimumHeight(36);
    editTitleBar->addWidget(m_titleEdit, 1);

    m_saveBtn = new QPushButton("保存", this);
    m_saveBtn->setObjectName("saveBtn");
    m_saveBtn->setFixedSize(70, 30);
    editTitleBar->addWidget(m_saveBtn);

    m_cancelBtn = new QPushButton("取消", this);
    m_cancelBtn->setObjectName("cancelBtn");
    m_cancelBtn->setFixedSize(70, 30);
    editTitleBar->addWidget(m_cancelBtn);

    editLayout->addLayout(editTitleBar);

    auto *editSep = new QFrame(this);
    editSep->setFrameShape(QFrame::HLine);
    editSep->setStyleSheet("color: #e0e0e0;");
    editLayout->addWidget(editSep);

    m_contentEdit = new QTextEdit(this);
    m_contentEdit->setObjectName("docContentEdit");
    m_contentEdit->setFrameShape(QFrame::NoFrame);
    m_contentEdit->setPlaceholderText("文档内容...");
    editLayout->addWidget(m_contentEdit);

    m_stack->addWidget(m_editWidget);

    mainLayout->addWidget(m_stack);

    // Default to view mode
    m_stack->setCurrentWidget(m_viewWidget);

    // Connections
    connect(m_editBtn, &QPushButton::clicked, this, &DocumentEditor::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DocumentEditor::onDelete);
    connect(m_saveBtn, &QPushButton::clicked, this, &DocumentEditor::onSave);
    connect(m_cancelBtn, &QPushButton::clicked, this, &DocumentEditor::onCancel);
}

void DocumentEditor::showDocument(const Document &doc)
{
    m_currentDoc = doc;
    m_titleLabel->setText(doc.title);

    // Format meta info
    QString meta;
    meta += "类型: " + doc.fileType.toUpper();
    if (!doc.categoryName.isEmpty())
        meta += "  |  分类: " + doc.categoryName;
    if (!doc.tags.isEmpty())
        meta += "  |  标签: " + doc.tags;
    meta += "  |  创建: " + doc.createdAt.left(16);
    meta += "  |  更新: " + doc.updatedAt.left(16);
    m_metaLabel->setText(meta);

    // Render content
    if (doc.fileType == "md") {
        // Simple Markdown to HTML rendering
        QString html = doc.content;
        html.replace(QRegularExpression("^### (.+)$", QRegularExpression::MultilineOption),
                     "<h3>\\1</h3>");
        html.replace(QRegularExpression("^## (.+)$", QRegularExpression::MultilineOption),
                     "<h2>\\1</h2>");
        html.replace(QRegularExpression("^# (.+)$", QRegularExpression::MultilineOption),
                     "<h1>\\1</h1>");
        html.replace(QRegularExpression("\\*\\*(.+?)\\*\\*"), "<b>\\1</b>");
        html.replace(QRegularExpression("\\*(.+?)\\*"), "<i>\\1</i>");
        html.replace(QRegularExpression("`(.+?)`"), "<code>\\1</code>");
        html.replace(QRegularExpression("^- (.+)$", QRegularExpression::MultilineOption),
                     "• \\1");
        html.replace("\n", "<br>");
        m_contentView->setHtml(html);
    } else {
        m_contentView->setPlainText(doc.content);
    }

    // Show/hide edit button based on file type
    m_editBtn->setVisible(true);
    m_deleteBtn->setVisible(true);

    m_stack->setCurrentWidget(m_viewWidget);
    m_isEditing = false;
}

void DocumentEditor::showEmpty()
{
    m_currentDoc = Document();
    m_titleLabel->setText("选择一个文档查看");
    m_metaLabel->clear();
    m_contentView->clear();
    m_editBtn->setVisible(false);
    m_deleteBtn->setVisible(false);
    m_stack->setCurrentWidget(m_viewWidget);
}

void DocumentEditor::enterEditMode()
{
    m_titleEdit->setText(m_currentDoc.title);
    m_contentEdit->setPlainText(m_currentDoc.content);
    m_stack->setCurrentWidget(m_editWidget);
    m_isEditing = true;
    m_titleEdit->setFocus();
}

void DocumentEditor::enterViewMode()
{
    m_stack->setCurrentWidget(m_viewWidget);
    m_isEditing = false;
}

Document DocumentEditor::currentDocument() const
{
    return m_currentDoc;
}

void DocumentEditor::onSave()
{
    m_currentDoc.title = m_titleEdit->text().trimmed();
    m_currentDoc.content = m_contentEdit->toPlainText();

    if (m_currentDoc.title.isEmpty()) {
        m_currentDoc.title = "未命名文档";
    }

    if (Database::instance().updateDocument(m_currentDoc)) {
        m_currentDoc = Database::instance().getDocument(m_currentDoc.id);
        showDocument(m_currentDoc);
        emit documentSaved(m_currentDoc);
    }
}

void DocumentEditor::onDelete()
{
    int ret = QMessageBox::question(this, "确认删除",
        QString("确定要删除文档「%1」吗？").arg(m_currentDoc.title),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        int id = m_currentDoc.id;
        Database::instance().deleteDocument(id);
        showEmpty();
        emit documentDeleted(id);
    }
}

void DocumentEditor::onEdit()
{
    enterEditMode();
}

void DocumentEditor::onCancel()
{
    enterViewMode();
    emit editCancelled();
}
