#include "api/ui/webBridge.h"

#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QTcpServer>

#include <stdexcept>

// public
UiWebBridge::UiWebBridge(const QUrl &source, QObject *parent)
    : QObject(parent), m_source(source.toLocalFile()) {
    if (!m_source.isFile() || !m_source.isReadable() || m_source.isSymLink()) throw std::runtime_error("cannot read web page: " + m_source.filePath().toStdString());
    const auto suffix = m_source.suffix().toLower();
    if (suffix != "html" && suffix != "htm") throw std::runtime_error("expected an HTML file");

    if (!m_httpServer.route("/.*", QHttpServerRequest::Method::Get, this, &UiWebBridge::resourceHandle))
        throw std::runtime_error("failed to register web resources");

    auto *listener = new QTcpServer(&m_httpServer);
    if (!listener->listen(QHostAddress::LocalHost, 0)) throw std::runtime_error(listener->errorString().toStdString());
    if (!m_httpServer.bind(listener)) throw std::runtime_error("failed to bind web server");
    m_url = QUrl(QString("http://127.0.0.1:%1/").arg(listener->serverPort()));
}

// private
QHttpServerResponse UiWebBridge::resourceHandle(const QHttpServerRequest &request) const {
    using StatusCode = QHttpServerResponse::StatusCode;
    if (request.headers().value("Host") != m_url.authority().toLatin1()) return StatusCode::Forbidden;

    const auto path = request.url().path();
    const auto name = path == "/" ? m_source.fileName() : path.sliced(1);
    if (name.contains(':') || name.contains('\\') || name.contains(QChar::Null)) return StatusCode::Forbidden;

    // check each component because Windows junctions can redirect a parent directory
    QFileInfo file(m_source.absolutePath());
    for (const auto &part: name.split('/')) {
        if (part.isEmpty() || part.startsWith('.')) return StatusCode::Forbidden;
        file.setFile(file.filePath() + '/' + part);
        if (file.isSymLink() || file.isJunction()) return StatusCode::Forbidden;
    }
    if (!file.isFile()) return StatusCode::NotFound;
    return QHttpServerResponse::fromFile(file.filePath());
}
