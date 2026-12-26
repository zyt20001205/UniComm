#ifndef UNICOMM_HID_H
#define UNICOMM_HID_H

#include <QJsonObject>
#include <hidapi.h>

#include "basePort.h"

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

    void clear() override {}

private:
    [[nodiscard]] static QVariant containerId(const QString &path);

    [[nodiscard]] static QVariantHash deviceInfo(const hid_device_info &device);

    hid_device *m_device{};
    QJsonObject m_portConfig{};
    QVariantHash m_deviceInfo{};
};

#endif //UNICOMM_HID_H
