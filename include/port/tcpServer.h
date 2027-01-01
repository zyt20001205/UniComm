#ifndef UNICOMM_TCPSERVER_H
#define UNICOMM_TCPSERVER_H

#include <QAbstractSocket>
#include <QJsonObject>
#include <memory>

#include "basePort.h"

class QTcpServer;
class QTcpSocket;

class TcpServer final : public BasePort {
    Q_OBJECT

public:
    explicit TcpServer(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~TcpServer() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &peerIp, const QString &logFormat);

protected:
    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    void handleStateChanged(QTcpSocket *tcpServerPeer, QAbstractSocket::SocketState state);

    void handleNewConnection();

    void handleReadyRead(QTcpSocket *tcpServerPeer);

    void handleServerError(QAbstractSocket::SocketError error);

    void handleSocketError(const QTcpSocket *tcpServerPeer, QAbstractSocket::SocketError error);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat = {});

    QTcpServer *m_tcpServer{};
    QJsonObject m_portConfig{};
    QHash<QString, QTcpSocket *> m_peerHash{};
    QHash<QString, std::shared_ptr<RingBuffer> > m_bufferHash{};
};

#endif //UNICOMM_TCPSERVER_H
