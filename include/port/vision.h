#ifndef UNICOMM_VISION_H
#define UNICOMM_VISION_H

#include "port/basePort.h"
#include "port/module/imageProcess.h"

class QVideoSink;

class VisionSource;

class Vision final : public BasePort {
    Q_OBJECT

public:
    explicit Vision(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~Vision() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] bool write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) override;

    [[nodiscard]] QVariantList read(int timeout);

private:
    [[nodiscard]] QImage snapshot(int timeout) const;

    QVideoSink *m_videoSink{};
    VisionSource *m_source{};
    // port config
    QJsonObject m_portConfig{};
    ImageProcess m_imageProcess{};
};

#endif //UNICOMM_VISION_H
