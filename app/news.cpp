#include "news.hpp"

#include <QNetworkReply>
#include <QXmlStreamReader>

QList<NewsItem> parseNews(const QByteArray &xml, int limit)
{
    QList<NewsItem> items;
    QXmlStreamReader reader(xml);
    NewsItem current;
    bool inside = false;
    while (!reader.atEnd() && items.size() < limit) {
        reader.readNext();
        if (reader.isStartElement()) {
            if (reader.name() == u"item") {
                inside = true;
                current = {};
            } else if (inside && reader.name() == u"title") {
                current.title = reader.readElementText();
            } else if (inside && reader.name() == u"link") {
                current.link = QUrl(reader.readElementText().trimmed());
            } else if (inside && reader.name() == u"pubDate") {
                current.date = QDateTime::fromString(reader.readElementText().trimmed(), Qt::RFC2822Date);
            }
        } else if (reader.isEndElement() && reader.name() == u"item") {
            inside = false;
            if (current.link.scheme() == "https" && current.link.host() == "archlinux.org"
                && !current.title.isEmpty())
                items.append(current);
        }
    }
    return items;
}

NewsFeed::NewsFeed(QObject *parent) : QObject(parent) {}

void NewsFeed::refresh()
{
    if (m_running)
        return;
    m_running = true;
    m_status = Status::Loading;
    emit changed();

    QNetworkRequest request(QUrl("https://archlinux.org/feeds/news/"));
    request.setTransferTimeout(10000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_running = false;
        if (reply->error() == QNetworkReply::NoError)
            m_items = parseNews(reply->read(2 * 1024 * 1024));
        m_status = reply->error() == QNetworkReply::NoError && !m_items.isEmpty() ? Status::Ready : Status::Failed;
        emit changed();
    });
}
