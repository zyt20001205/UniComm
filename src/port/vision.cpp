#include "port/vision.h"

#include <QBuffer>
#include <QCameraDevice>
#include <QMediaDevices>
#include <QScreen>
#include <QTimer>
#include <QVideoFrame>
#include <QtConcurrentRun>

#include "port/module/visionSource.h"

// public
QStringList Vision::screens() {
    QStringList devices{};
    for (const auto *screen: QGuiApplication::screens()) devices.append(screen->name());
    return devices;
}

QStringList Vision::cameras() {
    QStringList devices{};
    for (const auto &camera: QMediaDevices::videoInputs()) devices.append(camera.description());
    return devices;
}

Vision::Vision(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
    m_imageProcess.configSet(m_portConfig);
}

Vision::~Vision() {
    close();
    m_future.waitForFinished();
}

PortType::Value Vision::type() {
    return PortType::Vision;
}

QJsonObject Vision::config() {
    return m_portConfig;
}

bool Vision::open() {
    if (!m_source) {
        m_videoSink = new QVideoSink(this);
        m_source = new VisionSource(m_portConfig["source"].toString(), m_videoSink, this);
        connect(m_videoSink, &QVideoSink::videoFrameChanged, this, &Vision::process);
        connect(m_source, &VisionSource::errorOccurred, this, [this](int, const QString &reason) {
            clear();
            emit refreshPort(m_portConfig["portName"].toString(), false);
            emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), reason);
        });
    } else if (m_source->isActive() && m_videoSink->videoFrame().isValid()) return true;

    QEventLoop loop;
    bool failed = false;
    connect(m_source, &VisionSource::errorOccurred, &loop, [&] {
        failed = true;
        loop.quit();
    });
    connect(m_videoSink, &QVideoSink::videoFrameChanged, &loop, [&loop](const QVideoFrame &frame) {
        if (frame.isValid()) loop.quit();
    });
    m_source->start();
    QTimer::singleShot(30000, &loop, &QEventLoop::quit);
    if (!failed && !m_videoSink->videoFrame().isValid()) loop.exec();
    if (failed) return false;
    if (!m_videoSink->videoFrame().isValid()) {
        m_source->stop();
        emit refreshPort(m_portConfig["portName"].toString(), false);
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), tr("First frame timed out"));
        return false;
    }

    emit refreshPort(m_portConfig["portName"].toString(), true);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "opened");
    return true;
}

void Vision::close() {
    if (m_source) m_source->stop();
    clear();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void Vision::clear() {
    ++m_generation;
    m_result = {};
}

QVariantHash Vision::info() {
    return {};
}

Vision::Result Vision::read(const int timeout) {
    if (!m_source || !m_source->isActive()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const bool ready = waitForReadyRead(timeout);
    // preview follows capture, not recognition
    if (m_result.frame.isEmpty() && m_source->isActive()) {
        QBuffer buffer(&m_result.frame);
        buffer.open(QIODevice::WriteOnly);
        if (!m_videoSink->videoFrame().toImage().save(&buffer, "JPEG")) m_result.frame.clear();
    }
    if (!ready) return {.recognition = {}, .frame = m_result.frame};
    return m_result;
}

// private
void Vision::process() {
    m_result.frame.clear();
    if (m_future.isRunning()) return;
    const auto image = m_videoSink->videoFrame().toImage();
    if (image.isNull()) return;

    m_future = QtConcurrent::run([this, image] {
        QVariantList recognition{};
        try {
            for (const auto &region: m_imageProcess.process(image)) recognition.append(region.result);
        } catch (const std::exception &error) {
            recognition.append(QVariantHash{{"text", QString::fromUtf8(error.what())}, {"items", QVariantList{}}});
        }
        return recognition;
    });
    m_future.then(this, [this, generation = m_generation](const QVariantList &recognition) {
        if (generation != m_generation || !m_source->isActive()) return;
        m_result.recognition = recognition;
        emit readyRead();
    });
}

bool Vision::waitForReadyRead(const int timeout) const {
    if (timeout == 0) return true;
    QEventLoop loop;
    connect(this, &BasePort::readyRead, &loop, &QEventLoop::quit);
    connect(this, &BasePort::refreshPort, &loop, [&loop](const QString &, const bool active) {
        if (!active) loop.exit(1);
    });
    if (timeout > 0) QTimer::singleShot(timeout, &loop, [&loop] { loop.exit(1); });
    return loop.exec() == 0;
}
