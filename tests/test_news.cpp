#include "news.hpp"

#include <cstdio>
#include <cstdlib>

namespace {

void check(bool condition, const char *what)
{
    if (condition)
        return;
    std::fprintf(stderr, "FAILED: %s\n", what);
    std::exit(EXIT_FAILURE);
}

QByteArray item(const char *title, const char *link)
{
    return QByteArray("<item><title>") + title + "</title><link>" + link
           + "</link><pubDate>Mon, 14 Dec 2026 10:00:00 +0000</pubDate></item>";
}

QByteArray feed(const QByteArray &items)
{
    return "<?xml version='1.0'?><rss version='2.0'><channel><title>t</title>"
           "<link>https://archlinux.org/</link>" + items + "</channel></rss>";
}

} // namespace

int main()
{
    const auto good = parseNews(feed(item("A &amp; B", "https://archlinux.org/news/a/")));
    check(good.size() == 1, "valid item is read");
    check(good.first().title == "A & B", "entities are decoded");
    check(good.first().date.isValid(), "date is parsed");

    check(parseNews(feed(item("x", "https://evil.example/"))).isEmpty(), "foreign host is rejected");
    check(parseNews(feed(item("x", "http://archlinux.org/"))).isEmpty(), "plain http is rejected");
    check(parseNews(feed(item("x", "file:///etc/passwd"))).isEmpty(), "file link is rejected");

    QByteArray many;
    for (int i = 0; i < 9; ++i)
        many += item("n", "https://archlinux.org/news/n/");
    check(parseNews(feed(many)).size() == 5, "list is limited");

    check(parseNews("not xml at all").isEmpty(), "garbage gives nothing");
    return EXIT_SUCCESS;
}
