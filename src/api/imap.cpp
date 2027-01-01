#include "api/imap.h"

#include <QThread>
#include <sol/error.hpp>
#include <utility>

#include "runtime/luaInterpreter.h"
#include "util/uniCast.h"

// public
void Imap::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    lua.new_usertype<Imap>(
        "Imap",
        sol::no_constructor,
        sol::meta_function::garbage_collect, [](Imap *) {
        },
        "login", &Imap::login,
        "receive", &Imap::receive,
        "logout", &Imap::logout
    );
    auto imap = lua.create_table();
    imap.set_function("new", [interpreter](const std::string &portName, const std::optional<int> timeout) {
        auto *obj = new Imap(interpreter);
        obj->init(portName, timeout);
        return obj;
    });
    lua["Imap"] = imap;
}

Imap::Imap(QObject *parent)
    : QObject(parent) {
}

void Imap::init(const std::string &portName, const std::optional<int> timeout) {
    m_count = 1;
    m_port = PortHandle(portName);
    m_timeout = timeout.value_or(1000);

    const auto transaction = m_port.transaction();
    if (!m_port.open()) throw sol::error(m_port.name() + ": open failed");

    const auto rxData = m_port.readUntil("\r\n", m_timeout);
    const auto result = parser(rxData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());
    const auto untagged = std::get_if<Untagged>(&result.value);
    if (!untagged) throw sol::error(m_port.name() + ": invalid imap greeting");

    const auto space = untagged->value.indexOf(' ');
    if (space == -1) throw sol::error(m_port.name() + ": invalid imap greeting");
    const auto code = untagged->value.first(space);
    if (code == "OK" || code == "PREAUTH") return;

    const auto text = QString::fromUtf8(untagged->value.sliced(space + 1));
    if (!text.isEmpty()) throw sol::error(m_port.name() + ": " + text.toStdString());
    throw sol::error(m_port.name() + ": unexpected imap response(" + code.toStdString() + ")");
}

void Imap::login(const std::string &username, const std::string &password) {
    const auto _username = QByteArray::fromStdString(username);
    const auto _password = QByteArray::fromStdString(password);

    const auto transaction = m_port.transaction();
    const auto tag = nextTag();
    const auto txData = tag + " LOGIN " + _username + ' ' + _password;
    if (!m_port.write(txData + "\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");

    while (true) {
        const auto rxData = m_port.readUntil("\r\n", m_timeout);
        const auto result = parser(rxData);
        if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

        if (const auto untagged = std::get_if<Untagged>(&result.value)) {
            const auto space = untagged->value.indexOf(' ');
            const auto code = space == -1 ? untagged->value : untagged->value.first(space);
            if (code != "BYE") continue;
            if (space != -1) throw sol::error(m_port.name() + ": " + untagged->value.sliced(space + 1).toStdString());
            throw sol::error(m_port.name() + ": server closed connection");
        }

        if (std::get_if<Continuation>(&result.value)) throw sol::error(m_port.name() + ": unexpected imap continuation");

        const auto tagged = std::get_if<Tagged>(&result.value);
        if (!tagged) throw sol::error(m_port.name() + ": invalid imap response");
        if (tagged->tag != tag) throw sol::error(m_port.name() + ": tag mismatch");
        if (tagged->code == "OK") return;
        if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
        throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
    }
}

sol::object Imap::receive(const sol::this_state ts, const std::optional<std::string> &from, const std::optional<int> timeout) {
    Mail mail{};
    const auto _from = QString::fromStdString(from.value_or(""));
    const auto _timeout = timeout.value_or(600000);

    const auto transaction = m_port.transaction();
    const auto selectTag = nextTag();
    if (!m_port.write(selectTag + " SELECT INBOX\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");

    while (true) {
        const auto result = parser(m_port.readUntil("\r\n", m_timeout));
        if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

        const auto tagged = std::get_if<Tagged>(&result.value);
        if (!tagged) continue;
        if (tagged->tag != selectTag) throw sol::error(m_port.name() + ": tag mismatch");
        if (tagged->code == "OK") break;
        if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
        throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
    }

    const QDeadlineTimer deadline(_timeout);
    const auto checkInterruption = [this] {
        if (!QThread::currentThread()->isInterruptionRequested()) return;
        m_port.close();
        throw sol::error("terminated");
    };

    while (true) {
        const auto idleTag = nextTag();
        if (!m_port.write(idleTag + " IDLE\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");

        while (true) {
            const auto result = parser(m_port.readUntil("\r\n", m_timeout));
            checkInterruption();
            if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());
            if (std::get_if<Continuation>(&result.value)) break;

            if (std::get_if<Untagged>(&result.value)) continue;

            if (const auto tagged = std::get_if<Tagged>(&result.value)) {
                if (tagged->tag != idleTag) throw sol::error(m_port.name() + ": tag mismatch");
                if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
                throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
            }
        }

        int sequenceNumber{};
        QString waitException{};

        while (sequenceNumber == 0) {
            if (deadline.hasExpired()) {
                waitException = "read timeout";
                break;
            }

            const auto result = parser(m_port.readUntil("\r\n", static_cast<int>(deadline.remainingTime())));
            if (!result.exception.isEmpty()) {
                waitException = result.exception;
                break;
            }

            if (const auto untagged = std::get_if<Untagged>(&result.value)) {
                const auto space = untagged->value.indexOf(' ');
                if (space == -1) continue;
                bool numeric{};
                const auto number = untagged->value.first(space).toInt(&numeric);
                const auto tail = untagged->value.sliced(space + 1);
                const auto nextSpace = tail.indexOf(' ');
                const auto name = nextSpace == -1 ? tail : tail.first(nextSpace);
                if (numeric && name == "EXISTS") sequenceNumber = number;
                continue;
            }

            if (const auto tagged = std::get_if<Tagged>(&result.value)) {
                if (tagged->tag != idleTag) throw sol::error(m_port.name() + ": tag mismatch");
                if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
                throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
            }
        }

        checkInterruption();
        if (!m_port.write("DONE\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");

        while (true) {
            const auto result = parser(m_port.readUntil("\r\n", m_timeout));
            checkInterruption();
            if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

            const auto tagged = std::get_if<Tagged>(&result.value);
            if (!tagged) continue;
            if (tagged->tag != idleTag) throw sol::error(m_port.name() + ": tag mismatch");
            if (tagged->code == "OK") break;
            if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
            throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
        }
        if (!waitException.isEmpty()) throw sol::error(m_port.name() + ": " + waitException.toStdString());

        const auto fetchTag = nextTag();
        if (!m_port.write(fetchTag + " FETCH " + QByteArray::number(sequenceNumber) + " BODY.PEEK[]\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");
        QByteArray rxData{};
        const QDeadlineTimer fetchDeadline(m_timeout);
        while (true) {
            const auto header = m_port.peekUntil("\r\n", static_cast<int>(fetchDeadline.remainingTime()));
            const auto result = parser(header);
            if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

            int size{-1};
            if (const auto untagged = std::get_if<Untagged>(&result.value)) {
                const auto space = untagged->value.indexOf(' ');
                if (space != -1) {
                    bool numeric{};
                    untagged->value.first(space).toInt(&numeric);
                    const auto tail = untagged->value.sliced(space + 1);
                    const auto nextSpace = tail.indexOf(' ');
                    const auto name = nextSpace == -1 ? tail : tail.first(nextSpace);
                    if (numeric && name == "FETCH") {
                        const auto openingBrace = untagged->value.lastIndexOf('{');
                        const auto closingBrace = untagged->value.indexOf('}', openingBrace + 1);
                        if (openingBrace == -1 || closingBrace == -1) throw sol::error(m_port.name() + ": invalid imap fetch response");

                        bool validSize{};
                        size = untagged->value.sliced(openingBrace + 1, closingBrace - openingBrace - 1).toInt(&validSize);
                        if (!validSize || size < 0) throw sol::error(m_port.name() + ": invalid imap fetch response");
                    }
                }
            }

            const auto length = header.size() + qMax(0, size);
            if (!std::in_range<int>(length)) throw sol::error(m_port.name() + ": imap fetch response too large");
            rxData = m_port.read(static_cast<int>(length), static_cast<int>(fetchDeadline.remainingTime()));
            if (rxData.isEmpty()) throw sol::error(m_port.name() + ": read timeout");
            if (size >= 0) {
                rxData.remove(0, header.size());
                break;
            }

            if (const auto tagged = std::get_if<Tagged>(&result.value)) {
                if (tagged->tag != fetchTag) throw sol::error(m_port.name() + ": tag mismatch");
                if (tagged->code != "OK" && !tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
                throw sol::error(m_port.name() + ": invalid imap fetch response");
            }
            if (fetchDeadline.hasExpired()) throw sol::error(m_port.name() + ": read timeout");
        }

        if (m_port.readUntil("\r\n", m_timeout).isEmpty()) throw sol::error(m_port.name() + ": read timeout");

        while (true) {
            const auto result = parser(m_port.readUntil("\r\n", m_timeout));
            if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

            const auto tagged = std::get_if<Tagged>(&result.value);
            if (!tagged) continue;
            if (tagged->tag != fetchTag) throw sol::error(m_port.name() + ": tag mismatch");
            if (tagged->code == "OK") break;
            if (!tagged->text.isEmpty()) throw sol::error(m_port.name() + ": " + tagged->text.toStdString());
            throw sol::error(m_port.name() + ": unexpected imap response(" + tagged->code.toStdString() + ")");
        }

        mail = mailParser(rxData);
        if (_from.isEmpty()) break;
        if (mail.header.value("From").toString().contains(_from)) break;
    }

    QVariantList body{};
    body.reserve(mail.body.size());
    for (const auto &part: mail.body) {
        body.append(QVariantHash{
            {"contentType", part.contentType},
            {"data", part.data}
        });
    }

    QVariantList attachments{};
    attachments.reserve(mail.attachments.size());
    for (const auto &attachment: mail.attachments) {
        attachments.append(QVariantHash{
            {"name", attachment.name},
            {"contentType", attachment.contentType},
            {"data", attachment.data}
        });
    }

    return uni_cast<sol::object>(ts, QVariantHash{
        {"header", mail.header},
        {"body", body},
        {"attachments", attachments}
    });
}

void Imap::logout() {
    const auto transaction = m_port.transaction();
    const auto tag = nextTag();
    if (!m_port.write(tag + " LOGOUT\r\n", "utf-8")) throw sol::error(m_port.name() + ": write failed");
}

// private
Imap::Result Imap::parser(const QByteArray &rxData) {
    if (rxData.isEmpty()) return {.value = std::monostate{}, .exception = "read timeout"};

    const auto response = rxData.trimmed();
    // Continuation
    if (response.startsWith('+')) return {.value = Continuation{.value = response.sliced(1).trimmed()}, .exception = {}};
    // Untagged
    if (response.startsWith('*')) return {.value = Untagged{.value = response.sliced(1).trimmed()}, .exception = {}};
    // Tagged
    const auto space1 = response.indexOf(' ');
    if (space1 == -1) return {.value = std::monostate{}, .exception = "invalid imap tagged response"};
    const auto space2 = response.indexOf(' ', space1 + 1);
    if (space2 == -1) return {.value = std::monostate{}, .exception = "invalid imap tagged response"};
    return {.value = Tagged{.tag = response.first(space1), .code = response.sliced(space1 + 1, space2 - space1 - 1), .text = response.sliced(space2 + 1)}, .exception = {}};
}

QByteArray Imap::nextTag() {
    return 'A' + QByteArray::number(m_count++).rightJustified(3, '0');
}

Imap::Mail Imap::mailParser(const QByteArray &rxData) {
    Mail mail{};
    QList<QByteArray> boundaries{{"\r\n\r\n"}};
    qsizetype pos = 0;
    bool first = true;

    while (true) {
        qsizetype start{};
        qsizetype end{};
        QByteArray data = rxData;
        QVariantHash hash{};
        QString key{};
        QVariant value{};

        bool isRoot = false;
        if (boundaries.isEmpty()) break;
        const auto boundary = boundaries.last();
        if (boundary == "\r\n\r\n") {
            boundaries.pop_back();
        } else {
            start = rxData.indexOf(boundary, pos);
            if (start == -1) break;
            end = rxData.indexOf("\r\n", start);
            if (end == -1) break;
            if (rxData.sliced(start, end - start) == boundary + "--") {
                boundaries.pop_back();
                continue;
            }
            start = end + 2;
            end = rxData.indexOf(boundary, start);
            if (end == -1) break;
            data = rxData.sliced(start, end - start);
        }

        const auto separator = data.indexOf("\r\n\r\n");
        const auto headers = data.first(separator + 4).replace("\r\n", "\n");
        auto body = data.sliced(separator + 4);

        for (const auto &header: headers.split('\n')) {
            if (header.contains(':')) {
                if (!key.isEmpty()) {
                    if (value.toByteArray().contains("boundary")) {
                        const auto _value = value.toByteArray();
                        const auto quote1 = _value.indexOf('"', _value.indexOf("boundary"));
                        if (quote1 == -1) continue;
                        const auto quote2 = _value.indexOf('"', quote1 + 1);
                        if (quote2 == -1) continue;
                        boundaries.append("--" + _value.sliced(quote1 + 1, quote2 - quote1 - 1));
                        isRoot = true;
                    }
                    hash[key] = value.toString();
                    key.clear();
                    value.clear();
                }
                const auto comma = header.indexOf(':');
                key = header.first(comma);
                value = header.sliced(comma + 2);
            } else {
                value = value.toString() + " " + header.trimmed();
            }
        }

        if (!key.isEmpty()) {
            if (value.toByteArray().contains("boundary")) {
                const auto _value = value.toByteArray();
                const auto quote1 = _value.indexOf('"', _value.indexOf("boundary"));
                if (quote1 == -1) continue;
                const auto quote2 = _value.indexOf('"', quote1 + 1);
                if (quote2 == -1) continue;
                boundaries.append("--" + _value.sliced(quote1 + 1, quote2 - quote1 - 1));
                isRoot = true;
            }
            hash[key] = value.toString();
        }

        if (!isRoot && !body.isEmpty()) {
            if (hash.value("Content-Transfer-Encoding").toByteArray().contains("base64")) {
                body = QByteArray::fromBase64(body);
            }
            hash["Data"] = body;
        }

        if (first) {
            mail.header = hash;
            mail.header.remove("Data");
            first = false;
        }

        if (hash.contains("Content-Disposition") && hash.contains("Data")) {
            const auto disposition = hash.value("Content-Disposition").toByteArray();
            const auto quote1 = disposition.indexOf('"', disposition.indexOf("filename"));
            if (quote1 != -1) {
                const auto quote2 = disposition.indexOf('"', quote1 + 1);
                if (quote2 != -1) {
                    mail.attachments.append({
                        QString::fromUtf8(rfc2047Parser(disposition.sliced(quote1 + 1, quote2 - quote1 - 1))),
                        hash.value("Content-Type").toString(),
                        hash.value("Data").toByteArray()
                    });
                }
            }
        } else if (hash.contains("Data")) {
            mail.body.append({
                hash.value("Content-Type").toString(),
                hash.value("Data").toByteArray()
            });
        }
        pos = start;
    }

    return mail;
}

QByteArray Imap::rfc2047Parser(const QByteArray &text) {
    static const QRegularExpression re(R"(=\?([^?]+)\?([bBqQ])\?([^?]+)\?=)");
    const auto m = re.match(text);
    if (!m.hasMatch()) return text;

    const QByteArray encoding = m.captured(2).toLatin1().toUpper();
    QByteArray payload = m.captured(3).toLatin1();

    if (encoding == 'B') return QByteArray::fromBase64(payload);
    return QByteArray::fromPercentEncoding(payload.replace('_', ' '), '=');
}
