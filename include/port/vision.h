#ifndef UNICOMM_VISION_H
#define UNICOMM_VISION_H

#include <QFuture>

#include "port/basePort.h"
#include "port/module/imageProcess.h"

class QVideoSink;

class VisionSource;

class Vision final : public BasePort {
    Q_OBJECT

public:
    struct Result {
        QVariantList recognition;
        QByteArray frame;
    };

    [[nodiscard]] static QStringList screens();

    [[nodiscard]] static QStringList cameras();

    explicit Vision(const QJsonObject &portConfig, QObject *parent = nullptr);

    ~Vision() override;

    [[nodiscard]] PortType::Value type() override;

    [[nodiscard]] QJsonObject config() override;

    [[nodiscard]] bool open() override;

    void close() override;

    void clear() override;

    [[nodiscard]] QVariantHash info() override;

    [[nodiscard]] Result read(int timeout);

private:
    void process();

    [[nodiscard]] bool waitForReadyRead(int timeout) const;

    QVideoSink *m_videoSink{};
    VisionSource *m_source{};
    Result m_result{};
    QFuture<QVariantList> m_future{};
    quint64 m_generation{};
    // port config
    QJsonObject m_portConfig{};
    ImageProcess m_imageProcess{};
};

#endif //UNICOMM_VISION_H
