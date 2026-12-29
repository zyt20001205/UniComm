#ifndef UNICOMM_WEBSOCKETCLIENT_H
#define UNICOMM_WEBSOCKETCLIENT_H

#include <QJsonObject>
#include <QUrl>
#include <QWebSocket>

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

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) override;

    [[nodiscard]] bool write(const QByteArray &txData, WebSocketMessageType::Value messageType, const QString &logFormat, const QString &txSuffix);

    [[nodiscard]] QByteArray read(int length, int timeout, const QString &logFormat, bool peek) override;

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout, const QString &logFormat, bool peek) override;

private:
    [[nodiscard]] QString configure();

    void handleStateChanged(QAbstractSocket::SocketState state);

    void handleReadyRead(const QByteArray &rxData);

    void handleError();

    void handleErrors(const QList<QSslError> &errors);

    [[nodiscard]] bool handleWrite(const QByteArray &f_txData, WebSocketMessageType::Value messageType);

    [[nodiscard]] QByteArray handleRead(int length, int timeout, bool peek);

    [[nodiscard]] QByteArray handleReadUntil(const QByteArray &text, int timeout, bool peek);

    void handleLog(LogType::Value type, const QByteArray &data);

    UWebSocket *m_webSocketClient{};
    QJsonObject m_portConfig{};
    QUrl m_url{};
    QString m_localHost{};
    int m_localPort{};
    bool m_sslErrorsHandled{};
    RingBuffer m_buffer;
};

class UWebSocket final : public QWebSocket {
    Q_OBJECT

public:
    using QWebSocket::QWebSocket;

    [[nodiscard]] bool waitForConnected(int msecs = 30000);

    bool waitForReadyRead(int msecs = 30000);

    static bool waitForReadyRead(QWebSocket *socket, int msecs);
};

#endif //UNICOMM_WEBSOCKETCLIENT_H
