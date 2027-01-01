#ifndef UNICOMM_WEBSOCKETSERVER_H
#define UNICOMM_WEBSOCKETSERVER_H

#include <QAbstractSocket>
#include <QJsonObject>
#include <memory>

#include "basePort.h"

class QSslSocket;
class QSslError;
class QWebSocket;
class QWebSocketServer;

class WebSocketServer final : public BasePort {
    Q_OBJECT

public:
    explicit WebSocketServer(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~WebSocketServer() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] bool write(const QByteArray &txData, WebSocketMessageType::Value messageType, const QString &peerIp, const QString &logFormat);

protected:
    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    [[nodiscard]] QString configure();

    void handleStateChanged(QWebSocket *webSocketServerPeer, QAbstractSocket::SocketState state);

    void handleNewConnection();

    void handleReadyRead(QWebSocket *webSocketServerPeer, const QByteArray &rxData);

    void handleServerError();

    void handleSocketError(const QWebSocket *webSocketServerPeer, QAbstractSocket::SocketError error);

    void handleSocketErrors(const QSslSocket *webSocketServerPeer, const QList<QSslError> &errors);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat = {});

    QWebSocketServer *m_webSocketServer{};
    QJsonObject m_portConfig{};
    QHash<QString, QWebSocket *> m_peerHash{};
    QHash<QString, std::shared_ptr<RingBuffer> > m_bufferHash{};
};

#endif //UNICOMM_WEBSOCKETSERVER_H
