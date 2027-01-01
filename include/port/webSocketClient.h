#ifndef UNICOMM_WEBSOCKETCLIENT_H
#define UNICOMM_WEBSOCKETCLIENT_H

#include <QJsonObject>
#include <QUrl>
#include <QWebSocket>
#include <memory>

#include "basePort.h"
#include "port/module/ringBuffer.h"

class UWebSocket;

class WebSocketClient final : public BasePort {
    Q_OBJECT

public:
    explicit WebSocketClient(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~WebSocketClient() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] bool write(const QByteArray &txData, WebSocketMessageType::Value messageType, const QString &logFormat);

protected:
    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    [[nodiscard]] QString configure();

    void handleStateChanged(QAbstractSocket::SocketState state);

    void handleReadyRead(const QByteArray &rxData);

    void handleError();

    void handleErrors(const QList<QSslError> &errors);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat = {});

    UWebSocket *m_webSocketClient{};
    QJsonObject m_portConfig{};
    QUrl m_url{};
    QString m_localHost{};
    int m_localPort{};
    bool m_sslErrorsHandled{};
    std::shared_ptr<RingBuffer> m_buffer{};
};

class UWebSocket final : public QWebSocket {
    Q_OBJECT

public:
    using QWebSocket::QWebSocket;

    [[nodiscard]] bool waitForConnected(int msecs = 30000);
};

#endif //UNICOMM_WEBSOCKETCLIENT_H
