#include "core/logModule.h"

#include <QFileInfo>
#include <QPdfWriter>
#include <QSaveFile>
#include <QQuickWidget>
#include <QTextBlock>

#include "core/fileModule.h"
#include "core/globalManager.h"
#include "mainWindow/toastModule.h"

struct LogModule::LogBlockData final : QTextBlockUserData {
    explicit LogBlockData(const QString &text) : message(text) {}

    explicit LogBlockData(const QByteArray &bytes, const QString &format) : data(bytes), format(format), isData(true) {}

    [[nodiscard]] QString text() const {
        if (!isData) return message;
        if (format == "hex") return QString::fromLatin1(data.toHex(' ').toUpper());
        if (format == "ascii") return QString::fromLatin1(data);
        if (format != "raw") return QString::fromUtf8(data);
        static constexpr char16_t hex[] = u"0123456789abcdef";
        QString result(data.size() * 4, Qt::Uninitialized);
        auto *out = result.data();
        for (const quint8 byte: data) {
            *out++ = u'\\';
            *out++ = u'x';
            *out++ = hex[byte >> 4];
            *out++ = hex[byte & 0x0F];
        }
        return result;
    }

    QString message;
    QByteArray data;
    QString format;
    bool isData{};
};

// public
LogModule::LogModule()
    : DockWidget("Log"),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)),
      m_errorFore(g_globalManager->themeGet()["general"].toObject()["dangerFore3"].toString()),
      m_warningFore(g_globalManager->themeGet()["general"].toObject()["warningFore3"].toString()),
      m_infoFore(g_globalManager->themeGet()["general"].toObject()["fore"].toString()) {
    const auto config = g_workspaceConfig["logConfig"].toObject();
    m_timestamp = config["timestamp"].toBool();
    m_wrap = config["wrap"].toBool();
    m_collapseThreshold = config["collapseThreshold"].toInt(m_collapseThreshold);
    m_lineLimit = config["lineLimit"].toInt(config["height"].toInt(m_lineLimit));
    m_font = QFont(config["fontFamily"].toString(), config["fontSize"].toInt());
    setWidget(m_widget);
}

LogModule::~LogModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2 module destructed").arg(timestamp, uniqueName());
}

void LogModule::frontendInit() {
    m_widget->setInitialProperties({{"logModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/core/logModule.qml"));
}

void LogModule::logConfigSave() const {
    auto config = g_workspaceConfig["logConfig"].toObject();
    config.remove("height");
    config["collapseThreshold"] = m_collapseThreshold;
    config["lineLimit"] = m_lineLimit;
    config["timestamp"] = m_timestamp;
    config["wrap"] = m_wrap;
    g_workspaceConfig["logConfig"] = config;
}

void LogModule::logAppend(const LogType::Value type, const QString &prefix, const QString &message) {
    logRender(type, prefix, LogBlockData(message));
}

void LogModule::dataAppend(const LogType::Value type, const QString &prefix, const QByteArray &data, const QString &format) {
    logRender(type, prefix, LogBlockData(data, format));
}

void LogModule::documentSet(const QQuickTextDocument *document) {
    m_textDocument = document->textDocument();
    m_textDocument->setMaximumBlockCount(m_lineLimit);
    connect(this, &LogModule::lineLimitChanged, m_textDocument, &QTextDocument::setMaximumBlockCount);
}

void LogModule::logSave(const QUrl &fileUrl) const {
    auto *toast = g_globalManager->toastModuleGet();
    const QString filePath = fileUrl.toLocalFile();
    const auto suffix = QFileInfo(filePath).suffix().toLower();
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        toast->show(ToastLevel::Error, tr("Log export failed"), filePath);
        return;
    }

    if (suffix == "pdf") {
        QPdfWriter writer(&file);
        m_textDocument->print(&writer);
    } else if (suffix == "txt" || suffix == "html") {
        const auto data = (suffix == "txt" ? m_textDocument->toPlainText() : m_textDocument->toHtml()).toUtf8();
        if (file.write(data) != data.size()) file.cancelWriting();
    } else {
        file.cancelWriting();
    }
    if (file.commit()) {
        toast->show(ToastLevel::Success, tr("Log exported"), filePath, {
                        {.text = tr("Open"), .callback = [fileUrl] { g_globalManager->fileModuleGet()->fileOpenInApplication(fileUrl); }},
                        {.text = tr("Show in Explorer"), .callback = [fileUrl] { g_globalManager->fileModuleGet()->fileOpenInExplorer(fileUrl); }}
                    });
    } else {
        toast->show(ToastLevel::Error, tr("Log export failed"), filePath);
    }
}

QString LogModule::linkTextGet(const int position) const {
    const auto *entry = static_cast<const LogBlockData *>(m_textDocument->findBlock(position).userData());
    return entry ? entry->text() : QString{};
}

// private
void LogModule::logRender(const LogType::Value type, const QString &prefix, const LogBlockData &entry) {
    if (m_pause || !m_textDocument) return;
    const auto size = entry.isData ? entry.data.size() : entry.message.size();
    const bool collapsed = size >= m_collapseThreshold;
    const auto message = collapsed ? QString("<a href='#expand'>[%1 %2 collapsed]</a>").arg(size).arg(entry.isData ? "bytes" : "chars") : entry.text();
    auto line = QString("%1 %2").arg(prefix, message);
    switch (type) {
        case LogType::Error: line = QString("<span style='color:%1'>%2</span>").arg(m_errorFore, line); break;
        case LogType::Warning: line = QString("<span style='color:%1'>%2</span>").arg(m_warningFore, line); break;
        case LogType::Info: line = QString("<span style='color:%1'>%2</span>").arg(m_infoFore, line); break;
        case LogType::Transmit:
        case LogType::Receive: break;
    }
    if (m_timestamp) line.prepend(QString("[%1] ").arg(QDateTime::currentDateTime().toString("HH:mm:ss.zzz")));
    emit appendText(line);
    if (collapsed) m_textDocument->lastBlock().setUserData(new LogBlockData(entry));
}
