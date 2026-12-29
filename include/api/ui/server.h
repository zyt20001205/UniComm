#ifndef UNICOMM_UI_SERVER_H
#define UNICOMM_UI_SERVER_H

#include <QFileInfo>
#include <QHttpServer>
#include <QJsonValue>
#include <QPointer>
#include <QUrl>

class QWebSocket;
struct WebOptions;

struct WebRequest {
    QPointer<QWebSocket> socket;
    QJsonValue id;
};

class UiServer final : public QObject {
    Q_OBJECT

public:
    UiServer(const QUrl &source, const QStringList &names, const WebOptions &options, QObject *parent = nullptr);

    [[nodiscard]] QUrl url() const { return m_url; }

    void handleResponse(const WebRequest &request, const QVariant &value, const QString &error);

    void handleNotification(const QString &name, const QVariantList &args);

signals:
    void request(const WebRequest &request, const QString &name, const QVariantList &args);

    void broadcast(const QString &message);

private:
    [[nodiscard]] static QHostAddress addressGet(bool lan);

    [[nodiscard]] bool accepts(const QHttpServerRequest &request) const;

    [[nodiscard]] QHttpServerResponse resourceHandle(const QHttpServerRequest &request) const;

    [[nodiscard]] QHttpServerResponse resourceGet(const QString &path) const;

    void handleNewConnection();

    void handleTextMessage(QWebSocket *socket, const QString &message);

    static void handleError(QWebSocket *socket, const QJsonValue &id, int code, const QString &message);

    QHttpServer m_httpServer{};
    QUrl m_url{};
    QFileInfo m_source{};
    QStringList m_names{};
};

#endif //UNICOMM_UI_SERVER_H
