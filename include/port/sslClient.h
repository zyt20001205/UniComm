#ifndef UNICOMM_SSLCLIENT_H
#define UNICOMM_SSLCLIENT_H

#include <QAbstractSocket>
#include <QJsonObject>
#include <memory>

#include "basePort.h"
#include "port/module/ringBuffer.h"

class QSslSocket;
class QSslError;

class SslClient final : public BasePort {
    Q_OBJECT

public:
    explicit SslClient(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~SslClient() override;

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
    [[nodiscard]] QString configure();

    void handleStateChanged(QAbstractSocket::SocketState state);

    void handleReadyRead();

    void handleError();

    void handleErrors(const QList<QSslError> &errors);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat = {});

    QSslSocket *m_sslClient{};
    QJsonObject m_portConfig{};
    QString m_sslClientLocalHost{};
    int m_sslClientLocalPort{};
    std::shared_ptr<RingBuffer> m_buffer{};
};

#endif //UNICOMM_SSLCLIENT_H
