#ifndef UNICOMM_VISIONSOURCE_H
#define UNICOMM_VISIONSOURCE_H

#include <QPointer>
#include <QVideoSink>

class QMediaCaptureSession;
class QMediaPlayer;

class VisionSource final : public QObject {
    Q_OBJECT

public:
    VisionSource(const QString &source, QVideoSink *sink, QObject *parent);

    ~VisionSource() override;

    [[nodiscard]] const QString &source() const { return m_source; }

    [[nodiscard]] QVideoSink *sink() const { return m_sink; }

    [[nodiscard]] bool isActive() const;

    [[nodiscard]] static bool isNetwork(const QString &source);

    [[nodiscard]] static bool isValid(const QString &source);

    void start();

    void stop() const;

signals:
    void errorOccurred(int code, const QString &reason);

private:
    QString m_source;
    QPointer<QVideoSink> m_sink;
    QMediaCaptureSession *m_session{};
    QMediaPlayer *m_player{};
};

#endif //UNICOMM_VISIONSOURCE_H
