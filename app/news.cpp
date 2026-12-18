#include "news.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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

QList<NewsItem> parseDistroNews(const QByteArray &json, int limit)
{
    QList<NewsItem> items;
    const QJsonDocument document = QJsonDocument::fromJson(json);
    const QJsonArray entries = document.isArray() ? document.array() : document.object().value("items").toArray();
    for (const QJsonValue &value : entries) {
        if (items.size() >= limit)
            break;
        const QJsonObject object = value.toObject();
        NewsItem item;
        item.title = object.value("title").toString().trimmed().left(200);
        item.link = QUrl(object.value("link").toString().trimmed());
        item.date = QDateTime::fromString(object.value("date").toString(), Qt::ISODate);
        if (item.link.scheme() == "https" && !item.link.host().isEmpty() && !item.title.isEmpty())
            items.append(item);
    }
    return items;
}

NewsFeed::NewsFeed(QObject *parent) : QObject(parent), m_url("https://archlinux.org/feeds/news/") {}

NewsFeed::NewsFeed(const QUrl &url, Format format, QObject *parent)
    : QObject(parent), m_url(url.scheme() == "https" ? url : QUrl()), m_format(format)
{
}

void NewsFeed::refresh()
{
    if (m_running || !m_url.isValid())
        return;
    m_running = true;
    m_status = Status::Loading;
    emit changed();

    QNetworkRequest request(m_url);
    request.setTransferTimeout(10000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_running = false;
        if (reply->error() == QNetworkReply::NoError)
            {
            const QByteArray body = reply->read(2 * 1024 * 1024);
            m_items = m_format == Format::ArchRss ? parseNews(body) : parseDistroNews(body);
        }
        m_status = reply->error() == QNetworkReply::NoError && !m_items.isEmpty() ? Status::Ready : Status::Failed;
        emit changed();
    });
}
