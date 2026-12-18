#pragma once

#include "pages.hpp"

#include <QCompleter>
#include <QLineEdit>
#include <QStandardItemModel>

// Global search over apps, setup steps and fixes. Ignores case and Polish diacritics.
class SearchBox final : public QLineEdit {
    Q_OBJECT
public:
    explicit SearchBox(QWidget *parent = nullptr);
    void setPages(const QList<Page *> &pages);
    void retranslateUi();

signals:
    void picked(int page, Card *card);

private:
    void pick(const QModelIndex &index);

    QList<Page *> m_pages;
    QStandardItemModel m_model;
    QCompleter *m_completer = nullptr;
};
