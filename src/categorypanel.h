#ifndef CATEGORYPANEL_H
#define CATEGORYPANEL_H

#include <QWidget>
#include <QListWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include "database.h"

class CategoryPanel : public QWidget
{
    Q_OBJECT

public:
    explicit CategoryPanel(QWidget *parent = nullptr);

    void refresh();
    int selectedCategoryId() const;

signals:
    void categorySelected(int categoryId);
    void addCategoryRequested();

private slots:
    void onItemClicked(QListWidgetItem *item);
    void onAddCategory();

private:
    QListWidget *m_list;
    QPushButton *m_addBtn;
    int m_selectedId = -1;
};

#endif // CATEGORYPANEL_H
