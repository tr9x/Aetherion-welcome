#pragma once

#include "news.hpp"
#include "pages.hpp"

#include <QFutureWatcher>
#include <QPlainTextEdit>

class ToolsPage final : public Page {
    Q_OBJECT
public:
    explicit ToolsPage(NewsFeed *news, QWidget *parent = nullptr);
    void setBusy(bool busy) override;

private:
    QVBoxLayout *addSection(const QString &icon, const Text &title, const Text &description);
    void showNews();

    NewsFeed *m_news;
    QVBoxLayout *m_newsList = nullptr;
    QList<QPushButton *> m_lookButtons;
    QPlainTextEdit *m_report = nullptr;
    QPushButton *m_generate = nullptr;
    QPushButton *m_copy = nullptr;
    QPushButton *m_save = nullptr;
    QFutureWatcher<QString> m_builder;
    bool m_copied = false;
};
