#ifndef UNICOMM_HID_H
#define UNICOMM_HID_H

#include <QJsonObject>
#include <hidapi.h>
#include <memory>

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

protected:
    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat) override;

    [[nodiscard]] std::shared_ptr<RingBuffer> bufferGet(const QStringList &source) override;

private:
    [[nodiscard]] static QVariant containerId(const QString &path);

    [[nodiscard]] static QVariantHash deviceInfo(const hid_device_info &device);

    bool handleReadyRead();

    void handleLog(LogType::Value type, const QByteArray &data, const QString &logFormat = {});

    hid_device *m_device{};
    QTimer *m_timer{};
    QJsonObject m_portConfig{};
    QVariantHash m_deviceInfo{};
    QByteArray m_inputReport{};
    std::shared_ptr<RingBuffer> m_buffer{};
};

#endif //UNICOMM_HID_H
