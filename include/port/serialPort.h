#ifndef UNICOMM_SERIALPORT_H
#define UNICOMM_SERIALPORT_H

#include <QJsonObject>
#include <memory>

#include "basePort.h"
#include "port/module/ringBuffer.h"

class QSerialPort;

class SerialPort final : public BasePort {
    Q_OBJECT

public:
    [[nodiscard]] static QVariantList enumerate();

    explicit SerialPort(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~SerialPort() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

protected:
    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    void handleReadyRead();

    void handleError();

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat = {});

    QSerialPort *m_serialPort{};
    QJsonObject m_portConfig{};
    std::shared_ptr<RingBuffer> m_buffer{};
};

#endif //UNICOMM_SERIALPORT_H
