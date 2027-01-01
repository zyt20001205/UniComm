#ifndef UNICOMM_SSLSERVER_H
#define UNICOMM_SSLSERVER_H

#include <QAbstractSocket>
#include <QJsonObject>
#include <memory>

#include "basePort.h"

class QSslServer;
class QSslSocket;
class QSslError;

class SslServer final : public BasePort {
    Q_OBJECT

public:
    explicit SslServer(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~SslServer() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &peerIp, const QString &logFormat);

protected:
    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    [[nodiscard]] QString configure();

    void handleStateChanged(QSslSocket *sslServerPeer, QAbstractSocket::SocketState state);

    void handleNewConnection();

    void handleReadyRead(QSslSocket *sslServerPeer);

    void handleServerError(QAbstractSocket::SocketError error);

    void handleSocketError(const QSslSocket *sslServerPeer, QAbstractSocket::SocketError error);

    void handleSocketErrors(const QSslSocket *sslServerPeer, const QList<QSslError> &errors);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat = {});

    QSslServer *m_sslServer{};
    QJsonObject m_portConfig{};
    QHash<QString, QSslSocket *> m_peerHash{};
    QHash<QString, std::shared_ptr<RingBuffer> > m_bufferHash{};
};

#endif //UNICOMM_SSLSERVER_H
