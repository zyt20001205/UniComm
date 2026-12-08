#include "port/module/visionSource.h"

#include <QCamera>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QScreenCapture>
#include <QVideoFrame>

// public
VisionSource::VisionSource(QVideoSink *sink, QObject *parent)
    : QObject(parent), m_sink(sink) {
}

VisionSource::~VisionSource() {
    if (m_player) {
        disconnect(m_player, nullptr, this, nullptr);
        m_player->setVideoSink(nullptr);
        m_player->stop();
    } else if (m_session) {
        m_session->setVideoSink(nullptr);
        if (auto *camera = m_session->camera()) camera->stop();
        if (auto *screen = m_session->screenCapture()) screen->stop();
    }
    if (m_sink) m_sink->setVideoFrame({});
}

bool VisionSource::isActive() const {
    if (m_player) return m_player->isPlaying();
    if (!m_session) return false;
    if (auto *camera = m_session->camera()) return camera->isActive();
    if (auto *screen = m_session->screenCapture()) return screen->isActive();
    return false;
}

bool VisionSource::isNetwork(const QString &source) {
    return source.startsWith("http://", Qt::CaseInsensitive) || source.startsWith("https://", Qt::CaseInsensitive);
}

bool VisionSource::isValid(const QString &source) {
    const QUrl url(source, QUrl::StrictMode);
    return isNetwork(source) && url.isValid() && !url.host().isEmpty();
}

void VisionSource::start(const QString &source) {
    if (isNetwork(source)) {
        m_player = new QMediaPlayer(this);
        connect(m_player, &QMediaPlayer::errorOccurred, this, &VisionSource::errorOccurred);
        connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](const QMediaPlayer::MediaStatus status) {
            if (status == QMediaPlayer::EndOfMedia) emit errorOccurred(QMediaPlayer::NoError, tr("Camera stream ended"));
        });
        m_player->setVideoSink(m_sink);
        m_player->setSource(QUrl(source));
        m_player->play();
        return;
    }
    m_session = new QMediaCaptureSession(this);
    m_session->setVideoSink(m_sink);
    for (QScreen *screen: QGuiApplication::screens()) {
        if (screen->name() != source) continue;
        auto *capture = new QScreenCapture(this);
        connect(capture, &QScreenCapture::errorOccurred, this, &VisionSource::errorOccurred);
        capture->setScreen(screen);
        m_session->setScreenCapture(capture);
        capture->start();
        return;
    }
    for (const auto &device: QMediaDevices::videoInputs()) {
        if (device.description() != source) continue;
        auto *camera = new QCamera(device, this);
        connect(camera, &QCamera::errorOccurred, this, &VisionSource::errorOccurred);
        m_session->setCamera(camera);
        camera->start();
        return;
    }
    emit errorOccurred(QMediaPlayer::NoError, tr("Vision source is unavailable: %1").arg(source));
}
