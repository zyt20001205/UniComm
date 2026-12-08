#ifndef UNICOMM_VISIONSOURCE_H
#define UNICOMM_VISIONSOURCE_H

#include <QPointer>
#include <QVideoSink>

class QMediaCaptureSession;
class QMediaPlayer;

class VisionSource final : public QObject {
    Q_OBJECT

public:
    explicit VisionSource(QVideoSink *sink, QObject *parent);

    ~VisionSource() override;

    [[nodiscard]] QVideoSink *sink() const { return m_sink; }

    [[nodiscard]] bool isActive() const;

    [[nodiscard]] static bool isNetwork(const QString &source);

    [[nodiscard]] static bool isValid(const QString &source);

    void start(const QString &source);

signals:
    void errorOccurred(int code, const QString &reason);

private:
    QPointer<QVideoSink> m_sink;
    QMediaCaptureSession *m_session{};
    QMediaPlayer *m_player{};
};

#endif //UNICOMM_VISIONSOURCE_H
