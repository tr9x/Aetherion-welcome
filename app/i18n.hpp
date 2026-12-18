#pragma once

#include <QObject>
#include <QString>

// Every visible string is a PL/EN pair kept next to the place that uses it.
struct Text {
    const char *pl = "";
    const char *en = "";
};

class Language final : public QObject {
    Q_OBJECT
public:
    enum class Code { Pl, En };

    static Language &instance();
    Code code() const { return m_code; }
    void setCode(Code code);

signals:
    void changed();

private:
    Language();
    Code m_code = Code::Pl;
};

QString tx(const Text &text);
QString qs(std::string_view view);
