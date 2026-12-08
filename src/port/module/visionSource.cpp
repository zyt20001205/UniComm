#include "port/module/visionSource.h"

#include <QCamera>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QScreenCapture>
#include <QVideoFrame>

// public
VisionSource::VisionSource(const QString &source, QVideoSink *sink, QObject *parent)
    : QObject(parent), m_source(source), m_sink(sink) {
}

VisionSource::~VisionSource() {
    if (m_player) {
        disconnect(m_player, nullptr, this, nullptr);
        m_player->setVideoSink(nullptr);
    } else if (m_session) {
        m_session->setVideoSink(nullptr);
    }
    stop();
}

bool VisionSource::isActive() const {
    if (m_player) return m_player->isPlaying() && m_player->error() == QMediaPlayer::NoError;
    if (!m_session) return false;
    if (auto *camera = m_session->camera()) return camera->isActive();
    if (auto *screen = m_session->screenCapture()) return screen->isActive();
    return false;
}

bool VisionSource::isNetwork(const QString &source) {
    return source.startsWith("http://", Qt::CaseInsensitive) || source.startsWith("https://", Qt::CaseInsensitive);
}

bool VisionSource::isValid(const QString &source) {
    if (!isNetwork(source)) return !source.trimmed().isEmpty();
    const QUrl url(source, QUrl::StrictMode);
    return url.isValid() && !url.host().isEmpty();
}

void VisionSource::start() {
    if (isNetwork(m_source)) {
        if (!m_player) {
            m_player = new QMediaPlayer(this);
            connect(m_player, &QMediaPlayer::errorOccurred, this, &VisionSource::errorOccurred);
            connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](const QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::EndOfMedia) emit errorOccurred(QMediaPlayer::NoError, tr("Camera stream ended"));
            });
            m_player->setVideoSink(m_sink);
        }
        if (m_player->error() != QMediaPlayer::NoError || m_player->mediaStatus() == QMediaPlayer::EndOfMedia) stop();
        m_player->setSource(QUrl(m_source));
        m_player->play();
        return;
    }
    if (!m_session) {
        m_session = new QMediaCaptureSession(this);
        m_session->setVideoSink(m_sink);
    }
    if (auto *capture = m_session->screenCapture()) return capture->start();
    if (auto *camera = m_session->camera()) return camera->start();
    for (QScreen *screen: QGuiApplication::screens()) {
        if (screen->name() != m_source) continue;
        auto *capture = new QScreenCapture(this);
        connect(capture, &QScreenCapture::errorOccurred, this, &VisionSource::errorOccurred);
        capture->setScreen(screen);
        m_session->setScreenCapture(capture);
        capture->start();
        return;
    }
    for (const auto &device: QMediaDevices::videoInputs()) {
        if (device.description() != m_source) continue;
        auto *camera = new QCamera(device, this);
        connect(camera, &QCamera::errorOccurred, this, &VisionSource::errorOccurred);
        m_session->setCamera(camera);
        camera->start();
        return;
    }
    emit errorOccurred(QMediaPlayer::NoError, tr("Vision source is unavailable: %1").arg(m_source));
}

void VisionSource::stop() const {
    if (m_player) {
        m_player->stop();
        m_player->setSource({}); // Release the live HTTP connection, not the player.
    } else if (m_session) {
        if (auto *camera = m_session->camera()) camera->stop();
        if (auto *screen = m_session->screenCapture()) screen->stop();
    }
    if (m_sink) m_sink->setVideoFrame({});
}
