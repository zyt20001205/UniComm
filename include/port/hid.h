#ifndef UNICOMM_HID_H
#define UNICOMM_HID_H

#include <QJsonObject>
#include <hidapi.h>

#include "basePort.h"
#include "port/module/ringBuffer.h"

class QTimer;

class Hid final : public BasePort {
    Q_OBJECT

public:
    [[nodiscard]] static QVariantList enumerate();

    explicit Hid(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~Hid() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) override;

    [[nodiscard]] QByteArray read(int length, int timeout, const QString &logFormat, bool peek) override;

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout, const QString &logFormat, bool peek) override;

private:
    [[nodiscard]] static QVariant containerId(const QString &path);

    [[nodiscard]] static QVariantHash deviceInfo(const hid_device_info &device);

    bool handleReadyRead(int timeout, const QString &logFormat);

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat);

    hid_device *m_device{};
    QTimer *m_timer{};
    QJsonObject m_portConfig{};
    QVariantHash m_deviceInfo{};
    QByteArray m_inputReport{};
    RingBuffer m_buffer;
};

#endif //UNICOMM_HID_H
