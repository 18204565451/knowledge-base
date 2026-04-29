#ifndef SEARCHBAR_H
#define SEARCHBAR_H

#include <QWidget>
#include <QLineEdit>
#include <QToolButton>
#include <QHBoxLayout>

class SearchBar : public QWidget
{
    Q_OBJECT

public:
    explicit SearchBar(QWidget *parent = nullptr);

    QString text() const;
    void clear();

signals:
    void searchRequested(const QString &query);
    void cleared();

private slots:
    void onSearchClicked();
    void onTextChanged(const QString &text);

private:
    QLineEdit *m_edit;
    QToolButton *m_searchBtn;
    QToolButton *m_clearBtn;
};

#endif // SEARCHBAR_H
