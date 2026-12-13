#ifndef UNICOMM_IMAP_H
#define UNICOMM_IMAP_H

#include <QPointer>
#include <QVariantHash>
#include <sol/object.hpp>
#include <variant>

class BasePort;
class LuaInterpreter;

class Imap final : public QObject {
    Q_OBJECT

public:
    static void bind(LuaInterpreter *interpreter);

    explicit Imap(QObject *parent = nullptr);

    ~Imap() override = default;

    void init(const std::string &portName, std::optional<int> timeout);

    void login(const std::string &username, const std::string &password);

    [[nodiscard]] sol::object receive(sol::this_state ts, const std::optional<std::string> &from, std::optional<int> timeout);

    void logout();

private:
    struct Untagged {
        QByteArray value{};
    };

    struct Continuation {
        QByteArray value{};
    };

    struct Tagged {
        QByteArray tag{};
        QByteArray code{};
        QByteArray text{};
    };

    struct Result {
        std::variant<std::monostate, Untagged, Continuation, Tagged> value{};
        QString exception{};
    };

    struct MailBody {
        QString contentType{};
        QByteArray data{};
    };

    struct MailAttachment {
        QString name{};
        QString contentType{};
        QByteArray data{};
    };

    struct Mail {
        QVariantHash header{};
        QList<MailBody> body{};
        QList<MailAttachment> attachments{};
    };

    [[nodiscard]] static Result parser(const QByteArray &rxData);

    [[nodiscard]] QByteArray nextTag();

    [[nodiscard]] static Mail mailParser(const QByteArray &rxData);

    [[nodiscard]] static QByteArray rfc2047Parser(const QByteArray &text);

    std::string m_portName{};
    int m_timeout{};
    QPointer<BasePort> m_port{};
    int m_count{};
};

#endif //UNICOMM_IMAP_H
