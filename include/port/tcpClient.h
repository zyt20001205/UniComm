#ifndef UNICOMM_TCPCLIENT_H
#define UNICOMM_TCPCLIENT_H

#include <QAbstractSocket>
#include <QJsonObject>
#include <memory>

#include "basePort.h"
#include "port/module/ringBuffer.h"

class QTcpSocket;

class TcpClient final : public BasePort {
    Q_OBJECT

public:
    explicit TcpClient(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~TcpClient() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

protected:
    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    void handleStateChanged(QAbstractSocket::SocketState state);

    void handleReadyRead();

    void handleError();

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat = {});

    QTcpSocket *m_tcpClient{};
    QJsonObject m_portConfig{};
    QString m_tcpClientLocalHost{};
    int m_tcpClientLocalPort{};
    std::shared_ptr<RingBuffer> m_buffer{};
};

#endif //UNICOMM_TCPCLIENT_H
