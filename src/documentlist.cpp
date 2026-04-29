#include "documentlist.h"
#include <QStyledItemDelegate>
#include <QPainter>
#include <QApplication>

// Custom delegate for beautiful document cards
class DocumentCardDelegate : public QStyledItemDelegate
{
public:
    DocumentCardDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        painter->save();

        bool isSelected = option.state & QStyle::State_Selected;
        bool isHovered = option.state & QStyle::State_MouseOver;

        // Background
        if (isSelected) {
            painter->fillRect(option.rect, QColor("#e3f2fd"));
        } else if (isHovered) {
            painter->fillRect(option.rect, QColor("#f5f5f5"));
        }

        // Draw border at bottom
        painter->setPen(QPen(QColor("#e0e0e0"), 1));
        painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());

        QRect rect = option.rect.adjusted(12, 8, -12, -8);

        // File type icon/label
        QString fileType = index.data(DocumentModel::FileTypeRole).toString();
        QColor typeColor;
        QString typeLabel;
        if (fileType == "pdf") {
            typeColor = QColor("#e53935");
            typeLabel = "PDF";
        } else if (fileType == "md") {
            typeColor = QColor("#1e88e5");
            typeLabel = "MD";
        } else {
            typeColor = QColor("#43a047");
            typeLabel = "TXT";
        }

        // Type badge
        QRect badgeRect(rect.left(), rect.top() + 2, 36, 18);
        painter->setPen(Qt::NoPen);
        painter->setBrush(typeColor);
        painter->drawRoundedRect(badgeRect, 3, 3);
        painter->setPen(Qt::white);
        painter->setFont(QFont("Arial", 8, QFont::Bold));
        painter->drawText(badgeRect, Qt::AlignCenter, typeLabel);

        // Title
        QString title = index.data(DocumentModel::TitleRole).toString();
        painter->setPen(isSelected ? QColor("#1565c0") : QColor("#212121"));
        painter->setFont(QFont("Microsoft YaHei", 10, QFont::Bold));
        QRect titleRect(rect.left() + 44, rect.top(), rect.width() - 44, 22);
        painter->drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft,
                          painter->fontMetrics().elidedText(title, Qt::ElideRight, titleRect.width()));

        // Snippet
        QString snippet = index.data(DocumentModel::SnippetRole).toString();
        painter->setPen(QColor("#757575"));
        painter->setFont(QFont("Microsoft YaHei", 8));
        QRect snippetRect(rect.left(), rect.top() + 24, rect.width(), 18);
        painter->drawText(snippetRect, Qt::AlignVCenter | Qt::AlignLeft,
                          painter->fontMetrics().elidedText(snippet, Qt::ElideRight, snippetRect.width()));

        // Category + date
        QString catName = index.data(DocumentModel::CategoryNameRole).toString();
        QString updatedAt = index.data(DocumentModel::UpdatedAtRole).toString();
        QString meta = catName + "  ·  " + updatedAt.left(16);
        painter->setPen(QColor("#9e9e9e"));
        painter->setFont(QFont("Microsoft YaHei", 7));
        QRect metaRect(rect.left(), rect.top() + 44, rect.width(), 16);
        painter->drawText(metaRect, Qt::AlignVCenter | Qt::AlignLeft, meta);

        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override
    {
        return QSize(option.rect.width(), 72);
    }
};

// ========== DocumentList ==========

DocumentList::DocumentList(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Header bar
    auto *headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(8, 4, 8, 4);

    m_countLabel = new QLabel("文档列表", this);
    m_countLabel->setObjectName("docListHeader");
    headerLayout->addWidget(m_countLabel);

    headerLayout->addStretch();

    m_importBtn = new QPushButton("导入文件", this);
    m_importBtn->setObjectName("importBtn");
    m_importBtn->setFixedSize(90, 30);
    headerLayout->addWidget(m_importBtn);

    layout->addLayout(headerLayout);

    // List view
    m_listView = new QListView(this);
    m_listView->setObjectName("docListView");
    m_listView->setItemDelegate(new DocumentCardDelegate(this));
    m_listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_listView->setSpacing(0);
    m_listView->setUniformItemSizes(false);

    m_model = new DocumentModel(this);
    m_listView->setModel(m_model);

    layout->addWidget(m_listView);

    // Connections
    connect(m_listView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &DocumentList::onSelectionChanged);
    connect(m_listView, &QListView::doubleClicked,
            this, &DocumentList::onDoubleClicked);
    connect(m_importBtn, &QPushButton::clicked,
            this, &DocumentList::importRequested);
}

void DocumentList::setDocuments(const QList<Document> &docs)
{
    m_model->setDocuments(docs);
    m_countLabel->setText(QString("文档列表 (%1)").arg(docs.size()));
}

void DocumentList::addDocument(const Document &doc)
{
    m_model->addDocument(doc);
    int count = m_model->rowCount();
    m_countLabel->setText(QString("文档列表 (%1)").arg(count));
}

void DocumentList::updateDocument(const Document &doc)
{
    m_model->updateDocument(doc);
}

void DocumentList::removeDocument(int id)
{
    m_model->removeDocument(id);
    int count = m_model->rowCount();
    m_countLabel->setText(QString("文档列表 (%1)").arg(count));
}

Document DocumentList::selectedDocument() const
{
    QModelIndexList selected = m_listView->selectionModel()->selectedIndexes();
    if (!selected.isEmpty()) {
        return m_model->getDocumentAt(selected.first().row());
    }
    return Document();
}

void DocumentList::refreshForCategory(int categoryId)
{
    QList<Document> docs = Database::instance().getAllDocuments(categoryId);
    setDocuments(docs);
}

void DocumentList::onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    Q_UNUSED(deselected);
    if (!selected.indexes().isEmpty()) {
        int row = selected.indexes().first().row();
        Document doc = m_model->getDocumentAt(row);
        emit documentSelected(doc);
    }
}

void DocumentList::onDoubleClicked(const QModelIndex &index)
{
    Document doc = m_model->getDocumentAt(index.row());
    emit documentDoubleClicked(doc);
}
