#include "importdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QDebug>
#include <QProcess>

ImportDialog::ImportDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
}

void ImportDialog::setupUI()
{
    setWindowTitle("导入文件");
    setMinimumSize(560, 480);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(12);

    // File selection
    auto *fileLabel = new QLabel("选择文件（支持 TXT / Markdown / PDF）：", this);
    layout->addWidget(fileLabel);

    m_fileList = new QListWidget(this);
    m_fileList->setMinimumHeight(180);
    m_fileList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layout->addWidget(m_fileList);

    auto *fileBtnLayout = new QHBoxLayout();
    auto *browseBtn = new QPushButton("浏览文件...", this);
    auto *removeBtn = new QPushButton("移除选中", this);
    fileBtnLayout->addWidget(browseBtn);
    fileBtnLayout->addWidget(removeBtn);
    fileBtnLayout->addStretch();
    layout->addLayout(fileBtnLayout);

    // Category selection
    auto *catLayout = new QHBoxLayout();
    auto *catLabel = new QLabel("分类：", this);
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setMinimumWidth(200);

    // Populate categories
    QList<Category> cats = Database::instance().getAllCategories();
    m_categoryCombo->addItem("未分类", 0);
    for (const auto &cat : cats) {
        m_categoryCombo->addItem(cat.name, cat.id);
    }

    catLayout->addWidget(catLabel);
    catLayout->addWidget(m_categoryCombo, 1);
    layout->addLayout(catLayout);

    // Tags
    auto *tagsLayout = new QHBoxLayout();
    auto *tagsLabel = new QLabel("标签：", this);
    m_tagsEdit = new QLineEdit(this);
    m_tagsEdit->setPlaceholderText("多个标签用逗号分隔");
    tagsLayout->addWidget(tagsLabel);
    tagsLayout->addWidget(m_tagsEdit, 1);
    layout->addLayout(tagsLayout);

    // Buttons
    auto *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    auto *cancelBtn = new QPushButton("取消", this);
    m_importBtn = new QPushButton("导入", this);
    m_importBtn->setObjectName("primaryBtn");
    m_importBtn->setDefault(true);

    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(m_importBtn);
    layout->addLayout(btnLayout);

    // Connections
    connect(browseBtn, &QPushButton::clicked, this, &ImportDialog::onBrowseFiles);
    connect(removeBtn, &QPushButton::clicked, this, &ImportDialog::onRemoveSelected);
    connect(m_importBtn, &QPushButton::clicked, this, &ImportDialog::onImport);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void ImportDialog::onBrowseFiles()
{
    QStringList files = QFileDialog::getOpenFileNames(this,
        "选择文件", QString(),
        "文档文件 (*.txt *.md *.markdown *.pdf);;文本文件 (*.txt);;Markdown (*.md *.markdown);;PDF (*.pdf);;所有文件 (*)");

    for (const auto &file : files) {
        // Check for duplicates
        bool exists = false;
        for (int i = 0; i < m_fileList->count(); ++i) {
            if (m_fileList->item(i)->data(Qt::UserRole).toString() == file) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            QFileInfo fi(file);
            auto *item = new QListWidgetItem(fi.fileName());
            item->setData(Qt::UserRole, file);
            item->setToolTip(file);
            m_fileList->addItem(item);
        }
    }

    m_importBtn->setEnabled(m_fileList->count() > 0);
}

void ImportDialog::onRemoveSelected()
{
    QList<QListWidgetItem*> items = m_fileList->selectedItems();
    for (auto *item : items) {
        delete item;
    }
    m_importBtn->setEnabled(m_fileList->count() > 0);
}

void ImportDialog::onImport()
{
    if (m_fileList->count() == 0) return;

    int categoryId = m_categoryCombo->currentData().toInt();
    QString tags = m_tagsEdit->text().trimmed();

    int imported = 0;
    int failed = 0;

    for (int i = 0; i < m_fileList->count(); ++i) {
        QString filePath = m_fileList->item(i)->data(Qt::UserRole).toString();
        QString fileType;
        QString content = extractFileContent(filePath, fileType);

        if (content.isNull()) {
            failed++;
            continue;
        }

        QFileInfo fi(filePath);
        Document doc;
        doc.title = fi.completeBaseName();
        doc.content = content;
        doc.filePath = filePath;
        doc.fileType = fileType;
        doc.categoryId = categoryId;
        doc.tags = tags;

        int id = Database::instance().addDocument(doc);
        if (id > 0) {
            doc.id = id;
            m_importedDocs.append(doc);
            imported++;
        } else {
            failed++;
        }
    }

    if (failed > 0) {
        QMessageBox::warning(this, "导入结果",
            QString("成功导入 %1 个文件，%2 个失败。").arg(imported).arg(failed));
    }

    accept();
}

QString ImportDialog::extractFileContent(const QString &filePath, QString &outFileType)
{
    QFileInfo fi(filePath);
    QString suffix = fi.suffix().toLower();

    if (suffix == "txt") {
        outFileType = "txt";
    } else if (suffix == "md" || suffix == "markdown") {
        outFileType = "md";
    } else if (suffix == "pdf") {
        outFileType = "pdf";
    } else {
        outFileType = "txt";
    }

    if (outFileType == "pdf") {
        // PDF text extraction: try pdftotext first, then basic parsing
        QString text;

        // Method 1: Try external pdftotext tool
        QProcess pdftotext;
        pdftotext.start("pdftotext", QStringList() << "-layout" << filePath << "-");
        if (pdftotext.waitForStarted(3000)) {
            if (pdftotext.waitForFinished(10000)) {
                text = QString::fromUtf8(pdftotext.readAllStandardOutput());
            }
        }

        // Method 2: Basic in-process PDF text extraction
        if (text.trimmed().isEmpty()) {
            QFile file(filePath);
            if (file.open(QIODevice::ReadOnly)) {
                QByteArray data = file.readAll();
                file.close();

                // Extract text between BT and ET markers (basic PDF text extraction)
                QString raw = QString::fromLatin1(data);
                QRegularExpression textRegex("BT\\s*(.*?)\\s*ET",
                    QRegularExpression::DotMatchesEverythingOption);
                QRegularExpressionMatchIterator it = textRegex.globalMatch(raw);
                while (it.hasNext()) {
                    QRegularExpressionMatch match = it.next();
                    QString block = match.captured(1);
                    // Extract text from Tj and TJ operators
                    QRegularExpression tjRegex("\\(([^)]*)\\)\\s*Tj");
                    QRegularExpressionMatchIterator tjIt = tjRegex.globalMatch(block);
                    while (tjIt.hasNext()) {
                        text += tjIt.next().captured(1);
                    }
                    QRegularExpression tjArrayRegex("\\[([^\\]]*)\\]\\s*TJ");
                    QRegularExpressionMatchIterator tjArrIt = tjArrayRegex.globalMatch(block);
                    while (tjArrIt.hasNext()) {
                        QString arr = tjArrIt.next().captured(1);
                        QRegularExpression strRegex("\\(([^)]*)\\)");
                        QRegularExpressionMatchIterator strIt = strRegex.globalMatch(arr);
                        while (strIt.hasNext()) {
                            text += strIt.next().captured(1);
                        }
                    }
                    text += "\n";
                }
            }
        }

        if (text.trimmed().isEmpty()) {
            QMessageBox::warning(nullptr, "PDF 导入",
                "无法提取 PDF 文本。建议安装 poppler-utils (pdftotext) 以获得更好的 PDF 支持。");
            return QString();
        }
        return text;
    }

    // TXT or Markdown
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString content = in.readAll();
    file.close();

    // Try GBK if UTF-8 gives mojibake
    if (content.contains(QRegularExpression("[\\x{FFFD}\\x{00}]"))) {
        file.open(QIODevice::ReadOnly | QIODevice::Text);
        in.setEncoding(QStringConverter::System);
        content = in.readAll();
        file.close();
    }

    return content;
}

QList<Document> ImportDialog::importedDocuments() const
{
    return m_importedDocs;
}
