#include "searchbar.h"
#include <QTimer>

SearchBar::SearchBar(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    m_edit = new QLineEdit(this);
    m_edit->setPlaceholderText("搜索文档（标题、内容、标签）...");
    m_edit->setClearButtonEnabled(false);
    m_edit->setMinimumHeight(36);

    m_searchBtn = new QToolButton(this);
    m_searchBtn->setText("🔍");
    m_searchBtn->setToolTip("搜索");
    m_searchBtn->setFixedSize(36, 36);

    m_clearBtn = new QToolButton(this);
    m_clearBtn->setText("✕");
    m_clearBtn->setToolTip("清除");
    m_clearBtn->setFixedSize(36, 36);
    m_clearBtn->hide();

    layout->addWidget(m_edit);
    layout->addWidget(m_searchBtn);
    layout->addWidget(m_clearBtn);

    connect(m_searchBtn, &QToolButton::clicked, this, &SearchBar::onSearchClicked);
    connect(m_clearBtn, &QToolButton::clicked, this, [this]() {
        m_edit->clear();
        m_clearBtn->hide();
        emit cleared();
    });
    connect(m_edit, &QLineEdit::textChanged, this, &SearchBar::onTextChanged);
    connect(m_edit, &QLineEdit::returnPressed, this, &SearchBar::onSearchClicked);

    // Debounced search
    auto *timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(500);
    connect(m_edit, &QLineEdit::textChanged, this, [timer]() { timer->start(); });
    connect(timer, &QTimer::timeout, this, &SearchBar::onSearchClicked);
}

QString SearchBar::text() const
{
    return m_edit->text().trimmed();
}

void SearchBar::clear()
{
    m_edit->clear();
    m_clearBtn->hide();
}

void SearchBar::onSearchClicked()
{
    QString t = text();
    if (!t.isEmpty()) {
        emit searchRequested(t);
    }
}

void SearchBar::onTextChanged(const QString &text)
{
    m_clearBtn->setVisible(!text.isEmpty());
}
