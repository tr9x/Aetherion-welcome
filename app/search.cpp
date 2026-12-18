#include "search.hpp"

#include <QAbstractItemView>
#include <QTimer>

namespace {

QString fold(const QString &text)
{
    QString result;
    const QString decomposed = text.toCaseFolded().normalized(QString::NormalizationForm_D);
    for (const QChar ch : decomposed) {
        if (ch.category() == QChar::Mark_NonSpacing)
            continue;
        result += ch == QChar(0x0142) ? QChar('l') : ch; // "l with stroke" does not decompose
    }
    return result;
}

constexpr int FoldedRole = Qt::UserRole + 1;
constexpr int PageRole = Qt::UserRole + 2;
constexpr int EntryRole = Qt::UserRole + 3;

class FoldingCompleter final : public QCompleter {
public:
    using QCompleter::QCompleter;
    QStringList splitPath(const QString &path) const override { return {fold(path)}; }
};

} // namespace

SearchBox::SearchBox(QWidget *parent) : QLineEdit(parent)
{
    setClearButtonEnabled(true);
    addAction(themeIcon("edit-find"), QLineEdit::LeadingPosition);
    m_completer = new FoldingCompleter(&m_model, this);
    m_completer->setCompletionRole(FoldedRole);
    m_completer->setFilterMode(Qt::MatchContains);
    m_completer->setCaseSensitivity(Qt::CaseSensitive); // both sides are already folded
    m_completer->setMaxVisibleItems(8);
    setCompleter(m_completer);
    connect(m_completer, qOverload<const QModelIndex &>(&QCompleter::activated), this, &SearchBox::pick);
    connect(this, &QLineEdit::returnPressed, this, [this] {
        if (text().trimmed().isEmpty())
            return;
        m_completer->setCompletionPrefix(text());
        pick(m_completer->completionModel()->index(0, 0));
    });
}

void SearchBox::setPages(const QList<Page *> &pages)
{
    m_pages = pages;
    retranslateUi();
}

void SearchBox::retranslateUi()
{
    setPlaceholderText(tx({"Szukaj programu lub naprawy (Ctrl+K)", "Search for an app or a fix (Ctrl+K)"}));
    setToolTip(tx({"Np. „dźwięk”, „firefox”, „klucze”", "E.g. “sound”, “firefox”, “keys”"}));
    m_model.clear();
    for (int page = 0; page < m_pages.size(); ++page) {
        if (m_pages.at(page)->property("unavailable").toBool())
            continue;
        const auto &entries = m_pages.at(page)->searchEntries();
        for (int i = 0; i < entries.size(); ++i) {
            const SearchEntry &entry = entries.at(i);
            auto *item = new QStandardItem(themeIcon(entry.icon), tx(entry.title));
            item->setToolTip(tx(entry.description));
            item->setData(fold(tx(entry.title) + ' ' + tx(entry.description)), FoldedRole);
            item->setData(page, PageRole);
            item->setData(i, EntryRole);
            m_model.appendRow(item);
        }
    }
}

void SearchBox::pick(const QModelIndex &index)
{
    if (!index.isValid())
        return;
    const int page = index.data(PageRole).toInt();
    const int entry = index.data(EntryRole).toInt();
    Card *card = m_pages.at(page)->searchEntries().at(entry).card;
    // QCompleter writes into the line edit after this signal, so clear on the next turn.
    QTimer::singleShot(0, this, [this] {
        clear();
        m_completer->popup()->hide();
    });
    emit picked(page, card);
}
