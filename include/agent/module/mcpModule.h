#ifndef UNICOMM_MCPMODULE_H
#define UNICOMM_MCPMODULE_H

#include <QFuture>
#include <QHash>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QVariantHash>
#include <QUrl>

struct ToolResult;

class McpModule final : public QObject {
    Q_OBJECT

public:
    explicit McpModule(const QJsonObject &mcpConfig, QObject *parent = nullptr);

    ~McpModule() override = default;

    void initialize();

    [[nodiscard]] QString serverInsert(const QUrl &serverUrl);

    void serverRemove(const QUrl &serverUrl);

    void enabledSet(const QUrl &serverUrl, bool enabled);

    [[nodiscard]] QFuture<ToolResult> toolExecute(const QString &name, const QString &arguments);

    [[nodiscard]] bool toolContains(const QString &name) const;

    [[nodiscard]] bool toolReadOnly(const QString &name) const;

    [[nodiscard]] QVariantList serversGet() const;

signals:
    void serversChanged();

    void registerTools(const QJsonArray &tools);

private:
    static constexpr auto StatelessVersion = "2026-07-28";
    static constexpr auto StatefulVersion = "2025-11-25";

    struct Response {
        QByteArray buffer{};
        QJsonObject object{};
        bool eventStream{};
    };

    struct Server {
        QVariantHash details;
        QString protocolVersion{StatelessVersion};
        QByteArray sessionId{};
    };

    struct Tool {
        QUrl serverUrl{};
        QString name{};
        QJsonObject definition{};
        bool readOnly{};
    };

    void serverDiscover(const QUrl &serverUrl);

    void serverInitialize(const QUrl &serverUrl);

    void serverNotify(const QUrl &serverUrl, const QJsonObject &result);

    void serverUpdate(const QUrl &serverUrl, const QJsonObject &result);

    void toolsGet(const QUrl &serverUrl, const QString &cursor);

    void toolsRemove(const QUrl &serverUrl);

    void toolsRegister();

    [[nodiscard]] QFuture<QJsonObject> request(const QUrl &serverUrl, const QString &method, QJsonObject params, const QString &name = {});

    [[nodiscard]] static QByteArray headerValueGet(const QString &value);

    static void responseRead(Response &response, int id, bool finished);

    QMap<QUrl, Server> m_servers{};
    QHash<QString, Tool> m_tools{};
    int m_id = 0;
};

#endif //UNICOMM_MCPMODULE_H
