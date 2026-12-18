#include "i18n.hpp"

#include <QSettings>

Language::Language()
{
    if (QSettings().value("language", "pl").toString() == "en")
        m_code = Code::En;
}

Language &Language::instance()
{
    static Language language;
    return language;
}

void Language::setCode(Code code)
{
    if (code == m_code)
        return;
    m_code = code;
    QSettings().setValue("language", code == Code::En ? "en" : "pl");
    emit changed();
}

QString tx(const Text &text)
{
    return QString::fromUtf8(Language::instance().code() == Language::Code::En ? text.en : text.pl);
}

QString qs(std::string_view view)
{
    return QString::fromUtf8(view.data(), static_cast<qsizetype>(view.size()));
}
