#include "port/vision.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTimer>
#include <QVideoFrame>

#include "globals.h"
#include "port/module/visionSource.h"

// public
Vision::Vision(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
    m_imageProcess.configSet(m_portConfig);
}

Vision::~Vision() {
    close();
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
        connect(m_source, &VisionSource::errorOccurred, this, [this](int, const QString &reason) {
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
}

QVariantHash Vision::info() {
    return {};
}

bool Vision::write(const QByteArray &txData, const QString &, const QString &) {
    if (!m_source || !m_source->isActive()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const auto arguments = QProcess::splitCommand(QString::fromUtf8(txData));
    if (arguments.isEmpty()) return false;
    const auto command = arguments.constFirst().toLower();
    if (command != "bundle" && command != "processed" && command != "raw" && command != "roi") return false;
    const auto rawImage = snapshot(30000);
    if (rawImage.isNull()) return {};

    const auto absolutePath = [](const QString &path) {
        return QDir::isAbsolutePath(path) ? QDir::cleanPath(path) : QDir(g_workspaceUrl.toLocalFile()).absoluteFilePath(path);
    };
    const auto imageSave = [&absolutePath](const QImage &image, const QString &path) {
        const auto filePath = absolutePath(path);
        if (!QDir().mkpath(QFileInfo(filePath).absolutePath())) return false;
        return image.save(filePath);
    };

    if (command == "raw") {
        if (arguments.size() > 2) return false;
        return imageSave(rawImage, arguments.value(1, "raw.png"));
    }

    if (command == "bundle") {
        if (arguments.size() > 2) return false;
        const auto results = m_imageProcess.process(rawImage);
        const auto directoryPath = absolutePath(arguments.value(1, "bundle"));
        if (!QDir().mkpath(directoryPath)) return false;
        const QDir directory(directoryPath);
        if (!rawImage.save(directory.filePath("raw.png"))) return false;

        QVariantList recognitionResults{};
        for (int i = 0; i < results.size(); ++i) {
            const auto &result = results.at(i);
            if (!result.roiFrame.save(directory.filePath(QString("roi-%1.png").arg(i + 1)))) return false;
            if (!result.pipelineFrame.save(directory.filePath(QString("processed-%1.png").arg(i + 1)))) return false;
            recognitionResults.append(result.result);
        }

        const QJsonObject metadata{
            {"width", rawImage.width()},
            {"height", rawImage.height()},
            {"results", QJsonArray::fromVariantList(recognitionResults)}
        };
        QFile resultFile(directory.filePath("result.json"));
        if (!resultFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        const auto data = QJsonDocument(metadata).toJson(QJsonDocument::Indented);
        return resultFile.write(data) == data.size();
    }

    if (arguments.size() < 2 || arguments.size() > 3) return false;
    bool indexValid = false;
    const int index = arguments.at(1).toInt(&indexValid) - 1;
    if (!indexValid || index < 0) return false;
    const auto results = m_imageProcess.process(rawImage);
    if (index >= results.size()) return false;
    const auto defaultPath = QString("%1-%2.png").arg(command).arg(index + 1);
    const auto &image = command == "roi" ? results.at(index).roiFrame : results.at(index).pipelineFrame;
    return imageSave(image, arguments.value(2, defaultPath));
}

QVariantList Vision::read(const int timeout) {
    if (!m_source || !m_source->isActive()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const auto rawImage = timeout == 0 ? m_videoSink->videoFrame().toImage() : snapshot(timeout);
    if (rawImage.isNull()) return {};

    QVariantList results{};
    for (const auto &result: m_imageProcess.process(rawImage)) results.append(result.result);
    return results;
}

// private
QImage Vision::snapshot(const int timeout) const {
    QEventLoop loop;
    QImage image{};
    connect(m_source, &VisionSource::errorOccurred, &loop, &QEventLoop::quit);
    connect(m_videoSink, &QVideoSink::videoFrameChanged, &loop, [&loop, &image](const QVideoFrame &frame) {
        image = frame.toImage();
        loop.quit();
    });
    if (timeout > 0) QTimer::singleShot(timeout, &loop, &QEventLoop::quit);
    loop.exec();
    return image;
}
