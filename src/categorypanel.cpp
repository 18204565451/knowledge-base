#include "categorypanel.h"
#include <QInputDialog>
#include <QLabel>
#include <QMenu>

CategoryPanel::CategoryPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Header
    auto *header = new QLabel("  分类", this);
    header->setObjectName("categoryHeader");
    header->setFixedHeight(40);
    layout->addWidget(header);

    // Category list
    m_list = new QListWidget(this);
    m_list->setObjectName("categoryList");
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(m_list);

    // Add button
    m_addBtn = new QPushButton("+ 新建分类", this);
    m_addBtn->setObjectName("addCategoryBtn");
    m_addBtn->setFixedHeight(36);
    layout->addWidget(m_addBtn);

    connect(m_list, &QListWidget::itemClicked, this, &CategoryPanel::onItemClicked);
    connect(m_list, &QListWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        auto *item = m_list->itemAt(pos);
        if (!item) return;

        int catId = item->data(Qt::UserRole).toInt();
        if (catId == 0) return; // Don't allow deleting "All"

        QMenu menu;
        auto *renameAction = menu.addAction("重命名");
        auto *deleteAction = menu.addAction("删除");

        QAction *action = menu.exec(m_list->mapToGlobal(pos));
        if (action == renameAction) {
            bool ok;
            QString newName = QInputDialog::getText(this, "重命名分类",
                "分类名称:", QLineEdit::Normal, item->text(), &ok);
            if (ok && !newName.trimmed().isEmpty()) {
                Category cat = Database::instance().getCategory(catId);
                cat.name = newName.trimmed();
                Database::instance().updateCategory(cat);
                refresh();
            }
        } else if (action == deleteAction) {
            Database::instance().deleteCategory(catId);
            refresh();
            emit categorySelected(-1);
        }
    });
    connect(m_addBtn, &QPushButton::clicked, this, &CategoryPanel::onAddCategory);

    refresh();
}

void CategoryPanel::refresh()
{
    m_list->clear();

    // "All documents" item
    auto *allItem = new QListWidgetItem("📄 所有文档");
    allItem->setData(Qt::UserRole, -1);
    allItem->setSelected(m_selectedId == -1);
    m_list->addItem(allItem);

    // Load categories from database
    QList<Category> cats = Database::instance().getAllCategories();
    for (const auto &cat : cats) {
        QString text = cat.name;
        if (cat.documentCount > 0)
            text += QString(" (%1)").arg(cat.documentCount);
        auto *item = new QListWidgetItem("📁 " + text);
        item->setData(Qt::UserRole, cat.id);
        item->setSelected(m_selectedId == cat.id);
        m_list->addItem(item);
    }
}

int CategoryPanel::selectedCategoryId() const
{
    return m_selectedId;
}

void CategoryPanel::onItemClicked(QListWidgetItem *item)
{
    m_selectedId = item->data(Qt::UserRole).toInt();
    emit categorySelected(m_selectedId);
}

void CategoryPanel::onAddCategory()
{
    bool ok;
    QString name = QInputDialog::getText(this, "新建分类",
        "分类名称:", QLineEdit::Normal, "", &ok);
    if (ok && !name.trimmed().isEmpty()) {
        Category cat;
        cat.name = name.trimmed();
        cat.parentId = 0;
        Database::instance().addCategory(cat);
        refresh();
    }
}
