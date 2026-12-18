#pragma once

#include <QDateTime>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>

struct NewsItem {
    QString title;
    QUrl link;
    QDateTime date;
};

// Reads at most `limit` entries of an RSS 2.0 feed; keeps only https links to archlinux.org.
QList<NewsItem> parseNews(const QByteArray &xml, int limit = 5);

class NewsFeed final : public QObject {
    Q_OBJECT
public:
    enum class Status { Loading, Ready, Failed };

    explicit NewsFeed(QObject *parent = nullptr);
    void refresh();
    Status status() const { return m_status; }
    const QList<NewsItem> &items() const { return m_items; }

signals:
    void changed();

private:
    QNetworkAccessManager m_network;
    QList<NewsItem> m_items;
    Status m_status = Status::Loading;
    bool m_running = false;
};
