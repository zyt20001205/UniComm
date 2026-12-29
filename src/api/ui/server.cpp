#include "api/ui/server.h"

#include <QFile>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QTcpServer>
#include <QWebSocket>
#include <stdexcept>

#include "api/ui/web.h"

// public
UiServer::UiServer(const QUrl &source, const QStringList &names, const WebOptions &options, QObject *parent)
    : QObject(parent), m_source(source.toLocalFile()), m_names(names) {
    if (!m_source.isFile() || !m_source.isReadable() || m_source.isSymLink()) throw std::runtime_error("cannot read web page: " + m_source.filePath().toStdString());
    const auto suffix = m_source.suffix().toLower();
    if (suffix != "html" && suffix != "htm") throw std::runtime_error("expected an HTML file");

    if (!m_httpServer.route("/.*", QHttpServerRequest::Method::Get, this, &UiServer::resourceHandle))
        throw std::runtime_error("failed to register web resources");
    m_httpServer.addWebSocketUpgradeVerifier(this, [this](const QHttpServerRequest &request) {
        const auto origin = m_url.adjusted(QUrl::RemovePath).toEncoded();
        if (request.url().path() != "/bridge" || !accepts(request) || request.headers().value("Origin") != origin)
            return QHttpServerWebSocketUpgradeResponse::deny();
        return QHttpServerWebSocketUpgradeResponse::accept();
    });
    connect(&m_httpServer, &QHttpServer::newWebSocketConnection, this, &UiServer::handleNewConnection);

    auto *listener = new QTcpServer(&m_httpServer);
    if (!listener->listen(addressGet(options.lan), options.port)) throw std::runtime_error(listener->errorString().toStdString());
    if (!m_httpServer.bind(listener)) throw std::runtime_error("failed to bind web server");
    m_url = QUrl("http://" + listener->serverAddress().toString() + '/');
    if (listener->serverPort() != 80) m_url.setPort(listener->serverPort());
}

void UiServer::handleResponse(const WebRequest &request, const QVariant &value, const QString &error) {
    auto *socket = request.socket.data();
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) return;
    if (!error.isEmpty()) return handleError(socket, request.id, -32000, error);
    const QJsonObject message{{"jsonrpc", "2.0"}, {"id", request.id}, {"result", QJsonValue::fromVariant(value)}};
    socket->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

void UiServer::handleNotification(const QString &name, const QVariantList &args) {
    const QJsonObject message{{"jsonrpc", "2.0"}, {"method", name}, {"params", QJsonArray::fromVariantList(args)}};
    emit broadcast(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

// private
QHostAddress UiServer::addressGet(const bool lan) {
    if (!lan) return QHostAddress::LocalHost;

    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const auto type: {QNetworkInterface::Wifi, QNetworkInterface::Ethernet}) {
        for (const auto &adapter: interfaces) {
            if (adapter.type() != type || !adapter.flags().testFlag(QNetworkInterface::IsRunning)) continue;
            for (const auto &entry: adapter.addressEntries()) {
                const auto ip = entry.ip();
                if (ip.protocol() == QAbstractSocket::IPv4Protocol && ip.isPrivateUse()) return ip;
            }
        }
    }
    throw std::runtime_error("no private IPv4 address on Wi-Fi or Ethernet");
}

bool UiServer::accepts(const QHttpServerRequest &request) const {
    return request.headers().value("Host") == m_url.authority().toLatin1();
}

QHttpServerResponse UiServer::resourceHandle(const QHttpServerRequest &request) const {
    if (!accepts(request)) return QHttpServerResponse::StatusCode::Forbidden;
    auto page = resourceGet(request.url().path());
    auto headers = page.headers();
    headers.append("Cache-Control", "no-store");
    headers.append("X-Frame-Options", "DENY");
    page.setHeaders(headers);
    return page;
}

QHttpServerResponse UiServer::resourceGet(const QString &path) const {
    using StatusCode = QHttpServerResponse::StatusCode;
    if (path == "/bridge.js") {
        QFile script(":/web/bridge.js");
        if (!script.open(QIODevice::ReadOnly)) return StatusCode::InternalServerError;
        const auto names = QJsonDocument(QJsonArray::fromStringList(m_names)).toJson(QJsonDocument::Compact);
        return {"text/javascript; charset=utf-8", script.readAll().replace("__NAMES__", names)};
    }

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

void UiServer::handleNewConnection() {
    while (auto connection = m_httpServer.nextPendingWebSocketConnection()) {
        auto *socket = connection.release();
        socket->setParent(this);
        connect(this, &UiServer::broadcast, socket, &QWebSocket::sendTextMessage);
        connect(socket, &QWebSocket::textMessageReceived, this, [this, socket](const QString &message) {
            handleTextMessage(socket, message);
        });
        connect(socket, &QWebSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void UiServer::handleTextMessage(QWebSocket *socket, const QString &message) {
    QJsonParseError error;
    const auto data = QJsonDocument::fromJson(message.toUtf8(), &error).object();
    if (error.error != QJsonParseError::NoError) return handleError(socket, {}, -32700, "Parse error");
    const auto id = data.value("id");
    if (data["jsonrpc"] != "2.0" || !data["method"].isString() || (!id.isDouble() && !id.isString()))
        return handleError(socket, {}, -32600, "Invalid request");
    const auto name = data["method"].toString();
    if (!m_names.contains(name)) return handleError(socket, id, -32601, "Unknown handler: " + name);
    if (data.contains("params") && !data["params"].isArray()) return handleError(socket, id, -32602, "Expected positional arguments");

    emit request({socket, id}, name, data["params"].toArray().toVariantList());
}

void UiServer::handleError(QWebSocket *socket, const QJsonValue &id, const int code, const QString &message) {
    const QJsonObject error{{"code", code}, {"message", message}};
    const QJsonObject response{{"jsonrpc", "2.0"}, {"id", id}, {"error", error}};
    socket->sendTextMessage(QString::fromUtf8(QJsonDocument(response).toJson(QJsonDocument::Compact)));
}
