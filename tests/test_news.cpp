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
    {
        const auto good = parseDistroNews(R"json([{"title":"Hello","link":"https://example.org/a","date":"2026-12-01"},
            {"title":"Plain http","link":"http://example.org/b"},
            {"title":"Script","link":"javascript:alert(1)"},
            {"title":"","link":"https://example.org/c"}])json");
        check(good.size() == 1 && good.first().title == "Hello", "distro news keeps only https entries with a title");
        check(good.first().date.isValid(), "distro news date is parsed");
        check(parseDistroNews(R"json({"items":[{"title":"X","link":"https://example.org/x"}]})json").size() == 1,
              "distro news accepts an items object");
        check(parseDistroNews("not json").isEmpty(), "broken distro news is ignored");
        check(parseDistroNews(R"json([{"title":"1","link":"https://e.org/1"},{"title":"2","link":"https://e.org/2"}])json", 1).size() == 1,
              "distro news honours the limit");
    }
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
